// SPDX-License-Identifier: GPL-3.0-or-later
#include "settings.h"
#include "flash.h"
#include "mini.h"

#define MAGIC 0x57580335u	// "WX" layout 5
#define MAGIC4 0x57580334u	// layout 4 (0.6.x): carried over
saved_t saved;
static int dirty;
static uint32_t wait_ms;

static uint32_t sum(const saved_t *s)
{
	const uint8_t *p = (const uint8_t *)s;
	uint32_t h = 2166136261u;
	for (uint32_t i = 0; i < sizeof *s - 4; i++) h = (h ^ p[i]) * 16777619u;
	return h;
}

// Two 4 KB sectors used in turn (flash.h FLASH_SETTINGS, FLASH_SETTINGS2), each holding the block and a save count;
// the newer good one wins at power-on, so a save cut short by the power can't lose everything. Every save is read back.
// Before 0.6.5 the block lived at 0xFFF000 (FLASH_SETTINGS_OLD): read once if neither new sector has one.
#define WXMAGIC 0x57580401u	// "WX" + the extras block (settings.h wxs)
typedef struct { uint32_t magic; uint8_t b[WX_N]; uint32_t check; } wxext_t;
typedef struct { saved_t s; uint32_t seq, seq_check; wxext_t ext; } rec_t;	// (upstream's record ends at seq_check)
uint8_t wxs[WX_N];
static rec_t rec, back;			// a save and its read-back; 1.5: also the two sectors read at power-on (4 KB of RAM)
static uint32_t seq, next_addr;
static int8_t last_ok = -1;		// -1 no save yet, 1 saved and read back, 0 the write didn't stick
static uint32_t saves;

