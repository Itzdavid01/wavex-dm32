// SPDX-License-Identifier: GPL-3.0-or-later
// ---- Dual watch (Apps > Dual), the C twin of src/rust/dual.rs: the side watched is the home screen's other side; OK on / off, Up Down its
// channel, P1 P2 its zone. A module (mod.h) in its own file: the Rust one is the default, "make DUAL=c" builds this one;
// tests/dual_app_test.sh compares the two.
#include <stdint.h>
#include "mod.h"
#include "ui.h"

static void dual_part(void)		// the card and the on / off line, each painted whole (no clear first: no blink)
{
	char t1[80], t2[80], t3[80];
	int b, on;
	mod_dual_lines(t1, t2, t3, &b, &on);
	int s1 = mod_fit_line(0, t1, 184), s2 = mod_fit_line(1, t2, 184), s3 = mod_fit_line(0, t3, 184);	// 0: the medium type fits, 1: the small one
	gfx_item_t it[4] = { { mod_small, 16, 122, C_DIM, b ? "SIDE B  (this side)" : "SIDE A  (this side)" },
			     { s1 ? mod_small : mod_med, 16, (int16_t)(140 + (s1 ? 3 : 0)), C_TEXT, t1 },
			     { mod_small, 16, 174, C_TEAL, t2 },
			     { s3 ? mod_small : mod_med, 16, (int16_t)(192 + (s3 ? 3 : 0)), C_TEXT, t3 } };
	(void)s2;
	gfx_text_panel(CARD_X + 6, 120, CARD_W - 12, 116, C_CARD, it, 4);
	const char *s = on ? "Dual watch ON" : "Dual watch off";
	gfx_text_box(mod_med, 0, 240, SAFE_W, 26, (SAFE_W - gfx_text_w(mod_med, s)) / 2, 2, s, on ? C_GREEN : C_DIM, C_BG);
	s = mod_talk_b() ? "Talkaround on B: ON" : "Talkaround on B: off";	// #: TX B talks direct, dual watch on or off
	gfx_text_box(mod_tiny, 0, 266, SAFE_W, 16, (SAFE_W - gfx_text_w(mod_tiny, s)) / 2, 0, s, mod_talk_b() ? C_ORANGE : C_DIM, C_BG);
}
static void dual_draw(int full)
{
	(void)full;
	mod_title("Dual watch");
	gfx_round(83, 54, 54, 54, 14, C_ORANGE, C_BG);
	mod_icon_dual(95, 66, C_WHITE, C_ORANGE);
	gfx_round(CARD_X, 116, CARD_W, 124, 14, C_CARD, C_BG);
	gfx_text_c(mod_tiny, SAFE_W / 2, 284, "OK: on / off   #: talkaround on B", C_DIM, C_BG);
	gfx_text_c(mod_tiny, SAFE_W / 2, 298, "Up Dn: channel  P1 P2: zone  * home: swap", C_DIM, C_BG);
	dual_part();
}
static void dual_key(int k) { mod_dual_key(k); dual_part(); }	// (only what changed: the card and on / off)
const module_t dual_module = { .draw = dual_draw, .key = dual_key };
