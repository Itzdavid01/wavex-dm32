// SPDX-License-Identifier: GPL-3.0-or-later
// ---- WIRES-X (Digital > WIRES-X), the C twin of src/rust/wiresx.rs: search the node, connect to a room by its 5-digit ID, disconnect (YSF channel; the node answers) ----
// EA7JRS (Copyright (C) 2026 Manuel - EA7JRS): and the node's rooms (P1: all, P2: the FCS ones), 20 at a time, to pick one and connect; three digits and # link an FCS
// room by DTMF (A290: FCS00290), for YSFGateway. The node's page is this screen; the digits, the room list (it shares the band scope's waterfall) and what the keys send
// are the firmware's (mod_wx_*). A module (mod.h): the Rust one is the default, "make WIRESX=c" builds this one; tests/wiresx_app_test.sh compares the two.
#include <stdint.h>
#include <string.h>
#include "mod.h"
#include "ui.h"

static void wx_draw(int full)
{
	char t[80], *p; mod_wx_t r;
	mod_wx_get(&r);
	if (r.view == 2) { mod_wx_find_draw(); return; }
	if (r.view) { mod_wx_list_draw(); mod_wx_seen(); return; }
	if (full) { mod_title("WIRES-X"); gfx_text_c(mod_tiny, SAFE_W / 2, 262, "OK: node   0-9 #: connect   *: off", C_DIM, C_BG); gfx_text_c(mod_tiny, SAFE_W / 2, 278, "P1: all   P2: FCS   Up: find by name", C_DIM, C_BG); }
	gfx_round(CARD_X, 52, CARD_W, 110, 14, C_CARD, C_BG);
	gfx_text(mod_tiny, 14, 58, "NODE", C_DIM, C_CARD);
	if (!r.seq) gfx_text(mod_small, 14, 76, r.rv_mode == 6 ? "Not asked yet: OK asks it" : "Switch to YSF first", C_DIM, C_CARD);
	else {
		p = mod_put_u(t, (uint32_t)r.node_id, 5, '0'); p = mod_put_s(p, "  "); mod_put_s(p, r.node);
		mod_text_fit(mod_med, 14, 74, t, C_TEXT, C_CARD, SAFE_W - 10);
		static const char *const st[4] = { "Offline", "Busy", "Not linked", "Linked" };
		gfx_text(mod_small, 14, 102, st[r.status & 3], r.status == 3 ? C_GREEN : r.status == 2 ? C_DIM : C_ORANGE, C_CARD);
		if (r.status == 3) { p = mod_put_s(t, "Room "); p = mod_put_u(p, (uint32_t)r.room, 5, '0'); p = mod_put_s(p, "  "); mod_put_s(p, r.name); mod_text_fit(mod_small, 14, 126, t, C_CYAN, C_CARD, SAFE_W - 10); }
	}
	gfx_round(CARD_X, 172, CARD_W, 82, 14, C_CARD, C_BG);
	gfx_text(mod_tiny, 14, 178, "CONNECT TO ROOM", C_DIM, C_CARD);
	if (r.n) { p = mod_put_u(t, r.room_in, r.n, '0'); for (int i = r.n; i < 5; i++) *p++ = '-'; *p = 0; }
	else mod_put_s(t, "-----");
	gfx_text_c(mod_big, SAFE_W / 2, 196, t, r.n ? C_TEXT : C_SEP, C_CARD);
	if (r.n == 3) { p = mod_put_s(t, "#: FCS00"); p = mod_put_u(p, r.room_in, 3, '0'); mod_put_s(p, " by DTMF"); }
	else if (r.n == 5) mod_put_s(t, "#: this room ID");
	else mod_put_s(t, "5 digits: a room   3: an FCS room");
	gfx_text_c(mod_tiny, SAFE_W / 2, 234, t, r.n == 3 || r.n == 5 ? C_CYAN : C_DIM, C_CARD);
	mod_wx_seen();
}
static void wx_apply(int r) { if (r == 3) mod_wx_list_draw(); else if (r) wx_draw(r == 2); }
static void wx_open(void) { mod_wx_open(); }
static void wx_key(int k) { wx_apply(mod_wx_key(k)); }
static int wx_back(void) { int r = mod_wx_back(); if (!r) return 0; wx_apply(r); return 1; }
static void wx_tick(uint32_t ms) { wx_apply(mod_wx_tick((int)ms)); }
const module_t wiresx_module = { .open = wx_open, .draw = wx_draw, .key = wx_key, .back = wx_back, .tick = wx_tick };
