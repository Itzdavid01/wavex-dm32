// SPDX-License-Identifier: GPL-3.0-or-later
// WaveX DM-32: the Call app's screens, the C twin of src/rust/call.rs. A phone-style private DMR call to another WaveX radio by its DMR ID: a keypad to type
// the number, Recents, Contacts, a ringing screen on both sides and an in-call screen with a timer. The calls themselves (the ring, answer, decline and end
// as short DMR texts, the radio's setting up, the timers) are the firmware's (calls.inc); this is the screen: it draws what mod_call_get says, in parts
// (the page, the call screen, one key, the number, the buttons, the state line, the contacts' rows, Recents). A module (mod.h): the Rust one is the default,
// "make CALL=c" builds this one; tests/call_app_test.sh compares the two.
#include <stdint.h>
#include <string.h>
#include "mod.h"
#include "ui.h"

enum { CL_DIAL, CL_OUT, CL_IN, CL_TALK, CL_END };
static const int bar_x[4] = { 30, 82, 138, 190 };
enum { B_OK, B_P1, B_P2, B_BACK };
static void bar_round(int i, color_t c, int small_icon)
{
	(void)small_icon;
	mod_circle(bar_x[i], 271, 40, c);
	mod_icon_phone(bar_x[i] - 15, 256, C_WHITE, c);
}
static void bar_pill(int i, const char *label, int on)
{
	color_t c = on ? C_TEXT : C_GROUP;
	gfx_round(bar_x[i] - 25, 257, 50, 28, 14, c, C_BG);
	gfx_text_c(mod_tiny, bar_x[i], 263, label, on ? C_BG : C_TEXT, c);
}
static void bar_keys(int mask)
{
	static const char *const kn[4] = { "OK", "P1", "P2", "Back" };
	gfx_fill(0, 296, SAFE_W, 14, C_BG);
	for (int i = 0; i < 4; i++) if (mask & (1 << i)) gfx_text_c(mod_tiny, bar_x[i], 297, kn[i], C_SEP, C_BG);
}
static void bar_clear(void) { gfx_fill(0, 249, SAFE_W, SAFE_H - 249, C_BG); }
static void line_c(const font_t *f, int py, int ph, int ty, const char *t, color_t fg) { gfx_text_box(f, 0, py, SAFE_W, ph, (SAFE_W - gfx_text_w(f, t)) / 2, ty - py, t, fg, C_BG); }

