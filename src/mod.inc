// SPDX-License-Identifier: GPL-3.0-or-later
// ---- The modules (mod.h): the list, the firmware's calls to them, and the services they use. Included by ui.c.
static const struct { uint8_t app, action; const module_t *m; } mods[] = {	// its app, its key action (0 none), the module
#ifndef WAVEX_NO_CALLID
	{ A_CALLID, 26, &callid_module },	// (action 26 is after the Pick screens, so saved choices keep their meaning)
#endif
	{ A_REF, 0, &reference_module },	// (Tools > Reference; the page and scroll are the module's own)
	{ A_SMETER, 0, &smeter_module },	// (Tools > S-meter)
	{ A_KEYTEST, 0, &keytest_module },	// (Tools > Key test: every key lights up, Back three times leaves)
	{ A_FCOUNT, 0, &fcount_module },	// (Tools > Freq counter)
	{ A_NET, 0, &net_module },	// (Tools > Network)
	{ A_LIGHT, 0, &light_module },	// (Tools > Flashlight; any key ends it: ui.c)
	{ A_SIGNALS, 0, &signals_module },	// (Signals: the * key, clear, is ui.c's)
	{ A_RSSI, 0, &graph_module },	// (Tools > Signal graph)
	{ A_CLONE, 0, &clone_module },	// (Tools > Clone to radio)
	{ 0xFF, 0, &sleep_module },	// (Settings > Sleep timer: no app, a tick and ui.c's setting)
	{ A_RECENT, 0, &recent_module },	// (Recent: every signal heard)
#ifndef WAVEX_NO_CB
	{ A_CB, 0, &cb_module },
#endif
#ifndef WAVEX_NO_REPEATERS
	{ A_REPEAT, 0, &repeaters_module },
#endif
#ifndef WAVEX_NO_DUAL
	{ A_DUAL, 0, &dual_module },
#endif
#ifndef WAVEX_NO_SCAN
	{ A_SCAN, 0, &scan_module },
#endif
#ifndef WAVEX_NO_DTMF
	{ A_DTMF, 0, &dtmf_module },
#endif
	{ A_DV, 0, &digital_module },
#ifndef WAVEX_NO_SSTV
	{ A_IMAGES, 0, &images_module },
#endif
	{ A_NUMENT, 0, &nument_module },
	{ A_MSGS, 0, &msgs_module },
	{ A_INBOX, 0, &inbox_module },
	{ A_MORSE, 0, &morse_module },
	{ A_CALL, 0, &call_module },
	{ A_GW, 0, &gw_module },
	{ A_APRS, 0, &aprs_module },
	{ A_CHATS, 0, &chats_module },
#ifndef WAVEX_NO_GAMES
	{ A_GAME, 0, &games_module },
#endif
#ifndef WAVEX_NO_SSTV
	{ A_SSTV, 0, &sstv_module },
	{ A_SSDV, 0, &ssdv_module },
#endif
#ifndef WAVEX_NO_SAT
	{ A_SAT, 0, &sat_module },
#endif
#ifndef WAVEX_NO_VOR
	{ A_VOR, 0, &vor_module },
#endif
#ifndef WAVEX_NO_FM
	{ A_FM, 0, &fm_module },
#endif
#ifndef WAVEX_NO_WEATHER
	{ A_WEATHER, 0, &weather_module },
#endif
#ifndef WAVEX_NO_WIRESX
	{ A_WIRESX, 0, &wiresx_module },
#endif
#ifndef WAVEX_NO_PAGER
	{ A_PAGER, 0, &pager_module },
#endif
#ifndef WAVEX_NO_P25
	{ A_P25, 0, &p25_module },
#endif
#ifndef WAVEX_NO_CLOCK
	{ A_CLOCK, 0, &clock_module },
#endif
#ifndef WAVEX_NO_GPS
	{ A_GPS, 0, &gps_module },
#endif
#ifndef WAVEX_NO_DMRCHK
	{ A_DMRCHK, 0, &dmrchk_module },
#endif
#ifndef WAVEX_NO_RADIOCHK
	{ A_RADIOCHK, 0, &radiochk_module },
#endif
#ifndef WAVEX_NO_TRACKAPP
	{ A_TRACKAPP, 0, &trackapp_module },
#endif
#ifndef WAVEX_NO_FIND
	{ A_FIND, 0, &find_module },
#endif
#ifndef WAVEX_NO_TONE
	{ A_TONE, 0, &tone_module },
#endif
#ifndef WAVEX_NO_SCOPE
	{ A_SCOPE, 0, &scope_module },
#endif
	{ A_HUNT, 0, &hunt_module },	// (Hunt: find a nearby transmitter, or fox-hunt)
	{ A_PICKCT, 0, &pickct_module },	// (Pick contact)
	{ A_PICKQ, 0, &pickq_module },	// (Pick time slot, color code, RAN)
	{ A_TEXT, 0, &text_module },	// (Text: DMR and WaveX texts; the line typed is ui.c's)
	{ A_CHANNELS, 0, &channels_module },	// (Channels: a zone's channels)
	{ A_CHEDIT, 0, &chedit_module },
	{ A_CONTACTS, 0, &contacts_module },
	{ A_ZONES, 0, &zones_module },	// (Zones)
	{ A_QMENU, 0, &qmenu_module },	// (the quick menu: key action 21)
	{ A_WAYPT, 0, &waypts_module },	// (Tools > Waypoints)
	{ A_NONE, 0, 0 } };
