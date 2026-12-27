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
extern const font_t *const mod_tiny, *const mod_small, *const mod_med, *const mod_big;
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
void mod_station_list(void);		// leaves the module for the list
