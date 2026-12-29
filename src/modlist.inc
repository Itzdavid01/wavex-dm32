// SPDX-License-Identifier: GPL-3.0-or-later
// ---- more services for the modules (mod.h): the firmware's list, Recent's data and the places it goes to. Included by ui.c at its end, after the list and the Call app.
void mod_list_set(int n, int sel, mod_row_fn f) { list_set(n, sel, f); }
void mod_list_small(int on) { lst_small = on; }
void mod_circle_bg(int x, int y, int d, color_t c, color_t bg) { circle(x, y, d, c, bg); }
void mod_list_draw(const char *title, const char *hint) { list_draw(title, hint); }
void mod_list_empty(int icon, color_t col, const char *l1, const char *l2) { empty_card(icon, col, l1, l2); }
int mod_list_key(int k) { return list_key(k); }
void mod_list_hint(const char *h) { list_hint(h); }
int mod_list_sel(void) { return lst_i; }
int mod_list_n(void) { return lst_n; }
int mod_recent_n(void) { return recent_n; }
void mod_recent(int i, mod_recent_t *r) { const recent_t *s = &recent[i]; memcpy(r->name, s->name, sizeof r->name); r->hz = s->hz; r->src = s->src; r->hour = s->hour; r->minute = s->minute; r->secs = s->secs; }
int mod_hours24(void) { return settings[SET_HOURS].v; }
void mod_goto_hz(uint32_t hz)		// the channel of the zone in use on that frequency, else the VFO there; then the home screen (bug 29)
{
	int z = radio_zone(), n = radio_is_vfo() ? 0 : zone_len(z), i = 0;
	for (; i < n; i++) if (zone_chan(z, i)->rx == hz) break;
	if (i < n) { if (i != radio_index()) radio_select(z, i); screen = S_HOME; home_draw(); return; }
	int was = vfo_clean(); radio_vfo(hz); screen = S_HOME; home_draw(); vfo_clean_note(was);
}
void mod_call_id(uint32_t id) { open_app(A_CALL); cl_num = id; cl_dial(id); }
void mod_list_refresh(int n, mod_row_fn f) { lst_row = f; lst_n = n; if (lst_i >= lst_n) lst_i = lst_n - 1; }	// the same list, longer or shorter
void mod_list_rows(void) { list_rows(); }
void mod_gps(mod_gps_t *g) { g->fix = gps.fix; g->lat_e5 = gps.lat_e5; g->lon_e5 = gps.lon_e5; g->avg_n = gps.avg_n; g->course = gps.fix && gps.speed_kmh10 >= 30 && gps.hdg_conf ? (gps.hdg10 + 5) / 10 % 360 : -1; }
int mod_gps_best(int32_t *la, int32_t *lo) { return gps_best(la, lo); }	// the averaged position, when standing still
uint32_t mod_metres_to(int32_t la, int32_t lo) { return geo_metres_e5(gps.lat_e5, gps.lon_e5, la, lo); }
int mod_bearing_to(int32_t la, int32_t lo) { return wp_bearing(la, lo); }
char *mod_put_dist10(char *p, uint32_t v) { return put_dist10(p, v); }
char *mod_put_coord(char *p, int32_t e5, int lon) { return put_coord(p, e5, lon); }
void mod_multitap(char *s, int max, int k) { multitap(s, max, k); }
void mod_tap_reset(void) { mt_tap = -1; }
void mod_nav_goto(int kind, const char *name, int32_t la, int32_t lo) { nav_goto(kind, name, la, lo); }
static void wp_arrow(int cx, int cy, int r, int b, int w, color_t c)
{
	double t2 = b * M_PI_D / 180, sn = m_sin(t2), cs = m_cos(t2);
	int xe = cx + (int)((r - 4) * sn), ye = cy - (int)((r - 4) * cs);		// the tip
	int xb = cx + (int)((r - 20) * sn), yb = cy - (int)((r - 20) * cs);		// the base of the head
	line(cx, cy, xb, yb, w, c);
	nav_tri(xe, ye, xb + (int)(9 * cs), yb + (int)(9 * sn), xb - (int)(9 * cs), yb - (int)(9 * sn), c);
}
void mod_wp_rose(int cx, int cy, int r, int fix, int there, int b, int course)	// Waypoints: the rose, north up, the arrow pointing at the waypoint (the trigonometry stays in C)
{
	circle(cx, cy, 2 * r + 8, C_CARD, C_CARD);
	for (int a = 0; a < 360; a += 6) { double t2 = a * M_PI_D / 180; gfx_fill(cx + (int)(r * m_sin(t2)), cy - (int)(r * m_cos(t2)), 2, 2, a % 90 ? C_SEP : C_DIM); }
	gfx_text_c(&f_tiny, cx, cy - r + 5, "N", C_RED, C_CARD);
	gfx_text_c(&f_tiny, cx, cy + r - 16, "S", C_DIM, C_CARD);
	gfx_text_c(&f_tiny, cx + r - 9, cy - 6, "E", C_DIM, C_CARD);
	gfx_text_c(&f_tiny, cx - r + 9, cy - 6, "W", C_DIM, C_CARD);
	if (course >= 0) { double t2 = course * M_PI_D / 180; line(cx, cy, cx + (int)((r - 10) * m_sin(t2)), cy - (int)((r - 10) * m_cos(t2)), 1, C_DIM); }
	if (!fix) gfx_text_c(&f_small, cx, cy - 10, "Needs a GPS fix", C_DIM, C_CARD);
	else if (there) { circle(cx, cy, 34, C_GREEN, C_CARD); gfx_text_c(&f_small, cx, cy - 9, "OK", ink_on(C_GREEN), C_GREEN); }
	else { wp_arrow(cx, cy, r, b, 4, C_GREEN); circle(cx, cy, 10, C_TEXT, C_CARD); }
}
int mod_units(void) { return ui_units(); }	// Settings: 0 metric, 1 nautical, 2 imperial
int mod_qm_slot(int i) { return settings[SET_QM1 + i].v; }
void mod_do_action(int a) { screen = S_HOME; home_draw(); key_action(a); }	// the job starts from the home screen, as if its own key had been pressed
void mod_home(void) { screen = S_HOME; home_draw(); }
int mod_knob(void) { return knob_turn; }
int mod_digital(void) { return radio_digital(); }
int mod_is_vfo(void) { return radio_is_vfo(); }
int mod_rxg(void) { const chan_t *c = radio_dch(); return c && chm_has_rxg(c->digital) ? c->rxg : 0; }
int mod_rxg_tgs(int l, uint32_t *tg) { char nm[9]; return chans_rxg(l, nm, tg); }
int mod_contacts_count(void) { return contacts_count(); }
int mod_contact(int i, uint32_t *id, int *priv, char *name13) { contact_t c; if (!contacts_get(i, &c)) return 0; *id = c.id; *priv = c.priv; memcpy(name13, c.name, 13); return 1; }
uint32_t mod_tg_at(int kind, int k) { return chans_tg_at(kind, k); }
const char *mod_tg_name(int kind, uint32_t v) { return chans_tg_name(kind, v); }
const char *mod_ct_name(uint32_t n) { return ct_name_of(n); }
int mod_dst_active(void) { return radio_dst_active(); }
int mod_dst_group(void) { return radio_dst_group(); }
void mod_dst_set(uint32_t id, int group) { radio_dst_set(id, group); }
void mod_dst_clear(void) { radio_dst_clear(); }
uint32_t mod_quick_tg(void) { return radio_quick_tg(); }
void mod_chan_call(uint32_t id, int group) { radio_chan_call(id, group); }
int mod_quick_ran_get(void) { return radio_quick_ran_get(); }
void mod_quick_ran(int r) { radio_quick_ran(r); }
void mod_quick_tscc(int ts, int cc) { radio_quick_tscc(ts, cc); }
int mod_quick_tscc_active(void) { return radio_quick_tscc_active(); }
void mod_quick_clear(void) { radio_quick_clear(); }
int mod_ts(void) { return rv.ts; }
int mod_cc(void) { return rv.cc; }
void mod_open_app(int which) { open_app(which ? A_PICKQ : A_PICKCT); }
void mod_home_if(void) { if (screen == S_HOME) home_draw(); }
int mod_rv_mode(void) { return rv.mode; }
int mod_text_syncs(uint32_t *syncs, uint32_t *good, uint32_t *bad) { *syncs = wxt.syncs; *good = wxt.good; *bad = wxt.bad; return wxt.syncs != 0; }
int mod_text_n(void) { return rv.mode == 1 ? dmr_nmsg : wxt.n; }
void mod_text_item(int i, mod_text_t *m)
{
	if (rv.mode == 1) { m->s = dmr_msgs[i].text; m->mine = dmr_msgs[i].mine; m->st = 0; m->from = dmr_msgs[i].src; }
	else { m->s = wxt.log[i].t; m->mine = wxt.log[i].st != WX_GOT; m->st = wxt.log[i].st; m->from = wxt.log[i].from; }
}
int mod_text_wrap(const char *s, char *out) { return text_wrap(s, (char (*)[52])out); }
void mod_comp_draw(const char *empty) { compose_draw(empty); }
void mod_comp_tap(int d)
{
	const char *set = taps[d]; int n = (int)strlen(set);
	if (d == tx_tapkey && tx_tap_ms < 1000 && tx_clen) { tx_tapi = (tx_tapi + 1) % n; tx_comp[tx_clen - 1] = set[tx_tapi]; }
	else if (tx_clen < 50) { tx_tapi = 0; tx_comp[tx_clen++] = set[0]; tx_comp[tx_clen] = 0; }
	tx_tapkey = d; tx_tap_ms = 0;
}
void mod_comp_untap(void) { tx_tapkey = -1; }
void mod_comp_set(const char *s) { strcpy(tx_comp, s); tx_clen = (int)strlen(tx_comp); }
int mod_quick_pos(void)	// 1.8 (#189): the quick text "MY POSITION": "POS JO62QM 52.5231N 13.4123E" from the GPS; 0 (and an empty text) without a fix
{
	if (!gps.fix) { tx_comp[0] = 0; tx_clen = 0; return 0; }
	char *p = put_s(tx_comp, "POS "), g[10];
	geo_locator(gps.lat_e5, gps.lon_e5, 6, g); for (int i = 0; g[i]; i++) *p++ = g[i] >= 'a' && g[i] <= 'z' ? (char)(g[i] - 32) : g[i];
	for (int a = 0; a < 2; a++) {
		int32_t v = a ? gps.lon_e5 : gps.lat_e5; uint32_t m = (uint32_t)(v < 0 ? -v : v);
		*p++ = ' '; p = put_u(p, m / 100000u, 1, ' '); *p++ = '.'; p = put_u(p, m % 100000u / 10u, 4, '0');
		*p++ = a ? (v < 0 ? 'W' : 'E') : (v < 0 ? 'S' : 'N');
	}
	*p = 0; tx_clen = (int)(p - tx_comp);
	return 1;
}
int mod_comp_len(void) { return tx_clen; }
void mod_comp_del(void) { tx_comp[--tx_clen] = 0; }
int mod_text_send(void) { if (radio_text_send(tx_comp)) { tx_clen = 0; tx_comp[0] = 0; return 1; } return 0; }
const char *mod_tx_why(void) { return radio_tx_why(); }
void mod_zchan(int z, int i, mod_zc_t *c) { const chan_t *k = zone_chan(z, i); strncpy(c->name, k->name, 16); c->name[16] = 0; c->rx = k->rx; c->digital = k->digital; }
int mod_zcount(void) { return zone_count(); }
int mod_zlen(int z) { return zone_len(z); }
const char *mod_zname(int z) { return zone_name(z); }
int mod_zmine(int z) { return zone_is_mine(z); }
int mod_zcode(int z) { return zone_is_codeplug(z); }
int mod_zone_shown(int z) { return zone_shown(z); }
int mod_cur_zone(void) { return radio_zone(); }
int mod_cur_index(void) { return radio_index(); }
void mod_select(int z, int i) { radio_select(z, i); }
int mod_zone_ch(int z) { return radio_zone_ch(z); }
int mod_zone_ch_set(int z, int on) { return radio_zone_ch_set(z, on); }
int mod_zone_ch_count(void) { return radio_zone_ch_count(); }
int mod_chan_skip(int z, int i) { return radio_chan_skip(z, i); }
int mod_chan_skip_set(int z, int i, int on) { return radio_chan_skip_set(z, i, on); }
int mod_prio(int *z, int *i) { return radio_prio(z, i); }
void mod_set_prio(int z, int i) { radio_set_prio(z, i); }
int mod_prio_on(void) { return settings[SET_PRIOW].v; }
int mod_zone_delete(int z) { return radio_delete_zone(z); }
int mod_zone_copy(int z) { return radio_copy_zone(z); }
int mod_zone_new(const char *name) { return radio_new_zone(name); }
int mod_zone_rename(int z, const char *name) { return chans_rename_zone(zone_mine_index(z), name); }
int mod_zones_n(void) { return chans_zones(); }
int mod_chan_move(int z, int from, int to) { return chans_move(zone_mine_index(z), from, to); }
int mod_chan_remove(int z, int i) { return chans_remove(zone_mine_index(z), i); }
void mod_mem_delete(int i) { radio_delete(ZONE_MEM, i); }
void mod_mem_rename(int i, const char *name) { radio_rename(i, name); }
int mod_offer(void) { return dmr_offer[0] != 0; }
int mod_offer_save(void)		// the channel someone shared, into Memories
{
	char nm[17] = ""; uint32_t v[5] = { 0 }; int f = 0, n = 0; const char *s = dmr_offer;
	while (*s && *s != '|' && n < 12) nm[n++] = *s++;
	nm[n] = 0;
	while (*s && f < 5) { s++; uint32_t x = 0; while (*s >= '0' && *s <= '9') x = x * 10 + (uint32_t)(*s++ - '0'); v[f++] = x; }
	int w = *s == '|' ? s[1] == '1' : 1;
	if (f >= 2 && radio_mem_add(nm, v[0], v[1], (uint16_t)v[2], (uint16_t)v[3], w)) { dmr_offer[0] = 0; return 1; }
	return 0;
}
const char *mod_share_chan(int z, int i)	// share this channel over DMR (to the talk group you're on): the message
{
	const chan_t *c = zone_chan(z, i);
	static char t[80]; char *p = put_s(t, "#WXH ");
	for (int k = 0; k < 12 && c->name[k]; k++) *p++ = c->name[k] == '|' ? ' ' : c->name[k];
	*p++ = '|'; p = put_u(p, c->rx, 1, ' '); *p++ = '|'; p = put_u(p, c->tx, 1, ' '); *p++ = '|'; p = put_u(p, c->rx_tone, 1, ' ');
	*p++ = '|'; p = put_u(p, c->tx_tone, 1, ' '); *p++ = '|'; *p++ = c->wide ? '1' : '0'; *p = 0;
	if (rv.mode != 1) return "Sharing goes over DMR: switch to DMR";
	return radio_text_send(t) ? "Channel shared" : radio_tx_why();
}
void ched_open(int z, int i, const chan_t *src, int back);	// the channel editor (chedit_app.c, chedit.rs; i < 0: a new one; back: its place in the zone)
void mod_ched_edit(int z, int i) { ched_open(z, i, zone_chan(z, i), 0); }
void mod_ched_add(int z)		// a new channel after this one: what the radio is on now
{
	chan_t c; memset(&c, 0, sizeof c);
	if (radio_is_vfo()) {
		static const uint8_t rec[9] = { 0, 1, 3, 2, 4, 5, 6, 7, 8 };	// the card's modes (FM DMR P25 NXDN NXDN96 dPMR YSF M17 D-STAR) as the record's
		c.rx = rv.hz; c.tx = radio_tx_hz(); c.rx_tone = radio_tone(); c.tx_tone = radio_tx_tone(); c.wide = (uint8_t)radio_wide();
		c.digital = rv.mode <= 8 ? rec[rv.mode] : 0;	// 1.4: the VFO's mode (only DMR was kept: a P25 or NXDN frequency became an FM channel)
		if (!c.digital && (rv.mode == 9 || rv.am)) c.am = rv.mode == 9 ? 2 : 1;	// SSB / AM (the air band): receive only
		strcpy(c.name, "New");
	}
	else c = *zone_chan(radio_zone(), radio_index());
	c.cc = c.cc ? c.cc : 1; c.ts = c.ts ? c.ts : 1;
	ched_open(z, -1, &c, lst_n ? lst_i + 1 : 0);
}
void mod_open_find(void) { open_app(A_FIND); }
char *mod_put_tone(char *p, uint16_t t) { return put_tone(p, t); }
char *mod_put_hex3(char *p, int v) { return put_hex3(p, v); }
uint32_t mod_parse_mhz(const char *b) { return ed_parse_mhz(b); }
// ---- Contacts (src/rust/contacts.rs): what the pages need of the radio's settings and of the rest of the firmware
uint32_t mod_ct_last_caller(void) { return ct_last_caller(); }
char *mod_put_who(char *p, uint32_t id) { return put_who(p, id); }
void mod_cr_row(int r, char *a, char *b) { cr_row(r, a, b); }
int mod_cr_toggle(int r, const char **msg) { return cr_toggle(r, msg); }
int mod_cr_pkey_is_id(void) { return cr_pkey_is_id(); }
void mod_cr_dgid_clear(void) { cr_dgid_clear(); }
void mod_cr_commit(int r, uint32_t v) { cr_commit(r, v); }
uint32_t mod_ct_own_tg(void) { return radio_chan_own_tg(); }
uint32_t mod_ct_dst_tg(void) { return rv.tg; }
void mod_ct_use_dmr(uint32_t id, int group, const char *name) { ct_use_dmr(id, group, name); }
void mod_ct_use(int tab, uint32_t n) { ct_use(tab, n); }
void mod_ct_back_clear(void) { radio_dst_clear(); screen = S_HOME; home_draw(); toast("The channel's talk group again"); }
void mod_chat_with(uint32_t id, int group) { chat_from_ct = 1; chats_with(id, group); }
int mod_rxg_hear(int l) { return radio_rxg_hear(l); }
int mod_rxg_toggle_hear(int l) { int on = !radio_rxg_hear(l); radio_rxg_set_hear(l, on); settings_dirty(); radio_retune(); return on; }
void mod_ct_card(const char *title, const char *big, const char *help, const char *keys) { ct_card(title, big, help, keys); }
void mod_ct_empty(const char *l1, const char *l2, const char *l3) { empty_card_at(LIST_Y, IC_CONTACTS, C_BLUE, l1, l2, l3); }
int mod_iddb_name(uint32_t id, char *out)	// the database's name (else its callsign) for an ID: 13 bytes out
{
	char call[8], name[16];
	if (!iddb_count() || !iddb_find(id, call, name)) return 0;
	strncpy(out, name[0] ? name : call, 12); out[12] = 0; return 1;
}
void mod_app_title(const char *t) { app_title(t); }
uint8_t *mod_wf(void) { return &wf[0][0]; }
void mod_scan_info(char *line, char *name, uint32_t *hz, int *rx, int *scanning)	// what Scan shows: the zone or VFO band, the channel, its frequency
{
	char *p;
	if (radio_is_vfo()) { p = put_s(line, "VFO band, "); p = put_s(p, v_step[settings[SET_STEP].v]); put_s(p, " steps"); }
	else { p = put_s(line, "Zone "); strncpy(p, zone_name(radio_zone()), 14); p[14] = 0; }
	strncpy(name, rv.name, 23); name[23] = 0; *hz = rv.hz; *rx = rv.rx; *scanning = radio_scanning();
}
void mod_scan_key(int k) { if (k == K_OK) radio_scan(!radio_scanning()); else if (k == K_UP || k == K_DOWN) radio_step(k == K_UP ? 1 : -1); }
void mod_icon_scan(int x, int y, color_t fg, color_t bg) { gfx_icon(x, y, icons[IC_SCAN], ICON_SIZE, fg, bg); }
void mod_dual_lines(char *t1, char *t2, char *t3, int *b, int *on)	// the three lines of the card (not cut to fit yet), which side this is, on or off
{
	char *p; int vfo, z, i; uint32_t hz;
	other_get(&vfo, &z, &i, &hz);
	*b = saved.x[150] == 1;
	p = put_s(t1, rv.name); p = put_s(p, "  "); put_freq(p, rv.hz, 3);
	p = put_s(t2, *b ? "SIDE A  " : "SIDE B  "); put_s(p, vfo ? "VFO" : zone_name(z));
	if (vfo) { p = put_freq(t3, hz, 4); put_s(p, " MHz"); }
	else { const chan_t *c = zone_chan(z, i); p = put_s(t3, c->name); p = put_s(p, "  "); put_freq(p, c->rx, 3); }
	*on = radio_dual_on();
}
int mod_fit_line(int small, char *s, int w)	// cut s to w in the medium type (0) or the small (1); 1 when the medium one didn't fit and the small was used
{
	const font_t *f = small ? &f_small : &f_med;
	if (f == &f_med && gfx_text_w(f, s) > w) { f = &f_small; fit_dots(f, s, w); return 1; }
	fit_dots(f, s, w); return 0;
}
void mod_dual_key(int k) { dual_key(k); }
int mod_talk_b(void) { return radio_talk_b_get(); }
void mod_icon_dual(int x, int y, color_t fg, color_t bg) { gfx_icon(x, y, icons[IC_DUAL], ICON_SIZE, fg, bg); }
// 1.8 (EA7JRS #241 and test7): the Tone finder's listening, as Test has it in extras.inc: the chip's own tone / code scan
// next to the audio's reading, the way up of a DCS code asked of the chip, the channel put back. The screen is Rust's.
static uint32_t ts_ms;
static int ts_dbm = -160;
static uint16_t ts_code; static int8_t ts_yes; static uint32_t ts_ask_ms; static uint8_t ts_known;	// the code asked about, the answers so far
static void tone_way(void) { tonefind_dcs_swap = (uint8_t)((saved.x[45] & 1) ^ (rf.section == 'A')); }
void mod_tone_start(void)
{
	tone_from_mr = !radio_is_vfo(); tone_zone = radio_zone(); tone_index = radio_index();
	if (tone_from_mr) radio_vfo(rv.hz);	// the VFO on this frequency: its tone is ours to change
	ts_ms = 0; ts_dbm = -160;
	ts_code = 0; ts_known = 0; tone_way();
	radio_tone_find(1);
	rf_sub_scan(1);
}
int mod_tone_signal(void) { return radio_tone_signal(); }
// every tick: 1 when the screen is to be drawn again (the level in *dbm); the small line of what the chip and the audio hear is drawn here
int mod_tone_poll(int ms, int *dbm)
{
	static uint8_t shown, shown_inv; static uint16_t shown_w, shown_v; int redraw = 0;
	if (!tonefind.kind && ts_code) { rf_dcs_probe(0); ts_code = 0; ts_yes = 0; ts_ask_ms = 0; if (ts_known != 2) ts_known = 0; }
	if (tonefind.kind == 2 && !ts_known) {	// which way up is it? three answers running from the chip, or 2 s without one
		if (ts_code != tonefind.value) { ts_code = tonefind.value; ts_yes = 0; ts_ask_ms = 0; rf_dcs_probe(ts_code); }
		int a = rf_dcs_probe_read(); if (tonefind.inverted) a = -a;
		if (a > 0) ts_yes = (int8_t)(ts_yes > 0 ? ts_yes + 1 : 1); else if (a < 0) ts_yes = (int8_t)(ts_yes < 0 ? ts_yes - 1 : -1);
		if (ts_yes <= -3) { tonefind_dcs_swap ^= 1; tonefind_dcs_turn(); tonefind_restart(); }
		if (ts_yes >= 3 || ts_yes <= -3 || (ts_ask_ms += (uint32_t)ms) > 2000) { ts_known = 1; ts_code = tonefind.value; rf_dcs_probe(0); redraw = 1; }
	} else if (ts_known == 1 && tonefind.kind == 2 && tonefind.value != ts_code) ts_known = 0;	// another code: asked again
	if ((ts_ms += (uint32_t)ms) < 250) return redraw;
	ts_ms = 0;
	static uint16_t ck_last; static uint8_t ck_n;
	if (!ts_code) {
		uint16_t v = 0, key = 0; int k = 0, idx = 0, inv = 0;
		rf_sub_scan(1);
		if (radio_tone_signal()) k = rf_sub_scan_read(&v);
		if (k == 1) {
			int bd = 11; idx = 0;
			for (int i = 1; i <= 50; i++) { int e = (int)tonefind_ctcss[i] - (int)v; if (e < 0) e = -e; if (e < bd) { bd = e; idx = i; } }
			if (!idx) k = 0;
		} else if (k == 2) {
			idx = -1;
			for (int pass = 0; pass < 2 && idx < 0; pass++, v ^= 0xFFF)
				if ((v >> 9) == 4) for (int i = 0; i < 104; i++) if (tonefind_dcs[i] == (v & 0x1FF)) { idx = i; inv = pass; break; }
			if (idx < 0) k = 0;
		}
		key = (uint16_t)(k << 12 | inv << 8 | (idx & 0xFF));
		if (k && key == ck_last) { if (ck_n < 9) ck_n++; } else { ck_last = key; ck_n = (uint8_t)(k ? 1 : 0); }
		if (k && ck_n >= 3) {
			tonefind.chip = 1; tonefind.kind = (uint8_t)k; tonefind.index = (uint8_t)idx; tonefind.inverted = (uint8_t)inv;
			tonefind.value = k == 1 ? tonefind_ctcss[idx] : tonefind_dcs[idx];
			if (k == 2) { ts_known = 1; ts_code = 0; }	// the chip read the word itself: its way up is known
		}
	}
	{	// what each of the two hears, small
		static const char hx[] = "0123456789ABCDEF"; char t[48], *p = t; uint16_t a = rf_reg(0x68), b = rf_reg(0x69);
		p = put_s(p, "chip "); for (int sh = 12; sh >= 0; sh -= 4) *p++ = hx[a >> sh & 15]; *p++ = ' '; for (int sh = 12; sh >= 0; sh -= 4) *p++ = hx[b >> sh & 15];
		p = put_s(p, "  audio "); p = put_s(p, tonefind.heard ? v_ctcss[tonefind.heard] : "-"); *p++ = ' '; p = put_fix(p, tonefind.hshare, 0); *p++ = '%'; *p = 0;
		gfx_fill(0, 268, SAFE_W, 14, C_BG); gfx_text_c(&f_tiny, SAFE_W / 2, 270, t, C_GROUP, C_BG);
	}
	int d = rf_level();
	if (d != ts_dbm || tonefind.kind != shown || tonefind.windows != shown_w || tonefind.value != shown_v || tonefind.inverted != shown_inv) { ts_dbm = d; shown = tonefind.kind; shown_w = tonefind.windows; shown_v = tonefind.value; shown_inv = tonefind.inverted; redraw = 1; }
	*dbm = ts_dbm;
	return redraw;
}
int mod_tone_found(char *t, int *windows)	// 0 nothing yet, 1 CTCSS, 2 DCS; t: "67.0 Hz" or "D023N"; how many seconds it listened
{
	char *p = t; *windows = tonefind.windows; *t = 0;
	if (tonefind.kind == 1) { p = put_s(t, v_ctcss[tonefind.index]); put_s(p, " Hz"); }
	else if (tonefind.kind == 2) { p = put_s(t, "D"); *p++ = (char)('0' + (tonefind.value >> 6)); *p++ = (char)('0' + ((tonefind.value >> 3) & 7)); *p++ = (char)('0' + (tonefind.value & 7)); *p++ = tonefind.inverted ? 'I' : 'N'; *p = 0; }
	return tonefind.kind;
}
int mod_tone_here(void) { return screen == S_APP && app_id == A_TONE; }
int mod_level(void) { return rf_level(); }
void mod_tone_ok(void) { int f = tonefind.kind; tone_leave(1); toast(f ? "Kept: receive and transmit" : "Nothing found"); open_app(A_TOOLS); }
void mod_tone_again(void) { tonefind_reset(); ts_code = 0; ts_known = 0; }
void mod_tone_swap(void) { saved.x[45] ^= 1; tonefind_dcs_swap ^= 1; settings_dirty(); tonefind_reset(); ts_known = 2; ts_code = 0; toast(saved.x[45] & 1 ? "DCS read upside down" : "DCS read as it comes"); }
int mod_dtmf_send(const char *txt, int n)	// OK in the dialer: the digits on the air (FM), 100 ms each; 1 when it was sent
{
	if (rv.mode) { toast("DTMF needs an FM channel"); return 0; }
	if (!radio_ptt(1)) { toast(radio_tx_why()); return 0; }
	delay_ms(dtmflead_ms[settings[SET_DTMFLEAD].v % 6]);	// EA7JRS (#66): Settings > FM > DTMF lead-in, for repeaters and EchoLink
	for (int i = 0; i < n; i++) { radio_dtmf(txt[i]); delay_ms(100); radio_tick_dtmf_off(); delay_ms(60); }
	delay_ms(150); radio_ptt(0);
	toast("Sent");
	return 1;
}
int mod_text_fit(const font_t *f, int x, int y, const char *s, color_t fg, color_t bg, int right) { return text_fit(f, x, y, s, fg, bg, right); }
void mod_menu_list(int which, int sel)	// the menu's list: sel < 0: as it is if it is this menu's already (the selection kept), else row sel
{
	int n = which ? 2 : 4; mod_row_fn f = which ? images_row : dvapp_row;
	if (sel >= 0) list_set(n, sel, f); else if (lst_row != f || lst_n != n) list_set(n, 0, f);
}
const char *mod_menu_what(int which, int i) { return which ? img_apps[i < 2 ? i : 0].what : dv_apps[i < 4 ? i : 0].what; }
void mod_menu_open(int which, int i) { open_app(which ? img_apps[i].app : dv_apps[i].app); }
// DMR check (dmrchk_app.c, rust/dmrchk.rs): the readings, and the keys that change the modem
void mod_dc_get(mod_dc_t *r)
{
	memset(r, 0, sizeof *r);
	dck_rx_t x; dck_tx_t y; dck_rx_now(&x); dck_tx_now(&y);
	r->on = dmr_active(); r->section = rf.section; r->cc = rv.cc; r->ts = rv.ts; r->any = dmr_diag.any; r->cc_auto = !dmr_cc_mode; r->tx = rv.tx;
	r->bset = dmr_diag.bset; r->bset_kept = dmr_bset != 0; r->lvl = dmr_diag.lvl; r->call_active = dmr_call.active; r->call_group = dmr_call.group;
	r->def = x.def - dck_rx0.def; r->use = x.use - dck_rx0.use; r->voice = x.voice - dck_rx0.voice; r->lc = x.lc - dck_rx0.lc; r->term = x.term - dck_rx0.term; r->fec = x.fec - dck_rx0.fec;
	r->call_src = dmr_call.src; r->call_dst = dmr_call.dst; r->call_cc = dmr_call.cc;
	r->phase = dmr_diag.phase; r->phase_bad = dmr_diag.phase_bad; r->phase_now = r->on ? dmr_phase_now() : 0; r->rfmode = c7_rf_mode();
	r->info = dmr_diag.info; r->info_bad = dmr_diag.info_bad; r->err = dmr_diag.err;
	r->sent = y.sent - dck_tx0.sent; r->rfn = y.rf - dck_tx0.rf; r->pa = y.pa - dck_tx0.pa; r->tk = y.tick - dck_tx0.tick; r->pll_fail = rf.pll_fail;
	r->restarts = dmr_stats.restarts; r->stalls = dmr_diag.stalls; r->stuck = dmr_diag.stuck; r->stale = dmr_diag.stale; r->nosync = dmr_diag.nosync; r->moves = dmr_diag.moves;
	r->sys_ints = dmr_diag.sys_ints; r->ticks = dmr_diag.ticks;
	r->cap_shown = dmr_cap.shown; r->cap_crc_bad = dmr_cap.crc_bad; r->cap_ncsbk = dmr_cap.ncsbk; r->cap_n = dmr_cap.n;
	memcpy(r->hdr, dmr_cap.hdr, 10); memcpy(r->pkt, dmr_cap.pkt, 48); memcpy(r->csbk, dmr_cap.csbk, 30);
}
void mod_dc_reset(void) { dck_rx_now(&dck_rx0); dck_tx_now(&dck_tx0); }
void mod_dc_clearcap(void) { memset(&dmr_cap, 0, sizeof dmr_cap); }
int mod_dc_key(int k, const char **tst)
{
	static const char *const mode[3] = { "Color code: by radio type", "Only the channel's color code", "Any color code" };
	*tst = 0;
	if (k == K_5) { int m = (radio_dmr_cc_mode(-1) + 1) % 3; radio_dmr_cc_mode(m); *tst = mode[m]; return 1; }
	if (!dmr_active() || rv.tx) return 0;
	if (k == K_1 || k == K_3) {
		int g = (int)((c7_rf_mode() >> 16) & 0xFF) + (k == K_3 ? 2 : -2);
		c7_rf_mode_gain(g < 0x08 ? 0x08 : g > 0x7E ? 0x7E : g);
	} else if (k == K_7) c7_rf_mode_flip();
	else if (k == K_9) {
		static const char *const bs[5] = { "Set-up: auto (stock firmware's)", "Set-up 1: stock firmware's", "Set-up 2: stock, AFC off", "Set-up 3: raw audio, AFC off", "Set-up 4: raw audio (test5)" };
		if (rf.section != 'B') { toast("Only on the newer radios (RF B)"); return 0; }
		int b = (radio_dmr_bset(-1) + 1) % 5; radio_dmr_bset(b); *tst = bs[b]; return 1;
	}
	else return 0;
	return 1;
}
// GPS (gps_app.c, rust/gps.rs): the readings, the page and the keys that change settings
void mod_gv_get(mod_gv_t *r)
{
	memset(r, 0, sizeof *r);
	r->gps_on = ui_gps_on(); r->fix = gps.fix; r->mode = gps.mode; r->quality = gps.quality; r->used = gps.used; r->in_view = gps.in_view; r->nsat = gps.nsat;
	r->sentences = gps.sentences != 0; r->had_fix = gps.had_fix; r->have_time = gps.have_time; r->alt_ok = gps.alt_ok; r->hdg_conf = gps.hdg_conf; r->good = gps_good();
	r->units = ui_units(); r->dm = saved.x[135] == 1; r->avg_n = gps.avg_n; r->hdop10 = gps.hdop10; r->speed10 = gps.speed_kmh10;
	r->error_m = gps.fix && gps.hdop10 && gps.hdop10 < 990 ? gps_error_m() : 0;
	r->hour = gps.hour; r->minute = gps.minute; r->second = gps.second; r->alt_dm = gps.alt_dm; r->hdg10 = gps.hdg10; r->age_s = gps.age_s;
	int32_t bla = gps.lat_e5, blo = gps.lon_e5; gps_best(&bla, &blo); r->lat_e5 = bla; r->lon_e5 = blo;
	if (gps.fix || gps.had_fix) geo_locator(bla, blo, 8, r->loc);
	for (int i = 0; i < gps.nsat && i < 32; i++) { r->prn[i] = gps.sat[i].prn; r->elev[i] = gps.sat[i].elev; r->snr[i] = gps.sat[i].snr; r->sys[i] = gps.sat[i].sys; r->az[i] = gps.sat[i].az; }
}
int mod_gps_page(void) { return gps_page; }
void mod_gps_flip(void) { gps_page ^= 1; }
int mod_gps_key(int k, const char **tst)
{
	static const char *const un[3] = { "Metric: km, m, km/h", "Nautical: nm, m, knots", "Imperial: mi, ft, mph" };
	*tst = 0;
	if (k == K_OK) { saved.x[134] = (uint8_t)((ui_units() + 1) % 3 + 1); settings_dirty(); *tst = un[ui_units()]; return 1; }
	if (k == K_HASH) { saved.x[135] ^= 1; settings_dirty(); *tst = saved.x[135] ? "Degrees and minutes" : "Decimal degrees"; return 1; }
	if (k == K_STAR) {
		settings[SET_GPS].v ^= 1; *slot(SET_GPS) = settings[SET_GPS].v; settings_dirty(); settings_apply(SET_GPS);
		status_bar(); *tst = ui_gps_on() ? "GPS on: a fix takes a minute" : "GPS off"; return 1;
	}
	return 0;
}
void mod_nav_draw(int full) { nav_draw(full); }
void mod_nav_key(int k) { nav_key(k); }
char *mod_put_speed(char *p, uint32_t kmh10) { return put_speed(p, kmh10); }
// Clock (clock_app.c, rust/clock.rs): the readings, the radio's own clock, the time typed and the timer and the stopwatch
void mod_ck_get(mod_ck_t *r)
{
	static const char *const std[] = { "HST", "AKST", "PST", "MST", "MST", "CST", "EST", "AST", "UTC", "GMT", "CET",
		"EET", "MSK", "GST", "IST", "ICT", "CST", "AWST", "JST", "ACST", "AEST", "AEST", "NZST", "NST", "BRT", "AZOT", "SAST", "UTC" };
	static const char *const sum[] = { "HST", "AKDT", "PDT", "MDT", "MST", "CDT", "EDT", "ADT", "UTC", "BST", "CEST",
		"EEST", "MSK", "GST", "IST", "ICT", "CST", "AWST", "JST", "ACDT", "AEDT", "AEST", "NZDT", "NDT", "BRT", "AZOST", "SAST", "UTC" };
	memset(r, 0, sizeof *r);
	r->time_known = time_known; r->hours24 = settings[SET_HOURS].v; r->hour = rv.hour; r->minute = rv.minute; r->second = gps.second;
	time_text(r->text);
	r->lt_day = lt_day; r->lt_month = lt_month; r->lt_year = lt_year;
	if (lt_day) { int32_t dn = days_from_civil(2000 + lt_year, lt_month, lt_day); r->wd = (int)(((dn % 7) + 7) % 7); }
	int z = settings[SET_TZ].v < NTZ ? settings[SET_TZ].v : 8;
	if (z == TZ_CUSTOM) put_utc_off(r->tz, tz_custom()); else strcpy(r->tz, lt_dst ? sum[z] : std[z]);
	r->src = gps.time_src; r->age_s = gps.time_age_s; r->utc_h = gps.hour; r->utc_m = gps.minute; r->utc_s = gps.second;
	r->gps_ready = clock_gps_ready(); r->confirm = ck_rtc_confirm; r->rtc_read = clock_rtc_ok;
	int y, mo, d; r->rtc_date = clock_rtc_ok && clock_rtc_date(clock_rtc_now, &y, &mo, &d);
	if (r->rtc_date) { r->rtc_y = y; r->rtc_mo = mo; r->rtc_d = d; }
	r->rtc_h = clock_rtc_now[2]; r->rtc_m = clock_rtc_now[1]; r->rtc_s = clock_rtc_now[0];
	r->tm_mode = tm_mode; r->tm_run = (int32_t)tm_run; r->tm_alarm = (int32_t)tm_alarm; r->tm_ms = tm_ms; r->tm_set = tm_set; r->sw_ms = sw_ms; r->sw_run = sw_run;
}
void mod_ck_rtc_read(void) { clock_rtc_ok = (uint8_t)board_rtc_read(clock_rtc_now); clock_rtc_ms = 0; }
void mod_ck_confirm(int on) { ck_rtc_confirm = (uint8_t)on; }
int mod_ck_rtc_key(int k, const char **tst)
{
	*tst = 0; ck_rtc_confirm = 0;
	int ready = k == K_OK && clock_gps_ready(), r = RTC_WRITE_FAILED;
	if (ready) {
		local_time();
		if (lt_day && lt_year >= 24 && lt_year < 80) r = board_rtc_write((uint16_t)(days_from_civil(2000 + lt_year, lt_month, lt_day) + 10957), rv.hour, rv.minute, gps.second);
	}
	if (k == K_OK) *tst = !ready ? "Wait for the GPS time" : r == RTC_WRITE_IN_SYNC ? "The radio's clock is right" : r == RTC_WRITE_UPDATED ? "Radio's clock set" : "The radio's clock didn't take it";
	return 1;
}
int mod_ck_set_apply(const char *dig, int n)
{
	if (!clock_set_apply(dig, n)) return 0;
	local_time(); time_known = 1; status_bar(); return 1;
}
int mod_ck_key(int k)
{
	if (k == K_HASH) { tm_mode = !tm_mode; return 1; }
	if (tm_mode) {
		if (tm_alarm) { tm_alarm = 0; tm_ms = 0; }
		else if (k >= K_0 && k <= K_9 && !tm_run) { tm_set = (tm_set * 10 + (uint32_t)(k - K_0)) % 1000; tm_ms = 0; }
		else if (k == K_OK) { if (!tm_run && !tm_ms) tm_ms = tm_set * 60000u; if (tm_ms) tm_run = !tm_run; }
		else if (k == K_STAR) { tm_run = 0; tm_ms = 0; tm_set = 0; }
		return 0;
	}
	if (k == K_OK) sw_run = !sw_run;
	if (k == K_STAR) { sw_run = 0; sw_ms = 0; }
	return 0;
}
// Number entry (nument_app.c, rust/nument.rs): where it starts, and what OK saves
void mod_ne_init(mod_ne_t *s)
{
	memset(s, 0, sizeof *s); s->kind = ne_kind_req;
	if (s->kind == 1) { int32_t o = custom_offs(); s->neg = o < 0; s->val = (uint32_t)(o < 0 ? -o : o) / 1000; }
	else if (s->kind == 3) { int m = tz_custom(); s->neg = m < 0; if (m < 0) m = -m; s->val = (uint32_t)(m / 60 * 100 + m % 60); }
	else if (s->kind == 4) { uint32_t k = aprs_custom_khz(); s->val = k ? k : radio_aprs_hz() / 1000; s->nd = 6; s->fresh = 1; }
	else if (s->kind == 5) s->val = ne_seed;
	else s->val = custom_tg();
}
int mod_ne_time(int *h, int *m, int *h24) { *h = gps.hour; *m = gps.minute; *h24 = settings[SET_HOURS].v; return gps.tod_ok; }
int mod_ne_ok(int kind, uint32_t ne_val, int ne_neg, int ne_nd)
{
	if (kind == 4) {		// 4 or 5 digits are the rest zero: 14463 is 144.630
		uint32_t v = ne_val; for (int d = ne_nd; d < 6; d++) v *= 10;
		if (ne_nd < 4 || v < 144000 || v > 148000) { toast("144.000 to 148.000 MHz"); return 0; }
		aprs_custom_set(v); settings_dirty(); settings_apply(SET_APRSF); nument_want = 0; toast("APRS frequency saved");
	}
	else if (kind == 1) { int32_t o = (int32_t)ne_val * 1000 * (ne_neg ? -1 : 1); memcpy(&saved.x[126], &o, 4); settings_dirty(); settings_apply(SET_OFFS); nument_want = 0; toast("Offset saved"); }
	else if (kind == 3) {		// 1.3: the UTC offset, hours and minutes
		if (ne_val % 100 > 59 || ne_val > 1400) { toast("Minutes 00-59, up to 14:00"); return 0; }
		int16_t m = (int16_t)((int)(ne_val / 100 * 60 + ne_val % 100) * (ne_neg ? -1 : 1)); memcpy(&saved.x[137], &m, 2); settings_dirty(); nument_want = 0; toast("Time zone saved");
		if (gps.tod_ok) local_time();
		region_update(); status_bar();	// 1.5: the new time at once
	}
	else if (kind == 5) {		// Quick settings (PR #153): on this channel until you change channel, as Contacts
		int d = radio_digital(); uint32_t top = d == 1 || d == 5 ? 16777215u : 65535u;
		if (!ne_val || ne_val > top) { toast(top > 65535 ? "1-16777215" : "1-65535"); return 0; }
		radio_dst_set(ne_val, 1); nument_want = 0; toast("Talk group on this channel\n(until you change channel)");
	}
	else if (ne_val) { memcpy(&saved.x[130], &ne_val, 4); settings_dirty(); settings_apply(SET_TG); nument_want = 0; toast("Talk group saved"); }
	return 1;
}
void mod_ne_leave(int kind)
{
	if (kind == 4 && settings[SET_APRSF].v == APRS_CUSTOM && !aprs_custom_khz()) { settings[SET_APRSF].v = aprsf_last; settings_apply(SET_APRSF); }	// left with none: the list's again
	screen = S_SETTINGS; settings_draw();
}
// P25 (p25_app.c, rust/p25.rs): the readings, and the keys that change the radio and settings
void mod_p25_get(mod_p25_t *r)
{
	memset(r, 0, sizeof *r);
	r->gone = p25_edit_gone();
	r->on = rv.mode == 2; r->mode = (uint32_t)rv.mode; r->editing = (uint32_t)p25_editing; r->tg_edit = p25_tg_edit; r->nac_edit = p25_nac_edit; r->nac_n = (uint32_t)p25_nac_n;
	r->rx = rv.rx; r->hz = rv.hz; r->tx = radio_p25_tx(); r->nac_now = radio_p25_nac_now(); r->tg_now = radio_p25_tg_now(); r->id_now = radio_p25_id_now();
	r->trunking = radio_trunking(); { uint32_t thz = 0; uint16_t ttg = 0; r->tvoice = radio_trunk_voice(&thz, &ttg); r->thz = thz; }
	r->cc_lost = radio_trunk_cc_lost(); r->t_seen = p25t.seen; r->t_sysid = p25t.sysid; r->t_site = p25t.site; r->oob = p25t.oob; r->grants = p25t.grants; r->phase2 = p25t.phase2;
	r->t_enc = p25t.enc; r->oob_hz = p25t.oob_hz; r->phase2_tg = p25t.phase2_tg; r->tsbks = p25t.tsbks; r->lockouts = (uint32_t)radio_trunk_lockouts(); r->system = (uint32_t)radio_trunk_system();
	r->filter_tg = radio_trunk_filter_tg();
	r->p_nac = p25.nac; r->lc_ok = p25.lc_ok; r->group = p25.group; r->tg = p25.tg; r->dst = p25.dst; r->src = p25.src; r->es_ok = p25.es_ok; r->alg = p25.alg; r->prot = p25.prot;
	r->ldus = p25.ldus; r->bad = p25.bad; r->dsp = dsp_load; r->encrypted = (uint32_t)p25_encrypted(); r->nlog = (uint32_t)p25_nlog;
	strcpy(r->mode_name, mode_name(rv.mode));
	{ char *p = put_s(r->tgline, "TG "); put_tg(p, TGN_P25, p25.tg); }
	for (int i = 0; i < p25_nlog && i < P25_LOG; i++) {
		char *p = r->logt[i];
		if (p25_log[i].h < 24) { p = put_hm(p, p25_log[i].h, p25_log[i].m); *p++ = ' '; }	// 1.7: as the clock
		const char *lnm = p25_log[i].group ? chans_tg_name(TGN_P25, p25_log[i].tg) : 0;
		if (lnm) p = put_s(p, lnm);			// 1.3: its name in place of the number and the caller
		else if (p25_log[i].group) { p = put_s(p, "TG "); p = put_u(p, p25_log[i].tg, 1, ' '); } else p = put_s(p, "Private");
		if (!lnm && p25_log[i].src) { p = put_s(p, "  "); p = put_u(p, p25_log[i].src, 1, ' '); }
		if (p25_log[i].enc) p = put_s(p, "  enc");
		*p = 0;
		r->logt[i][63] = 0;
	}
}
int mod_p25_back(void) { if (!p25_editing) return 0; int full = p25_editing == 2; p25_editing = 0; return full ? 2 : 1; }
int mod_p25_key(int k, const char **after)
{
	*after = 0;
	if (p25_edit_gone()) return 2;	// (this key was for the number too)
	if (p25_editing == 2) return p25_nac_key(k, after);	// Custom: typing a NAC
	if (p25_editing) {			// typing the talk group
		if (k >= K_0 && k <= K_9 && p25_tg_edit < 6554) p25_tg_edit = p25_tg_edit * 10 + (uint32_t)(k - K_0);
		else if (k == K_OK || k == K_STAR) {
			if (p25_tg_edit >= 1 && p25_tg_edit <= 65535) {
				if (radio_ch_tg()) radio_chan_tg(p25_tg_edit);	// 1.7: a channel with its own talk group: on it, until you change channel
				else { radio_set_p25(radio_p25_nac(), (uint16_t)p25_tg_edit); p25_save_tx(); }
			}
			p25_editing = 0;
		}
		return 1;
	}
	if (k == K_STAR) { p25_edit(1); return 1; }
	if (k == K_HASH) { p25_edit(2); return 2; }	// Custom: type a NAC (1.7's # stepped heard / 293 / 001 and refused on a channel with its own)
	if (k == K_0 && rv.mode == 2) {	// trunking: this frequency is the control channel
		int now = !radio_trunking();
		radio_trunk(now);
		toast(now ? "Trunking on" : "Trunking off");
		return 2;
	}
	if (k == K_1 && rv.mode == 2) {	// every talk group / only the TX one / every one with the TX one first
		static int f;
		f = (f + 1) % 3;
		radio_trunk_filter(0, f == 1);
		radio_trunk_yours_first(f == 2);
		toast(f == 1 ? "Your talk group only" : f == 2 ? "All, yours first" : "Every talk group");
		return 1;
	}
	if (k == K_4 && rv.mode == 2) {	// skip the talk group playing now
		toast(radio_trunk_lockout() ? "Talk group skipped" : "Nothing playing to skip");
		return 1;
	}
	if (k == K_5 && rv.mode == 2) {	// hold: only the talk group playing now / back to all
		uint32_t thz; uint16_t ttg;
		if (radio_trunk_filter_tg()) { radio_trunk_filter(0, 0); toast("Every talk group"); }
		else if (radio_trunk_voice(&thz, &ttg) && ttg) { radio_trunk_filter(ttg, 0); toast("Holding this talk group"); }
		else toast("Nothing playing to hold");
		return 1;
	}
	if ((k == K_2 || k == K_3) && rv.mode == 2) {	// the systems to scan: add this control channel / clear
		uint32_t sys[4]; int n = 0;
		for (int i = 0; i < 4; i++) { uint32_t h = 0; for (int b = 0; b < 4; b++) h = h << 8 | saved.x[4 + 4 * i + b]; if (settings_p25_sys(h)) sys[n++] = h; }
		if (k == K_3) n = 0;
		else if (n < 4) { int dup = 0; for (int i = 0; i < n; i++) dup |= sys[i] == rv.hz; if (!dup) sys[n++] = rv.hz; }
		for (int i = 0; i < 4; i++) for (int b = 0; b < 4; b++) saved.x[4 + 4 * i + b] = (uint8_t)(i < n ? sys[i] >> (24 - 8 * b) : 0);
		settings_wx_forget();		// (the keys shown in the groups that are free again come back from wxs, not as zeros)
		settings_dirty();
		radio_trunk_systems(sys, n);
		char t[80], *p = put_s(t, "Systems: "); put_u(p, (uint32_t)n, 1, ' ');
		toast(n ? t : "System list cleared");
		return 1;
	}
	if (k == K_OK) { p25_set(rv.mode != 2); return 2; }
	if ((k == K_UP || k == K_DOWN) && rv.mode == 2) { radio_step(k == K_UP ? 1 : -1); return 1; }
	return 0;
}
// Pager (pager_app.c, rust/pager.rs): the readings, the list and the keys
void mod_pg_get(mod_pg_t *r)
{
	memset(r, 0, sizeof *r);
	r->view = page_view >= 0 && page_view < npages ? page_view : -1; r->npages = npages;
	if (r->view >= 0) { const page_t *pg = &pages[r->view]; r->ric = (int32_t)pg->ric; r->numeric = pg->numeric; r->baud = pg->baud; strcpy(r->text, pg->text); }
	char *p = put_freq(r->line1, rv.hz, 4);
	p = put_s(p, pager_hz[pager_i] == 439987500 ? " DAPNET  syncs " : pager_hz[pager_i] == 169650000 ? " FLEX   syncs " : !pager_hz[pager_i] ? " yours  syncs " : " MHz   syncs ");
	put_u(p, pager_hz[pager_i] == 169650000 ? flex_syncs : pocsag_syncs, 1, ' ');
	if (pager_pfxn) {	// the capcode filter: the digits typed, the rest as x
		p = put_s(r->line2, "Capcode ");
		uint32_t d = 1; for (int i = 1; i < pager_pfxn; i++) d *= 10;
		for (int i = 0; i < 7; i++) { if (i < pager_pfxn) { *p++ = (char)('0' + pager_pfx / d % 10); d = d > 1 ? d / 10 : 1; } else *p++ = 'x'; }
		*p = 0;
		put_s(p, "   *: del  #: all");
		r->line2_orange = 1;
	} else strcpy(r->line2, "P1 P2: channel   OK: read   0-9: filter");	// 1.7: with colons
}
void mod_pg_open(void) { pager_open(); }
void mod_pg_list(void) { list_set(npages, 0, pager_row); list_tall(); }
void mod_pg_empty(void) { empty_card(IC_PAGER, C_PURPLE, "Receives POCSAG and FLEX", "Sent by a paging network (DAPNET)"); }
int mod_pg_back(void) { if (page_view < 0) return 0; page_view = -1; return 1; }
int mod_pg_key(int k)
{
	if (page_view >= 0) return 0;
	if ((k >= K_0 && k <= K_9) || k == K_STAR || k == K_HASH) { pfx_key(k); return 1; }	// (only the lines that change)
	if (k == K_P1 || k == K_P2) { pager_i = (pager_i + (k == K_P2 ? 1 : NPAGER - 1)) % NPAGER; radio_vfo(pager_freq(pager_i)); return 1; }
	if (k == K_OK && lst_n) { page_view = lst_i; return 2; }
	list_key(k);
	return 0;
}
// WIRES-X (wiresx_app.c, rust/wiresx.rs): the readings and the keys (the node's rooms and their list are still extras.inc)
void mod_wx_get(mod_wx_t *r)
{
	memset(r, 0, sizeof *r);
	r->view = wx_view; r->n = wx_n; r->rv_mode = rv.mode; r->seq = (int32_t)ysf.wx_seq; r->node_id = (int32_t)ysf.wx_node_id; r->status = ysf.wx_status; r->room = (int32_t)ysf.wx_room; r->room_in = wx_room_in;
	strcpy(r->node, ysf.wx_node); strcpy(r->name, ysf.wx_name);
}
void mod_wx_open(void) { wiresx_open(); }
void mod_wx_list_draw(void) { wiresx_list_draw(); }
void mod_wx_find_draw(void) { wiresx_find_draw(); }
void mod_wx_seen(void) { wx_seen = ysf.wx_seq; }
int mod_wx_key(int k) { wx_req = 0; wiresx_key(k); return wx_req; }
int mod_wx_back(void) { wx_req = 0; if (!wiresx_back()) return 0; return wx_req; }
int mod_wx_tick(int ms) { wx_req = 0; if (screen == S_APP && app_id == A_WIRESX) wiresx_tick(ms); return wx_req; }
void mod_status_bar(void) { status_bar(); }
int mod_games_on(void) { return screen == S_APP && app_id == A_GAME; }
// FM radio (fm_app.c, rust/fm.rs): what it shows and the keys' work. The chip, RDS, the presets and the tuning are this file's.
void mod_fit_dots(const font_t *f, char *s, int w) { fit_dots(f, s, w); }
void mod_icon_fm(int x, int y, color_t fg, color_t bg) { gfx_icon(x, y, icons[IC_FM], ICON_SIZE, fg, bg); }
void mod_fm_get(mod_fm_t *r)
{
	char *p;
	memset(r, 0, sizeof *r);
	r->on = fm_on; r->chip = fm_chip; r->khz = (int32_t)fm_khz; r->n = fm_n; memcpy(r->dig, fm_dig, 4); r->list = fm_list; r->sel = fm_sel; r->soft = redraw_soft; r->ta = rds_ta();
	r->np = fm_list ? fmp_count(saved.x + FMP_AT) : 0;
	for (int i = 0; i < r->np; i++) {
		int f = fmp_get(saved.x + FMP_AT, i);
		p = put_u(r->pre[i], (uint32_t)(i + 1), 1, ' '); p = put_s(p, "  "); p = put_u(p, (uint32_t)f / 10, 1, ' '); *p++ = '.'; p = put_u(p, (uint32_t)f % 10, 1, '0'); *p = 0;
		r->pre_col[i] = i == fm_sel ? C_ORANGE : (uint32_t)f * 100 == fm_khz ? C_GREEN : C_TEXT;
	}
	if (fm_n) {	// typing: the digits so far, the decimal point before the last one
		int want = fm_dig[0] == '1' ? 4 : 3;	// the places still to type show as dashes
		p = r->freq;
		for (int i = 0; i < want; i++) { if (i == want - 1) *p++ = '.'; *p++ = i < fm_n ? fm_dig[i] : '-'; }
		*p = 0;
	} else { p = put_u(r->freq, fm_khz / 1000, 1, ' '); *p++ = '.'; p = put_u(p, (fm_khz % 1000) / 100, 1, '0'); }
	char *t = r->status;
	if (fm_on) {
		p = put_s(t, fm_stereo ? "Stereo   signal " : "Mono   signal ");
		p = put_u(p, (uint32_t)fm_rssi, 1, ' ');
		if (bcast_pi()) {		// 1.3: the station's PI code (GitHub #34)
			static const char hx[] = "0123456789ABCDEF"; uint16_t pi = bcast_pi();
			p = put_s(t, fm_stereo ? "Stereo " : "Mono "); p = put_u(p, (uint32_t)fm_rssi, 1, ' '); p = put_s(p, "  ");
			for (int k = 12; k >= 0; k -= 4) *p++ = hx[(pi >> k) & 15];
			*p = 0;
			const char *pn = pty_name(rds_pty());	// EA7JRS: the programme type, and TP / TA
			if (pn[0]) { p = put_s(p, "  "); p = put_s(p, pn); }
			if (rds_ta()) put_s(p, "  TA"); else if (rds_tp()) put_s(p, "  TP");
		}
	} else put_s(t, "Off");
	{	// RDS: the call letters (from the PI code, the first thing a station sends), then its name and text
		const char *ps, *rt, *call = bcast_call();
		char *a = r->a, *b = r->b;
		bcast_rds(&ps, &rt);
		if (settings[SET_TZ].v > 7) call = "";	// 1.3: call letters come out of the PI code only in the US (its time zones)
		char pst[9]; int n = 0; for (int i = 0; i < 8 && ps[i]; i++) pst[n++] = ps[i]; while (n && pst[n - 1] == ' ') n--; pst[n] = 0;
		const char *pss = pst; while (*pss == ' ') pss++;
		if (fm_on) {
			if (call[0] && pss[0] && !memcmp(pss, call, strlen(call))) put_s(a, pss);	// the name already starts with the letters
			else if (call[0]) { p = put_s(a, call); if (pss[0]) { p = put_s(p, "  "); put_s(p, pss); } }
			else put_s(a, pss);
			char ar[33], ti[33];		// EA7JRS: RT+ gives the artist and the title: shown as such
			if (rds_rtplus(4, ar, sizeof ar) && rds_rtplus(1, ti, sizeof ti)) { p = put_s(b, ar); p = put_s(p, " - "); put_s(p, ti); b[47] = 0; }
			else { strncpy(b, rt, 47); b[47] = 0; }
			n = (int)strlen(b); while (n && b[n - 1] == ' ') b[--n] = 0;
			if (!a[0]) {	// 1.5: how much RDS the chip hears here, so a station with none can be told from a weak one
				uint16_t g = 0, c = 0; bcast_rds_counts(&g, &c);
				if (!g) put_s(a, "Waiting for RDS: none heard yet");
				else { p = put_s(a, "Waiting for RDS: "); p = put_u(p, g, 1, ' '); p = put_s(p, " heard, "); p = put_u(p, c, 1, ' '); put_s(p, " usable"); }
				r->wait = 1;
			}
		}
	}
}
int mod_fm_key(int k)		// 0 nothing to draw, 1 draw again, 2 the whole screen over itself
{
	if (k >= K_0 && k <= K_9 && !fm_list) {
		if (fm_n < 4) fm_dig[fm_n++] = (char)('0' + k - K_0);
		int want = fm_dig[0] == '1' ? 4 : 3;		// 101.1 has four digits, 99.9 three
		if (fm_n < want) return 1;
		k = K_HASH;				// complete: tune it
	}
	if (fm_n && (k == K_HASH || k == K_OK)) {
		uint32_t v = 0; for (int i = 0; i < fm_n; i++) v = v * 10 + (uint32_t)(fm_dig[i] - '0');
		fm_n = 0;
		v *= 100;					// tenths of a MHz to kHz
		if (v >= 65000 && v <= 108000) {
			fm_khz = v;
			if (!fm_on) fm_toggle(); else bcast_tune(fm_khz);
			saved.fm_khz = fm_khz; settings_dirty();
		} else toast("65.0 to 108.0 MHz");
		return 1;
	}
	if (fm_n && k == K_STAR) { fm_n--; return 1; }	// *: delete a digit
	if (fm_list) {	// the presets: Up/Down pick, OK or a digit tunes, * deletes, Back closes
		int n = fmp_count(saved.x + FMP_AT);
		if (k >= K_1 && k <= K_9 + 0 && k - K_1 < n) fm_sel = k - K_1, k = K_OK;
		if (k == K_UP || k == K_DOWN) { if (n) fm_sel = (fm_sel + (k == K_UP ? n - 1 : 1)) % n; }
		else if (k == K_STAR && n) { fmp_del(saved.x + FMP_AT, fm_sel); if (fm_sel && fm_sel >= n - 1) fm_sel--; settings_dirty(); }
		else if (k == K_OK && n) {
			fm_khz = (uint32_t)fmp_get(saved.x + FMP_AT, fm_sel) * 100; fm_list = 0;
			if (!fm_on) fm_toggle(); else bcast_tune(fm_khz);
			saved.fm_khz = fm_khz; settings_dirty(); return 2;
		}
		return 1;
	}
	if (k == K_STAR) { fm_list = 1; fm_sel = 0; return 2; }
	if (k == K_HASH) {
		int r = fmp_add(saved.x + FMP_AT, fm_khz);
		if (r > 0) settings_dirty();
		toast(r > 0 ? "Saved as a preset" : r < 0 ? "Already a preset" : "Presets full (8)");
		return 0;
	}
	if (k == K_OK) { fm_toggle(); return 0; }
	if (fm_on && (k == K_UP || k == K_DOWN)) bcast_seek(k == K_UP);
	if (k == K_P1 || k == K_P2) {
		fm_khz = k == K_P2 ? fm_khz + 100 : fm_khz - 100;
		if (fm_khz > 108000) fm_khz = 65000;		// 65-108 MHz (65-76: the old OIRT band, 76-88: Japan)
		if (fm_khz < 65000) fm_khz = 108000;
		bcast_tune(fm_khz);
	}
	saved.fm_khz = fm_khz; settings_dirty();
	return 1;
}
int mod_fm_back(void)		// Back: the presets closed (2: the whole screen over itself), a typed frequency dropped (1); 0: the app is left
{
	if (fm_list) { fm_list = 0; return 2; }
	if (fm_n) { fm_n = 0; return 1; }
	return 0;
}
// Radio check (radiochk_app.c, rust/radiochk.rs): the readings
void mod_fit_item(gfx_item_t *it, char *buf, const font_t *f, int x, int y, const char *s, color_t fg, int right) { fit_item(it, buf, f, x, y, s, fg, right); }
int mod_tiny_h(void) { return f_tiny.h; }
int mod_rc_dstar(void) { return radio_dstar_dev(1); }
int mod_rc_selftest(void) { if (!codec_ready()) return 0; toast("Testing codec..."); codec_selftest(); toast_ms = 0; return 1; }
void mod_rc_get(mod_rc_t *r)
{
	memset(r, 0, sizeof *r);
	r->section = rf.section; r->chip_id = rf.chip_id; r->dbm = rf.dbm; r->quiet = rf.quiet; r->rssi_raw = rf.rssi_raw;
	r->tone_on = radio_tone() && !rv.am; r->tone_rx = r->tone_on && !rv.tx;
	r->noise = rf.noise; r->open = rf.open; r->sub = rf.sub; r->sub_found = rf.sub_found; r->sub_n = rf.sub_n; r->sub_tail = rf.sub_tail; r->ste_n = rf.ste_n;
	r->flash_id = flash_id(); r->ids = iddb_count(); r->zfound = (uint32_t)codeplug_found();
	r->cal_page = cal_page(); if (r->cal_page) { r->cal_rx = cal_rx_adjust(); r->cal_txc = cal_tx_center() + 384u; }
	if (r->tone_rx) {
		uint16_t v[3] = { rf_reg(0x68), rf_reg(0x69), rf_reg(0x6A) }; int inv = 0;
		r->reg0 = v[0]; r->reg1 = v[1]; r->reg2 = v[2];
		r->dcs_c = v[1] & 0x8000 ? 0 : dcs_decode(((uint32_t)(v[1] & 0x7FF) << 12) | (v[2] & 0xFFF), radio_tone() & 0x8000 ? radio_tone() & 0x1FF : 0, &inv);
		r->dcs_inv = inv; r->hz10 = ((uint32_t)(v[0] & 0x1FFF) * 4843u + 5000u) / 10000u;
	} else { r->pa0 = cal_drive(rf.hz, 0); r->pa1 = cal_drive(rf.hz, 1); r->pa2 = cal_drive(rf.hz, 2); }
	r->fm_chip = fm_chip; r->rx_count = port_rx_count(); r->frames_ok = port_frames_ok(); r->errors = port_errors(); r->sys_mhz = board_sys_mhz; r->uart_div = board_uart_div;
	r->p25mode = rv.mode == 2 && dsp_load; r->dsp_load = dsp_load; r->p25_0 = p25_load[0]; r->p25_1 = p25_load[1]; r->p25_2 = p25_load[2];
	r->battery_raw = rv.battery_raw < 0 ? 0 : rv.battery_raw;
	r->hz = rf.hz; r->pll_fail = rf.pll_fail; r->codec_ready = codec_ready(); strncpy(r->codec, codec_status(), 50);
	r->st = settings_state(&r->ns);
	r->crash_magic = crash_log.magic == CRASH_MAGIC; r->crash_count = crash_log.count; r->vec = crash_log.vec; r->pc = crash_log.pc; r->stack_low = crash_log.stack_low;
	r->stack_low_warn = r->crash_magic && crash_log.stack_low < STACK_WARN; r->stack_free = board_stack_free();
	r->chunks = phy_stats.chunks; r->underruns = phy_stats.underruns; r->ds_dev = radio_dstar_dev(-1);
}
// GPS track (trackapp_app.c, rust/trackapp.rs): the log is track.c's and the setting is ui's
uint32_t mod_track_every(void) { return track_every(); }
uint32_t mod_track_points(void) { return track_points(); }
int mod_track_fix(void) { return gps.fix; }
int mod_track_here(void) { return screen == S_APP && app_id == A_TRACKAPP; }
void mod_track_toggle(void)
{
	settings[SET_TRACK].v = track_every() ? 0 : (settings[SET_TRACK].v ? settings[SET_TRACK].v : 2);
	if (!track_every() && !settings[SET_TRACK].v) settings[SET_TRACK].v = 2;
	settings_apply(SET_TRACK);
}
int mod_track_clear(void)	// * pressed: the second one within two seconds clears the log (1), the first one only asks (0)
{
	if (tr_clear_ms < 2000) { track_clear(); toast("Track cleared"); tr_clear_ms = 999999; return 1; }
	tr_clear_ms = 0; toast("Press * again to clear"); return 0;
}
// Find (find_app.c, rust/find.rs): the search is here, the screen is the module's
void mod_find_open(void) { fd_q[0] = 0; fd_n = 0; lst_i = lst_top = 0; lst_n = 0; mt_tap = -1; }
const char *mod_find_query(void) { return fd_q; }
int mod_find_n(void) { return fd_n; }
void mod_find_row(int i, char *a, char *b) { find_row(i, a, b); }
int mod_list_h(void) { return LROWS * LROW_H - 30 + 30; }	// the height under the search box that is cleared
void mod_find_type(int k) { multitap(fd_q, 12, k); fd_dirty = 1; find_run(); lst_i = lst_top = 0; }
void mod_find_listen(int i) { radio_select(fd_z[i], fd_i[i]); screen = S_HOME; home_draw(); }
int mod_find_back(void) { int n = (int)strlen(fd_q); if (!n) return 0; fd_q[n - 1] = 0; mt_tap = -1; find_run(); lst_i = lst_top = 0; return 1; }
void mod_rpt_open(void) { rpt_open_now(); }
int mod_rpt_detail(int i, char *t)		// the town and tone line of repeater i; which hint goes under it (0 nearest first, 1 last position, 2 by area)
{
	const chan_t *c = zone_chan(ZONE_RPT, i);
	char *p = put_s(t, c->name);
	if (c->rx_tone & 0x8000) { p = put_s(p, "  D"); uint16_t o = c->rx_tone & 0x1FF; *p++ = (char)('0' + (o >> 6 & 7)); *p++ = (char)('0' + (o >> 3 & 7)); *p++ = (char)('0' + (o & 7)); *p++ = c->rx_tone & 0x4000 ? 'I' : 'N'; *p = 0; }
	else if (c->rx_tone) { p = put_s(p, "  T"); put_fix(p, c->rx_tone, 1); }
	return gps.fix ? 0 : have_pos() ? 1 : 2;
}
void mod_rpt_listen(int i) { radio_select(ZONE_RPT, i); screen = S_HOME; home_draw(); }
uint32_t mod_cb_hz(int i) { return cb_hz(i); }
int mod_cb_region(void) { return settings[SET_CBREG].v; }
int mod_cb_is_fm(void) { return cb_is_fm(); }
void mod_cb_toggle(void) { cb_toggle_now(); }
void mod_cb_listen(uint32_t hz) { int was = vfo_clean(); radio_vfo(hz); screen = S_HOME; home_draw(); vfo_clean_note(was); }
void mod_open_ched(void) { open_app(A_CHEDIT); }
void mod_list_clear(void) { lst_n = 0; }
int mod_mt_hit(int d) { return d == mt_tap && mt_ms < 1000; }
void mod_mt_note(int d) { mt_tap = d; mt_ms = 0; }
uint16_t mod_ctcss(int i) { return ctcss[i]; }
uint16_t mod_dcs(int i) { return dcs_codes[i]; }
const char *mod_m17_refl(int i) { return m17_refl[i]; }
const char *mod_dstar_refl(int i) { return dstar_refl[i]; }
void mod_set_app_channels(void) { app_id = A_CHANNELS; }
void mod_list_icon(void (*f)(int i, int x, int y, color_t bg), int w) { lst_icon = f; lst_icon_w = w; }
int mod_list_top(void) { return lst_top; }
void mod_list_set_sel(int i) { lst_i = i; }
void mod_list_set_top(int t) { lst_top = t; }
void mod_list_row(int i) { list_row(i); }
int mod_lrows(void) { return LROWS; }

