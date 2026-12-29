// WaveX DM-32: Chats (MESSAGES > Chats). The DMR texts (dmr_msgs, the last DMR_NMSG heard and sent) as conversations,
// iMessage style: one per person (private texts, either way) or talk group, newest first, with the unread ones bright.
// "+ New message" on top picks who: a number typed (7 digits or more: a person, else a talk group), this channel's
// destination, or one of your contacts. A chat shows its bubbles (yours on the right, with Sending / Sent / Not sent;
// in a talk group, who wrote each), and the text being typed at the bottom (multi-tap): OK sends it to that person or
// talk group on the DMR channel in use, its frequency, color code and slot; the channel's own destination stays.
// Contacts' 0 (on the DMR page: a contact or the last caller) opens the chat with them, the Inbox's # the chat a DMR
// text came in. Kept in RAM for now.
// Included by ui.c after contacts.inc.

enum { CHV_LIST, CHV_CHAT, CHV_NEW };
#define NCHATS 16
static uint8_t chv, chat_grp, chat_keep;		// the view; the chat open is a talk group; open_app keeps the view (chat_from_ct: opened from Contacts, ui.c)
static uint32_t chat_peer;				// the person or talk group of the chat open
static uint32_t chat_drawn_seq;			// dmr_msg_seq when the chat or the list was drawn
static int chat_scroll;					// texts skipped from the newest (Up shows older ones)
static char nw_buf[10];					// "+ New message": the number typed
static struct { uint32_t peer; uint8_t group, unread; int16_t last; } cht[NCHATS];
static int ncht;

static int starts(const char *s, const char *p) { while (*p && *s == *p) { s++; p++; } return !*p; }	// (the Inbox keeps 53 characters)
static uint32_t msg_peer(const dmr_msg_t *m) { return m->group || m->mine ? m->dst : m->src; }	// who the chat is with
static int in_chat(const dmr_msg_t *m, uint32_t peer, int group) { return msg_peer(m) == peer && (m->group != 0) == (group != 0); }
static void chats_build(void)		// the chats, newest first, from the texts kept
{
	ncht = 0;
	for (int i = dmr_nmsg - 1; i >= 0; i--) {
		const dmr_msg_t *m = &dmr_msgs[i];
		uint32_t p = msg_peer(m); int g = m->group != 0, k;
		for (k = 0; k < ncht; k++) if (cht[k].peer == p && cht[k].group == g) break;
		if (k == ncht) { if (ncht == NCHATS) continue; cht[k].peer = p; cht[k].group = (uint8_t)g; cht[k].unread = 0; cht[k].last = (int16_t)i; ncht++; }
		if (m->unread && !m->mine && cht[k].unread < 99) cht[k].unread++;
	}
}
static int chats_unread(void) { int n = 0; for (int i = 0; i < dmr_nmsg; i++) n += dmr_msgs[i].unread && !dmr_msgs[i].mine; return n; }
static char *put_hhmm(char *p, uint16_t at) { p = put_u(p, (uint32_t)(at / 60 % 24), 1, ' '); *p++ = ':'; return put_u(p, (uint32_t)(at % 60), 2, '0'); }
static char *put_peer(char *p, uint32_t peer, int group)	// a contact's name, else the callsign (a person) or "TG 214"
{
	if (group) {
		contact_t c;
		if (contacts_find(peer, &c) >= 0 && c.name[0] && !c.priv) return put_s(p, c.name);
		p = put_s(p, "TG "); return put_u(p, peer, 1, ' ');
	}
	return put_who(p, peer);
}

