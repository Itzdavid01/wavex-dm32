// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// ---- Reflectors (Tools), the C twin of src/rust/gw.rs: talking through a hotspot or a repeater with Pi-Star / MMDVMHost and G4KLX's gateways ----
// The rows, the keys' work, what goes on the air and the gateways' replies are the firmware's (gw.inc); this is the screen: the list (the rows of the mode in use,
// or the reflectors to pick from), the cards (the module, the letters, a number) and the message when there is nothing to pick. A module (mod.h): the Rust one
// is the default, "make GW=c" builds this one; tests/gw_app_test.sh compares the two.
#include <stdint.h>
#include <string.h>
#include "mod.h"
#include "ui.h"
#include "icons.h"

static void gw_card(const char *label, const char *big, const char *l1, const char *l2)
{
	gfx_round(CARD_X, 70, CARD_W, 96, 14, C_CARD, C_BG);
	gfx_text(mod_tiny, 14, 76, label, C_DIM, C_CARD);
	gfx_text_c(gfx_text_w(mod_big, big) <= CARD_W - 16 ? mod_big : mod_med, SAFE_W / 2, 104, big, C_TEXT, C_CARD);
	gfx_text_c(mod_tiny, SAFE_W / 2, 262, l1, C_DIM, C_BG);
	gfx_text_c(mod_tiny, SAFE_W / 2, 278, l2, C_DIM, C_BG);
}
static void gw_draw(int full)
{
	static mod_gw_t r;
	(void)full;
	mod_gw_get(&r);
	if (r.kind == 0) { mod_list_draw(r.title, r.hint); return; }
	mod_app_title(r.app);
	if (r.kind == 2) { mod_empty_card(52, IC_REPEAT, C_BLUE, "Pick a digital channel", "D-STAR, M17, YSF, P25,", "NXDN or DMR"); return; }
	gw_card(r.label, r.big, r.l1, r.l2);
}
const module_t gw_module = { .draw = gw_draw };
