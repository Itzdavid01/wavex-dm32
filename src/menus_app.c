// SPDX-License-Identifier: GPL-3.0-or-later
// ---- The two menu pages, the C twin of src/rust/menus.rs: Digital (the DV tile: P25 trunking, Reflectors, WIRES-X, DMR check) and Images (SSTV and SSDV).
// A list of apps, Up and Down show what the row is, OK or the row's number opens it. Back from an app comes back here, on its row (ui.c does that).
// Modules (mod.h) in their own file: the Rust ones are the default, "make MENUS=c" builds these; tests/menus_app_test.sh compares the two.
#include <stdint.h>
#include "mod.h"
#include "ui.h"

static void menu_draw(int which, const char *title)
{
	mod_menu_list(which, -1);
	mod_list_draw(title, mod_menu_what(which, mod_list_sel()));
}
static void menu_key(int which, int n, int k)
{
	if (k == K_UP || k == K_DOWN) { if (mod_list_key(k)) mod_list_hint(mod_menu_what(which, mod_list_sel())); return; }
	if (k == K_OK || (k >= K_1 && k <= K_1 + n - 1)) { int i = k == K_OK ? mod_list_sel() : k - K_1; if (i < n) mod_menu_open(which, i); }
}
static void digital_draw(int full) { (void)full; menu_draw(0, "Digital"); }
static void digital_key(int k) { menu_key(0, 4, k); }
static void images_draw(int full) { (void)full; menu_draw(1, "Images"); }
static void images_key(int k) { menu_key(1, 2, k); }
const module_t digital_module = { .draw = digital_draw, .key = digital_key };
const module_t images_module = { .draw = images_draw, .key = images_key };
