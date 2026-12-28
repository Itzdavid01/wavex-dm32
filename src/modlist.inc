// SPDX-License-Identifier: GPL-3.0-or-later
// ---- more services for the modules (mod.h): the firmware's list, Recent's data and the places it goes to. Included by ui.c at its end, after the list and the Call app.
void mod_list_set(int n, int sel, mod_row_fn f) { list_set(n, sel, f); }
void mod_list_small(int on) { lst_small = on; }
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
void mod_icon_dual(int x, int y, color_t fg, color_t bg) { gfx_icon(x, y, icons[IC_DUAL], ICON_SIZE, fg, bg); }
void mod_tone_start(void)
{
	if (!radio_is_vfo()) radio_vfo(rv.hz);	// the VFO on this frequency: its tone is ours to change
	tonefind_dcs_swap = saved.x[45] & 1;
	radio_tone_find(1);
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
void mod_tone_again(void) { tonefind_reset(); }
void mod_tone_swap(void) { saved.x[45] ^= 1; tonefind_dcs_swap = saved.x[45] & 1; settings_dirty(); tonefind_reset(); toast(saved.x[45] & 1 ? "DCS read upside down" : "DCS read as it comes"); }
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
