// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// ---- MESSAGES and its Inbox, the C twin of src/rust/msgs.rs ----
// MESSAGES lists Chats, Inbox, APRS messages, Pager and Text (Back from them comes back to it). The Inbox: everything received as text, newest first (inbox.c).
// New ones bright, read ones dimmed. OK: the message whole; there Up / Down the next one, #: open it where it came from, Back: the list. The lists, the
// keys' work and the senders' names are the firmware's (mod_msgs_*, mod_inb_*); this is the Inbox's message page and the screens' drawing calls. Modules
// (mod.h): the Rust ones are the default, "make MSGS=c" builds these; tests/msgs_app_test.sh compares the two.
#include <stdint.h>
#include <string.h>
#include "mod.h"
#include "ui.h"
#include "icons.h"

static void msgs_draw(int full) { (void)full; mod_list_draw("Messages", mod_msgs_prep()); }
static void msgs_key(int k) { mod_msgs_key(k); }
const module_t msgs_module = { .draw = msgs_draw, .key = msgs_key };

static int wrap(const char *s, char out[4][56])	// word wrap for the small font, 188 pixels, up to 4 lines
{
	int n = 0, len = (int)strlen(s), i = 0;
	while (i < len && n < 4) {
		while (s[i] == ' ') i++;
		int end = i, brk = -1; char ln[56];
		while (end < len && end - i < 54) {
			memcpy(ln, s + i, (size_t)(end - i + 1)); ln[end - i + 1] = 0;
			if (gfx_text_w(mod_small, ln) > 188) break;
			if (s[end] == ' ') brk = end;
			end++;
		}
		if (end < len && brk > i && n < 3) end = brk;
		memcpy(out[n], s + i, (size_t)(end - i)); out[n][end - i] = 0;
		n++; i = end;
	}
	return n;
}
static void inbox_draw(int full)
{
	static mod_inb_t r;
	mod_inb_get(&r);
	if (r.view >= 0) {
		mod_app_title(r.type);
		gfx_fill(0, 50, SAFE_W, 230, C_BG);
		gfx_round(CARD_X, 52, CARD_W, 190, 14, C_CARD, C_BG);
		mod_text_fit(mod_med, 16, 62, r.from, C_CYAN, C_CARD, 146);	// (clear of the time on the right)
		gfx_text_r(mod_small, 204, 66, r.when, C_DIM, C_CARD);
		char ln[4][56]; int n = wrap(r.text, ln);
		for (int k = 0; k < n; k++) gfx_text(mod_small, 16, 100 + 26 * k, ln[k], C_TEXT, C_CARD);
		gfx_text_c(mod_tiny, SAFE_W / 2, 222, r.pos, C_DIM, C_CARD);
		gfx_text_c(mod_tiny, SAFE_W / 2, 270, r.no_app ? "#: home   Back: list" : "#: open in its app   Back: list", C_DIM, C_BG);
		return;
	}
	if (!r.n) {
		mod_app_title("Inbox");
		gfx_fill(0, 50, SAFE_W, 230, C_BG);
		mod_empty_card(52, IC_MAIL, C_BLUE, "No messages yet", "APRS, pager, DMR, WaveX, D-STAR, M17", 0);
		return;
	}
	if (full && !r.soft) gfx_fill(0, 0, SAFE_W, SAFE_H, C_BG);
	mod_list_draw(r.title, "OK: the whole message");	// each row shows its kind and time
}
static void inbox_key(int k) { if (mod_inb_key(k)) inbox_draw(1); }
static int inbox_back(void) { if (!mod_inb_back()) return 0; inbox_draw(1); return 1; }
const module_t inbox_module = { .draw = inbox_draw, .key = inbox_key, .back = inbox_back };
