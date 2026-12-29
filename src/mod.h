// SPDX-License-Identifier: GPL-3.0-or-later
// WaveX DM-32: a module is one feature in its own files. The firmware reaches it only through its module_t; it reaches the radio
// through the services below and the drivers' own headers (gfx.h, radio.h, settings.h, voice.h, mcw.h), never through ui.c's variables.
// The list of the modules in a build is at the top of mod.inc: one that is not listed is not in the image.
#pragma once
#include <stdint.h>
#include "gfx.h"

typedef struct {			// what the firmware asks of a module; 0 for what it doesn't need
	void (*open)(void);		// its app: opened,
	void (*draw)(int full);		// ... drawn,
	void (*key)(int k);		// ... a key pressed in it,
	int (*back)(void);		// ... Back pressed in it: 1 = it was for the module, the app stays open
	void (*action)(void);		// the key action the list gives it (Settings > Keys)
	void (*tick)(uint32_t ms);	// every main-loop turn, before the rest of the interface. Never waits
	void (*key_raw)(int k);		// the key in hand changed (K_NONE: let go), also with the screen dark or the keys locked
	int (*key_first)(void);		// a key is about to act: 1 = the module took it, it does nothing else
	int (*ptt)(int down);		// PTT pressed or let go: 1 = the module took it
	void (*tx_begin)(void);		// PTT has keyed the radio
	int (*tx_end)(void);		// PTT let go: 1 = the radio stays keyed for the module, which ends it with mod_tx_stop()
} module_t;

extern const module_t callid_module;	// callid_app.c
extern const module_t signals_module;	// signals_app.c (C), or src/rust/signals.rs (the default; "make SIGNALS=c")
extern const module_t graph_module;	// graph_app.c (C), or src/rust/graph.rs (the default; "make GRAPH=c")
extern const module_t clone_module;	// clone_app.c (C), or src/rust/clone.rs (the default; "make CLONE=c")
extern const module_t sleep_module;	// sleep_app.c (C), or src/rust/sleep.rs (the default; "make SLEEP=c")
extern const module_t recent_module;	// recent_app.c (C), or src/rust/recent.rs (the default; "make RECENT=c")
extern const module_t cb_module;	// cb_app.c (C), or src/rust/cb.rs (the default; "make CB=c")
extern const module_t repeaters_module;	// repeaters_app.c (C), or src/rust/repeaters.rs ("make REPEATERS=c")
extern const module_t dual_module;	// dual_app.c (C), or src/rust/dual.rs ("make DUAL=c")
extern const module_t tone_module;	// tone_app.c (C), or src/rust/tone.rs ("make TONE=c")
extern const module_t dtmf_module;	// dtmf_app.c (C), or src/rust/dtmf.rs ("make DTMF=c")
extern const module_t digital_module, images_module;	// menus_app.c (C), or src/rust/menus.rs ("make MENUS=c")
extern const module_t trackapp_module;	// trackapp_app.c (C), or src/rust/trackapp.rs ("make TRACKAPP=c")
extern const module_t find_module;	// find_app.c (C), or src/rust/find.rs ("make FIND=c")
extern const module_t scan_module;	// scan_app.c (C), or src/rust/scan.rs (the default; "make SCAN=c")
extern const module_t scope_module;	// scope_app.c (C), or src/rust/scope.rs (the default; "make SCOPE=c")
void scope_slow(void);			// ui.c: every 100 ms (a sweep is done)
extern const module_t hunt_module;	// hunt_app.c (C), or src/rust/hunt.rs (the default; "make HUNT=c")
extern const module_t pickct_module, pickq_module;	// pick_app.c (C), or src/rust/pick.rs (the default; "make PICK=c")
extern const module_t text_module;	// text_app.c (C), or src/rust/text.rs (the default; "make TEXT=c")
extern const module_t contacts_module;	// contacts_ui.inc (C, "make CONTACTS=c"), or src/rust/contacts.rs (the default)
extern const module_t chedit_module;	// chedit_app.c (C), or src/rust/chedit.rs (the default; "make CHEDIT=c")
extern const module_t channels_module, zones_module;	// zones_app.c (C), or src/rust/zones.rs (the default; "make ZONES=c")
extern const module_t qmenu_module;	// qmenu_app.c (C), or src/rust/qmenu.rs (the default; "make QMENU=c")
extern const module_t waypts_module;	// waypts_app.c (C), or src/rust/waypts_app.rs (the default; "make WAYPTS=c")
extern const module_t net_module;	// net_app.c (C), or src/rust/net.rs (the default; "make NET=c")
extern const module_t light_module;	// light_app.c (C), or src/rust/light.rs (the default; "make LIGHT=c")
extern const module_t keytest_module;	// keytest_app.c (C), or src/rust/keytest.rs (the default; "make KEYTEST=c")
extern const module_t fcount_module;	// fcount_app.c (C), or src/rust/fcount.rs (the default; "make FCOUNT=c")
extern const module_t smeter_module;	// smeter_app.c (C), or src/rust/smeter.rs (Rust: the default, "make SMETER=c" for the C one)
extern const module_t reference_module;	// reference_app.c (C), or src/rust/reference.rs (Rust: the default, "make REFERENCE=c" for the C one)
extern const module_t landmap_module;	// landmap_app.c: not in mod.inc's list, the APRS app opens it, draws it and gives it its keys

