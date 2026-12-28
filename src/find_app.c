// SPDX-License-Identifier: GPL-3.0-or-later
// ---- Find (Apps > Tools > Find channel), the C twin of src/rust/find.rs: type part of a name (letters on 2-9), every zone is searched, OK listens.
// The search itself (the zones, the matches) is ui's; this is the screen and the keys. A module (mod.h) in its own file: the Rust one is the
// default, "make FIND=c" builds this one; tests/find_app_test.sh compares the two.
#include <stdint.h>
#include "mod.h"
#include "ui.h"

#define LIST_Y 52
static void find_draw(int full)
{
	(void)full;
	mod_title("Find");
	gfx_round(CARD_X, LIST_Y - 6, CARD_W, 30, 10, C_CARD, C_BG);
	gfx_fill(16, LIST_Y, 190, 18, C_CARD);
	const char *q = mod_find_query();
	gfx_text(mod_small, 16, LIST_Y, q[0] ? q : "Type a name: keys 2-9", q[0] ? C_TEXT : C_DIM, C_CARD);
	gfx_fill(0, LIST_Y + 30, SAFE_W, mod_list_h(), C_BG);
	int n = mod_find_n(), top = mod_list_top(), sel = mod_list_sel();
	int rows = n - top < 4 ? n - top : 4;
	for (int r = 0; r < rows; r++) {
		int i = top + r, y = LIST_Y + 32 + r * 40, s = i == sel;
		char a[64] = "", b[64] = "";
		mod_find_row(i, a, b);
		mod_fit_line(1, a, 204 - gfx_text_w(mod_small, b) - 8 - 16);
		gfx_round(6, y, 208, 38, 10, s ? C_SELBG : C_CARD, C_BG);
		gfx_text(mod_small, 16, y + 10, a, s ? C_SELTX : C_TEXT, s ? C_SELBG : C_CARD);
		gfx_text_r(mod_small, 204, y + 10, b, s ? C_SELTX : C_DIM, s ? C_SELBG : C_CARD);
	}
	if (q[0] && !n) gfx_text_c(mod_small, SAFE_W / 2, LIST_Y + 60, "Nothing found", C_DIM, C_BG);
	gfx_text_c(mod_tiny, SAFE_W / 2, 276, "OK: listen   Up Dn: pick   Back: delete", C_DIM, C_BG);
}
static void find_open(void) { mod_find_open(); }
static void find_key(int k)
{
	if (k >= K_0 && k <= K_9) { mod_find_type(k); find_draw(1); return; }
	int n = mod_find_n();
	if (k == K_OK && n) { mod_find_listen(mod_list_sel()); return; }
	if ((k == K_UP || k == K_DOWN) && n) {
		int i = (mod_list_sel() + (k == K_DOWN ? 1 : n - 1)) % n, top = mod_list_top();
		mod_list_set_sel(i);
		if (i < top) top = i;
		if (i >= top + 4) top = i - 3;
		mod_list_set_top(top);
		find_draw(1);
	}
}
static int find_back(void) { if (!mod_find_back()) return 0; find_draw(1); return 1; }
const module_t find_module = { .open = find_open, .draw = find_draw, .key = find_key, .back = find_back };