static const int kp_x[3] = { SAFE_W / 2 - 62, SAFE_W / 2, SAFE_W / 2 + 62 };
static int kp_y(int r) { return 113 + r * 39; }
static const char kp_ch[12] = { '1', '2', '3', '4', '5', '6', '7', '8', '9', '*', '0', '#' };
static void kp_button(const mod_call_t *r, int i)
{
	int cx = kp_x[i % 3], cy = kp_y(i / 3);
	color_t c = i == r->hl ? C_DIM : C_GROUP;
	char t[2] = { kp_ch[i], 0 };
	mod_circle(cx, cy, 36, c);
	gfx_text_c(mod_med, cx, cy - 12, t, C_TEXT, c);
}
static void number(const mod_call_t *r)
{
	gfx_fill(0, 30, SAFE_W, 64, C_BG);
	if (r->num) {
		if (gfx_text_w(mod_freq, r->numtxt) <= SAFE_W - 8) gfx_text_c(mod_freq, SAFE_W / 2, 32, r->numtxt, C_TEXT, C_BG);
		else gfx_text_c(mod_big, SAFE_W / 2, 40, r->numtxt, C_TEXT, C_BG);
		gfx_text_c(mod_tiny, SAFE_W / 2, 77, r->sub, C_DIM, C_BG);
	} else {
		gfx_text_c(mod_med, SAFE_W / 2, 44, "Enter a DMR ID", C_SEP, C_BG);
		gfx_text_c(mod_tiny, SAFE_W / 2, 77, r->sub, r->has_id ? C_DIM : C_ORANGE, C_BG);
	}
}
static void number_pills(const mod_call_t *r)
{
	bar_pill(B_P1, r->num ? "Group" : "Recent", 0);
	bar_pill(B_P2, r->num ? "Private" : "Redial", 0);
	bar_pill(B_BACK, r->num ? "Delete" : "Exit", 0);
}
static void dial_draw(const mod_call_t *r)
{
	gfx_fill(0, 22, SAFE_W, SAFE_H - 22, C_BG);
	mod_status_bar();
	number(r);
	for (int i = 0; i < 12; i++) kp_button(r, i);
	bar_clear();
	bar_round(B_OK, C_GREEN, 0);
	number_pills(r);
	bar_keys(15);
}
static void ct_rows(const mod_call_t *r)
{
	char t[24];
	int n = r->nct, rows = n - r->top < 4 ? n - r->top : 4;
	for (int k = 0; k < rows; k++) {
		int i = r->top + k, y = 52 + k * 44, sel = i == r->hl, last = k + 1 >= rows;
		gfx_item_t it[2] = { { mod_med, 14, (int16_t)(y + 4), SEL_TX(C_TEXT, sel), r->crow[k].a }, { mod_tiny, 14, (int16_t)(y + 27), SEL_TX(C_DIM, sel), r->crow[k].b } };
		color_t row[208];
		for (int line = 0; line < 44; line++) {
			mod_menu_line(row, line, 44, !k, last, sel);
			gfx_text_row(row, 6, y + line, 208, it, 2);
			if (line == 43 && !sel && !last && i + 1 != r->hl) for (int px = 16; px < 206; px++) row[px - 6] = C_SEP;
			gfx_row(6, y + line, row, 208);
		}
	}
	if (n > 4) { char *p = mod_put_u(t, (uint32_t)(r->hl + 1), 1, ' '); *p++ = '/'; mod_put_u(p, (uint32_t)n, 1, ' '); line_c(mod_tiny, 228, 18, 232, t, C_DIM); }
}
static void contacts_draw(const mod_call_t *r)
{
	int n = r->nct;
	mod_app_title("Contacts");
	if (!n) { gfx_text_c(mod_small, SAFE_W / 2, 130, "No private contacts", C_DIM, C_BG); gfx_text_c(mod_tiny, SAFE_W / 2, 152, "Add them in the Contacts app", C_DIM, C_BG); }
	else ct_rows(r);
	bar_clear();
	if (n) bar_round(B_OK, C_GREEN, 0);
	bar_pill(B_P1, "Keypad", 0);
	bar_pill(B_BACK, "Exit", 0);
	bar_keys(n ? 1 | 2 | 8 : 2 | 8);
}
static void recents_draw(const mod_call_t *r)
{
	mod_app_title("Recents");
	gfx_fill(0, 50, SAFE_W, SAFE_H - 50, C_BG);
	if (!r->nrec) gfx_text_c(mod_small, SAFE_W / 2, 140, "No calls yet", C_DIM, C_BG);
	else {
		int n = r->nrec < 4 ? r->nrec : 4;
		gfx_round(CARD_X, 52, CARD_W, n * 44, 14, C_CARD, C_BG);
		for (int k = 0; k < n; k++) {
			int y = 52 + k * 44, sel = k == r->hl;
			color_t bg = sel ? C_SELBG : C_CARD;
			if (sel) gfx_round(CARD_X + 2, y + 2, CARD_W - 4, 40, 12, C_SELBG, C_CARD);
			gfx_text(mod_med, 14, y + 4, r->rrow[k].a, SEL_TX(r->rrow[k].kind == 2 ? C_RED : C_TEXT, sel), bg);
			gfx_text(mod_tiny, 14, y + 27, r->rrow[k].b, SEL_TX(C_DIM, sel), bg);
			if (k + 1 < n && k != r->hl && k + 1 != r->hl) gfx_fill(14, y + 43, CARD_W - 20, 1, C_SEP);
		}
	}
	bar_clear();
	if (r->nrec) bar_round(B_OK, C_GREEN, 0);
	bar_pill(B_P1, "Contacts", 0);
	bar_pill(B_BACK, "Exit", 0);
	bar_keys(r->nrec ? 1 | 2 | 8 : 2 | 8);
}
static void status(const mod_call_t *r)
{
	char t[80], *p = t;
	gfx_fill(0, 148, SAFE_W, 42, C_BG);
	if (r->state == CL_TALK) {
		p = mod_put_u(t, r->secs / 60, 2, '0'); *p++ = ':'; p = mod_put_u(p, r->secs % 60, 2, '0');
		if (r->tx) mod_put_s(p, "   Talking");
		else if (r->rx) mod_put_s(p, "   Listening");
	} else if (r->state == CL_OUT) mod_put_s(t, r->rings ? "No answer yet..." : "Calling...");
	else if (r->state == CL_IN) mod_put_s(t, "WaveX call");
	else mod_put_s(t, r->why);
	gfx_text_c(mod_small, SAFE_W / 2, 150, t, r->state == CL_TALK && r->tx ? C_RED : C_DIM, C_BG);
	if (r->state == CL_END) { if (!strcmp(r->why, "No answer")) gfx_text_c(mod_tiny, SAFE_W / 2, 172, "Their radio needs WaveX too", C_DIM, C_BG); return; }
	gfx_text_c(mod_tiny, SAFE_W / 2, 172, r->secure == 2 ? "Encrypted" : r->secure ? "Not encrypted" : "DMR is off", r->secure == 2 ? C_GREEN : C_DIM, C_BG);
}
static void bar(const mod_call_t *r)
{
	bar_clear(); gfx_fill(0, 226, SAFE_W, 28, C_BG);
	if (r->state == CL_IN) {
		bar_round(B_OK, C_GREEN, 0);
		bar_round(B_BACK, C_RED, 0);
		gfx_text_c(mod_tiny, bar_x[B_OK], 297, "Accept", C_GREEN, C_BG);
		gfx_text_c(mod_tiny, bar_x[B_BACK], 297, "Decline", C_RED, C_BG);
		return;
	}
	if (r->state == CL_END) return;
	bar_round(B_OK, C_RED, 0);
	bar_pill(B_P1, r->mute ? "Muted" : "Mute", r->mute);
	if (r->state == CL_TALK) bar_pill(B_P2, r->tx ? "On air" : "Talk", r->tx);
	bar_pill(B_BACK, "End", 0);
	bar_keys(r->state == CL_TALK ? 15 : 1 | 2 | 8);
	if (r->state == CL_TALK) gfx_text_c(mod_tiny, SAFE_W / 2, 230, r->tx ? (r->hf ? "Talking hands-free: P2 to listen" : "Let go of PTT to listen") : "Hold PTT, or P2 to talk hands-free", C_DIM, C_BG);
}
static void call_screen(const mod_call_t *r)
{
	gfx_fill(0, 22, SAFE_W, SAFE_H - 22, C_BG);
	mod_status_bar();
	if (gfx_text_w(mod_small, r->head) <= SAFE_W - 12) gfx_text_c(mod_small, SAFE_W / 2, 24, r->head, C_DIM, C_BG); else mod_text_fit(mod_small, 6, 24, r->head, C_DIM, C_BG, SAFE_W - 6);
	mod_circle(SAFE_W / 2, 80, 64, C_GRAY);
	mod_icon_contacts(SAFE_W / 2 - 15, 65, C_WHITE, C_GRAY);
	gfx_text_c(mod_big, SAFE_W / 2, 116, r->big, C_TEXT, C_BG);
	status(r);
	bar(r);
}
static void call_draw(int part)
{
	static mod_call_t r;
	mod_call_get(&r, part);
	switch (part) {
	case 2: call_screen(&r); break;
	case 3: kp_button(&r, r.arg); break;
	case 4: number(&r); number_pills(&r); break;
	case 5: bar(&r); break;
	case 6: status(&r); break;
	case 7: ct_rows(&r); break;
	case 8: recents_draw(&r); break;
	default:
		if (r.state == CL_TALK || r.state == CL_OUT || r.state == CL_IN || r.state == CL_END) call_screen(&r);
		else if (r.tab == 2) contacts_draw(&r);
		else if (r.tab) recents_draw(&r);
		else dial_draw(&r);
	}
}
const module_t call_module = { .draw = call_draw };
