// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// ---- Satellites (Apps > SAT), the C twin of src/rust/sat.rs: the list sorted by the next pass with a countdown; three pages for a satellite ----
// the figures (pass to the second, where it rises, peaks and sets, the two passes after it, the age of the orbit data), the sky and pointing (the dials:
// still the firmware's drawing, as the GPS compass is). Doppler: the two links followed on every page, the shift shown, a trim and the 74.4 Hz tone
// that arms SO-50. The orbits (SGP4, in floating point), the passes, the Doppler and the radio are the firmware's (mod_sat_*); this is the screen of the
// list and the figures. A module (mod.h): the Rust one is the default, "make SAT=c" builds this one; tests/sat_app_test.sh compares the two.
#include <stdint.h>
#include <string.h>
#include "mod.h"
#include "ui.h"

#define LIST_Y 52
static void line(int y, const char *l, color_t lc, const char *r, color_t rc)
{
	gfx_fill(12, y, 198, 18, C_CARD);
	if (l) gfx_text(mod_small, 16, y, l, lc, C_CARD);
	if (r) gfx_text_r(mod_small, 204, y, r, rc, C_CARD);
}
static void data(const mod_sat_t *r, int full)
{
	if (full) gfx_round(CARD_X, 52, CARD_W, 212, 14, C_CARD, C_BG);
	gfx_fill(12, 58, 198, 34, C_CARD);
	gfx_text(mod_big, 16, 58, r->azel, r->azel_col, C_CARD);
	line(94, r->range, C_DIM, r->rate, C_DIM);
	gfx_fill(12, 114, 198, 50, C_CARD);
	gfx_text(mod_med, 16, 114, r->rx, C_TEXT, C_CARD); gfx_text_r(mod_small, 204, 118, r->rx_shift, C_CYAN, C_CARD);
	gfx_text(mod_med, 16, 139, r->tx, C_TEXT, C_CARD); gfx_text_r(mod_small, 204, 143, r->tx_shift, C_CYAN, C_CARD);
	if (r->when) {
		line(166, r->l1, r->l1_col, r->l1r, r->l1r_col);
		line(184, r->l2, C_TEXT, r->l2r, C_DIM);
		line(202, r->l3, C_DIM, 0, 0);
		line(220, r->l4, C_DIM, 0, 0);
	} else {
		line(166, r->l1, C_DIM, 0, 0);
		gfx_fill(12, 184, 198, 54, C_CARD);
	}
	line(240, r->note, C_DIM, r->age, r->age_col);
	gfx_fill(0, 268, SAFE_W, 18, C_BG);
	gfx_text_c(mod_small, SAFE_W / 2, 268, r->st, r->st_col ? C_GREEN : C_ORANGE, C_BG);
}
static void detail(const mod_sat_t *r, int full)
{
	static const char *const hint[3] = { "Up Dn: sky, pointing   * #: trim", "Up Dn: pointing, figures  * #: trim", "Up Dn: figures, sky   * #: trim" };
	if (full) {
		mod_app_title(r->name);
		gfx_fill(0, 48, SAFE_W, 246, C_BG);
	}
	if (!r->ready) { if (full) { gfx_round(CARD_X, 52, CARD_W, 212, 14, C_CARD, C_BG); gfx_text_c(mod_small, SAFE_W / 2, 120, "Needs a GPS fix once", C_DIM, C_CARD); } return; }
	if (full) gfx_text_c(mod_tiny, SAFE_W / 2, 294, !r->page && r->tone ? "Up Dn: sky  * #: trim  0: 74.4 Hz" : hint[r->page % 3], C_DIM, C_BG);
	if (r->page == 1 || r->page == 2) mod_sat_extra(full); else data(r, full);
}
static void sat_whole(void)
{
	static mod_sat_t r;
	mod_sat_get(&r);
	if (r.view >= 0) { detail(&r, 1); return; }
	mod_sat_sort();
	mod_list_draw("Satellites", "");
	int y = LIST_Y + mod_list_h() + 8;
	gfx_fill(0, y, SAFE_W, 14, C_BG);
	gfx_text_c(mod_tiny, SAFE_W / 2, y, r.hint, r.hint_orange ? C_ORANGE : C_DIM, C_BG);
}
static void sat_lines(void)
{
	static mod_sat_t r;
	mod_sat_get(&r);
	if (r.view >= 0) detail(&r, 0);
}
static void sat_draw(int full)
{
	if (full) { sat_whole(); return; }
	int p = mod_sat_plan();
	if (p == 1) sat_whole(); else if (p == 2) sat_lines();
}
static void sat_open(void) { mod_sat_open(); }
static void sat_key(int k) { int r = mod_sat_key(k); if (r == 1) sat_whole(); else if (r == 2) sat_lines(); }
static int sat_back(void) { if (!mod_sat_back()) return 0; sat_whole(); return 1; }
const module_t sat_module = { .open = sat_open, .draw = sat_draw, .key = sat_key, .back = sat_back };