// ---- services (mod.inc) ----
// The transmitter. Whatever the module does, the firmware itself ends a transmission held for one after MOD_TX_MAX_MS
#define MOD_TX_MAX_MS 9000u
const char *mod_tx_start(void);		// a transmission of the module's own: 0 = keyed, else why not
void mod_tx_stop(void);
// The screen
#define CARD_X	4			// (as ui.c's)
#define CARD_W	212
extern const font_t *const mod_tiny, *const mod_small, *const mod_med, *const mod_big, *const mod_freq, *const mod_pill;
void mod_title(const char *s);		// clears the screen: the status bar and a title
int mod_app_open(const module_t *m);	// its app is on the screen
void mod_home_refresh(void);		// the home screen, if it shows
void ui_toast(const char *s);
char *mod_put_s(char *p, const char *s);	// text into a buffer; both give its new end
char *mod_put_u(char *p, uint32_t v, int digits, char pad);
// The keys
typedef struct {			// what the FM decoders heard (analog.h's an_heard), for Signals
	char dtmf[24]; uint16_t mdc_unit; uint8_t mdc_op, mdc_arg; uint32_t mdc_count; char cw[40]; uint16_t cw_wpm; int decode_on;	// decode_on: Settings > FM > Decoders
} mod_heard_t;
void mod_heard(mod_heard_t *h);
uint32_t mod_heard_seq(void);		// changes when anything new is heard
void mod_empty_card(int y, int icon, color_t col, const char *l1, const char *l2, const char *l3);	// the round icon over a message
const char *mod_version(void);		// "1.7"
const char *mod_clone(void);		// Clone to radio: sends, "" when done, else why not
int mod_restoring(void);		// settings are being put back (a load): no messages
void sleep_set(int v);			// Settings > Sleep timer changed (sleep_app.c / sleep.rs)
int ui_sleep_due(void);			// the time is up (main.c asks)
// The firmware's list (the rows, the scrolling) and Recent's data
typedef void (*mod_row_fn)(int i, char *left, char *right);	// a row's two texts (the buffers hold 200 and 60)
typedef struct { char name[13]; uint32_t hz, src; uint8_t hour, minute; uint16_t secs; } mod_recent_t;	// a signal heard; src: a DMR caller's ID
void mod_list_set(int n, int sel, mod_row_fn f);	// a list of n rows, the one at sel chosen
void mod_list_small(int on);		// its rows in the small type
void mod_list_draw(const char *title, const char *hint);
void mod_list_empty(int icon, color_t col, const char *l1, const char *l2);	// the message when a list is empty
int mod_list_key(int k);		// Up and Down: 1 = the choice moved
void mod_list_hint(const char *h);
int mod_list_sel(void);
int mod_list_n(void);
int mod_recent_n(void);			// signals heard (newest first)
void mod_recent(int i, mod_recent_t *r);
int mod_hours24(void);			// Settings: 24 hour clock
void mod_goto_hz(uint32_t hz);		// to this frequency (its channel in the zone, else the VFO) and the home screen
void mod_call_id(uint32_t id);		// the Call app, dialing this DMR ID
int mod_atten_on(void);			// Hunt's attenuator (the band LNA off) is on
void mod_atten_toggle(void);
void mod_quick_tune(void);		// the receiver to the frequency now (the sweep takes it at its next step)
void mod_scope_start(uint32_t center, uint32_t step);	// the receiver's sweep: 41 points step apart round center
void mod_scope_stop(void);
int mod_scope_pass(void);		// full sweeps done
void mod_scope_peak(int *dbm, uint32_t *hz);	// the strongest point of the last sweep and its frequency
uint32_t mod_scope_center(void);
uint32_t mod_scope_step(void);
int16_t mod_scope_dbm(int i);
uint8_t *mod_wf(void);			// 64 x 41 bytes, the scope's waterfall (WIRES-X's list shares them)
color_t mod_scol(int i);		// the S-meter's 15 colours
void mod_tiny_num(int x, int y, const char *s, color_t c);
char *mod_put_fix(char *p, int32_t v, int decimals);	// 4071280, 5 -> "40.71280"
void mod_scope_listen(uint32_t hz);	// leaves the scope for the VFO on this frequency
void mod_hunt_go(uint32_t hz);		// leaves Hunt for the VFO on this frequency (the home screen, listening)
void hunt_slow(void);			// ui.c: every 100 ms (hunt_app.c / hunt.rs)
int hunt_fox(void);			// Hunt is in fox mode (the sweep is off)
typedef struct { int fix; int32_t lat_e5, lon_e5; int avg_n; int course; } mod_gps_t;	// the GPS: a fix, where, fixes averaged (standing still), your course (-1 none)
void mod_gps(mod_gps_t *g);
int mod_gps_best(int32_t *la, int32_t *lo);	// where you are: averaged when standing still
uint32_t mod_metres_to(int32_t la, int32_t lo);	// from where you are
int mod_bearing_to(int32_t la, int32_t lo);	// degrees from north
char *mod_put_dist10(char *p, uint32_t tenths);	// a distance in tenths of a mile, as the settings' units say
char *mod_put_coord(char *p, int32_t e5, int lon);	// "36.53000 N"
void mod_multitap(char *s, int max, int k);	// a key of the phone-style letter typing
void mod_tap_reset(void);
void mod_nav_goto(int kind, const char *name, int32_t la, int32_t lo);	// the Go-to arrow (2: a waypoint)
void mod_list_refresh(int n, mod_row_fn f);	// the same list, now n rows
void mod_list_rows(void);			// its rows drawn again
void mod_wp_rose(int cx, int cy, int r, int fix, int there, int b, int course);	// Waypoints' rose
void mod_clear(color_t c);		// the whole screen one colour
void mod_light_full(void);		// the backlight and the key light at full (Flashlight)
int mod_net_on(void);			// Settings > Cable port is Network
int mod_net_up(void);			// the computer has an address (PPP up)
uint32_t mod_net_hits(void);		// requests served
void mod_net_enable(void);		// Cable port to Network
int mod_toast_on(void);			// a message is showing
void mod_open_tools(void);		// leaves for the Tools list
void mod_counter(int on);		// the receiver chip's frequency counter (Freq counter)
int mod_counter_read(uint32_t *r0d, uint32_t *r0e);	// its reading in 10 kHz steps (0 none) and the two raw registers
char *mod_put_freq(char *p, uint32_t hz, int decimals);	// 146520000 -> "146.5200"
void mod_tune_home(uint32_t hz);	// the VFO to hz and the home screen (the way the Freq counter's OK does it)
int mod_key_down(void);			// the key in hand, K_NONE for none
// Drawing and distances (aprs_ui.inc)
void mod_line(int x0, int y0, int x1, int y1, int w, color_t c);
uint32_t mod_hz(void);			// the frequency now, Hz
int mod_dbm(void);			// the signal on the channel, dBm
void mod_arc(int cx, int cy, int a, int r, int *x, int *y);	// a point on a gauge's arc (a: 0-1000), for the S-meter's needle
void mod_circle(int x, int y, int d, color_t c);	// a filled disc, x y its centre, d across
int mod_units(void);			// Settings: 0 metric, 1 nautical, 2 imperial
const char *mod_unit(int units);	// " km", " nm", " mi"
char *mod_put_dist(char *p, int32_t lat, int32_t lon);	// how far from you, "12.3 km" (1e-5 degrees)
// The APRS app, for a module inside it. A station is a number in aprs.h's stations[]
int mod_station(void);			// the chosen one (it can be past the last)
void mod_station_choose(int i);
void mod_station_card(void);		// opens its card; Back returns to the module
typedef struct { char call[8], full[10]; int32_t lat, lon; int emerg; } mod_stn_t;	// a station, for the land map's screen (lat 0x7FFFFFFF: no position)
int mod_nstations(void);
void mod_station_info(int i, mod_stn_t *s);
int mod_you(int32_t *lat, int32_t *lon);	// where you are (the GPS, else the last fix): 1 = known
int mod_gps_fix(void);
void mod_map_open(void);		// the land map's logic on the built-in area
const char *mod_map_name(void);
void mod_station_list(void);		// leaves the module for the list
// The quick menu
int mod_qm_slot(int i);			// Settings > Key 1-9 (0-8): its choice, 0 Default
void mod_do_action(int a);		// the home screen, then this key action
void mod_home(void);			// the home screen
int mod_knob(void);			// the key being handled is the channel knob
// Pick contact, Pick time slot / color code / RAN (and Next / Previous contact on the keys)
const char *cy_pos(void);		// "  2/5" on the home screen while a contact of the cycle is in use
void cy_step(int dir);			// Next contact (1) / Previous contact (-1)
void cy_pick_open(void);
void pk_open(int what);			// 0 time slot, 1 color code, 2 RAN
int mod_digital(void);			// radio_digital()
int mod_is_vfo(void);
int mod_rxg(void);			// the channel's receive list (0 none)
int mod_rxg_tgs(int l, uint32_t *tg);	// its talk groups (12 places), 1 when it is there
int mod_contacts_count(void);
int mod_contact(int i, uint32_t *id, int *priv, char *name13);	// 1 when read
uint32_t mod_tg_at(int kind, int k);	// the k-th named talk group of a kind (chans.h's TGN_), 0 none
const char *mod_tg_name(int kind, uint32_t v);
const char *mod_ct_name(uint32_t n);	// a name for a number in a receive list
int mod_dst_active(void);
int mod_dst_group(void);
void mod_dst_set(uint32_t id, int group);
void mod_dst_clear(void);
uint32_t mod_quick_tg(void);
void mod_chan_call(uint32_t id, int group);
int mod_quick_ran_get(void);
void mod_quick_ran(int r);
void mod_quick_tscc(int ts, int cc);
int mod_quick_tscc_active(void);
void mod_quick_clear(void);
int mod_ts(void);
int mod_cc(void);
void mod_open_app(int which);		// 0 Pick contact, 1 Pick time slot / color code / RAN
void mod_home_if(void);			// the home screen drawn again, if it shows
// Text (the line being typed is the firmware's: the Chats use it too)
typedef struct { const char *s; int mine; int st; uint32_t from; } mod_text_t;	// a text: its words, sent by you, its state (wxtext.h's WX_), the sender
int mod_rv_mode(void);			// the channel's mode (1 DMR)
int mod_text_syncs(uint32_t *syncs, uint32_t *good, uint32_t *bad);	// what the receiver made of what it heard (0: nothing)
int mod_text_n(void);			// the texts on this frequency or talk group
void mod_text_item(int i, mod_text_t *m);
int mod_text_wrap(const char *s, char *out);	// word wrap into up to 3 lines of 52, a bubble wide: how many
void mod_comp_draw(const char *empty);	// the line being typed
void mod_comp_tap(int d);		// a digit key, the phone way
void mod_comp_untap(void);
void mod_comp_set(const char *s);
int mod_quick_pos(void);	// the quick text "MY POSITION" into the compose line; 0: no GPS fix
int mod_comp_len(void);
void mod_comp_del(void);
int mod_text_send(void);		// sends the line; 1 when it went (the line is empty then)
const char *mod_tx_why(void);
// Channels and Zones
typedef struct { char name[17]; uint32_t rx; uint8_t digital; } mod_zc_t;	// a channel of a zone, as the list shows it
void channels_open(int z);		// the channels of zone z (the channel editor comes back here)
void channels_draw(void);
void zones_open(void);
int zones_typing(void);			// a zone's new name is being typed
void mod_zchan(int z, int i, mod_zc_t *c);
int mod_zcount(void);
int mod_zlen(int z);
const char *mod_zname(int z);
int mod_zmine(int z);			// one of your own zones
int mod_zcode(int z);			// an old radio zone (read only)
int mod_zone_shown(int z);		// the zones list shows it
int mod_cur_zone(void);
int mod_cur_index(void);
void mod_select(int z, int i);		// channel mode on zone z, channel i
int mod_zone_ch(int z);			// the zone is ticked (channel mode)
int mod_zone_ch_set(int z, int on);
int mod_zone_ch_count(void);
int mod_chan_skip(int z, int i);
int mod_chan_skip_set(int z, int i, int on);
int mod_prio(int *z, int *i);
void mod_set_prio(int z, int i);
int mod_prio_on(void);			// Settings: priority channel on
int mod_zone_delete(int z);
int mod_zone_copy(int z);
int mod_zone_new(const char *name);
int mod_zone_rename(int z, const char *name);
int mod_zones_n(void);			// the zones of yours
int mod_chan_move(int z, int from, int to);
int mod_chan_remove(int z, int i);
void mod_mem_delete(int i);
void mod_mem_rename(int i, const char *name);
int mod_offer(void);			// a channel shared to you is waiting
int mod_offer_save(void);		// saves it to Memories: 1 when done
const char *mod_share_chan(int z, int i);	// shares channel i over DMR: the message to show
char *mod_put_tone(char *p, uint16_t t);	// "Off", "88.5", "D023N"
char *mod_put_hex3(char *p, int v);
uint32_t mod_parse_mhz(const char *b);	// "14652" -> 146520000, "." the point
uint32_t mod_ct_last_caller(void);	// Contacts (src/rust/contacts.rs)
char *mod_put_who(char *p, uint32_t id);	// a contact's name, else the callsign from the ID database, else the ID
void mod_cr_row(int r, char *a, char *b);	// one of the radio's own settings, as a row
int mod_cr_toggle(int r, const char **msg);	// OK on it: 0 it is typed, 1 it stepped (draw, then the message), 2 refused (the message)
int mod_cr_pkey_is_id(void);
void mod_cr_dgid_clear(void);
void mod_cr_commit(int r, uint32_t v);
uint32_t mod_ct_own_tg(void);
uint32_t mod_ct_dst_tg(void);
void mod_ct_use_dmr(uint32_t id, int group, const char *name);
void mod_ct_use(int tab, uint32_t n);
void mod_ct_back_clear(void);
void mod_chat_with(uint32_t id, int group);
int mod_rxg_hear(int l);
int mod_rxg_toggle_hear(int l);
void mod_ct_card(const char *title, const char *big, const char *help, const char *keys);
void mod_ct_empty(const char *l1, const char *l2, const char *l3);
int mod_iddb_name(uint32_t id, char *out);
void mod_app_title(const char *t);
void mod_scan_info(char *line, char *name, uint32_t *hz, int *rx, int *scanning);
void mod_scan_key(int k);
void mod_icon_scan(int x, int y, color_t fg, color_t bg);
uint32_t mod_cb_hz(int i);
int mod_cb_region(void);
int mod_cb_is_fm(void);
void mod_cb_toggle(void);		// # on the CB list: AM <-> FM
void mod_cb_listen(uint32_t hz);
void mod_dual_lines(char *t1, char *t2, char *t3, int *b, int *on);
int mod_fit_line(int small, char *s, int w);
void mod_dual_key(int k);
int mod_talk_b(void);			// Talkaround on B (the DUAL app's # key): 1 on
void mod_icon_dual(int x, int y, color_t fg, color_t bg);
void mod_tone_start(void);
int mod_tone_signal(void);	// 1.8: the finder hears a signal
int mod_tone_poll(int ms, int *dbm);	// 1.8: every tick: 1 = draw again (the level in *dbm)
int mod_tone_found(char *t, int *windows);
int mod_tone_here(void);
int mod_level(void);
void mod_tone_ok(void);
void mod_tone_again(void);
void mod_tone_swap(void);
int mod_dtmf_send(const char *txt, int n);
int mod_text_fit(const font_t *f, int x, int y, const char *s, color_t fg, color_t bg, int right);
void mod_menu_list(int which, int sel);
const char *mod_menu_what(int which, int i);
void mod_menu_open(int which, int i);
uint32_t mod_track_every(void);
uint32_t mod_track_points(void);
int mod_track_fix(void);
int mod_track_here(void);
void mod_track_toggle(void);
int mod_track_clear(void);
typedef struct {	// what Tools > Radio check shows, read at one moment (mod_rc_get)
	int32_t section, chip_id, dbm, quiet, rssi_raw, tone_on, tone_rx;
	uint32_t noise, open, sub, sub_found, sub_n, sub_tail, ste_n;
	uint32_t flash_id, ids, zfound, cal_page, cal_rx, cal_txc;
	uint32_t reg0, reg1, reg2; int32_t dcs_c, dcs_inv; uint32_t hz10;
	uint32_t pa0, pa1, pa2;
	int32_t fm_chip; uint32_t rx_count, frames_ok, errors, sys_mhz, uart_div;
	int32_t p25mode; uint32_t dsp_load, p25_0, p25_1, p25_2; int32_t battery_raw;
	uint32_t hz, pll_fail; int32_t codec_ready; char codec[56];
	int32_t st; uint32_t ns; int32_t crash_magic; uint32_t crash_count, vec, pc, stack_low; int32_t stack_low_warn; uint32_t stack_free;
	uint32_t chunks, underruns; int32_t ds_dev;	// 1.8: the last digital transmission's slots (late of all) and the D-STAR deviation (1000 = untouched)
} mod_rc_t;
int mod_rc_dstar(void);	// 1.8: key 8: the D-STAR transmit deviation one step on; its new value
void mod_rc_get(mod_rc_t *r);
typedef struct {	// what Tools > DMR check shows, read at one moment (mod_dc_get)
	int32_t on, section, cc, ts, any, cc_auto, tx, bset, bset_kept, lvl, call_active, call_group;
	uint32_t def, use, voice, lc, term, fec, call_src, call_dst, call_cc;
	uint32_t phase, phase_bad, phase_now, rfmode, info, info_bad, err;
	uint32_t tk, sent, rfn, pa, pll_fail, restarts, stalls, stuck, stale, nosync, moves, sys_ints, ticks;
	int32_t cap_shown, cap_crc_bad, cap_ncsbk; uint32_t cap_n; uint8_t hdr[10], pkt[48], csbk[3][10];
} mod_dc_t;
void mod_dc_get(mod_dc_t *r);
void mod_dc_reset(void);		// OK: the counters from now
void mod_dc_clearcap(void);		// OK on the raw page
int mod_dc_key(int k, const char **toast);	// 5, 1, 3, 7, 9: 1 = draw again, then the toast (if any)
typedef struct {	// what the GPS app shows, read at one moment (mod_gv_get)
	int32_t gps_on, fix, mode, quality, used, in_view, nsat, sentences, had_fix, have_time, alt_ok, hdg_conf, good, units, dm, avg_n, error_m, hdop10, speed10;
	int32_t hour, minute, second, lat_e5, lon_e5, alt_dm, hdg10; uint32_t age_s;
	uint8_t prn[32], elev[32], snr[32], sys[32]; uint16_t az[32]; char loc[12];
} mod_gv_t;
void mod_gv_get(mod_gv_t *r);
int mod_gps_page(void);			// 0 the satellites, 1 the compass (nav.inc)
void mod_gps_flip(void);
int mod_gps_key(int k, const char **toast);	// OK units, # degrees / minutes, * GPS on / off: 1 = draw again, then the toast
void mod_nav_draw(int full);
void mod_nav_key(int k);
char *mod_put_speed(char *p, uint32_t kmh10);
typedef struct {	// what the Clock app shows, read at one moment (mod_ck_get)
	int32_t time_known, hours24, hour, minute, second, lt_day, lt_month, lt_year, wd, src, utc_h, utc_m, utc_s, gps_ready, confirm, rtc_read, rtc_date, rtc_h, rtc_m, rtc_s, rtc_y, rtc_mo, rtc_d;
	int32_t tm_mode, tm_run, tm_alarm, tm_ms_set; uint32_t age_s, tm_ms, tm_set, sw_ms, sw_run;
	char text[16], tz[12];
} mod_ck_t;
void mod_ck_get(mod_ck_t *r);
void mod_ck_rtc_read(void);		// the radio's clock read (on its page: when drawn whole, then each second)
void mod_ck_confirm(int on);		// Up: the radio's clock page
int mod_ck_rtc_key(int k, const char **toast);	// OK: set it from the GPS (the toast), Back: leave the page
int mod_ck_set_apply(const char *dig, int n);	// the time (4 digits) or time and date (10) typed: set; 0 not a time
int mod_ck_key(int k);			// the timer's and the stopwatch's keys, # between them (1: the screen is drawn whole)
typedef struct { int32_t kind, neg, nd, fresh; uint32_t val; } mod_ne_t;	// the number entry's start: kind 1 offset (kHz), 2 talk group, 3 UTC offset (hhmm), 4 APRS frequency (kHz), 5 talk group on this channel
void mod_ne_init(mod_ne_t *s);
int mod_ne_time(int *h, int *m, int *h24);	// the UTC time (1: there is one), and the 24 h setting
int mod_ne_ok(int kind, uint32_t val, int neg, int nd);	// OK: save it (the message is shown); 0: not saved, stay
void mod_ne_leave(int kind);		// back to Settings
typedef struct {	// what the P25 app shows, read at one moment (mod_p25_get)
	uint32_t gone, on, editing, tg_edit, nac_edit, nac_n, rx, hz, tx, nac_now, tg_now, id_now, trunking, tvoice, thz, cc_lost;
	uint32_t t_seen, t_sysid, t_site, oob, grants, phase2, t_enc, oob_hz, phase2_tg, tsbks, lockouts, system, filter_tg;
	uint32_t p_nac, lc_ok, group, tg, dst, src, es_ok, alg, prot, ldus, bad, dsp, encrypted, nlog, mode;
	char mode_name[16], tgline[56], logt[3][64];
} mod_p25_t;
void mod_p25_get(mod_p25_t *r);
int mod_p25_key(int k, const char **after);	// 0 nothing, 1 draw again, 2 draw whole; then the message in *after if any
int mod_p25_back(void);			// Back: out of a number being typed (1 draw again, 2 draw whole, 0 not for it)
typedef struct {	// what the Pager app shows (mod_pg_get)
	int32_t view, npages, ric, numeric, baud, ric_flex; char text[241], line1[80], line2[80]; int32_t line2_orange;
} mod_pg_t;
void mod_pg_get(mod_pg_t *r);
void mod_pg_open(void);			// tunes the pager frequency, the list
void mod_pg_list(void);			// the list set again (a page came in)
void mod_pg_empty(void);		// the empty list's card
int mod_pg_key(int k);			// 0 nothing, 1 the lines under the list drawn again, 2 the screen drawn again
int mod_pg_back(void);			// Back out of a page (1: the list drawn again)
typedef struct {	// what the WIRES-X app shows (mod_wx_get)
	int32_t view, n, rv_mode, seq, node_id, status, room; uint32_t room_in; char node[12], name[18];
} mod_wx_t;
void mod_wx_get(mod_wx_t *r);
void mod_wx_open(void);
void mod_wx_find_draw(void);	// 1.8: the room name typed (view 2)
void mod_wx_list_draw(void);		// the node's rooms (the list: still the firmware's)
void mod_wx_seen(void);			// the node's last answer is on the screen
int mod_wx_key(int k);			// 0 nothing, 1 draw again, 2 draw whole, 3 only the rooms' list
int mod_wx_back(void);			// Back: out of the list or a digit off (0: leaves the app)
int mod_wx_tick(int ms);		// the node's answers as they come (same codes)
int mod_rc_selftest(void);		// OK: the codec's self-test (1 when it ran: draw again)
int mod_tiny_h(void);
void mod_fit_item(gfx_item_t *it, char *buf, const font_t *f, int x, int y, const char *s, color_t fg, int right);
typedef struct { char a[40], b[72], c[20]; uint16_t col; } mod_we_row_t;
typedef struct {	// what the Weather app shows (mod_we_get)
	int32_t page, sel, detail, edit_n, listening, n, top, ncodes; char edit[8]; int16_t dbm[7]; int8_t seg[7]; uint32_t codes[4], hz[7];
	mod_we_row_t row[5];	// the alerts (a: what, b: when and where), or the APRS stations (a: call, b: its readings, c: how far)
	char d_name[48], d_org[48], d_when[32], d_area[72], d_by[48], listen[32]; uint16_t d_col;
} mod_we_t;
void mod_we_get(mod_we_t *r);
void mod_we_open(void);			// looks for the NOAA station, tunes it
int mod_we_key(int k);			// 0 nothing to draw, 1 the whole screen, 2 the page again, 3 the app was left
int mod_we_back(void);			// 1 the whole screen, 2 the page again, 0 Back leaves the app
extern const module_t weather_module;	// weather_app.c (C), or src/rust/weather.rs ("make WEATHER=c")
typedef struct {	// what the FM radio shows (mod_fm_get)
	int32_t on, chip, khz, n, list, sel, soft, ta, np, wait; char dig[5], freq[16];
	char pre[8][16]; uint16_t pre_col[8];	// the presets as "2  101.1", and their colours
	char status[96], a[80], b[80];		// "Stereo 38  A1B2", the station's name, its text (wait: a is the "waiting for RDS" note)
} mod_fm_t;
void mod_fm_get(mod_fm_t *r);
int mod_fm_key(int k);			// 0 nothing to draw, 1 draw again, 2 the whole screen over itself
int mod_fm_back(void);			// 1 draw again, 2 the whole screen over itself, 0 Back is not the module's
void mod_fit_dots(const font_t *f, char *s, int w);	// cut with dots to w
void mod_icon_fm(int x, int y, color_t fg, color_t bg);
extern const module_t fm_module;	// fm_app.c (C), or src/rust/fm.rs ("make FM=c"); draw(2) paints the RDS lines only
typedef struct {	// what Tools > VOR shows (mod_vor_get)
	int32_t page, have, pos, rx, in_band, far, st_col;	// st_col: 0 dim, 1 green, 2 orange
	char freq[24], id[8], dits[48], heard[16], st[48], l1[48], l2[48], l3[64];
} mod_vor_t;
void mod_vor_get(mod_vor_t *r);
int mod_vor_plan(int full);		// what to draw: 0 nothing, 1 the list (set), 2 the page whole, 3 the page's changing parts
void mod_vor_open(void);
int mod_vor_key(int k);			// 0 nothing to draw, 2 the page whole
int mod_vor_back(void);			// 1 the list (set) to draw, 0 Back leaves
extern const module_t vor_module;	// vor_app.c (C), or src/rust/vor.rs ("make VOR=c")
typedef struct {	// what the Satellites app shows (mod_sat_get)
	int32_t view, page, tuned, ready, tone, hint_orange, when, st_col;	// view: the satellite on screen (-1 the list); st_col: 0 orange, 1 green
	uint16_t azel_col, l1_col, l1r_col, age_col;
	char name[20], hint[48], st[40], azel[40], range[24], rate[24], rx[28], rx_shift[16], tx[28], tx_shift[16];
	char l1[40], l1r[24], l2[48], l2r[24], l3[48], l4[64], note[40], age[16];
} mod_sat_t;
void mod_sat_get(mod_sat_t *r);
void mod_sat_extra(int full);		// the sky and pointing pages (still the firmware's drawing)
void mod_sat_open(void);
void mod_sat_sort(void);
int mod_sat_back(void);			// Back out of a satellite to the list (1: draw it)
int mod_sat_plan(void);			// every second or so: 0 nothing, 1 the whole screen, 2 the satellite's lines
int mod_sat_key(int k);			// 0 nothing to draw, 1 the whole screen, 2 the satellite's lines
extern const module_t sat_module;	// sat_app.c (C), or src/rust/sat.rs ("make SAT=c")
typedef struct { int32_t sx, typing, busy; char status[80], line2[80]; } mod_sstv_t;	// what the SSTV page says (the picture comes by itself)
void mod_sstv_get(mod_sstv_t *r);
int mod_sstv_fresh(void);		// the page was just opened (1, once): the picture area too
typedef struct { int redo, orange; char name[24], secs[16], pic[24], call[10], msg[48]; } mod_sx_t;	// the SSTV send page: what it says (redo: the title and the preview are drawn again)
void mod_sx_get(mod_sx_t *r, int full);
void mod_sx_preview(void);
void mod_sstv_send_draw(void);		// the send page (sstvtx.inc: still the firmware's)
void mod_sstv_open(void);
int mod_sstv_key(int k);		// 1: the key was taken (the typed frequency, the send page); it draws the line under the picture itself
typedef struct { int32_t on, done; char l1[64], l2[64], l3[64]; } mod_ssdv_t;	// what the SSDV page says under the picture
void mod_ssdv_get(mod_ssdv_t *r);
int mod_ssdv_replay(void);		// the last picture again from flash (1 when there is one)
void mod_ssdv_start(void);		// the radio on the frequency, listening
int mod_ssdv_key(int k);		// 0 nothing to draw, 1 the lines under the picture, 2 the whole screen
void mod_status_bar(void);
extern const module_t sstv_module, ssdv_module;	// sstv_app.c (C), or src/rust/sstv.rs ("make SSTV=c")
typedef struct {	// what the Inbox shows (mod_inb_get)
	int32_t view, n, soft, no_app;	// view: the message on screen (-1 the list); no_app: a D-STAR or M17 one (# goes home)
	char type[16], from[48], when[16], text[56], pos[24], title[32];
} mod_inb_t;
void mod_inb_get(mod_inb_t *r);
typedef struct {	// Morse and the CW beacon (page 2): what the two pages say; the layout is the module's
	int page, wpm, n, show, row, mode, fox, arts, arts_in, arts_dcs, note_on;
	char txt[33], quiz[8], code[8];
	char val[5][24];	// the five rows' values
	char msg[72];		// what goes out (beacon, fox)
	char dcs[40], status[40], note[40];
} mod_mo_t;
void mod_mo_get(mod_mo_t *r);
typedef struct {	// the Call app: what the screens say (the part asked for: 1 the page, 2 the call screen, 3 one keypad key, 4 the number and its buttons, 5 the call's buttons, 6 its state, 7 the contacts' rows, 8 Recents)
	int part, arg, state, tab, hl, mute, hf, tx, rx, rings, secure, has_id, nrec, nct, top;
	uint32_t num, secs;
	char why[24], numtxt[12], sub[80], head[96], big[24];
	struct { char a[24], b[12]; } crow[4];
	struct { char a[48], b[40]; int kind; } rrow[4];
} mod_call_t;
void mod_call_get(mod_call_t *r, int part);
typedef struct {	// Reflectors: what the screen says (kind 0 a list under title and hint, 1 a card, 2 nothing to pick)
	int kind;
	char title[40], hint[56], app[24], label[32], big[40], l1[40], l2[40];
} mod_gw_t;
void mod_gw_get(mod_gw_t *r);
typedef struct {	// Chats: what the screen says (kind 0 a list under title and hint, 1 a chat's page, 2 the line that says where texts go)
	int kind, full, via_ok, n, scroll;
	char title[40], hint[60], name[40], via[80], to[40];
} mod_chat_t;
typedef struct { int mine, failed; const char *text; char label[56]; } mod_chat_item_t;
void mod_chat_get(mod_chat_t *r, int part);
void mod_chat_item(int j, mod_chat_item_t *m);
typedef struct {	// the APRS app: what the screen says (the part asked for: 14 the message banner, 15 the emergency banner, 16 a note's banner, 1 your callsign, 3 a station's card, 4 the messages (5 without their frame), 6 Setup, 7 typing, 8 the symbol grid, 9 the group (10 without its frame), 11 My beacon (12 without its frame), 13 the list)
	int part, full, sel, n, ncells, symn;
	unsigned short col;
	char a[88], b[88], c[88];
	struct { char lab[12], val[64]; unsigned short col; } bk[9];
	struct { int used, state; char call[12], det[48]; } gr[5];
	struct { char lab[10], val[64]; } ln[14];	// a station's card: its lines
	char sym_t, sym_c, txt[32];
} mod_aprs_t;
typedef struct { int kind, red; const char *text; char cap[56]; } mod_aprs_msg_t;	// one message: kind 0 yours, 1 to you, 2 a bulletin
void mod_aprs_msg(int i, mod_aprs_msg_t *m);
typedef struct {	// the APRS map: its numbers (have: a position to draw from; the rings as points; the stations to draw, the selected one last; what is selected)
	int have, team, n, shown, ranged, symn;
	short ring[2][33][2];
	char lab[24], sel[40];
	struct { short x, y; unsigned short col; char kind, cur, sym_t, sym_c; char call[8]; } st[16];	// kind 0 a dot, 1 its symbol, 2 its symbol on a disc
} mod_aprs_map_t;
void mod_aprs_map_get(mod_aprs_map_t *r);
void mod_icon_aprs_small(int x, int y, color_t fg, color_t bg);
void mod_aprs_get(mod_aprs_t *r, int part);
void mod_aprs_list(const char *title);		// the list's rows under a title (small), the firmware's own
int mod_aprs_sym(int x, int y, char t, char c, color_t bg);	// a station's symbol (0: it sent none)
void mod_aprs_sympair(int i, char *t, char *c);
void mod_circle_bg(int x, int y, int d, color_t c, color_t bg);
extern const module_t aprs_module;	// aprs_app.c (C), or src/rust/aprs.rs ("make APRS=c")
void mod_icon_phone(int x, int y, color_t fg, color_t bg);
void mod_icon_phone_small(int x, int y, color_t fg, color_t bg);
void mod_icon_contacts(int x, int y, color_t fg, color_t bg);
void mod_menu_line(color_t *row, int line, int height, int first, int last, int selected);
void mod_morse_key(int k);
int mod_inb_key(int k);			// 1: the screen drawn again (the list's own keys draw the rows)
int mod_inb_back(void);			// 1: out of a message, the list drawn again
const char *mod_msgs_prep(void);	// Messages: the list set; what the choice's row says
int mod_msgs_key(int k);
extern const module_t msgs_module, inbox_module, morse_module, call_module, gw_module, chats_module, games_module;
int mod_game_playing(void);	// a game is on (not its menu)
int mod_games_on(void);		// the Games app is the one on the screen	// msgs_app.c (C), or src/rust/msgs.rs ("make MSGS=c")
extern const module_t wiresx_module;	// wiresx_app.c (C), or src/rust/wiresx.rs ("make WIRESX=c")
extern const module_t pager_module;	// pager_app.c (C), or src/rust/pager.rs ("make PAGER=c")
extern const module_t p25_module;	// p25_app.c (C), or src/rust/p25.rs ("make P25=c")
extern const module_t nument_module;	// nument_app.c (C), or src/rust/nument.rs ("make NUMENT=c")
extern const module_t clock_module;	// clock_app.c (C), or src/rust/clock.rs ("make CLOCK=c")
extern const module_t gps_module;	// gps_app.c (C), or src/rust/gps.rs ("make GPS=c")
extern const module_t dmrchk_module;	// dmrchk_app.c (C), or src/rust/dmrchk.rs ("make DMRCHK=c")
extern const module_t radiochk_module;	// radiochk_app.c (C), or src/rust/radiochk.rs ("make RADIOCHK=c")
void mod_find_open(void);
const char *mod_find_query(void);
int mod_find_n(void);
void mod_find_row(int i, char *a, char *b);
int mod_list_h(void);
void mod_find_type(int k);
void mod_find_listen(int i);
int mod_find_back(void);
void mod_rpt_open(void);
int mod_rpt_detail(int i, char *t);
void mod_rpt_listen(int i);
void mod_open_ched(void);
void mod_list_clear(void);
int mod_mt_hit(int d);		// the same key again within a second
void mod_mt_note(int d);
uint16_t mod_ctcss(int i);
uint16_t mod_dcs(int i);
const char *mod_m17_refl(int i);
const char *mod_dstar_refl(int i);
void mod_ched_edit(int z, int i);	// the channel editor on it
void mod_ched_add(int z);		// ... on a new one after the chosen, from what the radio is on
void mod_open_find(void);
void mod_set_app_channels(void);	// the open app is Channels
void mod_list_icon(void (*f)(int i, int x, int y, color_t bg), int w);	// a picture at the left of each row
int mod_list_top(void);
void mod_list_set_sel(int i);
void mod_list_set_top(int t);
void mod_list_row(int i);		// one row drawn again
int mod_lrows(void);			// rows on the screen

