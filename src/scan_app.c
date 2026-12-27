// SPDX-License-Identifier: GPL-3.0-or-later
// ---- Scan (Apps > Scan), the C twin of src/rust/scan.rs: the zone or the VFO band being scanned, what it is on, OK starts and stops,
// Up and Down go to the next. A module (mod.h) in its own file: the Rust one is the default, "make SCAN=c" builds this one;
// tests/scan_app_test.sh compares the two.
#include <stdint.h>
#include "mod.h"
#include "ui.h"

static void scan_draw(int full)
{
	char t[80], *p, line[40], name[24]; uint32_t hz; int rx, scanning;
	mod_scan_info(line, name, &hz, &rx, &scanning);
	if (full) {
		mod_title("Scan");
		gfx_round(83, 58, 54, 54, 14, C_RED, C_BG);
		mod_icon_scan(95, 70, C_WHITE, C_RED);
		gfx_text_c(mod_tiny, SAFE_W / 2, 270, "OK: start / stop   Up Dn: next", C_DIM, C_BG);
		gfx_text_c(mod_tiny, SAFE_W / 2, 286, "Home: # scan, * skips a channel", C_DIM, C_BG);
	}
	gfx_round(CARD_X, 124, CARD_W, 130, 14, C_CARD, C_BG);
	gfx_text(mod_small, 16, 132, line, C_DIM, C_CARD);
	gfx_text(mod_med, 16, 156, name, C_TEXT, C_CARD);
	mod_put_freq(t, hz, 4);
	gfx_text(mod_big, 16, 182, t, rx ? C_GREEN : C_TEXT, C_CARD);
	p = mod_put_s(t, scanning ? (rx ? "Stopped on a signal" : "Scanning...") : "Not scanning");
	(void)p;
	gfx_text(mod_small, 16, 222, t, scanning ? (rx ? C_GREEN : C_ORANGE) : C_DIM, C_CARD);
}
static void scan_key(int k)
{
	mod_scan_key(k);
	scan_draw(0);
}
const module_t scan_module = { .draw = scan_draw, .key = scan_key };
