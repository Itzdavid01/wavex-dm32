// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// ---- Tools > VOR, the C twin of src/rust/vor.rs ----
// The VOR nearest to you (OurAirports) with distance, bearing and whether it is over the radio horizon; OK tunes one (AM, the air band) with the Morse
// decoder on; its page compares the ident heard with the one expected, draws the expected one in dots and dashes, and gives the radial you are on and
// the way to it, worked out from the GPS. # sends the compass there (GO TO). The nearest list, the radials and the keys' work are the firmware's
// (mod_vor_*); this is the screen. A module (mod.h): the Rust one is the default, "make VOR=c" builds this one; tests/vor_app_test.sh compares the two.
#include <stdint.h>
#include <string.h>
#include "mod.h"
#include "ui.h"

#define LIST_Y 52
static void list_draw(void)
{
	int y = LIST_Y + mod_list_h() + 4;
	mod_list_draw("VOR", "");
	gfx_fill(0, y, SAFE_W, SAFE_H - y, C_BG);
	gfx_text_c(mod_tiny, SAFE_W / 2, y + 4, "OK: tune it and read its ident", C_DIM, C_BG);
	gfx_text_c(mod_tiny, SAFE_W / 2, y + 20, "( ): beyond the radio horizon", C_DIM, C_BG);
}
static void page_draw(int full)
{
	static mod_vor_t r;
	mod_vor_get(&r);
	if (full) {
		mod_app_title(r.have ? r.id : "VOR ident");
		gfx_round(CARD_X, 52, CARD_W, 196, 14, C_CARD, C_BG);
		gfx_fill(0, 250, SAFE_W, 60, C_BG);
		if (r.have) { gfx_text_c(mod_tiny, SAFE_W / 2, 262, "Up Dn: next VOR   #: GO TO", C_DIM, C_BG); gfx_text_c(mod_tiny, SAFE_W / 2, 278, "Back: the list", C_DIM, C_BG); }
		else { gfx_text_c(mod_tiny, SAFE_W / 2, 262, "Tune 108.00-117.95 MHz on home", C_DIM, C_BG); gfx_text_c(mod_tiny, SAFE_W / 2, 278, "No position: no list, no ident to expect", C_DIM, C_BG); }
	}
	gfx_fill(12, 56, 198, 188, C_CARD);
	gfx_text(mod_med, 16, 58, r.freq, r.in_band ? C_TEXT : C_ORANGE, C_CARD);
	if (r.in_band) gfx_text_r(mod_small, 204, 62, r.rx ? "Signal" : "No signal", r.rx ? C_GREEN : C_DIM, C_CARD);
	else gfx_text(mod_small, 16, 82, "Not a VOR frequency", C_ORANGE, C_CARD);
	if (r.have) {
		gfx_text(mod_small, 16, 82, r.id, C_ORANGE, C_CARD);
		int x = 16 + gfx_text_w(mod_small, r.id) + 10;
		for (const char *m = r.dits; *m; m++) {	// the ident in dots and dashes
			if (*m == ' ') { x += 8; continue; }
			int w = *m == '-' ? 9 : 3; gfx_fill(x, 89, w, 3, C_ORANGE); x += w + 3;
		}
	}
	gfx_text(mod_tiny, 16, 102, "HEARD", C_DIM, C_CARD);
	gfx_text(mod_big, 16, 116, r.heard, C_CYAN, C_CARD);
	if (r.have) gfx_text(mod_small, 16, 150, r.st, r.st_col == 1 ? C_GREEN : r.st_col == 2 ? C_ORANGE : C_DIM, C_CARD);
	if (r.have && r.pos) {
		gfx_text(mod_small, 16, 174, r.l1, C_TEXT, C_CARD);
		gfx_text(mod_tiny, 16, 196, r.l2, C_DIM, C_CARD);
		gfx_text(mod_tiny, 16, 214, r.l3, r.far ? C_ORANGE : C_DIM, C_CARD);
	}
}
static void vor_draw(int full)
{
	int p = mod_vor_plan(full);
	if (p == 1) list_draw();
	else if (p == 2) page_draw(1);
	else if (p == 3) page_draw(0);
}
static void vor_open(void) { mod_vor_open(); }
static void vor_key(int k) { if (mod_vor_key(k) == 2) page_draw(1); }
static int vor_back(void) { if (!mod_vor_back()) return 0; list_draw(); return 1; }
const module_t vor_module = { .open = vor_open, .draw = vor_draw, .key = vor_key, .back = vor_back };