// The shell's screens (the app grid and its dock, the power-on PIN, About): src/rust/launcher.rs, or its twin launcher_app.c ("make LAUNCHER=c")
void shell_draw(int part, int arg);	// 1 the app grid, 2 a page of tiles (arg: the page), 3 a tile (arg: its place; past the apps the dock's four), 4 the dock, 5 the PIN screen, 6 what changes as digits are typed, 7 About
typedef struct {	// what they say
	int part, arg, page, npages, nv, sel, cx, y, nb, isz, ism, th, pin_n, pin_new;
	unsigned short color;
	const unsigned char *ic;	// the tile's icon (big for an app, small for the dock's), IC_TOOLS and IC_RADIO for the PIN and About
	const unsigned char *ic2;
	char name[16], q[24], hint[24], s[5][48];
} mod_shell_t;
void mod_shell_get(mod_shell_t *r, int part, int arg);
void mod_icon_big(const unsigned char *ic, int x, int y, color_t fg, color_t bg);

// The list toolkit's drawing (lists_app.c, or src/rust/lists.rs ("make LISTS=c")): ui.c decides what goes where (the sizes, the cut texts, which row is chosen), this paints it.
typedef struct {	// part: 1 a list row, 2 a tall list row (Inbox, Pager), 3 the scroll bar, 4 the hint under a list, 5 a Settings row
	int part, y, i, r, sel, last, med, more, tx, wb, icon_w, icon_top, nosep, wt, h, th;
	int top, shown, n, two, had2, ax, ay, bx, by, small, isz;
	unsigned short nc, right, hc, tc, rc, bg, icol;
	const char *a, *b, *l1, *l2;
	const unsigned char *icon;
} mod_lists_t;
void lists_draw(const mod_lists_t *m);

