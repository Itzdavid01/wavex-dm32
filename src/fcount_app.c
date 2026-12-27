// SPDX-License-Identifier: GPL-3.0-or-later
// ---- Freq counter (the C twin of src/rust/fcount.rs), Tools > Freq counter (experimental): the receiver chip's own counter finds a
// strong nearby transmitter. OK tunes to it. A module (mod.h) in its own file: the Rust one is the default, "make FCOUNT=c" builds
// this one (after a make clean). tests/fcount_test.sh compares the two.
#include <stdint.h>
#include "mod.h"
#include "ui.h"

static uint32_t fc_last, fc_same, fc_t;
static void fcount_open(void) { fc_last = 0; fc_same = 0; mod_counter(1); }
static void fcount_draw(int full)
{
	char t[80], *p;
	if (full) { mod_title("Freq counter"); gfx_text_c(mod_tiny, SAFE_W / 2, 262, "Key up a radio close to this one", C_DIM, C_BG); gfx_text_c(mod_tiny, SAFE_W / 2, 278, "Experimental: OK tunes to it", C_DIM, C_BG); }
	if (full) gfx_round(CARD_X, 70, CARD_W, 120, 14, C_CARD, C_BG);	// 1.5: the card once, the figures in panels (issue #74)
	uint32_t raw0d = 0, raw0e = 0; int v = mod_counter_read(&raw0d, &raw0e);
	if (v > 0 && (uint32_t)v == fc_last) fc_same++; else fc_same = 0;
	if (v > 0) fc_last = (uint32_t)v;
	if (fc_last) { p = mod_put_freq(t, fc_last * 10u, 4); mod_put_s(p, " MHz"); } else mod_put_s(t, "Listening...");
	gfx_text_box(mod_big, CARD_X + 6, 96, CARD_W - 12, 40, (CARD_W - 12 - gfx_text_w(mod_big, t)) / 2, 4, t, fc_same >= 2 ? C_GREEN : C_DIM, C_CARD);
	p = mod_put_s(t, "0D "); for (int i = 12; i >= 0; i -= 4) *p++ = "0123456789ABCDEF"[(raw0d >> i) & 15];
	p = mod_put_s(p, "  0E "); for (int i = 12; i >= 0; i -= 4) *p++ = "0123456789ABCDEF"[(raw0e >> i) & 15]; *p = 0;
	gfx_text_box(mod_tiny, CARD_X + 6, 156, CARD_W - 12, 20, (CARD_W - 12 - gfx_text_w(mod_tiny, t)) / 2, 4, t, C_DIM, C_CARD);
}
static void fcount_key(int k) { if (k == K_OK && fc_last) mod_tune_home(fc_last * 10u); }
static int fcount_back(void) { mod_counter(0); mod_open_tools(); return 1; }
static void fcount_tick(uint32_t ms)		// four times a second while it is open
{
	extern const module_t fcount_module;
	if (mod_app_open(&fcount_module) && (fc_t += ms) >= 250) { fc_t = 0; fcount_draw(0); }
}
const module_t fcount_module = { .open = fcount_open, .draw = fcount_draw, .key = fcount_key, .back = fcount_back, .tick = fcount_tick };
