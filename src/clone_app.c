// SPDX-License-Identifier: GPL-3.0-or-later
// ---- Clone to radio (the C twin of src/rust/clone.rs): this radio's settings and channels to another WaveX DM-32 over a radio-to-radio
// cable. OK sends. A module (mod.h) in its own file: the Rust one is the default, "make CLONE=c" builds this one (after a make clean).
// tests/clone_test.sh compares the two.
#include <stdint.h>
#include "mod.h"
#include "ui.h"
#include "icons.h"

static void clone_draw(int full)
{
	char t[60], *p;
	(void)full;
	mod_title("Clone to radio");
	mod_empty_card(52, IC_DUAL, C_TEAL, "Copy to another DM-32", "Settings and channels go over", "a radio-to-radio clone cable");
	p = mod_put_s(t, "Other radio: WaveX "); mod_put_s(p, mod_version());
	gfx_text_c(mod_tiny, SAFE_W / 2, 220, t, C_DIM, C_BG);
	gfx_text_c(mod_tiny, SAFE_W / 2, 236, "turned on, Cable = PC link", C_DIM, C_BG);
	gfx_text_c(mod_tiny, SAFE_W / 2, 252, "It keeps its own IDs, keys, PIN", C_DIM, C_BG);
	gfx_text_c(mod_tiny, SAFE_W / 2, 276, "OK: send   Back: leave", C_DIM, C_BG);
}
static void clone_key(int k)
{
	if (k != K_OK) return;
	ui_toast("Sending...");
	const char *why = mod_clone();
	ui_toast(why[0] ? why : "Copied, other radio restarts");
}
const module_t clone_module = { .draw = clone_draw, .key = clone_key };