// ---- the list of chats ----
static void chat_row(int i, char *a, char *b)
{
	if (i == 0) { put_s(a, "+ New message\nA contact, this channel or a number"); return; }
	if (i - 1 >= ncht) return;
	const dmr_msg_t *m = &dmr_msgs[cht[i - 1].last];
	char *p = put_peer(a, cht[i - 1].peer, cht[i - 1].group);
	*p++ = '\n'; if (m->mine) p = put_s(p, m->st == DMR_ST_FAILED ? "Not sent: " : "You: ");
	put_s(p, m->text);
	if (cht[i - 1].unread) { p = put_u(b, cht[i - 1].unread, 1, ' '); put_s(p, " new"); }
	else put_hhmm(b, m->at);
}
static void chats_list(int sel)
{
	uint32_t dim = 0;
	chats_build();
	for (int k = 0; k < ncht && k < 31; k++) if (!cht[k].unread) dim |= 1u << (k + 1);
	list_set(ncht + 1, sel <= ncht ? sel : ncht, chat_row);
	lst_small = 1; lst_dim = dim; list_tall();
}

// ---- a chat ----
static void chat_seen(void)		// the chat open is read: in the Inbox too
{
	for (int i = 0; i < dmr_nmsg; i++) {
		dmr_msg_t *m = &dmr_msgs[i];
		if (!m->unread || !in_chat(m, chat_peer, chat_grp)) continue;
		m->unread = 0;
		char f[12]; put_u(f, m->src, 1, ' ');
		for (int j = 0; j < ninbox; j++)
			if (inbox[j].type == IN_DMR && !strcmp(inbox[j].from, f) && starts(m->text, inbox[j].text)) inbox_read(j);
	}
}
static uint32_t chat_via_sig(void) { return rv.hz ^ (uint32_t)rv.mode << 28 ^ (uint32_t)rv.ts << 24 ^ (uint32_t)rv.name[0] << 16 ^ (uint32_t)rv.name[1]; }
// The screens (the list, a chat's bubbles, the new message list) are the module's (src/rust/chats.rs); what they say is made here. The parts asked for:
// 1 the app as it is (chats_draw), 2 a chat with its title, 3 a chat without it, 4 the line that says where texts go, 5 the new message list
static void cc_part(int p) { mod_of(A_CHATS)->draw(p); }
static void chat_via(void) { cc_part(4); }
static void chat_draw(int full) { cc_part(full ? 2 : 3); }
static int chat_idx[DMR_NMSG], chat_n;
static void cc_cp(char *d, int n, const char *s) { int i = 0; while (s[i] && i < n - 1) { d[i] = s[i]; i++; } d[i] = 0; }
static void chat_via_text(mod_chat_t *r)
{
	char t[80], *p;
	int ok = radio_dmr_in_use();
	if (!ok) p = put_s(t, "Not on DMR: texts can't go out");
	else {
		p = put_s(t, "Via "); p = put_s(p, radio_is_vfo() ? "VFO" : rv.name); p = put_s(p, "  ");
		p = put_freq(p, rv.hz, 3); p = put_s(p, "  TS"); put_u(p, rv.ts ? rv.ts : 1, 1, ' ');
	}
	cc_cp(r->via, 80, t); r->via_ok = ok;
}
void mod_chat_get(mod_chat_t *r, int part)
{
	char t[80], *p;
	memset(r, 0, sizeof *r);
	if (part == 1) part = chv == CHV_CHAT ? 2 : chv == CHV_NEW ? 5 : 1;
	if (part == 5) {
		r->kind = 0; cc_cp(r->title, 40, "New message"); cc_cp(r->hint, 60, nw_buf[0] ? "OK: open the chat   Back: delete" : "OK: open the chat   0-9: a number");
		return;
	}
	if (part == 1) {
		chats_list(lst_row == chat_row ? lst_i : 0);
		chat_drawn_seq = dmr_msg_seq;
		p = put_s(t, "Chats");
		int u = chats_unread(); if (u) { p = put_s(p, "  "); p = put_u(p, (uint32_t)u, 1, ' '); put_s(p, " new"); }
		r->kind = 0; cc_cp(r->title, 40, t); cc_cp(r->hint, 60, ncht ? "OK: open   Up Dn: the chats" : "OK: a new message");
		return;
	}
	if (part == 4) { r->kind = 2; chat_via_text(r); return; }
	r->kind = 1; r->full = part == 2;
	if (r->full) { char nm[40]; put_peer(nm, chat_peer, chat_grp); cc_cp(r->name, 40, nm); }
	chat_seen();
	chat_drawn_seq = dmr_msg_seq;	// (the tick draws it again only when a text comes in or yours is sent)
	chat_via_text(r);
	int n = 0;
	for (int i = 0; i < dmr_nmsg; i++) if (in_chat(&dmr_msgs[i], chat_peer, chat_grp)) chat_idx[n++] = i;
	if (chat_scroll > n - 1) chat_scroll = n > 0 ? n - 1 : 0;
	chat_n = n; r->n = n; r->scroll = chat_scroll;
	if (!n) { p = put_s(t, chat_grp ? "To talk group " : "To ID "); put_u(p, chat_peer, 1, ' '); cc_cp(r->to, 40, t); }
	cc_cp(r->hint, 60, chat_scroll ? "Down: newer   OK: send   *: delete" : n > 1 ? "OK: send   *: delete   Up: older" : "OK: send   *: delete");
}
void mod_chat_item(int j, mod_chat_item_t *m)
{
	char t[80], *p;
	const dmr_msg_t *d = &dmr_msgs[chat_idx[j]];
	m->mine = d->mine != 0; m->failed = d->mine && d->st == DMR_ST_FAILED; m->text = d->text;
	if (d->mine) { p = put_hhmm(t, d->at); p = put_s(p, "  "); put_s(p, d->st == DMR_ST_FAILED ? "Not sent" : d->st == DMR_ST_SENT ? "Sent" : "Sending..."); }
	else { p = t; if (chat_grp) { p = put_who(p, d->src); p = put_s(p, "  "); } put_hhmm(p, d->at); }
	cc_cp(m->label, 56, t);
}
static void chat_open(uint32_t peer, int group)
{
	chat_peer = peer; chat_grp = (uint8_t)(group != 0); chat_scroll = 0; chv = CHV_CHAT;
	tx_clen = 0; tx_comp[0] = 0; tx_tapkey = -1;
	chat_draw(1);
}
static void chat_key(int k)
{
	if (k >= K_0 && k <= K_9) {		// multi-tap, as in Text
		int d = k - K_0; const char *set = taps[d]; int n = (int)strlen(set);
		if (d == tx_tapkey && tx_tap_ms < 1000 && tx_clen) { tx_tapi = (tx_tapi + 1) % n; tx_comp[tx_clen - 1] = set[tx_tapi]; }
		else if (tx_clen < 50) { tx_tapi = 0; tx_comp[tx_clen++] = set[0]; tx_comp[tx_clen] = 0; }
		tx_tapkey = d; tx_tap_ms = 0;
		if (chat_scroll) { chat_scroll = 0; chat_draw(0); } else compose_draw("");	// (only the line typed: the texts above don't blink)
		return;
	}
	tx_tapkey = -1;
	if (k == K_UP) { chat_scroll++; chat_draw(0); return; }
	if (k == K_DOWN) { if (chat_scroll) chat_scroll--; chat_draw(0); return; }
	if ((k == K_STAR || k == K_HASH) && tx_clen) { tx_comp[--tx_clen] = 0; compose_draw("Type a text"); return; }
	if (k == K_OK && tx_clen) {
		if (radio_text_send_to(tx_comp, chat_peer, chat_grp)) { tx_clen = 0; tx_comp[0] = 0; chat_scroll = 0; chat_draw(0); }
		else toast(radio_tx_why()[0] ? radio_tx_why() : "Can't send now");
	}
}

