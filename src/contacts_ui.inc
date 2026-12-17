// SPDX-License-Identifier: GPL-3.0-or-later
// WaveX DM-32: the Contacts app (included by ui.c): "My IDs and privacy" (the rows above it in ui.c), your contacts A-Z
// (contacts.h), then the built-in DMR groups you don't have as contacts. OK calls one in its own mode: a DMR group or a
// private contact on the DMR channel in use (else on the DMR VFO), a P25 or NXDN group on that mode's channel, in place
// of its own until you change channel.
static int ct_builtin(int k)			// the k-th built-in group not among your contacts, -1 past the last
{
	for (int t = 0; t < NTGS; t++) if (contacts_find(CT_DMR, tgs[t].id) < 0 && k-- == 0) return t;
	return -1;
}
static int ct_rows(void) { int n = 0; while (ct_builtin(n) >= 0) n++; return 1 + contacts_n() + n; }
static char *ct_kind_num(char *p, int kind, uint32_t num) { p = put_s(p, contacts_kind(kind)); *p++ = ' '; return put_u(p, num, 1, ' '); }
static void ct_row(int i, char *a, char *b)
{
	contact_t c;
	if (i == 0) { put_s(a, "My IDs and privacy"); return; }
	if (contacts_at(i - 1, &c)) { put_s(a, c.name); ct_kind_num(b, c.kind, c.num); return; }
	int t = ct_builtin(i - 1 - contacts_n());
	if (t >= 0) { put_s(a, tgs[t].name); ct_kind_num(b, CT_DMR, tgs[t].id); }
}
static int ct_del_row = -1;		// * once on this row: * again within 3 s deletes it
static void ct_open(void) { ct_ids = 0; id_edit = 0; ce_step = 0; cy_pick = 0; ct_del_row = -1; list_set(ct_rows(), 0, ct_row); }
static void ct_to_ids(void) { ct_ids = 1; id_edit = 0; list_set(C_IDS, 0, contact_row); contacts_draw(); }
static void ct_back(void) { ct_ids = 0; list_set(ct_rows(), 0, ct_row); contacts_draw(); }
static void ct_dmr(uint32_t id, int group)	// a DMR group or a private call to id, on the DMR channel in use, else on the DMR VFO
{
	if (radio_chan_dmr()) {				// (bug 29: the channel stays)
		radio_chan_call(id, group); screen = S_HOME; home_draw();
		toast(group ? "Talk group on this channel\n(until you change channel)" : "Private call on this channel\n(until you change channel)");
		return;
	}
	int was = 0;
	if (group) {
		settings[SET_TG].v = TG_CUSTOM; memcpy(&saved.x[130], &id, 4);	// a talk group not in the short list: kept as Custom
		for (int t = 0; t < 12; t++) if (tg_ids[t] == id) settings[SET_TG].v = (uint8_t)t;
	}
	settings[SET_MODE].v = 1;
	saved.v[SET_TG] = settings[SET_TG].v; saved.v[SET_MODE] = 1; settings_dirty();
	if (!radio_is_vfo()) { was = vfo_clean(); radio_toggle_vfo(); }
	radio_set_dmr(1, settings[SET_CC].v, settings[SET_TS].v + 1, group ? id : TG_OF(settings[SET_TG].v));
	if (!group) radio_chan_call(id, 0);		// the VFO's group stays saved; the private call is until you change
	screen = S_HOME; home_draw(); vfo_clean_note(was);
	if (!group) toast("Private call on the DMR VFO\nPTT to talk");
}
static void cy_note(const contact_t *c);
static void ct_call(const contact_t *c)
{
	int d = radio_digital();
	if (c->kind == CT_DMR || c->kind == CT_PRIV) { ct_dmr(c->num, c->kind == CT_DMR); cy_note(c); return; }
	if (c->kind == CT_P25) {
		if (d != 3) { toast("Go to a P25 channel first"); return; }
		radio_p25_temp_tg((uint16_t)c->num); cy_note(c);
		screen = S_HOME; home_draw(); toast("Talk group on this channel\n(until you change channel)");
		return;
	}
	if (c->kind == CT_NXDN) {
		if (d != 2 && d != 4) { toast("Go to a NXDN channel first"); return; }
		radio_nxdn_temp((uint16_t)c->num); cy_note(c);
		screen = S_HOME; home_draw(); toast("Talk group on this channel\n(until you change channel)");
	}
}

