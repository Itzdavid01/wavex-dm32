// SPDX-License-Identifier: GPL-3.0-or-later
// ---- Repeaters (Apps > Repeaters), the C twin of src/rust/repeaters.rs: nearest first (GPS), OK listens with the offset and tone set.
// A module (mod.h) in its own file: the Rust one is the default, "make REPEATERS=c" builds this one; tests/repeaters_test.sh compares the two.
#include <stdint.h>
#include "mod.h"
#include "ui.h"

static void rpt_open(void) { mod_rpt_open(); }
static void rpt_draw(int full)
{
	if (full) mod_list_draw("Repeaters", "");
	int n = mod_list_n();
	if (!n) {
		gfx_round(CARD_X, 60, CARD_W, 120, 14, C_CARD, C_BG);
		gfx_text_c(mod_med, SAFE_W / 2, 78, "No repeaters yet", C_TEXT, C_CARD);
		gfx_text_c(mod_tiny, SAFE_W / 2, 110, "Load the ones for your area", C_DIM, C_CARD);
		gfx_text_c(mod_tiny, SAFE_W / 2, 126, "from wavexradio.com/dm32", C_CYAN, C_CARD);
		gfx_text_c(mod_tiny, SAFE_W / 2, 142, "(My radio > Repeaters)", C_DIM, C_CARD);
	}
	if (n) {			// the selected one's town and tone under the list
		char t[80];
		static const char *const hints[3] = { "Nearest first   OK: listen and talk", "From your last GPS position", "No position yet: listed by area" };
		const char *hint = hints[mod_rpt_detail(mod_list_sel(), t)];
		gfx_item_t items[2] = { { mod_tiny, SAFE_W / 2 - gfx_text_w(mod_tiny, t) / 2, 276, C_CYAN, t },
			{ mod_tiny, SAFE_W / 2 - gfx_text_w(mod_tiny, hint) / 2, 292, C_DIM, hint } };
		gfx_text_panel(0, 276, SAFE_W, 34, C_BG, items, 2);
	}
}
static void rpt_key(int k)
{
	if (k == K_OK && mod_list_n()) { mod_rpt_listen(mod_list_sel()); return; }
	if (mod_list_key(k)) rpt_draw(0);
}
const module_t repeaters_module = { .open = rpt_open, .draw = rpt_draw, .key = rpt_key };
