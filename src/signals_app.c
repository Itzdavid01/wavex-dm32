// SPDX-License-Identifier: GPL-3.0-or-later
// ---- Signals (the C twin of src/rust/signals.rs): what the FM decoders heard (DTMF, MDC-1200, Morse). The * key (clear) is ui.c's.
// A module (mod.h) in its own file: the Rust one is the default, "make SIGNALS=c" builds this one (after a make clean).
// tests/signals_test.sh compares the two.
#include <stdint.h>
#include <string.h>
#include "mod.h"
#include "ui.h"

static uint32_t sig_seen;
static void sig_draw(int full)
{
	char t[80], *p;
	mod_heard_t h; mod_heard(&h);
	if (full) {
		mod_title("Signals");
		gfx_text_c(mod_tiny, SAFE_W / 2, 280, h.decode_on ? "*: clear   decoding on FM" : "Turn on Settings > FM > Decoders", C_DIM, C_BG);
	}
	gfx_round(CARD_X, 52, CARD_W, 64, 14, C_CARD, C_BG);
	gfx_text(mod_tiny, 14, 56, "DTMF", C_DIM, C_CARD);
	gfx_text(mod_med, 14, 72, h.dtmf[0] ? h.dtmf : "-", C_TEXT, C_CARD);
	gfx_round(CARD_X, 122, CARD_W, 64, 14, C_CARD, C_BG);
	gfx_text(mod_tiny, 14, 126, "MDC-1200", C_DIM, C_CARD);
	if (h.mdc_count) {
		static const char hx[] = "0123456789ABCDEF";
		p = mod_put_s(t, "ID ");
		for (int i = 12; i >= 0; i -= 4) *p++ = hx[(h.mdc_unit >> i) & 15];
		p = mod_put_s(p, h.mdc_op == 0x01 ? (h.mdc_arg & 0x80 ? "  PTT start" : "  PTT end") : "  other");
		*p = 0;
	} else mod_put_s(t, "-");
	gfx_text(mod_med, 14, 142, t, C_CYAN, C_CARD);
	gfx_round(CARD_X, 192, CARD_W, 80, 14, C_CARD, C_BG);
	p = mod_put_s(t, "MORSE");
	if (h.cw_wpm) { p = mod_put_s(p, "  "); p = mod_put_u(p, h.cw_wpm, 1, ' '); mod_put_s(p, " WPM"); }
	gfx_text(mod_tiny, 14, 196, t, C_DIM, C_CARD);
	int len = (int)strlen(h.cw);
	char l1[20] = { 0 }, l2[20] = { 0 };		// the last 36 characters on two lines
	const char *s = len > 36 ? h.cw + len - 36 : h.cw;
	int sl = (int)strlen(s);
	memcpy(l1, s, (size_t)(sl > 18 ? 18 : sl));
	if (sl > 18) memcpy(l2, s + 18, (size_t)(sl - 18));
	gfx_text(mod_small, 14, 214, l1[0] ? l1 : "-", C_TEXT, C_CARD);
	gfx_text(mod_small, 14, 238, l2, C_TEXT, C_CARD);
}
static void sig_tick(uint32_t ms)		// redrawn when something new is heard
{
	extern const module_t signals_module;
	(void)ms;
	if (mod_app_open(&signals_module) && mod_heard_seq() != sig_seen) { sig_seen = mod_heard_seq(); sig_draw(0); }
}
const module_t signals_module = { .draw = sig_draw, .tick = sig_tick };
