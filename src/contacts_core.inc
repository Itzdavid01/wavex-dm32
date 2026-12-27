// SPDX-License-Identifier: GPL-3.0-or-later
// ---- Contacts (1.7), the part both builds share: what the radio's own settings are and do, who a number is, what OK on a contact does.
// The pages and the editor are contacts_ui.inc (the C twin, "make CONTACTS=c") or src/rust/contacts.rs (the default) through mod.h's services.
// Included by ui.c after wx11.inc and gw.inc
enum { CT_DMR, CT_P25, CT_NXDN, CT_DPMR, CT_YSF, CT_FM, CT_RXL, CT_N };
// the radio's own settings of each mode (the page's settings), each typed or stepped in place
enum { CR_DMRID, CR_EMERG, CR_PRIV, CR_PKEY, CR_ENC, CR_P25ID, CR_P25NAC, CR_P25TG, CR_NXID, CR_NXTG, CR_NXRAN, CR_DPMRID, CR_DGID, CR_YSFVW, CR_MDC, CR_N };
static const char *const cr_title[CR_N] = { "My DMR ID", "Emergency calls", "DMR privacy", "Privacy key", "Encrypt my TX", "My P25 ID", "NAC", "Talk group",
	"My NXDN ID", "Talk group", "RAN", "My dPMR ID", "DG-ID sent", "Voice sent", "My MDC ID" };
