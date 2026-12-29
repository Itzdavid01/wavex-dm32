// SPDX-License-Identifier: GPL-3.0-or-later
// ---- Text (the C twin of src/rust/text.rs): DMR texts in DMR, WaveX texts (UV-32 / AR-5RM) otherwise; multi-tap typing. The line
// being typed is the firmware's (the Chats use it too); this draws the texts and takes the keys. A module (mod.h): the Rust one is
// the default, "make TEXT=c" builds this one (after a make clean). tests/text_test.sh compares them.
#include <stdint.h>
#include <string.h>
#include "mod.h"
#include "ui.h"
#include "icons.h"

static void text_draw(int full)
{
	char t[80], *p;
	int dmr = mod_rv_mode() == 1;
	if (full) {
		{ char tt[80], *tp = mod_put_freq(tt, mod_hz(), 3); mod_put_s(tp, dmr ? " DMR" : " MHz"); mod_title(tt); }
		gfx_text_c(mod_tiny, SAFE_W / 2, 294, dmr ? (mod_dst_group() ? "OK: send to the talk group   *: delete" : "OK: send to the private ID   *: delete") : "OK send   * # delete   P1 P2 quick texts", C_DIM, C_BG);
	}
	gfx_fill(0, 50, SAFE_W, 200, C_BG);
	uint32_t syncs, good, bad;
	if (!dmr && mod_text_syncs(&syncs, &good, &bad)) {
		p = mod_put_s(t, "Heard "); p = mod_put_u(p, syncs, 1, ' '); p = mod_put_s(p, "   good "); p = mod_put_u(p, good, 1, ' ');
		p = mod_put_s(p, "   bad "); mod_put_u(p, bad, 1, ' ');
		gfx_text_c(mod_tiny, SAFE_W / 2, 50, t, C_DIM, C_BG);
	}
	int y = 246;
	int n = mod_text_n();
	if (!n) {
		mod_empty_card(60, IC_CHAT, C_GREEN, "No texts yet", dmr ? "Texts to and from this talk group" : "Texts with WaveX UV-32 and",
			      dmr ? "show up here" : "AR-5RM radios on this frequency");
	}
	for (int i = n - 1; i >= 0 && y > 60; i--) {
		mod_text_t m; mod_text_item(i, &m);
		const char *s = m.s; int mine = m.mine, st = m.st;
		char ln[3][52];
		int lines = mod_text_wrap(s, ln), w = 0;
		for (int l = 0; l < lines; l++) { int lw = gfx_text_w(mod_tiny, ln[l]); if (lw > w) w = lw; }
		w += 16;
		int h = lines * 16 + 8;
		if (mine && !dmr) {
			const char *cap = st == 3 ? "Delivered" : st == 4 ? "Not delivered" : "Sending...";	// wxtext.h's WX_OK, WX_FAIL
			gfx_text_r(mod_tiny, 214, y - 12, cap, st == 4 ? C_RED : C_DIM, C_BG);
			y -= 14;
		} else if (!mine) {
			p = mod_put_s(t, "From ");
			mod_put_u(p, m.from, 1, ' ');
			gfx_text(mod_tiny, 10, y - 12, t, C_DIM, C_BG);
			y -= 14;
		}
		y -= h;
		if (y < 68) break;
		int x = mine ? 214 - w : 6;
		gfx_round(x, y, w, h, 10, mine ? C_BLUE : C_GROUP, C_BG);
		for (int l = 0; l < lines; l++) gfx_text(mod_tiny, x + 8, y + 4 + l * 16, ln[l], mine ? C_WHITE : C_TEXT, mine ? C_BLUE : C_GROUP);
		y -= 6;
	}
	mod_comp_draw(dmr ? "Type a DMR text" : "Type a text");
}
static void text_key(int k)
{
	if (k >= K_0 && k <= K_9) { mod_comp_tap(k - K_0); mod_comp_draw(""); return; }
	mod_comp_untap();
	if (k == K_P1 || k == K_P2) {
		// 1.8 (EA7JRS, PR #233): the common replies, plus ham standard messages (Q codes); after them (#189) "MY POSITION"
		static const char *const quick[] = { "OK", "YES", "NO", "73", "ON MY WAY", "CALL ME", "WHERE ARE YOU?", "BE RIGHT BACK", "ALL GOOD",
			"QRZ?", "QRL?", "QSY", "QRX", "QRT", "QRV", "THANKS", "URGENT" };
		static int qi = -1; int nq = (int)(sizeof quick / sizeof quick[0]) + 1;
		qi = k == K_P2 ? (qi + 1) % nq : (qi + nq - 1) % nq;
		if (qi == nq - 1) { if (!mod_quick_pos()) { mod_comp_draw(""); ui_toast("My position: needs a GPS fix"); return; } }
		else mod_comp_set(quick[qi]);
		mod_comp_draw(""); return;
	}
	if ((k == K_STAR || k == K_HASH) && mod_comp_len()) { mod_comp_del(); mod_comp_draw(mod_rv_mode() == 1 ? "Type a DMR text" : "Type a text"); return; }
	if (k == K_OK && mod_comp_len()) {
		if (mod_text_send()) text_draw(0);
		else { const char *w = mod_tx_why(); ui_toast(w[0] ? w : "Still sending the last one"); }
		return;
	}
}
const module_t text_module = { .draw = text_draw, .key = text_key };