// Layout 4 ended after last_lat / last_lon with its check word; its record's save count followed
#define OLD4 ((uint32_t)((const uint8_t *)&((saved_t *)0)->nxdn_id - (const uint8_t *)0))
static uint32_t sum_n(const uint8_t *p, uint32_t n)
{
	uint32_t h = 2166136261u;
	for (uint32_t i = 0; i < n; i++) h = (h ^ p[i]) * 16777619u;
	return h;
}
static uint32_t ext_sum(const wxext_t *e) { return sum_n((const uint8_t *)e, (uint32_t)((const uint8_t *)&e->check - (const uint8_t *)e)); }
static uint32_t be32(const uint8_t *p) { return (uint32_t)p[0] << 24 | (uint32_t)p[1] << 16 | (uint32_t)p[2] << 8 | p[3]; }
// A P25 scan system is a frequency (4 bytes, high first, saved.x[4..19]): in the radio's range and on a 6.25 kHz step. The
// four-byte groups of the knob and key rows (Test builds before the move) almost never look like one
static int is_sys(uint32_t h) { return h >= 100000000u && h <= 1300000000u && h % 6250u == 0; }
// A record with no extras block: a radio from upstream, or from a Test build before the move (940c539, bdb5727 and older).
// What those Test builds put inside saved.x on bytes that belong to something else is moved here when it can be told apart
// from what really lives there; what can't is left (the rule is in each step). Only on a radio that has saved before.
// The knob, P1, P2 and quick menu rows are kept in wxs (WXS_KEYS), but the CPS reads and writes them at x[4..15], over the
// P25 scan systems (x[4..19], 4 bytes each), and checks after a save that the radio kept what it wrote. So x[4..15] is a
// mirror of wxs for every group of 4 that is not a P25 system (a system: a frequency on the 6.25 kHz grid, or any byte over 47:
// a key choice never goes higher). A group that is a system is left alone, and the keys of that group are not shown on the
// cable (the CPS shows the system's bytes and writes them back unchanged; saving it changes nothing). Run whenever the
// settings change (settings_dirty) and after a CPS save: a byte of x that differs from what was last shown is the CPS's
// (or an older Test build's) write and goes into wxs, then x shows wxs again. A row never set (0xFF) shows 0
static uint16_t keys_pub[12];			// what x[4..15] showed last; 0xFFFF: not shown (the group is a system)
int settings_p25_sys(uint32_t h) { return h && (is_sys(h) || (h >> 24) > 47 || ((h >> 16) & 255) > 47 || ((h >> 8) & 255) > 47 || (h & 255) > 47); }
void settings_wx_forget(void) { for (int i = 0; i < 12; i++) keys_pub[i] = 0xFFFF; }	// x[4..15] was rewritten here (P25 systems): nothing in it is the CPS's
void settings_wx_sweep_keys(void)
{
	for (int g = 0; g < 3; g++) {
		uint8_t *p = saved.x + 4 + 4 * g;
		if (settings_p25_sys(be32(p))) { for (int j = 0; j < 4; j++) keys_pub[4 * g + j] = 0xFFFF; continue; }
		for (int j = 0; j < 4; j++) {
			int i = 4 * g + j; uint8_t *w = wxs + WXS_KEYS + i;
			if (keys_pub[i] != 0xFFFF && p[j] != keys_pub[i]) { *w = p[j]; dirty = 1; }
			p[j] = *w == 0xFF ? 0 : *w; keys_pub[i] = p[j];
		}
	}
}
#define wx_sweep_keys settings_wx_sweep_keys
static void wx_migrate_legacy(int had)
{
	memset(wxs, 0, sizeof wxs);
	memset(wxs + WXS_KEYS, 0xFF, 12);
	wxs[WXS_LAY] = 1;
	if (!had) return;
	uint8_t *x = saved.x;
	for (int i = 0; i < 12; i++) keys_pub[i] = be32(x + 4 + (i & ~3)) ? 0x100 : 0;	// (nothing shown yet: a group with anything in it is taken whole, zeros too)
	wx_sweep_keys();
	// the "moved to 1.7" marker was x[19] = 1, the last byte of the fourth system: 1 is not on the grid, so a system there is
	// real; otherwise the marker is taken out and the group cleared
	if (x[19] == 1 && !is_sys(be32(x + 16))) { wxs[WXS_MIG] = 1; memset(x + 16, 0, 4); }
	else if (!is_sys(be32(x + 16)) && be32(x + 16)) memset(x + 16, 0, 4);
	// the Call sign ID was kept at x[51..59], over nine Settings rows (VOX .. Start-up sound). It is only taken as the call
	// sign's when "when" (the top 2 bits of x[55]) says it is on; then the rows' bytes are cleared to 0xFF (a value no row
	// accepts: they start at their defaults). With "when" off the bytes stay as they are (rows, or an unused call sign)
	if (x[55] >> 6) { memcpy(wxs + WXS_CID, x + 51, 9); memset(x + 51, 0xFF, 9); }
	// the Morse pitch (and the Morse / Voice choice) was x[188], the Theme row's byte (0..17): a value the Theme can't be is ours
	if (x[188] >= 18 && x[188] != 0xFF) { wxs[WXS_PITCH] = x[188]; x[188] = 0xFF; }
	// "Hear only" was x[131..132], inside the typed talk group (x[130..133]): the two can't be told apart (a typed 3100 reads
	// as "Hear only off" on two lists). The typed talk group stays; Hear only starts on for every list. Unless the row says the
	// typed one is not in use (the TG row is not Custom), then the bytes are stale and cleared
	if (saved.v[9] != 12) memset(x + 130, 0xFF, 4);
}
static void wx_take(const rec_t *r, int had)
{
	if (r->ext.magic == WXMAGIC && r->ext.check == ext_sum(&r->ext)) {
		memcpy(wxs, r->ext.b, WX_N);
		for (int i = 0; i < 12; i++) keys_pub[i] = saved.x[4 + i];		// what the saved x[4..15] shows is not a CPS write: show wxs there now
		wx_sweep_keys(); return;
	}
	wx_migrate_legacy(had);
}
static int load_from(uint32_t addr, rec_t *r, int with_seq)
{
	if (!flash_read(addr, r, sizeof *r)) return 0;
	if (r->s.magic == MAGIC4) {			// a layout 4 block: the new fields start out zero (defaults)
		const uint8_t *p = (const uint8_t *)&r->s;
		uint32_t chk, sq, sqc;
		memcpy(&chk, p + OLD4, 4); memcpy(&sq, p + OLD4 + 4, 4); memcpy(&sqc, p + OLD4 + 8, 4);
		if (chk != sum_n(p, OLD4)) return 0;
		if (with_seq && sqc != ~sq) return 0;
		memset((uint8_t *)&r->s + OLD4, 0, sizeof r->s - OLD4);
		r->s.magic = MAGIC; r->s.check = sum(&r->s);
		r->seq = sq; r->seq_check = ~sq;
		return 1;
	}
	if (r->s.magic != MAGIC || r->s.check != sum(&r->s)) return 0;
	if (with_seq && r->seq_check != ~r->seq) return 0;
	return 1;
}
void settings_load(void)
{
	rec_t *a = &rec, *b = &back;		// (no save runs meanwhile: settings_flush fills both again)
	int ga = load_from(FLASH_SETTINGS, a, 1), gb = load_from(FLASH_SETTINGS2, b, 1);
	if (ga && (!gb || (int32_t)(a->seq - b->seq) > 0)) { saved = a->s; wx_take(a, 1); seq = a->seq; next_addr = FLASH_SETTINGS2; return; }
	if (gb) { saved = b->s; wx_take(b, 1); seq = b->seq; next_addr = FLASH_SETTINGS; return; }
	next_addr = FLASH_SETTINGS; seq = 0;
	if (load_from(FLASH_SETTINGS_OLD, a, 0)) { saved = a->s; wx_take(a, 1); return; }	// an earlier WaveX's settings
	wx_migrate_legacy(0);
	memset(&saved, 0, sizeof saved);
	saved.magic = MAGIC;
	saved.v[0] = 0xFF;		// "no values yet": the UI keeps its defaults
	saved.vfo_hz = 146520000;
	saved.fm_khz = 100000;
	saved.b_idx = 11;
	saved.ssid = 7;			// 7: a handheld
	saved.last_lat = saved.last_lon = 0x7FFFFFFF;
}
void settings_dirty(void) { dirty = 1; wait_ms = 0; settings_wx_sweep_keys(); }
void settings_flush(void)
{
	if (!dirty) return;
	saved.check = sum(&saved);
	rec.s = saved; rec.seq = seq + 1; rec.seq_check = ~rec.seq;
	rec.ext.magic = WXMAGIC; memcpy(rec.ext.b, wxs, WX_N); rec.ext.check = ext_sum(&rec.ext);
	int ok = 0;
	for (int tries = 0; tries < 2 && !ok; tries++) {
		ok = flash_save(next_addr, &rec, sizeof rec) && flash_read(next_addr, &back, sizeof back)
			&& !memcmp(&back, &rec, sizeof rec);
	}
	last_ok = (int8_t)ok;
	if (ok) { seq = rec.seq; saves++; next_addr = next_addr == FLASH_SETTINGS ? FLASH_SETTINGS2 : FLASH_SETTINGS; }
	dirty = 0;
}
void settings_tick(uint32_t ms)
{
	if (!dirty) return;
	wait_ms += ms;
	if (wait_ms >= 2000) settings_flush();	// 2 s after the last change: one write for a run of changes
}
int settings_state(uint32_t *count) { *count = saves; return last_ok; }
