// SPDX-License-Identifier: GPL-3.0-or-later
// ---- Channels and Zones (the C twin of src/rust/zones.rs): the zone list, a zone's channels, the keys that add, move, delete, rename,
// tick and copy. Two modules (mod.h): the Rust one is the default, "make ZONES=c" builds this one (after a make clean).
// tests/zones_test.sh compares them. The channel editor is the firmware's (ched_open): the Rust and the C one both open it.
#include <stdint.h>
#include <string.h>
#include "mod.h"
#include "ui.h"
#include "icons.h"

#define ZONE_MEM 1	// radio.h
#define ZONE_RPT 2
enum { ZTICK_W = 14 };
static int ch_zone;
static char ch_title[24];
static int ch_edit, ch_tap = -1, ch_tapi; static char ch_name[12]; static uint32_t ch_tap_ms;
static uint32_t del_ms = 999999; static int del_i = -1;
static uint8_t zmap[200]; static int zmap_n;
static int zdel_z = -1;
static int zr_on, zr_z; static char zr_buf[17];

static void ch_row(int i, char *a, char *b)
{
	mod_zc_t c; mod_zchan(ch_zone, i, &c);
	strncpy(a, c.name, 16); a[16] = 0;
	char *p = mod_put_freq(b, c.rx, 3);
	static const char *const dtag[9] = { "", " DMR", " NXDN", " P25", " NX96", " dPMR", " YSF", " M17", " DS" };
	if (c.digital && gfx_text_w(mod_small, a) + gfx_text_w(mod_small, b) + gfx_text_w(mod_small, dtag[c.digital <= 8 ? c.digital : 5]) + 10 <= 188)
		p = mod_put_s(p, dtag[c.digital <= 8 ? c.digital : 5]);
	if (mod_chan_skip(ch_zone, i)) mod_put_s(p, "  skip");
}
static void zmap_build(void) { zmap_n = 0; for (int z = 0; z < mod_zcount() && zmap_n < 200; z++) if (mod_zone_shown(z)) zmap[zmap_n++] = (uint8_t)z; if (!zmap_n) zmap[zmap_n++] = 0; }
static int zmap_pos(int z) { for (int i = 0; i < zmap_n; i++) if (zmap[i] == z) return i; return 0; }
static int zmap_step(int z, int d) { zmap_build(); int p = zmap_pos(z); return zmap[(p + d + zmap_n) % zmap_n]; }
static void zone_row(int i, char *a, char *b)
{
	int z = i < zmap_n ? zmap[i] : 0;
	strncpy(a, mod_zname(z), 14); a[14] = 0;
	char *p = mod_put_u(b, (uint32_t)mod_zlen(z), 1, ' ');
	mod_put_s(p, mod_zcode(z) ? " ch  old" : " ch");
}
static void zone_tick_icon(int i, int x, int y, color_t bg)
{
	int z = i < zmap_n ? zmap[i] : 0;
	int checked = mod_zone_ch(z);
	color_t row[ZTICK_W];
	for (int line = 0; line < ZTICK_W; line++) {
		int edge = line < ZTICK_W / 2 ? line : ZTICK_W - 1 - line;
		gfx_round_row(row, ZTICK_W, 4, edge, checked ? C_GREEN : C_DIM, bg);
		if (!checked && edge >= 2) gfx_round_row(row + 2, ZTICK_W - 4, 3, edge - 2, bg, C_DIM);
		if (checked) {
			for (int k = 0; k < 3; k++) if (line == 7 + k || line == 8 + k) row[3 + k] = row[4 + k] = C_BG;
			for (int k = 0; k < 5; k++) if (line == 8 - k || line == 9 - k) row[6 + k] = row[7 + k] = C_BG;
		}
		gfx_row(x, y + line, row, ZTICK_W);
	}
}
static void zones_list_set(int sel) { mod_list_set(zmap_n, sel, zone_row); mod_list_icon(zone_tick_icon, ZTICK_W); }
void channels_open(int z)
{
	ch_zone = z;
	mod_list_set(mod_zlen(z), z == mod_cur_zone() && !mod_is_vfo() ? mod_cur_index() : 0, ch_row);
	strncpy(ch_title, mod_zname(z), 16); ch_title[16] = 0;
}
void channels_draw(void)
{
	if (ch_edit) { mod_title("Rename"); gfx_round(CARD_X, 120, CARD_W, 40, 12, C_CARD, C_BG); gfx_text(mod_med, 16, 128, ch_name[0] ? ch_name : "", C_TEXT, C_CARD);
		gfx_fill(16 + gfx_text_w(mod_med, ch_name) + 1, 130, 2, 20, C_BLUE);
		gfx_text_c(mod_tiny, SAFE_W / 2, 180, "Letters on 2-9, 0 space", C_DIM, C_BG); gfx_text_c(mod_tiny, SAFE_W / 2, 196, "OK: save   Back: delete / leave", C_DIM, C_BG); return; }
	int n = mod_list_n();
	mod_list_draw(ch_title, ch_zone == ZONE_MEM ? (n ? (mod_offer() ? "8: save the shared channel" : "OK: listen   *: delete   #: rename   0: share   4: scan skip") : "Tools > Save VFO adds channels")
		: mod_zmine(ch_zone) ? (n ? "OK: listen   #: edit   5: add   *: delete   2 8: move" : "5: add a channel here") : ch_zone == 0 ? "OK: listen   4: scan skip   1: find" : "OK: listen   P1 P2: zone   1: find");
	if (!n) mod_list_empty(IC_CHANNELS, C_GREEN, "No channels yet", ch_zone == ZONE_MEM ? "Tools > Save VFO keeps what you hear" : mod_zmine(ch_zone) ? "5 adds the one the radio is on" : "This zone is empty");
}
static void ch_draw(int full) { (void)full; channels_draw(); }
static int channels_key11(int k)
{
	int mine = mod_zmine(ch_zone), n = mod_list_n(), i = mod_list_sel();
	if (k == K_1) { mod_open_find(); return 1; }
	if ((k == K_3 || k == K_9) && n) {
		int step = k == K_9 ? mod_lrows() : -mod_lrows();
		int s = i + step < 0 ? 0 : i + step >= n ? n - 1 : i + step, t = mod_list_top(), r = mod_lrows();
		mod_list_set_sel(s); mod_list_set_top(s < t ? s : s >= t + r ? s - r + 1 : t);
		channels_draw(); return 1;
	}
	if (k == K_7 && n) {
		int pz, pi; if (mod_prio(&pz, &pi) && pz == ch_zone && pi == i) { mod_set_prio(-1, 0); ui_toast("Priority channel off"); }
		else { mod_set_prio(ch_zone, i); ui_toast(mod_prio_on() ? "Priority channel set" : "Priority set: turn on Settings >\nScan & more > Priority ch."); }
		return 1;
	}
	if (k == K_4 && n) {
		int on = !mod_chan_skip(ch_zone, i);
		if (mod_chan_skip_set(ch_zone, i, on)) { mod_list_row(i); ui_toast(on ? "Left out of scans" : "Back in the scans"); }
		else ui_toast("Yours, Memories and WaveX's channels only");
		return 1;
	}
	if (!mine) return 0;
	if (k == K_HASH && n) { mod_ched_edit(ch_zone, i); return 1; }
	if (k == K_5) { mod_ched_add(ch_zone); return 1; }
	if (k == K_STAR && n) {
		if (del_i == i && del_ms < 2000) {
			del_i = -1;
			int ok = mod_chan_remove(ch_zone, i);
			int keep = i; channels_open(ch_zone); n = mod_list_n(); i = keep < n ? keep : n - 1; if (i < 0) i = 0;
			mod_list_set_sel(i); mod_list_set_top(i >= mod_lrows() ? i - mod_lrows() + 1 : 0);
			channels_draw(); ui_toast(ok ? "Deleted" : "Not deleted"); return 1;
		}
		del_i = i; del_ms = 0; ui_toast("Press * again to delete"); return 1;
	}
	if ((k == K_2 || k == K_8) && n > 1) {
		int to = i + (k == K_8 ? 1 : -1);
		if (to < 0 || to >= n) return 1;
		if (mod_chan_move(ch_zone, i, to)) { int t = mod_list_top(), r = mod_lrows(); mod_list_set_sel(to); mod_list_set_top(to < t ? to : to >= t + r ? to - r + 1 : t); channels_draw(); }
		else ui_toast("Not moved");
		return 1;
	}
	return 0;
}
static void ch_key(int k)
{
	if (ch_edit) {
		int n = (int)strlen(ch_name);
		if (k >= K_0 && k <= K_9) {
			static const char *const nt[10] = { " 0", "-/1", "ABC2", "DEF3", "GHI4", "JKL5", "MNO6", "PQRS7", "TUV8", "WXYZ9" };
			int d = k - K_0, m = (int)strlen(nt[d]);
			if (d == ch_tap && ch_tap_ms < 1000 && n) { ch_tapi = (ch_tapi + 1) % m; ch_name[n - 1] = nt[d][ch_tapi]; }
			else if (n < 11) { ch_tapi = 0; ch_name[n] = nt[d][0]; ch_name[n + 1] = 0; }
			ch_tap = d; ch_tap_ms = 0;
		} else if (k == K_OK) { if (n) mod_mem_rename(mod_list_sel(), ch_name); ch_edit = 0; channels_open(ZONE_MEM); ui_toast("Renamed"); }
		channels_draw(); return;
	}
	if (channels_key11(k)) return;
	if (k == K_8 && ch_zone == ZONE_MEM && mod_offer()) {
		if (mod_offer_save()) { channels_open(ZONE_MEM); ui_toast("Shared channel saved"); }
		else ui_toast("Memories full or bad channel");
		channels_draw(); return;
	}
	if (k == K_0 && mod_list_n()) { const char *m = mod_share_chan(ch_zone, mod_list_sel()); ui_toast(m); return; }
	if (k == K_HASH && ch_zone == ZONE_MEM && mod_list_n()) { ch_edit = 1; ch_name[0] = 0; ch_tap = -1; channels_draw(); return; }
	if (k == K_OK && mod_list_n()) { mod_select(ch_zone, mod_list_sel()); mod_home(); return; }
	if (k == K_STAR && ch_zone == ZONE_MEM && mod_list_n()) {
		mod_mem_delete(mod_list_sel());
		channels_open(ZONE_MEM); channels_draw(); ui_toast("Deleted"); return;
	}
	if ((k == K_P1 || k == K_P2) && mod_zcount() > 1) {
		channels_open(zmap_step(ch_zone, k == K_P2 ? 1 : -1));
		channels_draw(); return;
	}
	mod_list_key(k);
}
static int ch_back(void)
{
	if (!ch_edit) return 0;
	int n = (int)strlen(ch_name); if (n) ch_name[n - 1] = 0; else ch_edit = 0; ch_tap = -1; channels_draw(); return 1;
}
static void ch_tick(uint32_t ms) { ch_tap_ms += ms; del_ms += ms; }
const module_t channels_module = { .draw = ch_draw, .key = ch_key, .back = ch_back, .tick = ch_tick };

