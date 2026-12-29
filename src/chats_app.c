// SPDX-License-Identifier: GPL-3.0-or-later
// WaveX DM-32: Chats (MESSAGES > Chats), the C twin of src/rust/chats.rs. The DMR texts as conversations, iMessage style: one per person or talk group, newest
// first, with the unread ones bright; "+ New message" picks who; a chat shows its bubbles (yours on the right, with Sending / Sent / Not sent; in a talk
// group, who wrote each) and the text being typed at the bottom. The texts kept, the keys' work and the sending are the firmware's (chats.inc); this is the
// screen: the lists (under a title and a hint), a chat's page and the line that says where texts go. A module (mod.h): the Rust one is the default,
// "make CHATS=c" builds this one; tests/chats_app_test.sh compares the two.
#include <stdint.h>
#include <string.h>
#include "mod.h"
#include "ui.h"
#include "icons.h"

static void chat_page(const mod_chat_t *r)
{
	char t[80];
	if (r->full) mod_app_title(r->name);
	gfx_text_box(mod_tiny, 0, 46, SAFE_W, 16, (SAFE_W - gfx_text_w(mod_tiny, r->via)) / 2, 0, r->via, r->via_ok ? C_DIM : C_ORANGE, C_BG);
	gfx_fill(0, 62, SAFE_W, 192, C_BG);
	if (!r->n) mod_empty_card(68, IC_CHAT, C_GREEN, "No texts yet", "Type below, OK sends it", r->to);
	int y = 250;
	for (int j = r->n - 1 - r->scroll; j >= 0 && y > 76; j--) {
		mod_chat_item_t m;
		mod_chat_item(j, &m);
		char ln[3][52];
		int lines = mod_text_wrap(m.text, (char *)ln), w = 0;
		for (int l = 0; l < lines; l++) { int lw = gfx_text_w(mod_tiny, ln[l]); if (lw > w) w = lw; }
		w += 16;
		int h = lines * 16 + 8;
		if (m.mine) {		// the time, and how it went
			if (y - 12 - h < 64) break;
			gfx_text_r(mod_tiny, 214, y - 12, m.label, m.failed ? C_RED : C_DIM, C_BG);
		} else {		// in a talk group, who wrote it
			if (y - 12 - h < 64) break;
			gfx_text(mod_tiny, 10, y - 12, m.label, C_DIM, C_BG);
		}
		y -= 14 + h;
		int x = m.mine ? 214 - w : 6;
		color_t bub = m.mine ? (m.failed ? C_RED : C_BLUE) : C_GROUP;
		gfx_round(x, y, w, h, 10, bub, C_BG);
		for (int l = 0; l < lines; l++) gfx_text(mod_tiny, x + 8, y + 4 + l * 16, ln[l], m.mine ? C_WHITE : C_TEXT, bub);
		y -= 6;
	}
	(void)t;
	mod_comp_draw("Type a text");
	gfx_text_box(mod_tiny, 0, 290, SAFE_W, SAFE_H - 290, (SAFE_W - gfx_text_w(mod_tiny, r->hint)) / 2, 4, r->hint, C_DIM, C_BG);
}
static void chats_draw(int part)
{
	static mod_chat_t r;
	mod_chat_get(&r, part);
	if (r.kind == 0) mod_list_draw(r.title, r.hint);
	else if (r.kind == 2) gfx_text_box(mod_tiny, 0, 46, SAFE_W, 16, (SAFE_W - gfx_text_w(mod_tiny, r.via)) / 2, 0, r.via, r.via_ok ? C_DIM : C_ORANGE, C_BG);
	else chat_page(&r);
}
const module_t chats_module = { .draw = chats_draw };
