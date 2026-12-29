// SPDX-License-Identifier: GPL-3.0-or-later
// Weather app changes: Copyright (C) 2026 Manuel - EA7JRS
// ---- Weather (Apps > Weather), the C twin of src/rust/weather.rs: four pages (P1 / P2) ----
//  - NOAA: the seven NOAA Weather Radio channels (WaveX zone, 5-11) with an S-meter each (OK: listen, Up Dn: change);
//  - Alerts: the SAME headers decoded, newest first: what, issued when, for how long, where, by whom (OK: one in full);
//  - APRS: the weather stations heard on APRS, nearest first (anywhere in the world, not only where NOAA is);
//  - Area: up to four SAME county codes; with any set, only alerts for them sound (the others are kept, dimmed).
// What the pages say (the alerts' words, the stations' readings in the units the settings choose, the S levels) is made by the firmware
// (mod_we_get), as are the keys' work and the SAME headers; this is the screen. A module (mod.h): the Rust one is the default,
// "make WEATHER=c" builds this one; tests/weather_app_test.sh compares the two.
#include <stdint.h>
#include <string.h>
#include "mod.h"
#include "ui.h"
#include "icons.h"

#define LIST_Y 52
static void page_title(const mod_we_t *r)
{
	static const char *const nm[4] = { "Weather", "Weather alerts", "APRS weather", "Alert area" };
	mod_title(nm[r->page & 3]);
	gfx_fill(0, 286, SAFE_W, 24, C_BG);
	gfx_text_c(mod_tiny, SAFE_W / 2, 290, "P1 P2: NOAA, alerts, APRS, area", C_DIM, C_BG);
}
static void noaa_row(const mod_we_t *r, int i)
{
	char t[16], f[16];
	int y = 54 + i * 28, sel = i == r->sel, ls = i == r->listening;
	color_t bg = sel ? C_SELBG : C_CARD;
	t[0] = 'W'; t[1] = 'X'; t[2] = (char)('1' + i); t[3] = 0;	// (the zone lists them in the NWS order: WX1 162.550 .. WX7 162.525)
	mod_put_freq(f, r->hz[i], 3);
	{ gfx_item_t it[2] = { { mod_small, 16, (int16_t)(y + 4), SEL_TX(ls ? C_CYAN : C_TEXT, sel), t }, { mod_small, 56, (int16_t)(y + 4), SEL_TX(ls ? C_CYAN : C_DIM, sel), f } };
	  gfx_text_panel(10, y, 112, 27, bg, it, 2); }
	int d = r->dbm[i], s = r->seg[i];
	gfx_fill(122, y, 45, 9, bg); gfx_fill(122, y + 18, 45, 9, bg);
	for (int k = 0; k < 9; k++) { gfx_fill(122 + k * 5, y + 9, 4, 9, k <= s ? mod_scol(k) : gfx_blend(mod_scol(k), bg, 2)); gfx_fill(126 + k * 5, y + 9, 1, 9, bg); }
	char *p = t;
	if (d <= -160) mod_put_s(p, "--");
	else { *p++ = 'S'; if (s <= 8) { *p++ = (char)('1' + (s < 0 ? -1 : s)); *p = 0; } else { *p++ = '9'; *p++ = '+'; mod_put_u(p, (uint32_t)((s - 8) * 10), 1, ' '); } }
	gfx_text_box(mod_small, 167, y, 43, 27, 39 - gfx_text_w(mod_small, t), 4, t, SEL_TX(s >= 0 ? mod_scol(s < 14 ? s : 14) : C_DIM, sel), bg);
}
static void noaa_draw(const mod_we_t *r, int full)
{
	if (full) {
		gfx_round(CARD_X, 50, CARD_W, 7 * 28 + 8, 12, C_CARD, C_BG);
		gfx_fill(0, 258, SAFE_W, 28, C_BG);
		gfx_text_c(mod_tiny, SAFE_W / 2, 262, "OK: listen   Up Dn: change", C_DIM, C_BG);
	}
	for (int i = 0; i < 7; i++) noaa_row(r, i);
}
// centred, on two lines at the space that fits best; the next y
static int lines(const char *s, const font_t *f, int y, color_t c, color_t bg)
{
	char a[48]; int n = (int)strlen(s), best = -1, bw = 9999;
	if (n > 47) n = 47;
	memcpy(a, s, (size_t)n); a[n] = 0;
	int lh = f == mod_big ? 32 : f == mod_small ? 20 : 24;
	if (gfx_text_w(f, a) <= 196) { gfx_text_c(f, SAFE_W / 2, y, a, c, bg); return y + lh + 2; }
	for (int i = 1; i < n; i++) {
		if (a[i] != ' ') continue;
		a[i] = 0; int w1 = gfx_text_w(f, a), w2 = gfx_text_w(f, a + i + 1); a[i] = ' ';
		int w = w1 > w2 ? w1 : w2;
		if (w < bw) { bw = w; best = i; }
	}
	if (best < 0 || bw > 196) return f == mod_small ? (gfx_text_c(f, SAFE_W / 2, y, a, c, bg), y + 24) : lines(s, mod_small, y, c, bg);
	a[best] = 0;
	gfx_text_c(f, SAFE_W / 2, y, a, c, bg); gfx_text_c(f, SAFE_W / 2, y + lh, a + best + 1, c, bg);
	return y + 2 * lh + 2;
}
static void alerts_draw(const mod_we_t *r)
{
	if (r->detail) {
		gfx_fill(0, 50, SAFE_W, 236, C_BG);
		gfx_round(CARD_X, 52, CARD_W, 200, 14, C_CARD, C_BG);
		int y = lines(r->d_name, mod_med, 62, r->d_col, C_CARD);
		gfx_text_c(mod_small, SAFE_W / 2, y, r->d_org, r->d_col, C_CARD); y += 22;
		gfx_text_c(mod_small, SAFE_W / 2, y, r->d_when, r->d_col, C_CARD); y += 22;
		gfx_text_c(mod_tiny, SAFE_W / 2, y, r->d_area, r->d_col, C_CARD); y += 16;
		gfx_text_c(mod_tiny, SAFE_W / 2, y, r->d_by, r->d_col, C_CARD);
		gfx_fill(0, 258, SAFE_W, 28, C_BG);
		gfx_text_c(mod_tiny, SAFE_W / 2, 262, "Back: the list", C_DIM, C_BG);
		return;
	}
	gfx_fill(0, 50, SAFE_W, 236, C_BG);
	if (!r->n) mod_empty_card(LIST_Y, IC_WEATHER, C_ORANGE, "No alerts yet", "SAME headers heard on NOAA", "show here");
	for (int i = 0; i < r->n && i < 5; i++) {
		int y = 52 + i * 41, sel = i == r->sel;
		color_t bg = sel ? C_SELBG : C_CARD;
		gfx_round(CARD_X, y, CARD_W, 39, 10, bg, C_BG);
		gfx_text(gfx_text_w(mod_small, r->row[i].a) > 190 ? mod_tiny : mod_small, 16, y + 2, r->row[i].a, SEL_TX(r->row[i].col, sel), bg);
		gfx_text(mod_tiny, 16, y + 22, r->row[i].b, SEL_TX(C_DIM, sel), bg);
	}
	gfx_fill(0, 258, SAFE_W, 28, C_BG);
	if (r->n) gfx_text_c(mod_tiny, SAFE_W / 2, 262, "OK: the alert in full", C_DIM, C_BG);
}
static void aprs_draw(const mod_we_t *r)
{
	gfx_fill(0, 50, SAFE_W, 236, C_BG);
	if (!r->n) mod_empty_card(LIST_Y, IC_WEATHER, C_CYAN, "No APRS weather yet", r->listen, 0);
	for (int q = 0; q < 5 && r->top + q < r->n; q++) {
		int y = 52 + q * 41, sel = r->top + q == r->sel;
		color_t bg = sel ? C_SELBG : C_CARD;
		gfx_round(CARD_X, y, CARD_W, 39, 10, bg, C_BG);
		gfx_text(mod_small, 16, y + 2, r->row[q].a, SEL_TX(C_TEXT, sel), bg);
		if (r->row[q].c[0]) gfx_text_r(mod_small, 206, y + 2, r->row[q].c, SEL_TX(C_DIM, sel), bg);
		gfx_text(mod_tiny, 16, y + 22, r->row[q].b[0] ? r->row[q].b : "weather station", SEL_TX(C_DIM, sel), bg);
	}
	gfx_fill(0, 258, SAFE_W, 28, C_BG);
	if (r->n) gfx_text_c(mod_tiny, SAFE_W / 2, 262, "OK: its APRS card", C_DIM, C_BG);
}
static void area_draw(const mod_we_t *r)
{
	char t[24];
	gfx_fill(0, 50, SAFE_W, 236, C_BG);
	gfx_round(CARD_X, 52, CARD_W, 4 * 30 + 8, 12, C_CARD, C_BG);
	for (int k = 0; k < 4; k++) {
		int y = 56 + k * 30, sel = k == r->sel;
		color_t bg = sel ? C_SELBG : C_CARD;
		gfx_fill(10, y, 200, 29, bg);
		char *p = mod_put_s(t, "Code "); mod_put_u(p, (uint32_t)k + 1, 1, ' ');
		gfx_text(mod_small, 16, y + 5, t, SEL_TX(C_DIM, sel), bg);
		if (sel && r->edit_n) { memcpy(t, r->edit, (size_t)r->edit_n); for (int i = r->edit_n; i < 6; i++) t[i] = '_'; t[6] = 0; gfx_text_r(mod_med, 204, y + 2, t, SEL_TX(C_ORANGE, sel), bg); }
		else if (r->codes[k]) { *mod_put_u(t, r->codes[k], 6, '0') = 0; gfx_text_r(mod_med, 204, y + 2, t, SEL_TX(C_TEXT, sel), bg); }
		else gfx_text_r(mod_small, 204, y + 5, "none", SEL_TX(C_DIM, sel), bg);
	}
	int y = 56 + 4 * 30 + 12;
	gfx_text_c(mod_small, SAFE_W / 2, y, r->ncodes ? "Only these sound" : "None: every alert sounds", r->ncodes ? C_GREEN : C_DIM, C_BG);
	gfx_text_c(mod_tiny, SAFE_W / 2, y + 24, "Your county's 6-digit SAME code:", C_DIM, C_BG);
	gfx_text_c(mod_tiny, SAFE_W / 2, y + 40, "weather.gov/nwr/counties", C_DIM, C_BG);
	gfx_fill(0, 258, SAFE_W, 28, C_BG);
	gfx_text_c(mod_tiny, SAFE_W / 2, 262, "0-9: type   *: delete   #: clear", C_DIM, C_BG);
}
static void we_draw(int full)
{
	static mod_we_t r;
	mod_we_get(&r);
	if (full) page_title(&r);
	if (r.page == 0) noaa_draw(&r, full);
	else if (r.page == 1) alerts_draw(&r);
	else if (r.page == 2) aprs_draw(&r);
	else area_draw(&r);
}
static void we_open(void) { mod_we_open(); }
static void we_key(int k) { int r = mod_we_key(k); if (r == 1) we_draw(1); else if (r == 2) we_draw(0); }
static int we_back(void) { int r = mod_we_back(); if (!r) return 0; we_draw(r == 1); return 1; }
const module_t weather_module = { .open = we_open, .draw = we_draw, .key = we_key, .back = we_back };