// ---- 1: adding, changing and deleting on the radio. # adds (a new one, or the group or caller last heard), 7 changes
// the one picked: its mode, its number, its name (letters on the keys as for a zone's name). * twice deletes it ----
static uint8_t lh_kind; static uint32_t lh_tg, lh_src;	// the last call heard: its group (and the group's kind), a DMR caller
static void ct_heard(void)				// (ui_tick)
{
	if (!rv.rx) return;
	if (rv.mode == 1 && rv.src) { lh_src = rv.src; if (rv.group && rv.tg) { lh_kind = CT_DMR; lh_tg = rv.tg; } }
	else if (rv.mode == 2 && p25.lc_ok && p25.group && p25.tg) { lh_kind = CT_P25; lh_tg = p25.tg; }
	else if ((rv.mode == 3 || rv.mode == 4) && nxdn.ids && nxdn.group && nxdn.dst) { lh_kind = CT_NXDN; lh_tg = nxdn.dst; }
}
static contact_t ce;			// the one being made
static uint8_t ce_was_kind; static uint32_t ce_was_num;	// the one it replaces (0: a new one)
static int ce_typed;			// a digit typed since the number was shown (the first one replaces it)
static const uint8_t ce_kinds[4] = { CT_DMR, CT_PRIV, CT_P25, CT_NXDN };
static int ce_picks(void) { return 1 + (lh_tg != 0) + (lh_src != 0); }
static void ce_pick_row(int i, char *a, char *b)
{
	if (i == 0) { put_s(a, "New contact"); return; }
	if (i == 1 && lh_tg) { put_s(a, "Group heard"); ct_kind_num(b, lh_kind, lh_tg); return; }
	put_s(a, "Caller heard"); ct_kind_num(b, CT_PRIV, lh_src);
}
static void ce_kind_row(int i, char *a, char *b)
{
	static const char *const n[4] = { "DMR talk group", "DMR private (a person)", "P25 talk group", "NXDN talk group" };
	put_s(a, n[i]); (void)b;
}
static void ct_list(int sel) { list_set(ct_rows(), sel, ct_row); }
static void ce_draw(void)
{
	char t[80], *p;
	if (ce_step == 1) { list_draw("Add a contact", "OK: pick"); return; }
	if (ce_step == 2) { list_draw(ce_was_num ? "Its mode" : "New contact", "OK: pick"); return; }
	app_title(ce_step == 3 ? "Its number" : "Its name");
	gfx_round(CARD_X, 80, CARD_W, 60, 14, C_CARD, C_BG);
	if (ce_step == 3) {
		if (ce.num) put_u(t, ce.num, 1, ' '); else put_s(t, "-");
		gfx_text_c(&f_big, SAFE_W / 2, 94, t, C_TEXT, C_CARD);
		p = put_s(t, contacts_kind(ce.kind)); p = put_s(p, ce.kind == CT_PRIV ? ": a DMR ID, 1 to " : ": 1 to "); put_u(p, contacts_max(ce.kind), 1, ' ');
		gfx_text_c(&f_small, SAFE_W / 2, 160, t, C_DIM, C_BG);
		gfx_text_c(&f_small, SAFE_W / 2, 184, "Back: delete    OK: next", C_DIM, C_BG);
		return;
	}
	p = put_s(t, ce.name); put_s(p, "_");
	gfx_text_c(gfx_text_w(&f_med, t) <= CARD_W - 16 ? &f_med : &f_small, SAFE_W / 2, 94, t, C_TEXT, C_CARD);
	p = put_s(t, contacts_kind(ce.kind)); *p++ = ' '; put_u(p, ce.num, 1, ' ');
	gfx_text_c(&f_small, SAFE_W / 2, 160, t, C_DIM, C_BG);
	gfx_text_c(&f_tiny, SAFE_W / 2, 262, "0-9: letters   #: delete", C_DIM, C_BG);
	gfx_text_c(&f_tiny, SAFE_W / 2, 278, "OK: save   Back: delete", C_DIM, C_BG);
}
static void ce_name_for(int made)	// a name to start from: the built-in group's, the caller's call sign, else (made) "TG 3100"
{
	char call[8], nm[16];
	ce.name[0] = 0;
	if (ce.kind == CT_DMR) for (int t = 0; t < NTGS; t++) if (tgs[t].id == ce.num) { strncpy(ce.name, tgs[t].name, 12); ce.name[12] = 0; }
	if (ce.kind == CT_PRIV && iddb_find(ce.num, call, nm)) { strncpy(ce.name, call, 7); ce.name[7] = 0; }
	if (!ce.name[0] && made) { char *p = put_s(ce.name, ce.kind == CT_PRIV ? "ID " : "TG "); put_u(p, ce.num % 100000000u, 1, ' '); ce.name[12] = 0; }
}
static void ce_go(int step)
{
	ce_step = step; mt_tap = -1;
	if (step == 1) list_set(ce_picks(), 0, ce_pick_row);
	if (step == 2) { int s = 0; for (int i = 0; i < 4; i++) if (ce_kinds[i] == ce.kind) s = i; list_set(4, s, ce_kind_row); }
	if (step == 3) ce_typed = 0;
	ce_draw();
}
static void ce_start(const contact_t *was)	// 7 on a contact (was), or # (0)
{
	ct_del_row = -1;
	if (was) { ce = *was; ce_was_kind = was->kind; ce_was_num = was->num; ce_go(2); return; }
	memset(&ce, 0, sizeof ce); ce.kind = CT_DMR; ce_was_kind = 0; ce_was_num = 0;
	if (ce_picks() > 1) ce_go(1); else ce_go(2);
}
static void ce_end(int sel) { ce_step = 0; ct_list(sel); contacts_draw(); }
static void ce_save(void)
{
	if (!ce.name[0]) { toast("Type a name"); return; }
	int r = ce_was_num ? contacts_set(ce_was_kind, ce_was_num, &ce) : contacts_add(&ce);
	if (r == -2) { toast("Already a contact"); return; }
	if (r == -1) { toast("Contacts are full (511)"); return; }
	if (r != 1) { toast("Couldn't save it"); return; }
	ce_end(1 + contacts_find(ce.kind, ce.num));
	toast("Saved");
}
static void ce_back(void)		// Back: a digit or letter less, else the step before
{
	int n = (int)strlen(ce.name);
	if (ce_step == 4 && n) { ce.name[n - 1] = 0; mt_tap = -1; ce_draw(); return; }
	if (ce_step == 4) { ce_go(3); return; }
	if (ce_step == 3 && ce.num) { ce.num /= 10; ce_typed = 1; ce_draw(); return; }
	if (ce_step == 3) { ce_go(2); return; }
	if (ce_step == 2 && !ce_was_num && ce_picks() > 1) { ce_go(1); return; }
	ce_end(ce_was_num ? 1 + contacts_find(ce_was_kind, ce_was_num) : 0);
}
static void ce_key(int k)
{
	if (ce_step == 1 || ce_step == 2) {
		if (k != K_OK) { list_key(k); return; }
		if (ce_step == 2) { ce.kind = ce_kinds[lst_i]; if (ce.num > contacts_max(ce.kind)) ce.num = 0; ce_go(3); return; }
		if (lst_i == 0) { ce_go(2); return; }
		if (lst_i == 1 && lh_tg) { ce.kind = lh_kind; ce.num = lh_tg; } else { ce.kind = CT_PRIV; ce.num = lh_src; }
		ce_name_for(1); ce_go(4);
		return;
	}
	if (ce_step == 3) {
		if (k >= K_0 && k <= K_9) {
			uint32_t v = ce_typed ? ce.num : 0, d = (uint32_t)(k - K_0);
			if (v * 10 + d <= contacts_max(ce.kind)) ce.num = v * 10 + d; else if (!ce_typed) ce.num = d;
			ce_typed = 1; ce_draw(); return;
		}
		if (k == K_OK) {
			if (!ce.num) { toast("Type its number"); return; }
			if (!ce_was_num) ce_name_for(0);	// (a contact changed keeps its name)
			ce_go(4); return;
		}
		return;
	}
	if (ce_step == 4) {
		if (k >= K_0 && k <= K_9) { multitap(ce.name, 12, k); ce_draw(); return; }
		if (k == K_HASH) { int n = (int)strlen(ce.name); if (n) ce.name[n - 1] = 0; mt_tap = -1; ce_draw(); return; }
		if (k == K_OK) ce_save();
	}
}
static void ct_delete(void)		// * on a contact: once, the warning; again within 3 s, gone
{
	contact_t c;
	if (lst_i == 0 || !contacts_at(lst_i - 1, &c)) { ct_del_row = -1; toast("Built in: it can't be deleted"); return; }
	if (ct_del_row != lst_i || del_ms > 3000) { ct_del_row = lst_i; del_ms = 0; list_hint(ct_hint()); toast("* again: delete it"); return; }
	ct_del_row = -1;
	int r = contacts_del(c.kind, c.num);
	ct_list(lst_i < ct_rows() ? lst_i : ct_rows() - 1); contacts_draw();
	toast(r == 1 ? "Deleted" : "Couldn't delete it");
}
static const char *ct_hint(void)
{
	if (ct_ids) return "OK: change it";
	if (lst_i == 0) return "OK open   # add";
	if (lst_i - 1 < contacts_n()) return ct_del_row == lst_i ? "* again: delete it" : "OK call  #add  7edit  *del";
	return "OK call   # add";
}
static void ct_add_from(int kind, uint32_t num)	// "Add as contact" from elsewhere (Recent): straight to its name
{
	open_app(A_CONTACTS);
	int at = contacts_find(kind, num);
	if (at >= 0) { ct_list(1 + at); contacts_draw(); toast("Already a contact"); return; }
	memset(&ce, 0, sizeof ce); ce.kind = (uint8_t)kind; ce.num = num; ce_was_kind = 0; ce_was_num = 0;
	ce_name_for(1); ce_go(4);
}
static void cy_pick_key(int k);
static void ct_key(int k)
{
	if (ce_step) { ce_key(k); return; }
	if (cy_pick) { cy_pick_key(k); return; }
	contact_t c;
	if (k != K_STAR) ct_del_row = -1;
	if (k == K_STAR) { ct_delete(); return; }
	if (k == K_HASH) { ce_start(0); return; }
	if (k == K_7 && lst_i > 0 && contacts_at(lst_i - 1, &c)) { ce_start(&c); return; }
	if (k == K_OK) {
		if (lst_i == 0) { ct_to_ids(); return; }
		if (contacts_at(lst_i - 1, &c)) { ct_call(&c); return; }
		int t = ct_builtin(lst_i - 1 - contacts_n());
		if (t >= 0) ct_dmr(tgs[t].id, 1);
		return;
	}
	if (list_key(k)) list_hint(ct_hint());
}

