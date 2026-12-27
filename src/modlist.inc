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
