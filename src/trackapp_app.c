// SPDX-License-Identifier: GPL-3.0-or-later
// ---- GPS track (Apps > Tools > GPS track), the C twin of src/rust/trackapp.rs: start and stop the log, * twice clears it. The log itself
// (track.c, the setting) is ui's; this is the screen and the keys. A module (mod.h) in its own file: the Rust one is the default,
// "make TRACKAPP=c" builds this one; tests/trackapp_app_test.sh compares the two.
#include <stdint.h>
#include "mod.h"
#include "ui.h"

static void track_draw(int full)
{
	(void)full;
	char t[80], *p;
	mod_title("GPS track");
	gfx_round(CARD_X, 56, CARD_W, 150, 14, C_CARD, C_BG);
	uint32_t ev = mod_track_every();
	p = mod_put_s(t, ev ? "Logging every " : "Not logging");
	if (ev) { if (ev >= 60) { p = mod_put_u(p, ev / 60, 1, ' '); mod_put_s(p, " min"); } else { p = mod_put_u(p, ev, 1, ' '); mod_put_s(p, " s"); } }
	gfx_text(mod_small, 16, 66, t, ev ? C_GREEN : C_DIM, C_CARD);
	p = mod_put_u(t, mod_track_points(), 1, ' '); mod_put_s(p, " points saved");
	gfx_text(mod_med, 16, 96, t, C_TEXT, C_CARD);
	gfx_text(mod_small, 16, 130, mod_track_fix() ? "GPS: fix" : "GPS: no fix yet", mod_track_fix() ? C_GREEN : C_ORANGE, C_CARD);
	gfx_text(mod_tiny, 16, 160, "GPX file: on the cable, at", C_DIM, C_CARD);
	gfx_text(mod_tiny, 16, 178, "wavexradio.com/dm32 > Track", C_DIM, C_CARD);
	gfx_text_c(mod_tiny, SAFE_W / 2, 262, "OK: start / stop   * twice: clear", C_DIM, C_BG);
	gfx_text_c(mod_tiny, SAFE_W / 2, 278, "Settings > Scan & more: how often", C_DIM, C_BG);
}
static void track_key(int k)
{
	if (k == K_OK) { mod_track_toggle(); track_draw(1); return; }
	if (k == K_STAR && mod_track_clear()) track_draw(1);
}
static int track_n;
static uint32_t track_t;
static void track_tick(uint32_t ms)
{
	if (!mod_track_here() || mod_toast_on() || (track_t += ms) < 1000) return;
	track_t = 0;
	if ((int)mod_track_points() != track_n) { track_n = (int)mod_track_points(); track_draw(1); }
}
const module_t trackapp_module = { .draw = track_draw, .key = track_key, .tick = track_tick };
