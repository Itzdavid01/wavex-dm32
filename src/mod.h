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
extern const font_t *const mod_tiny, *const mod_small, *const mod_med, *const mod_big, *const mod_freq;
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
void mod_icon_dual(int x, int y, color_t fg, color_t bg);
void mod_tone_start(void);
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