// ---- the shell's screens: what they say (the screens are launcher_app.c / src/rust/launcher.rs) ----
void mod_icon_big(const unsigned char *ic, int x, int y, color_t fg, color_t bg) { gfx_icon(x, y, ic, ICON_SIZE, fg, bg); }
void mod_shell_get(mod_shell_t *r, int part, int arg)
{
	memset(r, 0, sizeof *r);
	r->part = part; r->arg = arg; r->nv = NV; r->npages = NPAGES; r->isz = ICON_SIZE; r->ism = ICON_SMALL; r->th = f_tiny.h; r->sel = app_i;
	switch (part) {
	case 1: r->page = app_i < NV ? app_i / PAGE : (page_last < 0 ? 0 : page_last); break;
	case 2: r->page = arg; break;
	case 3: {
		int i = arg;
		if (i >= NV) {
			int k = i - NV;
			r->cx = 30 + k * 160 / 3; r->y = 266; r->color = dock[k].color; r->ic = icons_small[dock[k].icon];
			break;
		}
		int pg = i / PAGE, k = i - pg * PAGE;
		r->cx = 37 + (k % 3) * 73; r->y = 27 + (k / 3) * 73;
		r->color = APP(i).color; r->ic = icons[APP(i).icon];
		r->nb = APP(i).id == A_MSGS ? inbox_unread() : 0;
		strncpy(r->name, APP(i).name, 15);
		break;
	}
	case 5: case 6:
		strcpy(r->q, pin_new == 1 ? "Choose a 4-digit PIN" : pin_new == 2 ? "Type it again" : "Enter your PIN");
		strcpy(r->hint, pin_new ? "Back: cancel" : "Back: delete a digit");
		r->pin_n = pin_n;
		r->ic = icons[IC_TOOLS];
		break;
	case 7: {
		static const char hx[] = "0123456789ABCDEF";
		uint32_t w[4]; char t[64], *p = put_s(t, "Radio ID ");
		uint32_t id = cal_radio_id();
		if (id) { for (int i = 7; i >= 0; i--) *p++ = hx[(id >> (4 * i)) & 15]; *p = 0; } else put_s(p, "-");
		strcpy(r->s[0], t);
		p = put_s(t, "CPU");
		board_cpuid(w);
		if (board_sys_mhz) { p = put_s(p, " "); p = put_u(p, board_sys_mhz, 1, ' '); put_s(p, " MHz"); }
		strcpy(r->s[1], t);
		for (int l = 0; l < 2; l++) {
			p = t;
			for (int i = 2 * l; i < 2 * l + 2; i++) { if (i & 1) *p++ = ' '; for (int k = 28; k >= 0; k -= 4) *p++ = hx[(w[i] >> k) & 15]; }
			*p = 0;
			strcpy(r->s[2 + l], t);
		}
		strcpy(r->s[4], "Version " VERSION);
		r->ic = icons[IC_RADIO];
		break;
	}
	}
}
