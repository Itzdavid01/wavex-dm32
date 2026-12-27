// SPDX-License-Identifier: GPL-3.0-or-later
// ---- Signal graph (the C twin of src/rust/graph.rs): dBm on this frequency over the last seconds, even with the squelch shut
// (antenna pointing). OK: auto or fixed scale, Up/Down: the time across. A module (mod.h) in its own file: the Rust one is the default,
// "make GRAPH=c" builds this one (after a make clean). tests/graph_test.sh compares the two.
#include <stdint.h>
#include "mod.h"
#include "ui.h"

#define GR_X 34			// 1.7: the scale is left of the graph (it was in it, and the sweep wiped it each time round)
#define GR_Y 96
#define GR_W 180
#define GR_H 150
static int gr_x, gr_scale_auto, gr_lo = -130, gr_hi = -40, gr_win = 3;	// window: 2, 5, 10, 20, 30 s
static const uint8_t gr_secs[5] = { 2, 5, 10, 20, 30 };
static int16_t gr_v[GR_W];
static int gr_y(int dbm) { int y = GR_Y + GR_H - 1 - (dbm - gr_lo) * (GR_H - 1) / (gr_hi - gr_lo); return y < GR_Y ? GR_Y : y > GR_Y + GR_H - 1 ? GR_Y + GR_H - 1 : y; }
static void graph_labels(void)
{
	char t[80];
	gfx_fill(0, GR_Y - 10, GR_X - 3, GR_H + 20, C_BG);
	for (int d = -120; d <= -40; d += 20) if (d > gr_lo && d < gr_hi) {
		int y = gr_y(d);
		t[0] = '-'; mod_put_u(t + 1, (uint32_t)-d, 1, ' '); gfx_text_r(mod_tiny, GR_X - 5, y - 8, t, C_DIM, C_BG);
	}
}
static void graph_grid_col(int x)		// one column of the card with its grid lines (the sweep clears as it goes)
{
	int y0 = GR_Y;				// 1.5: the card between the grid dots, each pixel once (issue #74)
	for (int d = -40; d >= -120; d -= 20) if (d > gr_lo && d < gr_hi) {
		int y = gr_y(d);
		if (y > y0) gfx_fill(GR_X + x, y0, 1, y - y0, C_CARD);
		if (y >= y0) { gfx_fill(GR_X + x, y, 1, 1, C_GROUP); y0 = y + 1; }
	}
	if (y0 < GR_Y + GR_H) gfx_fill(GR_X + x, y0, 1, GR_Y + GR_H - y0, C_CARD);
}
static void graph_frame(void)
{
	gfx_round(GR_X - 2, GR_Y - 2, GR_W + 4, GR_H + 4, 6, C_CARD, C_BG);
	for (int d = -120; d <= -40; d += 20) if (d > gr_lo && d < gr_hi) gfx_fill(GR_X, gr_y(d), GR_W, 1, C_GROUP);
	graph_labels();
}
static void graph_draw(int full)
{
	char t[80], *p;
	int d = mod_dbm();
	if (full) {
		mod_title("Signal graph");
		p = mod_put_freq(t, mod_hz(), 4); mod_put_s(p, " MHz");
		gfx_text_c(mod_small, SAFE_W / 2, 52, t, C_DIM, C_BG);
		gfx_text_c(mod_tiny, SAFE_W / 2, 270, gr_scale_auto ? "OK: fixed scale   (auto now)" : "OK: auto scale   (fixed now)", C_DIM, C_BG);
		{ char w[80], *q = mod_put_s(w, "Up Dn: "); q = mod_put_u(q, gr_secs[gr_win], 1, ' '); mod_put_s(q, " s across"); gfx_text_c(mod_tiny, SAFE_W / 2, 286, w, C_DIM, C_BG); }
		graph_frame();
		for (int i = 0; i < GR_W; i++) gr_v[i] = -200;
		gr_x = 0;
	}
	// the value now, big, on the right of the frequency line (1.5: painted once, not cleared first: issue #74)
	p = mod_put_s(t, d < 0 ? "-" : ""); p = mod_put_u(p, (uint32_t)(d < 0 ? -d : d), 1, ' '); mod_put_s(p, " dBm");
	gfx_text_box(mod_med, 0, 70, SAFE_W, 24, (SAFE_W - gfx_text_w(mod_med, t)) / 2, 0, t, d > -80 ? C_GREEN : d > -105 ? C_ORANGE : C_TEXT, C_BG);
	if (full) return;
	// a sweep: this column drawn, the next few cleared (no full redraw, no flicker)
	gr_v[gr_x] = (int16_t)d;
	graph_grid_col((gr_x + 3) % GR_W);	// (1.5: the two before it were cleared already, the last times)
	int prev = gr_v[(gr_x + GR_W - 1) % GR_W], y = gr_y(d), y0 = prev > -200 ? gr_y(prev) : y;
	int top = y < y0 ? y : y0, h = (y < y0 ? y0 - y : y - y0) + 2;
	{	// 1.5: this column in one pass, the card and its grid dots round the trace (issue #74)
		color_t bar = d > -80 ? C_GREEN : d > -105 ? C_ORANGE : C_CYAN, run = 0; int rs = GR_Y, gy[5], ng = 0;
		for (int g = -120; g <= -40; g += 20) if (g > gr_lo && g < gr_hi) gy[ng++] = gr_y(g);
		for (int yy = GR_Y; yy <= GR_Y + GR_H; yy++) {
			color_t c = 0;
			if (yy < GR_Y + GR_H) { c = yy >= top && yy < top + h ? bar : C_CARD; if (c == C_CARD) for (int k = 0; k < ng; k++) if (gy[k] == yy) c = C_GROUP; }
			if (yy == GR_Y) run = c;
			else if (yy == GR_Y + GR_H || c != run) { gfx_fill(GR_X + gr_x, rs, 1, yy - rs, run); rs = yy; run = c; }
		}
		if (top + h > GR_Y + GR_H) gfx_fill(GR_X + gr_x, GR_Y + GR_H, 1, top + h - (GR_Y + GR_H), bar);	// (as before: the trace's last 2 rows)
	}
	gr_x = (gr_x + 1) % GR_W;
	if (gr_scale_auto && gr_x == 0) {	// auto: the next sweep fitted to what this one saw
		int lo = 0, hi = -200;
		for (int i = 0; i < GR_W; i++) if (gr_v[i] > -200) { if (gr_v[i] < lo) lo = gr_v[i]; if (gr_v[i] > hi) hi = gr_v[i]; }
		if (hi > lo) { gr_lo = lo - 5; gr_hi = hi + 5 > gr_lo + 20 ? hi + 5 : gr_lo + 20; graph_frame(); }
	}
}

static void graph_key(int k)
{
	if (k == K_OK) { gr_scale_auto = !gr_scale_auto; if (!gr_scale_auto) { gr_lo = -130; gr_hi = -40; } graph_draw(1); }
	if (k == K_UP || k == K_DOWN) { gr_win = (gr_win + (k == K_UP ? 1 : 4)) % 5; graph_draw(1); }
}
static void graph_tick(uint32_t ms)		// one more column every window / width
{
	extern const module_t graph_module;
	static uint32_t ga;
	if (mod_app_open(&graph_module) && (ga += ms) >= (uint32_t)gr_secs[gr_win] * 1000u / GR_W) { ga = 0; graph_draw(0); }
}
const module_t graph_module = { .draw = graph_draw, .key = graph_key, .tick = graph_tick };
