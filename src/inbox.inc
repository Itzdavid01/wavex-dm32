// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// WaveX DM-32, APRS+: MESSAGES > Inbox: everything received as text, newest first (inbox.c). New ones bright, read
// ones dimmed. OK: the message whole; there Up / Down the next one, #: open it where it came from (APRS messages, the
// Pager, Text; D-STAR and M17 on the home screen), Back: the list. Included by ui.c after aprs_ui.inc.
// The MESSAGES tile first lists Inbox, APRS messages, Pager and Text; Back from them comes back to it.

static int inb_view = -1;		// the message shown whole, or -1 the list
static uint32_t inbox_drawn_seq;	// inbox_seq when MESSAGES or the Inbox was drawn (the tick draws them again only for a new one)
static uint8_t msg_from;		// an app opened from MESSAGES: Back goes back there
#define NMSGAPPS 5
static const struct { const char *name, *what; uint8_t app; } msg_apps[NMSGAPPS] = {
	{ "Chats", "DMR, by person or talk group", A_CHATS },
	{ "Inbox", "Everything received, newest first", A_INBOX }, { "APRS messages", "To you, and bulletins", A_APRS },
	{ "Pager", "POCSAG and FLEX pages", A_PAGER }, { "Text", "DMR and WaveX texts", A_TEXT } };
static void msg_row(int i, char *a, char *b)
{
	char *p = put_s(a, msg_apps[i].name); put_s(b, ">");
	int u = msg_apps[i].app == A_INBOX ? inbox_unread() : msg_apps[i].app == A_CHATS ? chats_unread() : 0;
	if (u) { p = put_s(p, "  ("); p = put_u(p, (uint32_t)u, 1, ' '); put_s(p, " new)"); }
}
const char *mod_msgs_prep(void)	// the list set (Messages' screen is msgs_app.c / rust/msgs.rs); what the row under the choice says
{
	inbox_drawn_seq = inbox_seq;
	if (lst_row != msg_row || lst_n != NMSGAPPS) list_set(NMSGAPPS, 0, msg_row);
	return msg_apps[lst_i < NMSGAPPS ? lst_i : 0].what;
}
static void aprs_open_msgs(void) { aprs_v = AV_MSGS; aprs_msgs_draw(1); }
// 1.6: a DMR sender by its callsign and name when the radio's ID list has it, as the text banner shows it (else the ID
// and its country); every other kind as it came
static char *inb_put_from(char *p, const inbox_t *m, int full)	// full: the message opened (else a list row: the callsign only)
{
	if (m->type == IN_DMR && m->from[0] >= '0' && m->from[0] <= '9') {
		uint32_t id = 0; for (const char *q = m->from; *q >= '0' && *q <= '9'; q++) id = id * 10 + (uint32_t)(*q - '0');
		char c[8], n[16];
		if (full) return put_caller(p, id, 0);
		if (iddb_find(id, c, n)) return put_s(p, c);
	}
	return put_s(p, m->from[0] ? m->from : "?");
}
static void inb_row(int i, char *a, char *b)	// 1.6: who, then the message on two lines (tall rows); its kind and time on the right
{
	char *p = inb_put_from(a, &inbox[i], 0); *p++ = '\n'; put_s(p, inbox[i].text);
	p = put_s(b, inbox_type_name(inbox[i].type)); p = put_s(p, " "); put_hm(p, inbox[i].hour, inbox[i].minute);	// 1.7: 12 or 24 h as the clock
}
static void inb_list(void)
{
	uint32_t dim = 0; for (int i = 0; i < ninbox && i < 32; i++) if (!inbox[i].unread) dim |= 1u << i;
	if (lst_row != inb_row || lst_n != ninbox) list_set(ninbox, lst_row == inb_row ? lst_i : 0, inb_row);
	lst_small = 1; lst_dim = dim; list_tall();
}
void mod_inb_get(mod_inb_t *r)		// what the Inbox shows: a message whole, or the list's title (the list itself is the firmware's)
{
	char t[80], *p;
	memset(r, 0, sizeof *r);
	inbox_drawn_seq = inbox_seq;
	r->soft = redraw_soft;
	if (inb_view >= 0 && inb_view < ninbox) {
		const inbox_t *m = &inbox[inb_view];
		inbox_read(inb_view);
		r->view = inb_view; r->n = ninbox;
		strcpy(r->type, inbox_type_name(m->type));
		inb_put_from(r->from, m, 1);
		put_hm(r->when, m->hour, m->minute);	// 1.7: as the clock
		strcpy(r->text, m->text);
		p = put_u(r->pos, (uint32_t)(inb_view + 1), 1, ' '); p = put_s(p, " of "); put_u(p, (uint32_t)ninbox, 1, ' ');
		r->no_app = m->type == IN_DSTAR || m->type == IN_M17;
		return;
	}
	inb_view = -1;
	r->view = -1; r->n = ninbox;
	if (!ninbox) return;
	inb_list();
	int u = inbox_unread();
	p = put_s(t, "Inbox"); if (u) { p = put_s(p, "  "); p = put_u(p, (uint32_t)u, 1, ' '); put_s(p, " new"); }
	strcpy(r->title, t);
}
int mod_inb_key(int k)		// 1: the screen drawn again
{
	if (inb_view >= 0) {
		if (k == K_UP || k == K_DOWN) { int n = inb_view + (k == K_DOWN ? 1 : -1); if (n >= 0 && n < ninbox) { inb_view = n; return 1; } return 0; }
		if (k == K_HASH) {
			int ty = inbox[inb_view].type, was = inb_view; inb_view = -1;
			if (ty == IN_APRS) { open_app(A_APRS); msg_from = 1; aprs_open_msgs(); }
			else if (ty == IN_POCSAG || ty == IN_FLEX) { open_app(A_PAGER); msg_from = 1; }
			else if (ty == IN_DMR) { chats_open_dmr(inbox[was].from, inbox[was].text); msg_from = 1; }	// its chat (chats.inc)
			else if (ty == IN_WAVEX) { open_app(A_TEXT); msg_from = 1; }
			else { screen = S_HOME; home_draw(); }
		}
		return 0;
	}
	if (!ninbox) return 0;
	if (k == K_UP || k == K_DOWN) { list_key(k); return 0; }	// (list_key draws the rows it changes: no blink)
	if (k == K_OK) { inb_view = lst_i; return 1; }
	return 0;
}
static void msgs_open(int i)
{
	int a = msg_apps[i].app;
	open_app(a);
	msg_from = 1;
	if (a == A_APRS) aprs_open_msgs();
}
static void msgs_back(int app)	// back to MESSAGES, on that app's row
{
	int i = 0; while (i < NMSGAPPS - 1 && msg_apps[i].app != app) i++;
	open_app(A_MSGS); list_set(NMSGAPPS, i, msg_row); mod_of(A_MSGS)->draw(1);
}
int mod_inb_back(void) { if (inb_view < 0) return 0; inb_view = -1; lst_row = 0; return 1; }
int mod_msgs_key(int k)		// the list's keys: Up and Down move the choice (the line under the rows changes), OK or 1-5 open one
{
	if (k == K_UP || k == K_DOWN) { if (list_key(k)) list_hint(msg_apps[lst_i < NMSGAPPS ? lst_i : 0].what); return 0; }	// (only the rows and the line under them)
	if (k == K_OK || (k >= K_1 && k <= K_5)) { int i = k == K_OK ? lst_i : k - K_1; if (i < NMSGAPPS) msgs_open(i); }
	return 0;
}
