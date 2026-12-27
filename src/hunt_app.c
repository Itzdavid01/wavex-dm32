// SPDX-License-Identifier: GPL-3.0-or-later
// ---- Hunt (the C twin of src/rust/hunt.rs): find a nearby transmitter (a sweep of VHF and UHF, then a fine one round the strongest),
// or fox-hunt on the current frequency (the signal big, with its peak). A module (mod.h) in its own file: the Rust one is the default,
// "make HUNT=c" builds this one (after a make clean). tests/hunt_test.sh compares the two.
#include <stdint.h>
#include "mod.h"
#include "ui.h"

// ---- hunt: find a nearby transmitter (a sweep of VHF and UHF, then a fine one round the strongest), or fox-hunt
// on the current frequency (the signal big, with its peak) ----
static int hunt_mode;			// 0 find, 1 fox
static int hunt_win, hunt_fine, hunt_seen;
static uint32_t hunt_best_hz, hunt_found_hz;
static int16_t hunt_best, hunt_found = -200, fox_peak = -200;
#define HUNT_STEP 100000u		// coarse: 41 points 100 kHz apart = 4.1 MHz a window, the whole of 136-174 + 400-480 in about 12 s
#define HUNT_WIN (41u * HUNT_STEP)
#define HUNT_VHF ((38000000u + HUNT_WIN - 1) / HUNT_WIN)	// windows over 136-174
#define HUNT_WINS (HUNT_VHF + (80000000u + HUNT_WIN - 1) / HUNT_WIN)	// and 400-480 MHz
static uint32_t hunt_center(int w)
{
	if (w < (int)HUNT_VHF) return 136000000u + HUNT_WIN / 2 + (uint32_t)w * HUNT_WIN;
	return 400000000u + HUNT_WIN / 2 + (uint32_t)(w - (int)HUNT_VHF) * HUNT_WIN;
}
static void hunt_start(void) { hunt_win = 0; hunt_fine = 0; hunt_best = -200; mod_scope_start(hunt_center(0), HUNT_STEP); hunt_seen = mod_scope_pass(); }
// 1.5 (Discord, Eric): what the fine sweeps found, the strongest first: up to six frequencies with the strongest reading
// of each (one within 15 kHz of another is the same signal); 1-6 listens there, * clears the list
static struct { uint32_t hz; int16_t dbm; } hunt_list[6];
static int hunt_n;
static void hunt_note(uint32_t hz, int dbm)
{
	int i = 0;
	while (i < hunt_n && (hz > hunt_list[i].hz ? hz - hunt_list[i].hz : hunt_list[i].hz - hz) > 15000u) i++;
	if (i < hunt_n) { if (dbm > hunt_list[i].dbm) { hunt_list[i].dbm = (int16_t)dbm; hunt_list[i].hz = hz; } }
	else if (hunt_n < 6) { hunt_list[hunt_n].hz = hz; hunt_list[hunt_n].dbm = (int16_t)dbm; hunt_n++; }
	else if (dbm > hunt_list[5].dbm) { hunt_list[5].hz = hz; hunt_list[5].dbm = (int16_t)dbm; }
	for (int a = 1; a < hunt_n; a++)
		for (int b = a; b > 0 && hunt_list[b].dbm > hunt_list[b - 1].dbm; b--) { __typeof__(hunt_list[0]) t = hunt_list[b]; hunt_list[b] = hunt_list[b - 1]; hunt_list[b - 1] = t; }
}
static void hunt_draw(int full)
{
	char t[80], *p;
	if (full) {
		mod_title("Hunt");
		gfx_text_c(mod_tiny, SAFE_W / 2, 278, hunt_mode ? "#: find mode   *: reset peak" : "OK 1-6: listen   *: clear   #: fox hunt", C_DIM, C_BG);	// 1.7: two lines, "att" written out
		gfx_text_c(mod_tiny, SAFE_W / 2, 293, "0: attenuator (for close by)", C_DIM, C_BG);
	}
	// 1.5: the card once; what changes is painted in place, each pixel once (it was cleared each time: issue #74)
	if (full) gfx_round(CARD_X, 52, CARD_W, 210, 14, C_CARD, C_BG);
	if (hunt_mode) {			// fox: the signal on this frequency (redrawn in place 5 times a second)
		int d = mod_dbm();
		if (d > fox_peak) fox_peak = (int16_t)d;
		p = mod_put_freq(t, mod_hz(), 4); mod_put_s(p, mod_atten_on() ? " MHz  ATT" : " MHz");	// 1.5: the attenuator (0)
		if (full) gfx_text_c(mod_small, SAFE_W / 2, 60, t, C_DIM, C_CARD);
		p = mod_put_s(t, d < 0 ? "-" : ""); mod_put_u(p, (uint32_t)(d < 0 ? -d : d), 1, ' ');
		int nw = gfx_text_w(mod_freq, t), uw = gfx_text_w(mod_small, " dBm"), x0 = SAFE_W / 2 - (nw + uw) / 2;
		{ gfx_item_t it[2] = { { mod_freq, (int16_t)x0, 90, d > -80 ? C_GREEN : d > -105 ? C_ORANGE : C_TEXT, t }, { mod_small, (int16_t)(x0 + nw), 108, C_DIM, " dBm" } };
		  gfx_text_panel(14, 88, 192, 46, C_CARD, it, 2); }
		int w = (d + 130) * 190 / 90; if (w < 0) w = 0; if (w > 190) w = 190;
		int pw = (fox_peak + 130) * 190 / 90; if (pw < 0) pw = 0; if (pw > 190) pw = 190;
		{	// the bar and the peak mark, a row at a time
			color_t row[192], bc = d > -80 ? C_GREEN : d > -105 ? C_ORANGE : C_TEAL;
			for (int y = 154; y < 188; y++) {
				for (int x = 0; x < 192; x++) {
					int bx = x - 1;		// (the bar from x 15, the row from x 14)
					color_t c = C_CARD;
					if (y >= 160 && y < 182 && bx >= 0 && bx < 190) c = bx < w ? bc : C_GROUP;
					if (pw > 0 && y >= 156 && y < 186 && bx >= pw - 2 && bx < pw + 1) c = C_RED;
					row[x] = c;
				}
				gfx_row(14, y, row, 192);
			}
		}
		p = mod_put_s(t, "Peak "); p = mod_put_s(p, fox_peak < 0 ? "-" : ""); p = mod_put_u(p, (uint32_t)(fox_peak < 0 ? -fox_peak : fox_peak), 1, ' '); mod_put_s(p, " dBm");
		gfx_text_box(mod_small, 14, 198, 192, 22, SAFE_W / 2 - gfx_text_w(mod_small, t) / 2 - 14, 2, t, C_TEXT, C_CARD);
		return;
	}
	{ const char *h = hunt_fine ? (mod_atten_on() ? "FINE SWEEP  ATT" : "FINE SWEEP") : (mod_atten_on() ? "SWEEPING VHF + UHF  ATT" : "SWEEPING VHF + UHF"); gfx_text_box(mod_tiny, 14, 56, 192, 16, 0, 2, h, C_DIM, C_CARD); }
	int done = hunt_fine ? (int)HUNT_WINS : hunt_win, dw = done * 190 / (int)HUNT_WINS;
	if (dw > 0) gfx_fill(15, 76, dw, 6, C_CYAN);
	if (dw < 190) gfx_fill(15 + dw, 76, 190 - dw, 6, C_GROUP);
	char t2[80]; gfx_item_t it[2]; int n = 1;
	if (hunt_found > -200) {
		p = mod_put_freq(t, hunt_found_hz, 4); mod_put_s(p, " MHz");
		it[0] = (gfx_item_t){ mod_med, (int16_t)(SAFE_W / 2 - gfx_text_w(mod_med, t) / 2), 110, C_TEXT, t };
		p = mod_put_s(t2, hunt_found < 0 ? "-" : ""); p = mod_put_u(p, (uint32_t)(hunt_found < 0 ? -hunt_found : hunt_found), 1, ' '); mod_put_s(p, " dBm, strongest heard");
		it[1] = (gfx_item_t){ mod_small, (int16_t)(SAFE_W / 2 - gfx_text_w(mod_small, t2) / 2), 146, hunt_found > -90 ? C_GREEN : C_DIM, t2 }; n = 2;
	} else if (hunt_best > -100) {		// something well over the noise already
		p = mod_put_s(t, "Strongest so far "); mod_put_freq(p, hunt_best_hz, 3);
		it[0] = (gfx_item_t){ mod_small, (int16_t)(SAFE_W / 2 - gfx_text_w(mod_small, t) / 2), 120, C_ORANGE, t };
	} else it[0] = (gfx_item_t){ mod_small, (int16_t)(SAFE_W / 2 - gfx_text_w(mod_small, "Waiting for a nearby radio") / 2), 120, C_DIM, "Waiting for a nearby radio" };
	gfx_text_panel(10, 100, 200, 70, C_CARD, it, n);
	if (hunt_n) {				// 1.5: the list, each box painted once (it covers the two lines below)
		gfx_text_box(mod_tiny, 14, 182, 192, 16, 0, 0, "Found, strongest first", C_DIM, C_CARD);
		for (int i = 0; i < 6; i++) {		// the key's digit dim, then the frequency and the reading
			char n[2] = { (char)('1' + i), 0 }, c[32], *q = c;
			int x = 14 + (i & 1) * 96, y = 198 + (i >> 1) * 16, d = i < hunt_n ? hunt_list[i].dbm : 0;
			q = mod_put_freq(q, i < hunt_n ? hunt_list[i].hz : 0, 3); *q++ = ' ';
			q = mod_put_s(q, d < 0 ? "-" : ""); mod_put_u(q, (uint32_t)(d < 0 ? -d : d), 1, ' ');
			gfx_item_t it[2] = { { mod_tiny, (int16_t)x, (int16_t)y, C_DIM, n }, { mod_tiny, (int16_t)(x + 11), (int16_t)y, C_TEXT, c } };
			gfx_text_panel(x, y, 96, 16, C_CARD, it, i < hunt_n ? 2 : 0);
		}
	} else if (full) {
		gfx_text_c(mod_tiny, SAFE_W / 2, 190, "Key up a radio close by: it shows", C_DIM, C_CARD);
		gfx_text_c(mod_tiny, SAFE_W / 2, 206, "here as the strongest signal", C_DIM, C_CARD);
	}
}
static void hunt_tick(void)		// a sweep finished: the next window, then the fine sweep round the best
{
	if (mod_scope_pass() == hunt_seen) return;
	hunt_seen = mod_scope_pass();
	int peak; uint32_t hz;
	mod_scope_peak(&peak, &hz);
	if (hunt_fine) {			// the fine sweep's peak is the answer; then round again
		hunt_found = (int16_t)peak; hunt_found_hz = hz;
		if (peak > -105) hunt_note(hz, peak);	// 1.5: the list (a reading in the noise is not one)
		hunt_start();
	} else {
		// the strongest reading of the whole sweep wins: a radio close by overloads the front end, so it also shows
		// (weaker) all over the band, and the first window that "stands out" was often the wrong one
		if (peak > hunt_best) { hunt_best = (int16_t)peak; hunt_best_hz = hz; }
		if (++hunt_win < (int)HUNT_WINS) mod_scope_start(hunt_center(hunt_win), HUNT_STEP);
		else if (hunt_best > -120) { hunt_fine = 1; mod_scope_start(hunt_best_hz, 5000); }	// +-100 kHz round it
		else hunt_start();		// nothing above the noise: round again
		hunt_seen = mod_scope_pass();
	}
	if (mod_app_open(&hunt_module)) hunt_draw(0);
}
static void hunt_open(void) { if (hunt_mode) fox_peak = -200; else hunt_start(); }
static void hunt_key(int k)
{
	if (k == K_HASH) { hunt_mode = !hunt_mode; if (hunt_mode) { mod_scope_stop(); fox_peak = -200; } else hunt_start(); hunt_draw(1); return; }
	if (k == K_STAR && hunt_mode) { fox_peak = -200; hunt_draw(0); return; }
	if (k == K_OK && !hunt_mode && hunt_found > -200) { mod_hunt_go(hunt_found_hz); return; }
	if (k >= K_1 && k <= K_6 && !hunt_mode && k - K_1 < hunt_n) { mod_hunt_go(hunt_list[k - K_1].hz); return; }	// 1.5
	if (k == K_STAR && !hunt_mode && hunt_n) { hunt_n = 0; hunt_draw(1); ui_toast("List cleared"); return; }
	if (k == K_0) {				// 1.5 (Discord, Eric): the attenuator, for a strong transmitter close by
		mod_atten_toggle();
		if (hunt_mode) mod_quick_tune();	// (the sweep takes it at its next step)
		fox_peak = -200;
		ui_toast(mod_atten_on() ? "Attenuator on: for close by" : "Attenuator off");
		hunt_draw(1);
		return;
	}
}
void hunt_slow(void)			// every 100 ms: the sweep goes on, or the fox's signal is redrawn every other time
{
	static int fx;
	if (!mod_app_open(&hunt_module)) return;
	if (!hunt_mode) hunt_tick();
	else if (++fx >= 2) { fx = 0; hunt_draw(0); }
}
int hunt_fox(void) { return hunt_mode; }
const module_t hunt_module = { .open = hunt_open, .draw = hunt_draw, .key = hunt_key };
