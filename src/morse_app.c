// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// ---- Morse (Tools > Morse) and its second page, the CW beacon, the C twin of src/rust/morse.rs ----
// Page 1: type a message; OK plays it here (practice), # sends it on the air (FM, a 700 Hz tone); * a practice group. Page 2 (Down): the CW beacon, the
// fox for hunts and ARTS (cwb.inc). The texts, the keys' work, the keying and the timers are the firmware's (mod_mo_get, mod_morse_key); this is the
// screen. A module (mod.h): the Rust one is the default, "make MORSE=c" builds this one; tests/morse_app_test.sh compares the two.
#include <stdint.h>
#include <string.h>
#include "mod.h"
#include "ui.h"

static void page1(const mod_mo_t *r, int full)
{
	char t[40], *p;
	if (full) {
		mod_app_title("Morse");
		gfx_text_c(mod_tiny, SAFE_W / 2, 286, "*: practice   Down: beacon and fox", C_DIM, C_BG);
		gfx_text_c(mod_tiny, SAFE_W / 2, 254, "OK: play here   #: send on air", C_DIM, C_BG);
		gfx_text_c(mod_tiny, SAFE_W / 2, 270, "P1 P2: speed   Back: delete", C_DIM, C_BG);
	}
	gfx_round(CARD_X, 52, CARD_W, 190, 14, C_CARD, C_BG);
	p = mod_put_u(t, (uint32_t)r->wpm, 1, ' '); mod_put_s(p, " words a minute");
	gfx_text_c(mod_small, SAFE_W / 2, 60, t, C_DIM, C_CARD);
	mod_text_fit(mod_med, 16, 92, r->n ? r->txt : "Type a message", r->n ? C_TEXT : C_DIM, C_CARD, 206);
	if (r->code[0]) gfx_text_c(mod_big, SAFE_W / 2, 130, r->code, C_YELLOW, C_CARD);
	if (r->quiz[0]) gfx_text_c(mod_med, SAFE_W / 2, 196, r->show ? r->quiz : "? ? ? ? ?", r->show ? C_GREEN : C_DIM, C_CARD);
}
static void page2(const mod_mo_t *r, int full)
{
	static const char *const lab[5] = { "Mode", "Every", "Text", "Speed", "Dashes" };
	if (full) {
		mod_app_title("CW beacon");
		gfx_round(CARD_X, 52, CARD_W, 104, 14, C_CARD, C_BG);
		gfx_round(CARD_X, 162, CARD_W, 84, 14, C_CARD, C_BG);
		gfx_text_c(mod_tiny, SAFE_W / 2, 254, "Up Dn: row   OK P1 P2: change", C_DIM, C_BG);
		gfx_text_c(mod_tiny, SAFE_W / 2, 270, "#: send now   any key stops it", C_DIM, C_BG);
	}
	for (int i = 0; i < 5; i++) {
		int y = 56 + i * 19, sel = i == r->row;
		color_t bg = sel ? (SEL_ON ? C_SELBG : C_GROUP) : C_CARD;
		gfx_fill(12, y, 198, 19, bg);
		gfx_text(mod_small, 16, y, i == 1 && r->fox ? "Fox" : lab[i], SEL_TX(C_DIM, sel), bg);
		gfx_text_r(mod_small, 204, y, r->val[i], SEL_TX(i == 0 && r->mode ? C_GREEN : C_TEXT, sel), bg);
	}
	gfx_fill(12, 166, 198, 76, C_CARD);
	if (r->arts) {
		gfx_text(mod_med, 16, 170, r->arts_in ? "IN RANGE" : "OUT OF RANGE", r->arts_in ? C_GREEN : C_ORANGE, C_CARD);
		if (r->arts_dcs) gfx_text(mod_small, 16, 204, r->dcs, C_TEXT, C_CARD);
		else gfx_text(mod_small, 16, 204, "Set a DCS code first", C_ORANGE, C_CARD);
		if (r->note[0] && r->arts_dcs) gfx_text(mod_tiny, 16, 226, r->note, C_ORANGE, C_CARD);
		return;
	}
	{	// on two lines, broken at a space
		char t[72]; int n = (int)strlen(r->msg), cut = n;
		memcpy(t, r->msg, (size_t)n + 1);
		if (n > 21) { cut = 21; while (cut > 8 && t[cut] != ' ') cut--; }
		char c = t[cut]; t[cut] = 0;
		gfx_text(mod_small, 16, 168, t, C_YELLOW, C_CARD);
		t[cut] = c;
		if (cut < n) mod_text_fit(mod_small, 16, 186, t + cut + (c == ' '), C_YELLOW, C_CARD, 206);
	}
	gfx_text(mod_small, 16, 208, r->status, r->mode ? C_TEXT : C_DIM, C_CARD);
	if (r->note[0] && r->mode) gfx_text(mod_tiny, 16, 228, r->note, C_DIM, C_CARD);
}
static void morse_draw(int full)
{
	static mod_mo_t r;
	mod_mo_get(&r);
	if (r.page) page2(&r, full); else page1(&r, full);
}
static void morse_key(int k) { mod_morse_key(k); }
const module_t morse_module = { .draw = morse_draw, .key = morse_key };
