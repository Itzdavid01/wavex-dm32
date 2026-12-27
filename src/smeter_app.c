// SPDX-License-Identifier: GPL-3.0-or-later
// ---- S-meter (the C twin of src/rust/smeter.rs): an analog needle, S1 to S9+40, with a peak marker. OK: peak again, #: antenna check
// (this antenna against antenna A: the same signal, swap antennas). A module (mod.h) in its own file: the Rust one is the default,
// "make SMETER=c" builds this one (after a make clean). tests/smeter_test.sh compares the two screen by screen.
#include <stdint.h>
#include "mod.h"
#include "ui.h"

#define SM_CX (SAFE_W / 2)
#define SM_CY 210
#define SM_R 92
static int sm_ang, sm_peak = -999, sm_ref = -999, sm_t;	// sm_ref: antenna check, antenna A's level
static int sm_angle(int dbm) { int a = (dbm + 141) * 1000 / 100; return a < 0 ? 0 : a > 1000 ? 1000 : a; }	// -141..-41 dBm over the arc (0-1000)
static void sm_xy(int a, int r, int *x, int *y) { mod_arc(SM_CX, SM_CY, a, r, x, y); }
static void smeter_scale(void)
{
	static const char *const lab[] = { "1", "3", "5", "7", "9", "+20", "+40" };
	static const int db[] = { -141, -129, -117, -105, -93, -73, -53 };
	gfx_round(CARD_X, 50, CARD_W, 196, 14, C_CARD, C_BG);
	for (int a = 0; a <= 1000; a += 10) { int x, y; sm_xy(a, SM_R, &x, &y); gfx_fill(x, y, 2, 2, a > 480 ? C_RED : C_DIM); }
	for (int i = 0; i < 7; i++) {
		int a = sm_angle(db[i]), x0, y0, x1, y1;
		sm_xy(a, SM_R, &x0, &y0); sm_xy(a, SM_R - 8, &x1, &y1); mod_line(x0, y0, x1, y1, 2, i > 4 ? C_RED : C_TEXT);
		sm_xy(a, SM_R + 12, &x0, &y0); gfx_text_c(mod_tiny, x0, y0 - 7, lab[i], i > 4 ? C_RED : C_TEXT, C_CARD);
	}
	gfx_text_c(mod_tiny, SM_CX, 62, "S", C_DIM, C_CARD);
}
static void smeter_draw(int full)
{
	char t[80], *p;
	int d = mod_dbm();
	if (full) { mod_title("S-meter"); smeter_scale(); sm_ang = -1; sm_peak = -999; gfx_text_c(mod_tiny, SAFE_W / 2, 278, "OK: peak    #: antenna check", C_DIM, C_BG); }
	int a = sm_angle(d);
	if (d > sm_peak) sm_peak = d;
	if (a != sm_ang) {
		int x, y;
		int xs, ys;				// 1.5: the needle from outside the hub, so the hub isn't painted over and back (issue #74)
		if (sm_ang >= 0) { sm_xy(sm_ang, SM_R - 12, &x, &y); sm_xy(sm_ang, 9, &xs, &ys); mod_line(xs, ys, x, y, 3, C_CARD); }
		for (int k = 0; k <= 1000; k += 10) { int x2, y2; sm_xy(k, SM_R, &x2, &y2); gfx_fill(x2, y2, 2, 2, k > 480 ? C_RED : C_DIM); }
		sm_xy(a, SM_R - 12, &x, &y); sm_xy(a, 9, &xs, &ys); mod_line(xs, ys, x, y, 3, C_ORANGE);
		if (sm_ang < 0) gfx_round(SM_CX - 6, SM_CY - 6, 12, 12, 6, C_TEXT, C_CARD);
		sm_ang = a;
	}
	// 1.5: the figures each painted once (cleared first ten times a second: issue #74)
	p = mod_put_s(t, d < 0 ? "-" : ""); p = mod_put_u(p, (uint32_t)(d < 0 ? -d : d), 1, ' '); p = mod_put_s(p, " dBm   peak ");
	p = mod_put_s(p, sm_peak < 0 ? "-" : ""); mod_put_u(p, (uint32_t)(sm_peak < 0 ? -sm_peak : sm_peak), 1, ' ');
	gfx_text_box(mod_small, CARD_X + 8, 222, CARD_W - 16, 20, SAFE_W / 2 - gfx_text_w(mod_small, t) / 2 - (CARD_X + 8), 0, t, C_TEXT, C_CARD);
	t[0] = 0;
	if (sm_ref > -999) {			// antenna check: this antenna against antenna A (the same signal, swap antennas)
		int df = d - sm_ref;
		p = mod_put_s(t, "vs antenna A: "); *p++ = df < 0 ? '-' : '+'; p = mod_put_u(p, (uint32_t)(df < 0 ? -df : df), 1, ' '); mod_put_s(p, " dB");
	}
	gfx_text_box(mod_small, 0, 252, SAFE_W, 20, (SAFE_W - gfx_text_w(mod_small, t)) / 2, 0, t, sm_ref > -999 && d - sm_ref >= 0 ? C_GREEN : C_ORANGE, C_BG);
}
static void smeter_key(int k)
{
	if (k == K_OK) { sm_peak = -999; smeter_draw(0); }
	if (k == K_HASH) { if (sm_ref > -999) { sm_ref = -999; ui_toast("Antenna check off"); } else { sm_ref = mod_dbm(); ui_toast("Antenna A saved: swap"); } smeter_draw(0); }
}
static void smeter_tick(uint32_t ms)		// ten times a second while it is open
{
	extern const module_t smeter_module;
	if (mod_app_open(&smeter_module) && (sm_t += (int)ms) >= 100) { sm_t = 0; smeter_draw(0); }
}
const module_t smeter_module = { .draw = smeter_draw, .key = smeter_key, .tick = smeter_tick };