// ---- 1: the cycle: Next contact / Previous contact / Pick contact (Settings > Keys). On a channel with a contact list,
// its contacts of the channel's mode in the list's order, then the channel's own group; without one (and on the VFO)
// every contact of that mode A-Z. A DMR channel takes DMR groups and private contacts. The one chosen lasts until
// another channel is chosen, as one chosen in the app does ----
static int cy_pos;			// its place in the cycle (0: the channel's own)
static uint32_t cy_sel, cy_key;		// radio_sel_count() and the contact's key when it was chosen
static int cy_kind_ok(int kind, int d) { return d == 1 ? kind == CT_DMR || kind == CT_PRIV : d == 3 ? kind == CT_P25 : (d == 2 || d == 4) && kind == CT_NXDN; }
static int cy_get(int i, contact_t *c)	// the i-th contact of the cycle (from 1); the count if i is 0 (c may be 0 then)
{
	int d = radio_digital(), l = radio_chan_clist(), n = 0; clist_t L; contact_t t;
	if (l && clist_get(l, &L)) {
		for (int m = 0; m < L.n; m++) {
			uint32_t k = clist_key(l, m); int at = contacts_find((int)(k >> 24), k & 0xFFFFFF);
			if (at < 0 || !contacts_at(at, &t) || !cy_kind_ok(t.kind, d)) continue;
			if (++n == i) { *c = t; return n; }
		}
		return i ? 0 : n;
	}
	for (int a = 0; contacts_at(a, &t); a++) if (cy_kind_ok(t.kind, d) && ++n == i) { *c = t; return n; }
	return i ? 0 : n;
}
static uint32_t cy_now(int d)		// the group or ID transmit sends now in mode d
{
	return d == 1 ? rv.tg : d == 3 ? radio_p25_tx_tg() : radio_nxdn_tx_tg();
}
static int cy_on(void)			// a contact from the cycle (or the app) is still the one in use: its place
{
	int d = radio_digital();
	return cy_pos && cy_sel == radio_sel_count() && cy_kind_ok((int)(cy_key >> 24), d) && cy_now(d) == (cy_key & 0xFFFFFF) ? cy_pos : 0;
}
static void cy_use(const contact_t *c)	// c in place of the channel's own (0: back to it), in the mode in use
{
	int d = radio_digital();
	if (d == 1) {
		if (radio_is_vfo()) radio_chan_call(c ? c->num : TG_OF(settings[SET_TG].v), c ? c->kind == CT_DMR : 1);
		else radio_chan_call(c ? c->num : 0, c ? c->kind == CT_DMR : 1);
	} else if (d == 3) radio_p25_temp_tg(c ? (uint16_t)c->num : 0);
	else radio_nxdn_temp(c ? (uint16_t)c->num : 0);
}
static void cy_note(const contact_t *c)	// c chosen (in the app too): its place in this channel's cycle, if it has one
{
	contact_t t; int n = cy_get(0, 0);
	cy_pos = 0;
	for (int i = 1; i <= n; i++) if (cy_get(i, &t) && t.kind == c->kind && t.num == c->num) { cy_pos = i; cy_key = contact_key(c->kind, c->num); cy_sel = radio_sel_count(); }
}
static void cy_step(int dir)		// Next contact (1) / Previous contact (-1)
{
	int d = radio_digital(), n;
	if (d != 1 && d != 2 && d != 3 && d != 4) { toast("Contacts: on DMR, P25 or NXDN"); return; }
	if (!(n = cy_get(0, 0))) { toast(radio_chan_clist() ? "No contacts of this mode\nin the channel's list" : "No contacts of this mode"); return; }
	int p = (cy_on() + (dir > 0 ? 1 : n)) % (n + 1);
	contact_t c;
	if (p && cy_get(p, &c)) { cy_use(&c); cy_pos = p; cy_key = contact_key(c.kind, c.num); cy_sel = radio_sel_count(); }
	else { cy_use(0); cy_pos = 0; }
	if (screen == S_HOME) home_draw();
}
static void cy_pick_row(int i, char *a, char *b)
{
	contact_t c;
	if (i == 0) { put_s(a, "The channel's own"); return; }
	if (cy_get(i, &c)) { put_s(a, c.name); ct_kind_num(b, c.kind, c.num); }
}
static void cy_pick_open(void)		// Pick contact
{
	int d = radio_digital();
	if (d != 1 && d != 2 && d != 3 && d != 4) { toast("Contacts: on DMR, P25 or NXDN"); return; }
	open_app(A_CONTACTS); cy_pick = 1;
	list_set(1 + cy_get(0, 0), cy_on(), cy_pick_row); contacts_draw();
}
static void cy_pick_key(int k)
{
	contact_t c;
	if (k != K_OK) { list_key(k); return; }
	if (lst_i && cy_get(lst_i, &c)) { cy_use(&c); cy_pos = lst_i; cy_key = contact_key(c.kind, c.num); cy_sel = radio_sel_count(); }
	else { cy_use(0); cy_pos = 0; }
	cy_pick = 0; screen = S_HOME; home_draw();
}
