// Host test: the settings layout move (src/settings.c wxs, settings.h). WaveX's own bytes live outside saved_t; a record
// from a Test build before the move (their bytes inside saved.x, on bytes upstream's rows and P25 systems use) is moved
// where it can be told apart. Also the clashes themselves (what each pair did) and the round trip through the flash.
//   gcc -O1 -Isrc -o build/wxsettings_test tests/wxsettings_test.c src/settings.c && build/wxsettings_test
#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include "settings.h"
#include "flash.h"
static uint8_t sec[2][4096]; static int have[2];
static int idx(uint32_t a) { return a == 0x71E000u ? 0 : a == 0x71F000u ? 1 : -1; }
int flash_read(uint32_t a, void *b, uint32_t n) { int i = idx(a); if (i < 0 || !have[i]) return 0; memcpy(b, sec[i], n); return 1; }
int flash_save(uint32_t a, const void *b, uint32_t n) { int i = idx(a); if (i < 0) return 0; memset(sec[i], 0xFF, 4096); memcpy(sec[i], b, n); have[i] = 1; return 1; }
uint32_t millis(void) { return 0; }
static int fails, oks;
#define CHECK(c, ...) do { if (c) oks++; else { fails++; printf("FAIL " __VA_ARGS__); printf("\n"); } } while (0)
static void be(uint8_t *p, uint32_t v) { p[0] = v >> 24; p[1] = v >> 16; p[2] = v >> 8; p[3] = v; }
// an upstream-style record (as the build before the move saved it): saved_t, seq, ~seq, nothing after
static void old_record(const saved_t *s) { saved_t t = *s; uint32_t h = 2166136261u; extern uint8_t wxs[]; (void)wxs;
	t.magic = 0x57580335u; const uint8_t *p = (const uint8_t *)&t; for (uint32_t i = 0; i < sizeof t - 4; i++) h = (h ^ p[i]) * 16777619u; t.check = h;
	uint8_t r[sizeof t + 8]; memcpy(r, &t, sizeof t); uint32_t sq = 7, nq = ~sq; memcpy(r + sizeof t, &sq, 4); memcpy(r + sizeof t + 4, &nq, 4);
	memset(sec, 0xFF, sizeof sec); memcpy(sec[0], r, sizeof r); have[0] = 1; have[1] = 0; }