// ---- + New message: who to ----
static int nw_rows(void) { return 2 + contacts_count(); }
static uint32_t nw_num(void) { uint32_t v = 0; for (int i = 0; nw_buf[i]; i++) v = v * 10 + (uint32_t)(nw_buf[i] - '0'); return v; }
static void nw_row(int i, char *a, char *b)
{
	char *p;
	if (i == 0) {
		if (!nw_buf[0]) { put_s(a, "Type a number"); put_s(b, "ID or TG"); return; }
		p = put_s(a, "To "); put_s(p, nw_buf);
		put_s(b, strlen(nw_buf) >= 7 ? "Private" : "Talk group");
		return;
	}
	if (i == 1) { put_s(a, "This channel"); p = radio_dst_group() ? put_s(b, "TG ") : b; put_u(p, rv.tg, 1, ' '); return; }
	contact_t c;
	if (!contacts_get(i - 2, &c)) return;
	put_s(a, c.name[0] ? c.name : "?");
	if (c.priv) put_s(b, "Private"); else { p = put_s(b, "TG "); put_u(p, c.id, 1, ' '); }
}
static void nw_draw(void) { cc_part(5); }
static void nw_open(void) { chv = CHV_NEW; nw_buf[0] = 0; list_set(nw_rows(), 2 < nw_rows() ? 2 : 1, nw_row); nw_draw(); }
static void nw_key(int k)
{
	if (k >= K_0 && k <= K_9) {
		int n = (int)strlen(nw_buf);
		uint32_t v = nw_num() * 10 + (uint32_t)(k - K_0);
		if (v > 16777215u || n >= 8) { toast("DMR IDs go up to 16777215"); return; }
		if (!n && k == K_0) return;
		nw_buf[n] = (char)('0' + k - K_0); nw_buf[n + 1] = 0;
		if (lst_i != 0) { lst_i = 0; lst_top = 0; list_rows(); } else list_row(0);
		list_hint("OK: open the chat   Back: delete");
		return;
	}
	if (k == K_UP || k == K_DOWN) { list_key(k); return; }
	if (k != K_OK) return;
	if (lst_i == 0) { if (nw_buf[0]) chat_open(nw_num(), strlen(nw_buf) < 7); return; }
	if (lst_i == 1) { if (rv.tg) chat_open(rv.tg, radio_dst_group()); return; }
	contact_t c;
	if (contacts_get(lst_i - 2, &c)) chat_open(c.id, !c.priv);
}

