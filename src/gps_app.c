// SPDX-License-Identifier: GPL-3.0-or-later
// ---- GPS (Apps > GPS), the C twin of src/rust/gps.rs: a sky view of the satellites, their signals and the position ----
// APRS+ (Copyright (C) 2026 Manuel - EA7JRS): the satellites in the colour of their constellation (as the GNSS page of the
// APRS LoRa+ app: GPS green, Galileo blue, BeiDou red, GLONASS grey), solid when they are part of the fix; signal bars;
// 2D / 3D and HDOP; the last position with its age when the fix is lost; metric, nautical or imperial units (OK) and
// the position in degrees or in degrees and minutes (#). The readings (mod_gv_get), the page and the settings keys are ui's;
// the second page (the compass and GO TO, nav.inc) is still C in ui. A module (mod.h): the Rust one is the default,
// "make GPS=c" builds this one; tests/gps_app_test.sh compares the two.
#include <stdint.h>
#include <string.h>
#include "mod.h"
#include "ui.h"

static color_t sys_color(int sys)
{
	const color_t c[5] = { C_GREEN, C_GRAY, C_RED, C_BLUE, RGB(200, 200, 205) };
	sys &= 7;
	return c[sys > 4 ? 4 : sys];
}
static void gps_draw_part(int full)
{
	char t[80], *p; mod_gv_t g;
	if (mod_gps_page()) { mod_nav_draw(full); return; }
	if (full) mod_title("GPS");
	mod_gv_get(&g);
	static uint32_t sky_seen, bars_seen; static int16_t legend_seen = -1;
	uint32_t sky = 2166136261u, bars = 2166136261u;
	for (int i = 0; i < g.nsat; i++) {
		sky = (sky ^ (uint32_t)(g.elev[i] | g.az[i] << 8 | (g.snr[i] ? 1u : 0u) << 17 | (uint32_t)(g.sys[i] & 0x80 ? 1 : 0) << 18 | (uint32_t)g.sys[i] << 19)) * 16777619u;
		bars = (bars ^ (uint32_t)(g.snr[i] | g.prn[i] << 8 | (uint32_t)g.sys[i] << 16)) * 16777619u;
	}
	sky ^= (uint32_t)g.nsat << 24; bars ^= (uint32_t)g.nsat << 24;
	static uint16_t prn_at[32];
	if (full) { sky_seen = ~sky; bars_seen = ~bars; legend_seen = -1; for (int i = 0; i < 32; i++) prn_at[i] = 0xFFFF; }
	int told = 0;
	for (int i = 0; i < g.nsat; i++) if (g.sys[i] & 0x80) told = 1;
	int cx = 50, cy = 98, r = 44;
	if (sky != sky_seen) { sky_seen = sky;
	gfx_round(cx - r, cy - r, 2 * r, 2 * r, r, C_CARD, C_BG);
	gfx_round(cx - r * 2 / 3, cy - r * 2 / 3, r * 4 / 3, r * 4 / 3, r * 2 / 3, C_GROUP, C_CARD);
	gfx_round(cx - r / 3, cy - r / 3, r * 2 / 3, r * 2 / 3, r / 3, C_SEP, C_GROUP);
	gfx_text_c(mod_tiny, cx, cy - r + 1, "N", C_DIM, C_CARD);
	static const int16_t sn[16] = { 0, 383, 707, 924, 1000, 924, 707, 383, 0, -383, -707, -924, -1000, -924, -707, -383 };
	for (int pass = 0; pass < 2; pass++)
	for (int i = 0; i < g.nsat; i++) {
		int in = !told || (g.sys[i] & 0x80);
		if (in != pass) continue;
		int rr = (90 - (g.elev[i] > 90 ? 90 : g.elev[i])) * r / 90;
		int a = ((g.az[i] + 11) / 22) & 15;
		int x = cx + rr * sn[a] / 1000, y = cy - rr * sn[(a + 4) & 15] / 1000;
		color_t under = rr > r * 2 / 3 ? C_CARD : rr > r / 3 ? C_GROUP : C_SEP;
		color_t c = g.snr[i] ? sys_color(g.sys[i]) : C_DIM;
		gfx_round(x - 4, y - 4, 8, 8, 4, c, under);
		if (!in) gfx_round(x - 2, y - 2, 4, 4, 2, under, c);
	}
	}
	int x = 104, y = 52;
	gfx_item_t it[5]; char bf[5][32]; int ni = 0;
#define GP_ADD(y_, s_, c_) do { strncpy(bf[ni], s_, 31); bf[ni][31] = 0; it[ni] = (gfx_item_t){ mod_small, (int16_t)x, (int16_t)(y_), c_, bf[ni] }; ni++; } while (0)
	const char *st = !g.gps_on ? "GPS off" : !g.fix ? (g.sentences ? "Searching" : "No data") : g.mode == 2 ? "2D fix" : g.mode == 3 ? (g.quality == 2 ? "3D fix +SBAS" : "3D fix") : "Fix";
	GP_ADD(y, st, g.fix ? (g.mode == 2 || !g.good ? C_ORANGE : C_GREEN) : C_ORANGE);
	p = mod_put_u(t, (uint32_t)g.used, 1, ' '); p = mod_put_s(p, " of "); p = mod_put_u(p, (uint32_t)g.in_view, 1, ' '); mod_put_s(p, " sats");
	GP_ADD(y + 19, t, C_TEXT);
	if (g.hdop10 && g.hdop10 < 990) {
		p = mod_put_s(t, "HDOP "); p = mod_put_u(p, (uint32_t)g.hdop10 / 10, 1, ' '); *p++ = '.'; p = mod_put_u(p, (uint32_t)g.hdop10 % 10, 1, '0');
		GP_ADD(y + 38, t, g.hdop10 <= 20 ? C_TEXT : g.hdop10 <= 50 ? C_ORANGE : C_RED);
		if (g.fix) {
			int e = g.error_m;
			p = mod_put_s(t, "about "); p = mod_put_u(p, g.units == 2 ? (uint32_t)e * 328 / 100 : (uint32_t)e, 1, ' '); p = mod_put_s(p, g.units == 2 ? " ft" : " m");
			if (g.avg_n >= 10) mod_put_s(p, " avg");
			GP_ADD(y + 57, t, g.avg_n >= 10 ? C_GREEN : C_DIM);
		}
	}
	if (!g.fix && g.had_fix) {
		p = mod_put_s(t, "Last ");
		if (g.age_s < 60) { p = mod_put_u(p, g.age_s, 1, ' '); mod_put_s(p, " s ago"); }
		else if (g.age_s < 3600) { p = mod_put_u(p, g.age_s / 60, 1, ' '); mod_put_s(p, " min ago"); }
		else { p = mod_put_u(p, g.age_s / 3600, 1, ' '); mod_put_s(p, " h ago"); }
		GP_ADD(y + 57, t, C_ORANGE);
	}
	if (g.have_time) {
		p = mod_put_u(t, (uint32_t)g.hour, 2, '0'); *p++ = ':'; p = mod_put_u(p, (uint32_t)g.minute, 2, '0'); *p++ = ':';
		p = mod_put_u(p, (uint32_t)g.second, 2, '0'); mod_put_s(p, " UTC");
		GP_ADD(y + 76, t, C_DIM);
	}
#undef GP_ADD
	gfx_text_panel(x, y, SAFE_W - x, 96, C_BG, it, ni);
	if (bars != bars_seen) { bars_seen = bars;
	int n = g.nsat, pitch = 212 / (n < 12 ? 12 : n), k = 0;
	if (pitch > 14) pitch = 14;
	static int pitch_was;
	if (pitch != pitch_was) { pitch_was = pitch; for (int i = 0; i < 32; i++) prn_at[i] = 0xFFFF; }
	if (!n) gfx_fill(0, 145, SAFE_W, 33, C_BG);
	for (int sys = 0; sys < 5 && n; sys++)
	for (int i = 0; i < n; i++) {
		int ss = g.sys[i] & 7;
		if ((ss > 4 ? 4 : ss) != sys) continue;
		int bx = 4 + k++ * pitch, h = g.snr[i] * 22 / 50;
		if (h > 22) h = 22;
		color_t c = sys_color(g.sys[i]);
		if (told && !(g.sys[i] & 0x80)) c = gfx_blend(c, C_BG, 6);
		gfx_fill(bx, 145, pitch, 167 - 145 - h, C_BG);
		if (h) gfx_fill(bx, 167 - h, pitch - 2, h, c);
		gfx_fill(bx + pitch - 2, 167 - h, 2, h, C_BG);
		gfx_fill(bx, 167, pitch - 2, 1, C_SEP);
		gfx_fill(bx + pitch - 2, 167, 2, 1, C_BG);
		if (k - 1 >= 32 || prn_at[k - 1] != g.prn[i]) {
			if (k - 1 < 32) prn_at[k - 1] = (uint16_t)g.prn[i];
			gfx_fill(bx, 168, pitch, 10, C_BG);
			if (pitch >= 10) { char d[3] = { (char)('0' + g.prn[i] % 100 / 10), (char)('0' + g.prn[i] % 10), 0 }; mod_tiny_num(bx + (pitch - 9) / 2, 170, d, C_DIM); }
		}
	}
	if (n) gfx_fill(4 + k * pitch, 145, SAFE_W - 4 - k * pitch, 33, C_BG);
	for (int i = k; i < 32; i++) prn_at[i] = 0xFFFF;
	}
	if (full) gfx_round(CARD_X, 178, CARD_W, 112, 14, C_CARD, C_BG);
	const char *lab[6] = { "Latitude", "Longitude", "Grid", "Altitude", "Speed", "Course" };
	int have = g.fix || g.had_fix;
	color_t vc = g.fix ? C_TEXT : C_DIM;
	gfx_item_t pv[12]; char pb[6][32];
	for (int i = 0; i < 6; i++) {
		int yy = 180 + i * 18;
		pv[i] = (gfx_item_t){ mod_small, 16, (int16_t)yy, C_DIM, lab[i] };
		p = t;
		if (!have) mod_put_s(p, "--");
		else if (i == 0) mod_put_coord(p, g.lat_e5, 0);
		else if (i == 1) mod_put_coord(p, g.lon_e5, 1);
		else if (i == 2) strcpy(t, g.loc);
		else if (i == 3) {
			if (!g.fix || !g.alt_ok) mod_put_s(p, g.fix ? "2D: none" : "--");
			else if (g.units == 2) { p = mod_put_fix(p, g.alt_dm * 328 / 1000, 0); mod_put_s(p, " ft"); }
			else { p = mod_put_fix(p, g.alt_dm / 10, 0); mod_put_s(p, " m"); }
		}
		else if (!g.fix) mod_put_s(p, "--");
		else if (i == 4) mod_put_speed(p, (uint32_t)g.speed10);
		else if (!g.hdg_conf) mod_put_s(p, "--");
		else {
			static const char *const pt[8] = { "N", "NE", "E", "SE", "S", "SW", "W", "NW" };
			int c = (g.hdg10 + 5) / 10 % 360;
			p = mod_put_u(p, (uint32_t)c, 3, '0'); p = mod_put_s(p, " T  "); p = mod_put_s(p, pt[(c * 2 + 45) / 90 % 8]);
			if (g.hdg_conf == 1) mod_put_s(p, " ~");
		}
		strncpy(pb[i], t, 31); pb[i][31] = 0;
		pv[6 + i] = (gfx_item_t){ mod_small, (int16_t)(204 - gfx_text_w(mod_small, pb[i])), (int16_t)yy, i == 5 && !g.speed10 ? C_DIM : vc, pb[i] };
	}
	gfx_text_panel(16, 180, 190, 6 * 18, C_CARD, pv, 12);
	int lk = !g.gps_on ? 2 : g.sentences != 0;
	if (legend_seen == lk) return;
	legend_seen = (int16_t)lk;
	gfx_fill(0, 290, SAFE_W, 18, C_BG);
	if (lk == 2) gfx_text_c(mod_tiny, SAFE_W / 2, 291, "GPS is off: * turns it on", C_ORANGE, C_BG);
	else if (!g.sentences) gfx_text_c(mod_tiny, SAFE_W / 2, 291, "No data from the GPS yet", C_DIM, C_BG);
	else {
		static const char *const nm[4] = { "GPS", "GLO", "BDS", "GAL" };
		const color_t nc[4] = { C_GREEN, C_GRAY, C_RED, C_BLUE };
		int lx = 6;
		for (int i = 0; i < 4; i++) { gfx_round(lx, 295, 6, 6, 3, nc[i], C_BG); gfx_text(mod_tiny, lx + 8, 291, nm[i], C_DIM, C_BG); lx += 10 + gfx_text_w(mod_tiny, nm[i]) + 4; }
		gfx_round(SAFE_W - 20, 295, 6, 6, 3, C_TEXT, C_BG); gfx_round(SAFE_W - 10, 295, 6, 6, 3, C_SEP, C_BG);
	}
}
static void gps_draw(int full) { gps_draw_part(full); }
static void gps_key(int k)
{
	if (k == K_UP || k == K_DOWN || k == K_P1 || k == K_P2) { mod_gps_flip(); gps_draw_part(1); return; }
	if (mod_gps_page()) { mod_nav_key(k); return; }
	const char *tst;
	if (!mod_gps_key(k, &tst)) return;
	gps_draw_part(0);
	if (tst) ui_toast(tst);
}
const module_t gps_module = { .draw = gps_draw, .key = gps_key };