static saved_t base(void) { saved_t s; memset(&s, 0, sizeof s); s.magic = 0x57580335u; s.v[9] = 0; s.vfo_hz = 146520000; return s; }
int main(void)
{
	// ---- a fresh radio: the keys start unset, nothing else
	memset(have, 0, sizeof have); settings_load();
	CHECK(wxs[WXS_KEYS] == 0xFF && wxs[WXS_KEYS + 11] == 0xFF && wxs[WXS_CID] == 0 && wxs[WXS_PITCH] == 0 && wxs[WXS_LAY] == 1, "fresh radio: keys unset (0xFF), the rest 0");
	// ---- round trip: the extras survive a save and a load, and the upstream part is exactly saved_t (upstream's own sum)
	wxs[WXS_CID] = 5; wxs[WXS_PITCH] = 0x16; wxs[WXS_HEAR] = 4; wxs[WXS_KEYS + 3] = 9; wxs[WXS_MIG] = 1; saved.x[4] = 0x1A; settings_dirty(); settings_flush();
	memset(wxs, 0, WX_N); saved.x[4] = 0; settings_load();
	CHECK(wxs[WXS_CID] == 5 && wxs[WXS_PITCH] == 0x16 && wxs[WXS_HEAR] == 4 && wxs[WXS_KEYS + 3] == 9 && wxs[WXS_MIG] == 1 && saved.x[4] == 0x1A, "round trip through the flash");
	// a record written by an upstream build (no extras: erased bytes after it) starts the extras from the legacy rules, and saved_t is as it was
	{ saved_t s = base(); s.x[100] = 33; old_record(&s); settings_load(); CHECK(saved.x[100] == 33 && wxs[WXS_LAY] == 1 && wxs[WXS_KEYS] == 0xFF, "upstream record: read as it was, extras unset"); }
	// ---- the P25 systems and the keys (x[4..19]): a frequency stays a system, anything else was keys
	{ saved_t s = base(); be(s.x + 4, 449275000); be(s.x + 8, 460000000); be(s.x + 12, 0); be(s.x + 16, 462562500);
	  old_record(&s); settings_load();
	  CHECK(wxs[WXS_KEYS] == 0xFF && wxs[WXS_KEYS + 4] == 0xFF && wxs[WXS_KEYS + 8] == 0xFF, "four real systems: no key taken, none cleared");
	  uint8_t a[4]; be(a, 449275000); CHECK(!memcmp(saved.x + 4, a, 4), "a system on the grid stays"); }
	{ saved_t s = base(); s.x[4] = 1; s.x[5] = 26; s.x[6] = 0; s.x[7] = 3;	// keys in group 0
	  be(s.x + 8, 462562500);				// a real system in group 1
	  s.x[12] = 4; s.x[13] = 5; s.x[14] = 6; s.x[15] = 7;	// keys in group 2
	  old_record(&s); settings_load();
	  CHECK(wxs[WXS_KEYS] == 1 && wxs[WXS_KEYS + 1] == 26 && wxs[WXS_KEYS + 2] == 0 && wxs[WXS_KEYS + 3] == 3, "keys of group 0 moved");
	  CHECK(wxs[WXS_KEYS + 4] == 0xFF && saved.x[8] == 0x1B, "a real system next to keys: stays, its key rows unset");
	  CHECK(wxs[WXS_KEYS + 8] == 4 && wxs[WXS_KEYS + 11] == 7 && saved.x[12] == 4 && saved.x[4] == 1, "keys of group 2 moved, and shown again at x[4..15] (the CPS reads them there)"); }
	// the sweep at any time (an older CPS saves its key rows at x[4..15]): keys moved, a system next to them kept, all zero left
	{ saved_t s = base(); old_record(&s); settings_load(); be(saved.x + 4, 0x00010203u); be(saved.x + 8, 462562500); be(saved.x + 12, 0); wxs[WXS_KEYS + 8] = 77;
	  settings_wx_sweep_keys();
	  CHECK(wxs[WXS_KEYS + 1] == 1 && wxs[WXS_KEYS + 3] == 3 && saved.x[5] == 1 && saved.x[7] == 3, "sweep: a group of small bytes moves, and stays shown");
	  CHECK(saved.x[8] == 0x1B && wxs[WXS_KEYS + 4] == 0xFF, "sweep: a system stays");
	  CHECK(wxs[WXS_KEYS + 8] == 77, "sweep: all zero is left (set earlier stays)"); }
	// ---- the marker x[19] = 1: taken out; a real fourth system is kept
	{ saved_t s = base(); s.x[19] = 1; old_record(&s); settings_load(); CHECK(wxs[WXS_MIG] == 1 && saved.x[19] == 0, "marker moved out of the fourth system"); }
	{ saved_t s = base(); be(s.x + 16, 462562500); old_record(&s); settings_load(); CHECK(wxs[WXS_MIG] == 0 && saved.x[16] == 0x1B, "a real fourth system: no marker, kept"); }
	// ---- Call sign ID at x[51..59]: moved only with "when" on; rows' bytes cleared to 0xFF; with "when" off the bytes are the rows'
	{ saved_t s = base(); uint8_t c[9] = { 1, 2, 3, 4, 0x45, 6, 7, 8, 9 }; memcpy(s.x + 51, c, 9); old_record(&s); settings_load();
	  CHECK(!memcmp(wxs + WXS_CID, c, 9) && saved.x[51] == 0xFF && saved.x[59] == 0xFF, "call sign with 'when' on: moved, rows set to their defaults"); }
	{ saved_t s = base(); uint8_t c[9] = { 1, 1, 0, 1, 2, 0, 1, 0, 0 }; memcpy(s.x + 51, c, 9); old_record(&s); settings_load();
	  CHECK(wxs[WXS_CID] == 0 && !memcmp(saved.x + 51, c, 9), "'when' off: the bytes stay as the rows' own"); }
	// ---- Morse pitch at x[188] (the Theme row, 0..17): a value Theme can't have is ours
	{ saved_t s = base(); s.x[188] = 0x16; old_record(&s); settings_load(); CHECK(wxs[WXS_PITCH] == 0x16 && saved.x[188] == 0xFF, "pitch with the Voice nibble: moved, Theme to its default"); }
	{ saved_t s = base(); s.x[188] = 6; old_record(&s); settings_load(); CHECK(wxs[WXS_PITCH] == 0 && saved.x[188] == 6, "6 could be a Theme: kept as the Theme, pitch 700"); }
	// ---- Hear only at x[131..132]: not carried; the typed talk group stays when the TG row is Custom (12), else the stale bytes are cleared
	{ saved_t s = base(); s.v[9] = 12; be(s.x + 130, 0); s.x[130] = 91; s.x[131] = 12; old_record(&s); settings_load();
	  CHECK(wxs[WXS_HEAR] == 0 && wxs[WXS_HEAR + 1] == 0 && saved.x[130] == 91 && saved.x[131] == 12, "typed talk group in use: kept, Hear only on for all lists"); }
	{ saved_t s = base(); s.v[9] = 3; s.x[131] = 12; old_record(&s); settings_load(); CHECK(saved.x[130] == 0xFF && saved.x[131] == 0xFF && saved.x[132] == 0xFF && saved.x[133] == 0xFF, "typed talk group not in use: stale bytes cleared"); }
	// ---- once the extras block is there, nothing is migrated again
	{ saved_t s = base(); s.x[188] = 0x16; old_record(&s); settings_load(); settings_dirty(); settings_flush(); wxs[WXS_PITCH] = 3; saved.x[188] = 7; settings_dirty(); settings_flush(); settings_load();
	  CHECK(wxs[WXS_PITCH] == 3 && saved.x[188] == 7, "a record with the extras block is taken as it is"); }
	// ---- upstream's layout is untouched: saved_t is the size and the offsets it had
	CHECK(sizeof(saved_t) == SAVED_T_SIZE && __builtin_offsetof(saved_t, x) == SAVED_T_X, "saved_t is as it was: size %zu, x at %zu", sizeof(saved_t), __builtin_offsetof(saved_t, x));
	printf("%d ok, %d fail\n", oks, fails);
	return fails != 0;
}