#define EACH_MOD(i, hook) for (int i = 0; mods[i].m; i++) if (mods[i].m->hook)

// ---- the firmware's side ----
static const module_t *mod_of(int app) { for (int i = 0; mods[i].m; i++) if (mods[i].app == app) return mods[i].m; return 0; }
static void mods_action(int a) { EACH_MOD(i, action) if (mods[i].action == a) mods[i].m->action(); }
static void mods_key_raw(int k) { EACH_MOD(i, key_raw) mods[i].m->key_raw(k); }
static int mods_key_first(void) { EACH_MOD(i, key_first) if (mods[i].m->key_first()) return 1; return 0; }
static int mods_ptt(int down) { int took = 0; EACH_MOD(i, ptt) took |= mods[i].m->ptt(down); return took; }	// (all of them hear it)
static void mods_tx_begin(void) { EACH_MOD(i, tx_begin) mods[i].m->tx_begin(); }
static uint32_t mod_tx_ms; static uint8_t mod_tx;	// a module holds the transmitter, and for how long
static int mods_tx_end(void) { EACH_MOD(i, tx_end) if (mods[i].m->tx_end()) { mod_tx = 1; mod_tx_ms = 0; return 1; } return 0; }
static void mods_tick(uint32_t ms)
{
	if (mod_tx && !rv.tx) mod_tx = 0;
	if (mod_tx && (mod_tx_ms += ms) >= MOD_TX_MAX_MS) { mod_tx_ms -= 500; radio_ptt(0); }	// too long: keyed down here, asked again until the over is out
	EACH_MOD(i, tick) mods[i].m->tick(ms);
}