// ---- the app ----
static void chats_draw(void) { cc_part(1); }
static void chats_key(int k)
{
	if (chv == CHV_CHAT) { chat_key(k); return; }
	if (chv == CHV_NEW) { nw_key(k); return; }
	if (k == K_UP || k == K_DOWN) { list_key(k); return; }
	if (k != K_OK) return;
	if (lst_i == 0) { nw_open(); return; }
	if (lst_i - 1 < ncht) chat_open(cht[lst_i - 1].peer, cht[lst_i - 1].group);
}
static int chats_back(void)		// 1 when Back stays in Chats
{
	if (chv == CHV_NEW && nw_buf[0]) { nw_buf[strlen(nw_buf) - 1] = 0; list_row(0); if (!nw_buf[0]) nw_draw(); return 1; }
	if (chv == CHV_CHAT && tx_clen) { tx_comp[--tx_clen] = 0; compose_draw("Type a text"); return 1; }
	if (chv == CHV_CHAT && chat_from_ct) { chat_from_ct = 0; open_app(A_CONTACTS); return 1; }
	if (chv != CHV_LIST) { int sel = 0; chv = CHV_LIST; chats_build(); for (int k = 0; k < ncht; k++) if (cht[k].peer == chat_peer && cht[k].group == chat_grp) sel = k + 1; lst_row = 0; chats_list(sel); chats_draw(); return 1; }
	return 0;
}
static void chats_with(uint32_t peer, int group)	// open Chats on this person's or talk group's chat
{
	chat_peer = peer; chat_grp = (uint8_t)(group != 0); chat_scroll = 0; chv = CHV_CHAT;
	tx_clen = 0; tx_comp[0] = 0; tx_tapkey = -1;
	chat_keep = 1; open_app(A_CHATS);	// (it draws the chat)
}
static void chats_open_dmr(const char *from, const char *text)	// the Inbox's #: the chat a DMR text came in
{
	uint32_t id = 0; for (const char *q = from; *q >= '0' && *q <= '9'; q++) id = id * 10 + (uint32_t)(*q - '0');
	for (int i = dmr_nmsg - 1; i >= 0; i--) {
		const dmr_msg_t *m = &dmr_msgs[i];
		if (!m->mine && m->src == id && starts(m->text, text)) { chats_with(msg_peer(m), m->group); return; }
	}
	chats_with(id, 0);
}
