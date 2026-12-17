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
static void ct_open(void) { ct_ids = 0; id_edit = 0; list_set(ct_rows(), 0, ct_row); }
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
static void ct_call(const contact_t *c)
{
	int d = radio_digital();
	if (c->kind == CT_DMR || c->kind == CT_PRIV) { ct_dmr(c->num, c->kind == CT_DMR); return; }
	if (c->kind == CT_P25) {
		if (d != 3) { toast("Go to a P25 channel first"); return; }
		int temp = radio_p25_set_tg((uint16_t)c->num);
		if (!temp) p25_save_tx();
		screen = S_HOME; home_draw(); toast(temp ? "Talk group on this channel\n(until you change channel)" : "Talk group set");
		return;
	}
	if (c->kind == CT_NXDN) {
		if (d != 2 && d != 4) { toast("Go to a NXDN channel first"); return; }
		radio_nxdn_temp((uint16_t)c->num);
		screen = S_HOME; home_draw(); toast("Talk group on this channel\n(until you change channel)");
	}
}
static void ct_key(int k)
{
	if (k == K_OK) {
		contact_t c;
		if (lst_i == 0) { ct_to_ids(); return; }
		if (contacts_at(lst_i - 1, &c)) { ct_call(&c); return; }
		int t = ct_builtin(lst_i - 1 - contacts_n());
		if (t >= 0) ct_dmr(tgs[t].id, 1);
		return;
	}
	list_key(k);
}