// ---- the modules' side ----
static void fm_toggle(void);
static void open_app(int id);
static void home_draw(void);
static int vfo_clean(void); static void vfo_clean_note(int was);
static void scope_off_for_tx(void);
static void home_live(void);
static void app_title(const char *t);
static void empty_card_at(int y, int icon, color_t col, const char *l1, const char *l2, const char *l3);
const char *mod_tx_start(void)
{
	if (fm_on) fm_toggle();
	scope_off_for_tx();
	if (!radio_ptt(1)) return radio_tx_why();
	mod_tx = 1; mod_tx_ms = 0;
	return 0;
}
void mod_tx_stop(void) { radio_ptt(0); }
const font_t *const mod_tiny = &f_tiny, *const mod_small = &f_small, *const mod_med = &f_med, *const mod_pill = &f_pill;
void mod_title(const char *s) { app_title(s); }
int mod_app_open(const module_t *m) { return screen == S_APP && mod_of(app_id) == m; }
void mod_home_refresh(void) { if (screen == S_HOME) home_live(); }
char *mod_put_s(char *p, const char *s) { return put_s(p, s); }
char *mod_put_u(char *p, uint32_t v, int digits, char pad) { return put_u(p, v, digits, pad); }
int mod_key_down(void) { return raw_key; }
const font_t *const mod_big = &f_big;
const font_t *const mod_freq = &f_freq;
void mod_open_tools(void) { open_app(A_TOOLS); }
void mod_heard(mod_heard_t *h) { memcpy(h->dtmf, an_heard.dtmf, sizeof h->dtmf); h->mdc_unit = an_heard.mdc_unit; h->mdc_op = an_heard.mdc_op; h->mdc_arg = an_heard.mdc_arg; h->mdc_count = an_heard.mdc_count; memcpy(h->cw, an_heard.cw, sizeof h->cw); h->cw_wpm = an_heard.cw_wpm; h->decode_on = settings[SET_DECODE].v; }
uint32_t mod_heard_seq(void) { return an_heard.seq; }
void mod_empty_card(int y, int icon, color_t col, const char *l1, const char *l2, const char *l3) { empty_card_at(y, icon, col, l1, l2, l3); }
const char *mod_version(void) { return VERSION; }
const char *mod_clone(void) { return port_clone(); }
int mod_restoring(void) { return restoring; }
int mod_atten_on(void) { return rf_atten_on(); }
void mod_atten_toggle(void) { rf_atten(!rf_atten_on()); }
void mod_quick_tune(void) { rf_quick_tune(rv.hz); }
void mod_scope_start(uint32_t center, uint32_t step) { scope_start(center, step); }
void mod_scope_stop(void) { scope_stop(); }
uint32_t mod_scope_center(void) { return scope_center(); }
uint32_t mod_scope_step(void) { return scope_step(); }
int16_t mod_scope_dbm(int i) { return scope_dbm[i]; }
color_t mod_scol(int i) { return s_col[i]; }
void mod_tiny_num(int x, int y, const char *s, color_t c) { tiny_num(x, y, s, c); }
char *mod_put_fix(char *p, int32_t v, int decimals) { return put_fix(p, v, decimals); }
void mod_scope_listen(uint32_t hz) { int was = vfo_clean(); scope_stop(); radio_vfo(hz); screen = S_HOME; home_draw(); vfo_clean_note(was); }
int mod_scope_pass(void) { return scope_pass(); }
void mod_scope_peak(int *dbm, uint32_t *hz)	// the strongest point of the sweep done and its frequency
{
	int best = 0;
	for (int i = 0; i < SCOPE_N; i++) if (scope_dbm[i] > scope_dbm[best]) best = i;
	*dbm = scope_dbm[best];
	*hz = scope_center() + (uint32_t)((best - SCOPE_N / 2) * (int)scope_step());
}
void mod_hunt_go(uint32_t hz) { vfo_clean(); scope_stop(); radio_vfo(hz); screen = S_HOME; home_draw(); detect_start(); }
void mod_clear(color_t c) { gfx_clear(c); }
void mod_light_full(void) { backlight_full(); }
int mod_net_on(void) { return port_mode() == PORT_NET; }
int mod_net_up(void) { return net_up(); }
uint32_t mod_net_hits(void) { return net_hits(); }
void mod_net_enable(void) { port_set_mode(PORT_NET); }
int mod_toast_on(void) { return toast_ms != 0; }
void mod_counter(int on) { rf_counter(on); }
int mod_counter_read(uint32_t *r0d, uint32_t *r0e) { return rf_counter_read(r0d, r0e); }
char *mod_put_freq(char *p, uint32_t hz, int decimals) { return put_freq(p, hz, decimals); }
void mod_tune_home(uint32_t hz) { int was = vfo_clean(); rf_counter(0); radio_vfo(hz); screen = S_HOME; home_draw(); vfo_clean_note(was); }
static void line(int x0, int y0, int x1, int y1, int w, color_t c);	// (extras.inc)
void mod_line(int x0, int y0, int x1, int y1, int w, color_t c) { line(x0, y0, x1, y1, w, c); }
int mod_dbm(void) { return rf.dbm; }
uint32_t mod_hz(void) { return rv.hz; }
void mod_arc(int cx, int cy, int a, int r, int *x, int *y)	// a point on a gauge's arc: a is 0-1000 over the 0.9 pi .. 0.1 pi sweep, r its radius, cx cy its centre
{ double t = M_PI_D * (0.9 - 0.8 * a / 1000.0); *x = cx + (int)(r * m_cos(t)); *y = cy - (int)(r * m_sin(t)); }