// The classic home screen's parts (home_app.c, or src/rust/home.rs ("make HOME=c")): ui.c says what they show and in which colours, this lays them out.
typedef struct {	// part: 1 the name line, 2 the frequency (or the channel number being typed), 3 the row of pills, 4 the S-meter, 5 the line under it, 6 the zone card, 7 the side card (the other side, or the call heard), 8 the status bar, 9 a toast; the tile home screen's pieces: 10 seven-segment digits, 11 a chip, 12 a tile, 13 the call card
	int part, full, big, lv, tx, mic, blocked, dual;
	unsigned short c[8], col[4], ink[5];
	char s1[80], s2[48], s3[8], lab[4][12], sq2[12];
	const unsigned char *icon;
	int v[10];	// part 8, the status bar: the transmit lock, VOX (0 none, 1 listening, 2 sending), key lock, unread texts, missed calls, GPS on, GPS fix, signal level, battery %, a battery reading
	const unsigned char *ic[3];	// phone, message, GPS
	int nl, lf[3];	// part 7, the side card: its lines (medium type when lf)
	unsigned short lc[3];
	char line[3][64];
	int pk;	// part 4, the S-meter: the held peak's segment count (1.8, PR #218), 0 none
} mod_home_t;
int homescr_draw(const mod_home_t *m);	// 0, except for a toast (part 9: s1 its text, v[0] on the home screen, c[0] its colour, c[1] the text's, c[2] the background): how long it stays, in ms
