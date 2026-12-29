// SPDX-License-Identifier: GPL-3.0-or-later
// WaveX DM-32: the APRS app's screens, the C twin of src/rust/aprs.rs. The firmware (aprs_ui.inc) keeps the state, the keys, the beacons and every string;
// this draws what it says: your callsign, typing a text, the symbol grid, the group, My beacon, and the list and Setup under their titles. A module
// (mod.h): the Rust one is the default, "make APRS=c" builds this one; tests/aprs_app_test.sh compares the two.
#include <stdint.h>
#include <string.h>
#include "mod.h"
#include "ui.h"
#include "icons.h"

#define MAP_CX (SAFE_W / 2)
#define MAP_CY 166
#define MAP_R 96
#define CARD_X 4
#define CARD_W 212

static void callsign(const mod_aprs_t *r)
{
	mod_app_title("Your callsign");
	gfx_round(CARD_X, 70, CARD_W, 60, 14, C_CARD, C_BG);
	gfx_text_c(mod_big, SAFE_W / 2, 84, r->a, C_TEXT, C_CARD);
	gfx_text_c(mod_small, SAFE_W / 2, 150, "Keys type letters like a phone:", C_DIM, C_BG);
	gfx_text_c(mod_small, SAFE_W / 2, 172, "2 = A B C 2, press again to cycle", C_DIM, C_BG);
	gfx_text_c(mod_small, SAFE_W / 2, 204, "Back: delete   P1 P2: SSID", C_DIM, C_BG);
	gfx_text_c(mod_small, SAFE_W / 2, 226, "OK: done", C_DIM, C_BG);
}
static void typing(const mod_aprs_t *r)
{
	mod_app_title(r->a);
	gfx_fill(0, 50, SAFE_W, 270, C_BG);
	gfx_round(CARD_X, 70, CARD_W, 40, 12, C_CARD, C_BG);
	const char *s = r->b;
	while (*s && gfx_text_w(mod_small, s) > 196) s++;
	gfx_text(mod_small, 12, 80, s[0] || r->b[0] ? s : "(empty)", s[0] ? C_TEXT : C_DIM, C_CARD);
	if (r->b[0]) gfx_fill(13 + gfx_text_w(mod_small, s), 81, 2, 17, C_BLUE);
	gfx_text_r(mod_tiny, 212, 116, r->c, C_DIM, C_BG);
	gfx_text_c(mod_tiny, SAFE_W / 2, 150, "Keys type letters like a phone:", C_DIM, C_BG);
	gfx_text_c(mod_tiny, SAFE_W / 2, 168, "2 = A B C 2, press again to cycle", C_DIM, C_BG);
	gfx_text_c(mod_tiny, SAFE_W / 2, 196, r->sel ? "1: -   # or Back: delete" : "0: space   1: . , ? ! - /   # or Back: delete", C_DIM, C_BG);
	gfx_text_c(mod_tiny, SAFE_W / 2, 214, "OK: done", C_DIM, C_BG);
}
static void symgrid(const mod_aprs_t *r)
{
	mod_app_title("Your symbol");
	gfx_fill(0, 50, SAFE_W, 260, C_BG);
	for (int i = 0; i < r->ncells; i++) {
		int x = 10 + (i % 4) * 50, y = 56 + (i / 4) * 50;
		color_t bg = i == r->n ? C_TEXT : C_CARD;
		char t, c;
		gfx_round(x, y, 46, 46, 10, bg, C_BG);
		mod_aprs_sympair(i, &t, &c);
		mod_aprs_sym(x + (46 - r->symn) / 2, y + (46 - r->symn) / 2, t, c, bg);
	}
	gfx_text_c(mod_small, SAFE_W / 2, 262, r->a, C_TEXT, C_BG);
	gfx_text_c(mod_tiny, SAFE_W / 2, 290, "Up Dn P1 P2: move   OK: choose", C_DIM, C_BG);
}
static void group(const mod_aprs_t *r)
{
	if (r->full) { mod_app_title("Group"); gfx_fill(0, 50, SAFE_W, 270, C_BG); }
	for (int i = 0; i < 5; i++) {
		int y = 52 + i * 42, sel = i == r->sel;
		color_t bg = sel ? (SEL_ON ? C_SELBG : C_GROUP) : C_CARD;
		const typeof(r->gr[0]) *m = &r->gr[i];
		gfx_round(CARD_X, y, CARD_W, 39, 10, bg, C_BG);
		if (!m->used) { gfx_text(mod_small, 16, y + 10, "(free)", SEL_TX(C_DIM, sel), bg); continue; }
		char t[2] = { (char)('1' + i), 0 };
		int in = m->state == 1;
		mod_circle_bg(22, y + 19, 18, in ? C_GREEN : C_SEP, bg);
		gfx_text_c(mod_tiny, 22, y + 13, t, in ? C_BG : C_TEXT, in ? C_GREEN : C_SEP);
		gfx_text(mod_small, 38, y + 2, m->call, SEL_TX(C_TEXT, sel), bg);
		gfx_text_r(mod_small, 206, y + 2, in ? "IN" : m->state == 2 ? "OUT" : "--", SEL_TX(in ? C_GREEN : m->state == 2 ? C_RED : C_DIM, sel), bg);
		gfx_text(mod_tiny, 38, y + 22, m->det, SEL_TX(C_DIM, sel), bg);
	}
	gfx_fill(0, 264, SAFE_W, 50, C_BG);
	gfx_text_c(mod_tiny, SAFE_W / 2, 264, r->a, r->col, C_BG);
	gfx_text_c(mod_tiny, SAFE_W / 2, 280, "OK: card  #: radar  *: ping  0: ping all", C_DIM, C_BG);
	gfx_text_c(mod_tiny, SAFE_W / 2, 296, "Add or remove: * on a station's card", C_DIM, C_BG);
}
static void bk_line(int i, const char *lab, const char *val, color_t c)
{
	int y = 56 + i * 21, w = CARD_W - 16;
	const font_t *f = gfx_text_w(mod_small, val) + gfx_text_w(mod_small, lab) + 10 <= w ? mod_small : mod_tiny;
	gfx_item_t it[2] = { { mod_small, (int16_t)(CARD_X + 10), (int16_t)y, C_DIM, lab }, { f, (int16_t)(CARD_X + 8 + w - gfx_text_w(f, val)), (int16_t)(y + (f == mod_tiny ? 3 : 0)), c, val } };
	if (!lab[0]) it[1].x = (int16_t)(CARD_X + 8 + (w - gfx_text_w(f, val)) / 2);
	gfx_text_panel(CARD_X + 8, y, w, 21, C_CARD, lab[0] ? it : it + 1, lab[0] ? 2 : 1);
}
static void beacon(const mod_aprs_t *r)
{
	if (r->full) {
		mod_app_title("My beacon");
		gfx_fill(0, 50, SAFE_W, SAFE_H - 50, C_BG);
		gfx_round(CARD_X, 52, CARD_W, 9 * 21 + 10, 14, C_CARD, C_BG);
		gfx_text_c(mod_tiny, SAFE_W / 2, 270, "P2: send now   #: beacon mode", C_DIM, C_BG);
		gfx_text_c(mod_tiny, SAFE_W / 2, 288, "*: callsign   Back: the list", C_DIM, C_BG);
	}
	for (int i = 0; i < 9; i++) bk_line(i, r->bk[i].lab, r->bk[i].val, r->bk[i].col);
}
static void info(const mod_aprs_t *r)
{
	mod_app_title(r->a);
	gfx_fill(0, 50, SAFE_W, 270, C_BG);
	gfx_round(CARD_X, 52, CARD_W, 226, 14, C_CARD, C_BG);
	int y = 60;
	int sx = mod_aprs_sym(14, y + (r->symn > 20 ? -4 : 1), r->sym_t, r->sym_c, C_CARD) ? 14 + r->symn + 6 : 14;
	gfx_text(mod_small, sx, y, r->b, r->col, C_CARD);
	y += r->symn > 20 ? 28 : 24;
	for (int i = 0; i < r->n; i++) {
		gfx_text(mod_tiny, 14, y, r->ln[i].lab, C_DIM, C_CARD);
		mod_text_fit(mod_small, 74, y - 2, r->ln[i].val, C_TEXT, C_CARD, 208);
		y += 22;
	}
	if (r->txt[0]) {
		char ln[3][52];
		int n = mod_text_wrap(r->txt, (char *)ln);
		for (int l = 0; l < n && y < 262; l++) { gfx_text(mod_tiny, 14, y, ln[l], C_TEXT, C_CARD); y += 16; }
	}
	gfx_text_c(mod_tiny, SAFE_W / 2, 288, r->c, C_DIM, C_BG);
}
static void msgs(const mod_aprs_t *r)
{
	if (r->full) {
		mod_app_title("APRS messages");
		gfx_text_c(mod_tiny, SAFE_W / 2, 294, "OK: send  #: delete  *: to  Up Dn: who", C_DIM, C_BG);
	}
	gfx_fill(0, 50, SAFE_W, 204, C_BG);
	if (!r->n) mod_empty_card(60, IC_CHAT, C_GREEN, "No messages yet", "Messages to you and bulletins", "show here; acks go by themselves");
	int y = 246;
	for (int i = r->n - 1; i >= 0 && y > 60; i--) {
		mod_aprs_msg_t m;
		mod_aprs_msg(i, &m);
		int mine = m.kind == 0;
		char ln[3][52];
		int lines = mod_text_wrap(m.text, (char *)ln), w = 0;
		for (int l = 0; l < lines; l++) { int lw = gfx_text_w(mod_tiny, ln[l]); if (lw > w) w = lw; }
		w += 16;
		int h = lines * 16 + 8;
		color_t cc = m.red ? C_RED : C_DIM;
		if (mine) gfx_text_r(mod_tiny, 214, y - 12, m.cap, cc, C_BG); else gfx_text(mod_tiny, 10, y - 12, m.cap, C_DIM, C_BG);
		y -= 14 + h;
		if (y < 64) break;
		int x = mine ? 214 - w : 6;
		color_t bg = mine ? C_BLUE : m.kind == 2 ? C_SEP : C_GROUP;
		gfx_round(x, y, w, h, 10, bg, C_BG);
		for (int l = 0; l < lines; l++) gfx_text(mod_tiny, x + 8, y + 4 + l * 16, ln[l], mine ? C_WHITE : C_TEXT, bg);
		y -= 6;
	}
	gfx_round(CARD_X, 256, CARD_W, 32, 12, C_CARD, C_BG);
	int x = 12 + gfx_text_w(mod_tiny, r->a);
	gfx_text(mod_tiny, 10, 266, r->a, C_CYAN, C_CARD);
	if (r->sel) {
		const char *s = r->b;
		while (*s && gfx_text_w(mod_small, s) > 200 - x) s++;
		gfx_text(mod_small, x + 2, 262, s, C_TEXT, C_CARD);
		gfx_fill(x + 3 + gfx_text_w(mod_small, s), 263, 2, 17, C_BLUE);
	} else gfx_text(mod_small, x + 2, 262, "Type a message", C_DIM, C_CARD);
}
static void map(void)
{
	static mod_aprs_map_t r;
	mod_aprs_map_get(&r);
	mod_app_title(r.team ? "Group radar" : "APRS map");
	gfx_fill(0, 52, SAFE_W, 268, C_BG);
	if (!r.have) { mod_empty_card(52, IC_GPS, C_BLUE, "No position yet", "The map needs a GPS fix", 0); gfx_text_c(mod_tiny, SAFE_W / 2, 288, "0: the list", C_DIM, C_BG); return; }
	for (int k = 0; k < 2; k++) {
		int px = r.ring[k][0][0], py = r.ring[k][0][1];
		for (int q = 1; q < 33; q++) { int x = r.ring[k][q][0], y = r.ring[k][q][1]; mod_line(px, py, x, y, 1, C_SEP); px = x; py = y; }
	}
	mod_line(MAP_CX - MAP_R, MAP_CY, MAP_CX + MAP_R, MAP_CY, 1, C_GROUP);
	mod_line(MAP_CX, MAP_CY - MAP_R, MAP_CX, MAP_CY + MAP_R, 1, C_GROUP);
	gfx_text_c(mod_tiny, MAP_CX, MAP_CY - MAP_R - 14, "N", C_RED, C_BG);
	gfx_text(mod_tiny, MAP_CX + MAP_R - 30, MAP_CY + 4, r.lab, C_DIM, C_BG);
	mod_circle_bg(MAP_CX, MAP_CY, 7, C_CYAN, C_BG);
	for (int i = 0; i < r.n; i++) {
		const typeof(r.st[0]) *s = &r.st[i];
		int x = s->x, y = s->y, h = r.symn / 2;
		if (s->kind) {
			color_t bg = C_BG;
			if (s->kind == 2) { mod_circle_bg(x, y, r.symn + 10, s->col, C_BG); bg = s->col; h += 4; }
			mod_aprs_sym(x - r.symn / 2, y - r.symn / 2, s->sym_t, s->sym_c, bg);
		} else { mod_circle_bg(x, y, s->cur ? 8 : 6, s->col, C_BG); h = 4; }
		int w = gfx_text_w(mod_tiny, s->call), tx = x + h + 2 + w > SAFE_W ? x - h - 2 - w : x + h + 2;
		gfx_text(mod_tiny, tx, y - 6, s->call, s->cur ? C_TEXT : C_DIM, C_BG);
	}
	if (r.sel[0]) gfx_text_c(mod_small, SAFE_W / 2, 270, r.sel, C_TEXT, C_BG);
	else if (!r.shown) gfx_text_c(mod_small, SAFE_W / 2, 270, "No positions heard yet", C_DIM, C_BG);
	gfx_text_c(mod_tiny, SAFE_W / 2, 292, r.ranged ? "P1 P2: station  Up Dn: range  0: list" : "P1 P2: station  Up Dn: range (auto)", C_DIM, C_BG);
}
static void banner(const mod_aprs_t *r)
{
	if (r->part == 14) {
		const color_t bg = C_GROUP;
		gfx_round(2, 2, SAFE_W - 4, 76, 16, bg, C_BG);
		gfx_round(12, 10, 26, 26, 7, C_GREEN, bg);
		mod_icon_aprs_small(15, 13, C_WHITE, C_GREEN);
		gfx_text(mod_tiny, 46, 15, "APRS MESSAGE", C_DIM, bg);
		gfx_text_r(mod_tiny, SAFE_W - 14, 15, "now", C_DIM, bg);
		gfx_text(mod_small, 14, 36, r->a, C_TEXT, bg);
		mod_text_fit(mod_small, 14, 55, r->b, C_DIM, bg, SAFE_W - 14);
	} else if (r->part == 15) {
		gfx_round(2, 2, SAFE_W - 4, 76, 16, C_RED, C_BG);
		gfx_text(mod_tiny, 14, 12, "APRS EMERGENCY", C_WHITE, C_RED);
		gfx_text(mod_med, 14, 28, r->a, C_WHITE, C_RED);
		gfx_text(mod_small, 14, 54, r->b, C_WHITE, C_RED);
	} else {
		gfx_round(2, 2, SAFE_W - 4, 76, 16, r->col, C_BG);
		gfx_text(mod_tiny, 14, 12, r->a, C_WHITE, r->col);
		mod_text_fit(mod_med, 14, 32, r->b, C_WHITE, r->col, SAFE_W - 14);
	}
}
static void list(const mod_aprs_t *r)
{
	mod_aprs_list("APRS");
	if (!r->n) mod_empty_card(52, IC_APRS, C_GREEN, r->a, "Stations show here when heard", 0);
	gfx_fill(0, 268, SAFE_W, 42, C_BG);
	gfx_text_c(mod_tiny, SAFE_W / 2, 270, r->b, r->col, C_BG);
	gfx_text_c(mod_tiny, SAFE_W / 2, 288, "OK info 1 msg 5 group 9 setup 0 map", C_DIM, C_BG);
}
static void setup(const mod_aprs_t *r)
{
	mod_aprs_list("APRS setup");
	gfx_fill(0, 268, SAFE_W, 42, C_BG);
	gfx_text_c(mod_tiny, SAFE_W / 2, 272, r->b, C_CYAN, C_BG);
	gfx_text_c(mod_tiny, SAFE_W / 2, 290, "OK P2: next  P1: back  Back: save", C_DIM, C_BG);
}
static void aprs_draw(int part)
{
	static mod_aprs_t r;
	mod_aprs_get(&r, part);
	switch (r.part) {
	case 1: callsign(&r); break;
	case 14: case 15: case 16: banner(&r); break;
	case 2: map(); break;
	case 3: info(&r); break;
	case 4: case 5: msgs(&r); break;
	case 6: setup(&r); break;
	case 7: typing(&r); break;
	case 8: symgrid(&r); break;
	case 9: case 10: group(&r); break;
	case 11: case 12: beacon(&r); break;
	case 13: list(&r); break;
	}
}
const module_t aprs_module = { .draw = aprs_draw };
