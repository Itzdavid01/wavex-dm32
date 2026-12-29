// SPDX-License-Identifier: GPL-3.0-or-later
// ---- FM radio (Apps > FM, and SK2 anywhere), the C twin of src/rust/fm.rs: broadcast FM with RDS ----
// EA7JRS (Copyright (C) 2026 Manuel - EA7JRS): the programme type, TP / TA, the clock time, traffic and alternative frequencies.
// The chip, RDS, the presets, the keys' work and the AF switching are the firmware's (mod_fm_*); this is the screen: the frequency and "MHz",
// the line of signal and programme type, the station's name and text, the presets (two columns of four), the keys under the card.
// A module (mod.h): the Rust one is the default, "make FM=c" builds this one; tests/fm_app_test.sh compares the two.
// draw(1): the whole screen, draw(0): the card's lines, draw(2): only the RDS lines (the name and the text come in piece by piece),
// draw(3): the whole screen over itself (nothing cleared first: the title and the tile stay, so a toast going away or the presets opening don't blink).
#include <stdint.h>
#include <string.h>
#include "mod.h"
#include "ui.h"
#include "icons.h"

#define FM_BOX_X (CARD_X + 6)		// the card's lines: each one a box painted whole (the panel has no frame buffer:
#define FM_BOX_W (CARD_W - 12)		// a part cleared and drawn again blinks), the card itself only on a fresh screen
static void rds_draw(const mod_fm_t *r)
{
	char a[80], b[80];
	memcpy(a, r->a, sizeof a); memcpy(b, r->b, sizeof b);
	const font_t *f1 = mod_med; int y1 = 1; color_t c1 = C_TEXT;
	if (a[0] && !r->wait) { if (gfx_text_w(mod_med, a) > FM_BOX_W) { f1 = mod_small; y1 = 4; mod_fit_dots(f1, a, FM_BOX_W); } }
	else if (r->wait) { f1 = mod_tiny; y1 = 6; c1 = C_SEP; mod_fit_dots(f1, a, FM_BOX_W); }
	mod_fit_dots(mod_tiny, b, FM_BOX_W);
	gfx_text_box(f1, FM_BOX_X, 196, FM_BOX_W, 24, (FM_BOX_W - gfx_text_w(f1, a)) / 2, y1, a, c1, C_CARD);
	gfx_text_box(mod_tiny, FM_BOX_X, 220, FM_BOX_W, 20, (FM_BOX_W - gfx_text_w(mod_tiny, b)) / 2, 4, b, C_DIM, C_CARD);
}
static void fm_draw(int full)
{
	static mod_fm_t r;
	mod_fm_get(&r);
	if (full == 2) { rds_draw(&r); return; }
	int soft = r.soft || full == 3;
	if (full == 3) full = 1;
	if (full) {
		if (!soft) {	// (over itself: the title and the tile are there already)
			mod_app_title("FM radio");
			gfx_round(83, 58, 54, 54, 14, C_PINK, C_BG);
			mod_icon_fm(95, 70, C_WHITE, C_PINK);
		}
		static const char *const keys[2][3] = { { "Up Dn: seek   P1 P2: 0.1 MHz", "0-9: type 1011 or 999   OK: on / off", "#: save   *: presets   SK2: stop" },
							{ "Up Dn: pick   OK or 1-9: tune", "*: delete   Back: close", "" } };
		for (int i = 0; i < 3; i++) { const char *s = keys[r.list != 0][i]; gfx_text_box(mod_tiny, 0, 252 + 16 * i, SAFE_W, 16, (SAFE_W - gfx_text_w(mod_tiny, s)) / 2, 2, s, C_DIM, C_BG); }
		gfx_fill(0, 300, SAFE_W, SAFE_H - 300, C_BG);	// (the toast's place, below them)
	}
	if (full && !soft) gfx_round(CARD_X, 120, CARD_W, 124, 14, C_CARD, C_BG);
	if (r.list && !r.np) { gfx_text_box(mod_small, FM_BOX_X, 126, FM_BOX_W, 114, (FM_BOX_W - gfx_text_w(mod_small, "No presets: # saves one")) / 2, 44, "No presets: # saves one", C_DIM, C_CARD); return; }
	if (r.list) {	// the presets, two columns of four: a row of the two in one box (a slot past the last one: blank)
		for (int row = 0; row < 4; row++) {
			gfx_item_t it[2]; int ni = 0;
			for (int col = 0; col < 2; col++) {
				int i = col * 4 + row;
				if (i >= r.np) continue;
				it[ni++] = (gfx_item_t){ mod_small, (int16_t)(CARD_X + 14 + col * 110), (int16_t)(129 + row * 24), r.pre_col[i], r.pre[i] };
			}
			gfx_text_panel(FM_BOX_X, 126 + row * 24, FM_BOX_W, 24, C_CARD, it, ni);
		}
		gfx_text_box(mod_tiny, FM_BOX_X, 222, FM_BOX_W, 18, 0, 0, "", C_DIM, C_CARD);
		return;
	}
	if (r.chip == 0) {
		gfx_item_t it[2] = { { mod_small, (int16_t)(SAFE_W / 2 - gfx_text_w(mod_small, "The FM chip didn't answer") / 2), 150, C_ORANGE, "The FM chip didn't answer" },
				     { mod_tiny, (int16_t)(SAFE_W / 2 - gfx_text_w(mod_tiny, "Tools > Radio check shows the details") / 2), 176, C_DIM, "Tools > Radio check shows the details" } };
		gfx_text_panel(FM_BOX_X, 126, FM_BOX_W, 114, C_CARD, it, 2);
		return;
	}
	int w = gfx_text_w(mod_freq, r.freq), x0 = (SAFE_W - w - 40) / 2;
	{	// the frequency and "MHz" in one box, painted once; "MHz" on the digits' baseline
		gfx_item_t it[2] = { { mod_freq, (int16_t)x0, 130, r.n ? C_ORANGE : r.on ? C_TEXT : C_DIM, r.freq }, { mod_small, (int16_t)(x0 + w + 6), 148, C_DIM, "MHz" } };
		gfx_text_panel(FM_BOX_X, 126, FM_BOX_W, 48, C_CARD, it, 2);
	}
	{	// with the programme type and TP / TA the line can be long: the small size then; orange in traffic news
		char t[96]; memcpy(t, r.status, sizeof t);
		const font_t *fs = gfx_text_w(mod_small, t) <= FM_BOX_W ? mod_small : mod_tiny; color_t fc = r.on ? (r.ta ? C_ORANGE : C_GREEN) : C_DIM;
		mod_fit_dots(fs, t, FM_BOX_W);
		gfx_text_box(fs, FM_BOX_X, 174, FM_BOX_W, 22, (FM_BOX_W - gfx_text_w(fs, t)) / 2, fs == mod_small ? 2 : 5, t, fc, C_CARD);
	}
	rds_draw(&r);
}
static void fm_key(int k) { int r = mod_fm_key(k); if (r == 1) fm_draw(0); else if (r == 2) fm_draw(3); }
static int fm_back(void) { int r = mod_fm_back(); if (!r) return 0; fm_draw(r == 2 ? 3 : 0); return 1; }
const module_t fm_module = { .draw = fm_draw, .key = fm_key, .back = fm_back };