// ---- the zones list
void zones_open(void) { zmap_build(); zdel_z = -1; zones_list_set(zmap_pos(mod_cur_zone())); }
static void zren_draw(void)
{
	char t[80], *p = mod_put_s(t, zr_buf); mod_put_s(p, "_");
	mod_title("Zone name");
	gfx_round(CARD_X, 70, CARD_W, 70, 14, C_CARD, C_BG);
	gfx_text_c(gfx_text_w(mod_med, t) <= CARD_W - 16 ? mod_med : mod_small, SAFE_W / 2, 94, t, C_TEXT, C_CARD);
	gfx_text_c(mod_tiny, SAFE_W / 2, 262, "0-9: letters   #: delete", C_DIM, C_BG);
	gfx_text_c(mod_tiny, SAFE_W / 2, 278, "OK: save   Back: leave it", C_DIM, C_BG);
}
static const char *zone_hint(void)
{
	int z = mod_list_n() && mod_list_sel() < zmap_n ? zmap[mod_list_sel()] : -1;
	return z >= 0 && mod_zmine(z) ? (zdel_z == z ? "* again: delete this zone" : "OK: open   0: tick   #: new zone   *: delete   7: rename")
		: z >= 0 && mod_zcode(z) ? "OK: open   0: tick   5: copy to my zones" : "OK: open   0: tick   #: new zone";
}
static void zones_draw(int full)
{
	(void)full;
	if (zr_on) { zren_draw(); return; }
	mod_list_draw("Zones", zone_hint());
}
int zones_typing(void) { return zr_on; }
static void zones_key(int k)
{
	if (zr_on) {
		int n = (int)strlen(zr_buf);
		if (k >= K_0 && k <= K_9) mod_multitap(zr_buf, 16, k);
		else if (k == K_HASH) { if (n) zr_buf[n - 1] = 0; mod_tap_reset(); }
		else if (k == K_BACK) zr_on = 0;
		else if (k == K_OK) {
			zr_on = 0;
			int ok = n && mod_zone_rename(zr_z, zr_buf);
			zones_draw(1);
			if (n) ui_toast(ok ? "Renamed" : "Not renamed");
			return;
		}
		else return;
		zones_draw(1);
		return;
	}
	int n = mod_list_n(), i = mod_list_sel();
	if (k == K_HASH) {
		char nm[80] = "My channels"; int zn = mod_zones_n();
		if (zn) { char *p = mod_put_s(nm, "Zone "); mod_put_u(p, (uint32_t)zn + 1, 1, ' '); }
		int z = mod_zone_new(nm);
		if (z < 0) { ui_toast("No room for another zone"); return; }
		channels_open(3 + z); mod_set_app_channels(); channels_draw();
		ui_toast("New zone: 5 adds a channel"); return;
	}
	if (k == K_OK && n) { channels_open(zmap[i]); mod_set_app_channels(); channels_draw(); return; }
	if (k == K_STAR && n && mod_zmine(zmap[i])) {
		int z = zmap[i];
		if (zdel_z != z || del_ms > 3000) { zdel_z = z; del_ms = 0; zones_draw(1); return; }
		ui_toast("Deleting...");
		int ok = mod_zone_delete(z);
		zdel_z = -1;
		zmap_build(); zones_list_set(i < zmap_n ? i : zmap_n - 1);
		ui_toast(ok ? "Zone deleted" : "Couldn't delete it"); zones_draw(1); return;
	}
	if (k == K_0 && n) {
		int z = zmap[i], on = !mod_zone_ch(z);
		zdel_z = -1;
		if (!mod_zone_ch_set(z, on)) { ui_toast("Couldn't save that"); return; }
		int moved = on && mod_zlen(z) && (mod_is_vfo() || !mod_zone_ch(mod_cur_zone()));
		if (moved) mod_select(z, 0);
		zones_draw(1);
		ui_toast(!on ? "Out of channel mode" : moved ? "In channel mode: on this zone now" : mod_zone_ch_count() > 1 ? "In channel mode with the others" : mod_zlen(z) ? "In channel mode" : "In channel mode (no channels yet)");
		return;
	}
	if (k == K_7 && n && mod_zmine(zmap[i])) {
		zr_z = zmap[i]; zr_on = 1; mod_tap_reset();
		strncpy(zr_buf, mod_zname(zr_z), 16); zr_buf[16] = 0;
		zones_draw(1); return;
	}
	if (k == K_STAR && n) {
		int z = zmap[i];
		ui_toast(z == 0 ? "Built in. Settings can hide it" : z == ZONE_MEM ? "Open it: * deletes a memory" : z == ZONE_RPT ? "Loaded from the PC page"
			: mod_zcode(z) ? "Old zone: 5 copies it" : "Part of this firmware");
		return;
	}
	if (k == K_5 && n && mod_zcode(zmap[i])) {
		ui_toast("Copying...");
		int nz = mod_zone_copy(zmap[i]);
		zmap_build(); zones_list_set(nz >= 0 ? zmap_pos(nz) : i);
		ui_toast(nz >= 0 ? "Copied to your zones" : "No room for another zone"); zones_draw(1); return;
	}
	zdel_z = -1;
	mod_list_key(k);
	if (k == K_UP || k == K_DOWN) mod_list_hint(zone_hint());
}
const module_t zones_module = { .draw = zones_draw, .key = zones_key };