static uint32_t ct_last_caller(void) { for (int i = 0; i < recent_n; i++) if (recent[i].src) return recent[i].src; return 0; }
static char *put_who(char *p, uint32_t id)	// a contact's name, else the callsign from the ID database, else the ID
{
	contact_t c; char call[8], name[16];
	if (contacts_find(id, &c) >= 0 && c.name[0]) return put_s(p, c.name);
	if (iddb_count() && iddb_find(id, call, name)) return put_s(p, call);
	return put_u(p, id, 1, ' ');
}
static uint32_t cr_get(int r)
{
	switch (r) {
	case CR_DMRID: case CR_P25ID: return radio_dmr_id();
	case CR_DPMRID: return radio_dmr_id() % 10000000u;	// 1.7: the 7-digit ID dPMR sends (radio.c dpmr_me)
	case CR_P25NAC: return radio_p25_nac();
	case CR_P25TG: return radio_p25_tg();
	case CR_NXID: return saved.nxdn_id ? saved.nxdn_id : 1;
	case CR_NXTG: return saved.nxdn_tg ? saved.nxdn_tg : 1;
	case CR_NXRAN: return saved.nxdn_ran ? saved.nxdn_ran : 1;	// (what NXDN sends with: radio.c nxdn_cfg)
	case CR_MDC: { uint32_t m = (uint32_t)(saved.x[0] << 8 | saved.x[1]); return m ? m : 1; }
	}
	return 0;
}
static void cr_row(int r, char *a, char *b)	// one of the radio's own settings
{
	put_s(a, cr_title[r]);
	switch (r) {
	case CR_EMERG: put_s(b, dmr_emergency ? "On" : "Off"); return;
	case CR_PRIV: put_s(b, priv_names[crypt_type()]); return;
	case CR_PKEY: {
		int t = crypt_type(); put_s(a, t == PRIV_BASIC || t == PRIV_ANYTONE ? "Privacy key" : "Key ID");
		if (t == PRIV_OFF) put_s(b, "None");
		else if (t == PRIV_BASIC || t == PRIV_ANYTONE) put_u(b, (uint32_t)(saved.x[65] << 8 | saved.x[66]), 1, ' ');
		else { char *p = put_u(b, saved.x[67], 1, ' '); put_s(p, key_present() ? "  key set" : "  no key (PC)"); }
		return; }
	case CR_ENC: put_s(b, crypt_tx_on() ? "On" : "Off"); return;
	case CR_P25NAC: put_hex3(b, (int)radio_p25_nac()); return;
	case CR_DGID: if (!saved.x[40]) put_s(b, "As heard"); else put_u(b, (uint32_t)(saved.x[40] - 1), 2, '0'); return;
	case CR_YSFVW: put_s(b, radio_ysf_vw_default() ? "VW" : "DN"); return;	// 1.7: a channel may set its own
	case CR_DMRID: case CR_P25ID: if (!radio_dmr_id()) { put_s(b, "Not set"); return; } break;
	case CR_DPMRID: if (!cr_get(r)) put_s(b, "Not set"); else dpmr_id_put(b, cr_get(r)); return;	// 1.7: as a dPMR radio shows it (0000042)
	}
	put_u(b, cr_get(r), 1, ' ');
}
static const char *ct_name_of(uint32_t n)	// a name for a number in a receive list: this mode's first, then the others
{
	static const uint8_t kinds[3] = { TGN_P25, TGN_NXDN, TGN_DPMR };
	int d = radio_digital(), mine = d == 3 ? TGN_P25 : d == 2 || d == 4 ? TGN_NXDN : d == 5 ? TGN_DPMR : TGN_DMR;
	const char *nm = mine == TGN_DMR ? tg_name(n) : chans_tg_name(mine, n);
	if (!nm) nm = tg_name(n);
	for (int k = 0; !nm && k < 3; k++) nm = chans_tg_name(kinds[k], n);
	return nm;
}
static void ct_go_vfo(int mode)		// the VFO in a mode (from a channel: the VFO, without an offset or tones)
{
	int was = 0;
	settings[SET_MODE].v = (uint8_t)mode; saved.v[SET_MODE] = (uint8_t)mode; settings_dirty();
	if (!radio_is_vfo()) { was = vfo_clean(); radio_toggle_vfo(); }
	settings_apply(SET_MODE);
	screen = S_HOME; home_draw(); vfo_clean_note(was);
}
static void ct_use_dmr(uint32_t id, int group, const char *name)	// (PR #151) on a DMR channel or the DMR VFO the radio stays; else the DMR VFO
{
	char t[80], *p;
	if (radio_dmr_in_use()) radio_dst_set(id, group);	// only where PTT goes changes, until another channel (1.6 radio_chan_call)
	else {
		settings[SET_TG].v = TG_CUSTOM; memcpy(&saved.x[130], &id, 4);	// a talk group not in the short list: kept as Custom
		for (int t2 = 0; t2 < 12; t2++) if (group && tg_ids[t2] == id) settings[SET_TG].v = (uint8_t)t2;
		settings[SET_MODE].v = 1;
		saved.v[SET_TG] = settings[SET_TG].v; saved.v[SET_MODE] = 1; settings_dirty();
		int was = 0;
		if (!radio_is_vfo()) { was = vfo_clean(); radio_toggle_vfo(); }
		radio_set_dmr(1, settings[SET_CC].v, settings[SET_TS].v + 1, group ? id : 9);
		if (!group) radio_dst_set(id, 0);
		screen = S_HOME; home_draw(); vfo_clean_note(was);
		return;
	}
	p = put_s(t, group ? "Talk group " : "Private call to ");
	if (name && name[0]) put_s(p, name); else put_u(p, id, 1, ' ');
	screen = S_HOME; home_draw(); toast(t);
}
static void ct_use(int tab, uint32_t n)		// OK on a talk group / ID / room of the other modes
{
	int d = radio_digital();
	if (tab == CT_YSF) {
		if (d != 6) { toast("Pick a YSF channel first"); return; }
		if (!radio_ysf_wx(2, n, 0)) { toast(radio_tx_why()); return; }
		toast("Connecting to the room..."); return;
	}
	int same = tab == CT_P25 ? d == 3 : tab == CT_NXDN ? d == 2 || d == 4 : d == 5;
	if (same && !radio_is_vfo()) {	// a channel of this mode: until you change channel (bug 29: the channel stays)
		radio_chan_tg(n); screen = S_HOME; home_draw(); toast("Talk group on this channel\n(until you change channel)"); return;
	}
	if (tab == CT_P25) { radio_set_p25(radio_p25_nac(), (uint16_t)n); p25_save_tx(); if (!same) ct_go_vfo(3); else { screen = S_HOME; home_draw(); } return; }
	if (tab == CT_NXDN) { saved.nxdn_tg = (uint16_t)n; settings_dirty(); if (!same) ct_go_vfo(2); else { screen = S_HOME; home_draw(); } return; }
	if (!same) { toast("Pick a dPMR channel first"); return; }	// dPMR: the ID called on the VFO
	radio_chan_call(n, 1); screen = S_HOME; home_draw();
}
static void ct_card(const char *title, const char *big, const char *help, const char *keys)
{
	app_title(title);
	gfx_round(CARD_X, 80, CARD_W, 60, 14, C_CARD, C_BG);
	gfx_text_c(gfx_text_w(&f_big, big) <= CARD_W - 16 ? &f_big : &f_med, SAFE_W / 2, 94, big, C_TEXT, C_CARD);
	if (help[0]) gfx_text_c(&f_small, SAFE_W / 2, 160, help, C_DIM, C_BG);
	gfx_text_c(&f_small, SAFE_W / 2, 184, keys, C_DIM, C_BG);
}
// OK on one of the radio's own settings: 0 it is typed (the card opens); 1 it stepped (draw again, then the message if any); 2 refused (the message only)
static int cr_toggle(int r, const char **msg)
{
	*msg = 0;
	if (r == CR_EMERG) { dmr_emergency = !dmr_emergency; *msg = dmr_emergency ? "DMR calls go out as emergency" : "Emergency off"; return 1; }
	if (r == CR_PRIV) { saved.x[64] = (uint8_t)((saved.x[64] + 1) % PRIV_N); ui_crypt_apply(); settings_dirty(); return 1; }
	if (r == CR_ENC) {
		if (!crypt_type()) { *msg = "Choose a privacy type first"; return 2; }
		saved.x[100] = !saved.x[100]; ui_crypt_apply(); settings_dirty();
		*msg = crypt_tx_on() ? "Your DMR calls go out encrypted" : "Your DMR calls go out clear"; return 1;
	}
	if (r == CR_YSFVW) {			// 1.7: VW (full-rate IMBE, as many Yaesu repeaters use) or DN
		radio_set_ysf_vw_default(!radio_ysf_vw_default());
		*msg = radio_ysf_vw_default() ? "YSF goes out as VW (full rate)" : "YSF goes out as DN"; return 1;
	}
	if (r == CR_PKEY && !crypt_type()) { *msg = "Choose a privacy type first"; return 2; }
	return 0;
}
static int cr_pkey_is_id(void) { return crypt_type() != PRIV_BASIC && crypt_type() != PRIV_ANYTONE; }	// the Privacy key row is a Key ID
static void cr_dgid_clear(void) { saved.x[40] = 0; radio_dgid_typed(-1); settings_dirty(); }
// the typed value of one of the radio's own settings, kept
static void cr_commit(int r, uint32_t v)
{
	switch (r) {
	case CR_DMRID: case CR_P25ID: case CR_DPMRID: saved.dmr_id = v; break;
	case CR_P25NAC: radio_set_p25((uint16_t)v, radio_p25_tg()); p25_save_tx(); break;
	case CR_P25TG: if (v) { radio_set_p25(radio_p25_nac(), (uint16_t)v); p25_save_tx(); } break;
	case CR_NXID: if (v) saved.nxdn_id = (uint16_t)v; break;
	case CR_NXTG: if (v) saved.nxdn_tg = (uint16_t)v; break;
	case CR_NXRAN: saved.nxdn_ran = (uint8_t)v; break;
	case CR_DGID: saved.x[40] = (uint8_t)(v + 1); radio_dgid_typed((int)v); break;
	case CR_MDC: if (v) { saved.x[0] = (uint8_t)(v >> 8); saved.x[1] = (uint8_t)v; analog_apply(); } break;
	case CR_PKEY: {
		int t = crypt_type();
		if (t == PRIV_BASIC || t == PRIV_ANYTONE) { uint32_t b = t == PRIV_BASIC && (v < 1 || v > 255) ? 1 : v; saved.x[65] = (uint8_t)(b >> 8); saved.x[66] = (uint8_t)b; }
		else saved.x[67] = (uint8_t)(v > 255 ? 255 : v);
		ui_crypt_apply(); break; }
	}
	settings_dirty();
}
