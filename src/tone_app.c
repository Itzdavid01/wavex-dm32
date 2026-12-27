// SPDX-License-Identifier: GPL-3.0-or-later
// ---- Tone (Apps > Tools > Tone), the C twin of src/rust/tone.rs: which CTCSS tone or DCS code the other station sends; OK keeps it, * again,
// # reads DCS the other way up. The detector (tonefind.c) is ui's; this is the screen, the signal bar and the 250 ms look. A module (mod.h) in its
// own file: the Rust one is the default, "make TONE=c" builds this one; tests/tone_app_test.sh compares the two.
#include <stdint.h>
#include "mod.h"
#include "ui.h"

static int ts_ms, ts_dbm = -160;
static void tone_draw(int full)
{
	char t[80], *p;
	if (full) {
		mod_title("Tone");
		gfx_round(CARD_X, 52, CARD_W, 150, 14, C_CARD, C_BG);
		gfx_text_c(mod_tiny, SAFE_W / 2, 222, "OK: keep (receive and transmit)", C_DIM, C_BG);
		gfx_text_c(mod_tiny, SAFE_W / 2, 238, "Back: leave it   *: again", C_DIM, C_BG);
		gfx_text_c(mod_tiny, SAFE_W / 2, 254, "#: DCS the other way up", C_DIM, C_BG);
		gfx_text_c(mod_tiny, SAFE_W / 2, 286, "Nothing is heard while it listens", C_DIM, C_BG);
	}
	gfx_fill(12, 56, 198, 142, C_CARD);
	p = mod_put_freq(t, mod_hz(), 4); mod_put_s(p, " MHz");
	gfx_text_c(mod_small, SAFE_W / 2, 60, t, C_DIM, C_CARD);
	int windows; int kind = mod_tone_found(t, &windows);	// 0 nothing yet, 1 CTCSS, 2 DCS (the text of it in t)
	if (kind == 1) {
		gfx_text_c(mod_small, SAFE_W / 2, 92, "CTCSS found", C_GREEN, C_CARD);
		gfx_text_c(mod_big, SAFE_W / 2, 116, t, C_TEXT, C_CARD);
	} else if (kind == 2) {
		gfx_text_c(mod_small, SAFE_W / 2, 92, "DCS found", C_GREEN, C_CARD);
		gfx_text_c(mod_big, SAFE_W / 2, 116, t, C_TEXT, C_CARD);
	} else if (ts_dbm < -112) {
		gfx_text_c(mod_small, SAFE_W / 2, 110, "Waiting for a signal", C_DIM, C_CARD);
	} else {
		gfx_text_c(mod_small, SAFE_W / 2, 92, "Listening", C_ORANGE, C_CARD);
		gfx_text_c(mod_small, SAFE_W / 2, 120, windows >= 3 ? "No tone or code so far" : "Have them talk", C_DIM, C_CARD);
	}
	{	// the signal, as a bar from -125 to -65 dBm
		int w = (ts_dbm + 125) * 3; if (w < 0) w = 0; if (w > 180) w = 180;
		gfx_fill(20, 168, 180, 5, C_GROUP); gfx_fill(20, 168, w, 5, kind ? C_GREEN : C_CYAN);
		p = mod_put_fix(t, ts_dbm, 0); mod_put_s(p, " dBm");
		gfx_text_c(mod_tiny, SAFE_W / 2, 178, t, C_DIM, C_CARD);
	}
}
static void tone_open(void) { mod_tone_start(); ts_ms = 0; ts_dbm = -160; }
static void tone_tick(uint32_t ms)
{
	static uint8_t shown; static uint16_t shown_w;
	if (!mod_tone_here()) return;
	if ((ts_ms += (int)ms) < 250) return;
	ts_ms = 0;
	char t[16]; int w; int d = mod_level(); int kind = mod_tone_found(t, &w);
	if (d != ts_dbm || kind != shown || w != shown_w) { ts_dbm = d; shown = (uint8_t)kind; shown_w = (uint16_t)w; tone_draw(0); }
}
static void tone_key(int k)
{
	if (k == K_OK) { mod_tone_ok(); return; }
	if (k == K_STAR) mod_tone_again();
	else if (k == K_HASH) mod_tone_swap();
	else return;
	tone_draw(0);
}
const module_t tone_module = { .open = tone_open, .draw = tone_draw, .key = tone_key, .tick = tone_tick };
