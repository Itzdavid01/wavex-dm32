// SPDX-License-Identifier: GPL-3.0-or-later
// WaveX DM-32: everything kept across power-off, in one block in the data flash
#pragma once
#include <stdint.h>

#define NMEM 64
typedef struct {
	char name[12];
	uint32_t rx, tx;
	uint16_t rx_tone, tx_tone;	// 0 none; CTCSS 0.1 Hz (1..3000); DCS: 0x8000 | octal code (0x4000 inverted)
	uint8_t wide, used;
} mem_t;

typedef struct {
	uint32_t magic;
	uint8_t v[24];			// the Settings rows' values (ui/preferences.h SET_*)
	uint8_t vfo, zone, idx, b_idx;
	uint32_t vfo_hz, fm_khz;
	mem_t mem[NMEM];		// your own channels (the Memories zone)
	char call[10];			// your callsign (APRS)
	uint8_t ssid, beacon;		// APRS SSID, beacon interval index
	uint32_t dmr_id;		// your DMR ID
	int32_t last_lat, last_lon;	// the last GPS fix (1e-5 degrees), 0x7FFFFFFF none yet
	// layout 5
	uint16_t nxdn_id, nxdn_tg;	// NXDN: your unit ID, the group you call (0: defaults)
	uint8_t nxdn_ran;
	uint8_t x[255];			// later settings: reserved, zero = default ([60..63]: the SSTV app's frequency)
	uint32_t check;
} saved_t;

extern saved_t saved;

// WaveX's own settings bytes, kept OUTSIDE saved_t (so upstream's layout and checksum stay exactly as they are, and a radio
// that goes to or from an upstream build keeps every upstream setting). They ride in the same flash record, after the
// save count, with a magic and a check of their own; an upstream build ignores them (and drops them at its next save).
// Before this (Test builds up to 940c539 / bdb5727) these lived inside saved.x, on bytes that upstream's rows and P25 systems
// use as well: settings.c wx_migrate_legacy() moves what can be told apart
#define WX_N 48
extern uint8_t wxs[WX_N];
void settings_wx_forget(void);		// x[4..15] was rewritten by the radio (P25 systems): the next sweep takes nothing from it
int settings_p25_sys(uint32_t h);	// a 4-byte group of x[4..19] is a P25 scan system (not a knob / key row mirror)
void settings_wx_sweep_keys(void);	// keys a CPS wrote at saved.x[4..15] (where P25 systems live) move to wxs[WXS_KEYS..]
enum {
	WXS_CID = 0,		// [0..8] Call sign ID: the GMRS call sign (5 bytes, "when" in the top 2 bits of [4]), your own (4 bytes)
	WXS_PITCH = 9,		// the Morse pitch (callid.h), low nibble steps, high nibble the Morse / Voice choice
	WXS_HEAR = 10,		// [10..11] Hear only, a bit a receive list (set = off)
	WXS_KEYS = 12,		// [12..23] the knob, P1, P2 and the quick menu's nine slots (Settings rows SET_KNOB..SET_QM9); 0xFF: never set
	WXS_MIG = 24,		// 1: the 1.7 move (migrate17.inc) is done
	WXS_LAY = 25,		// 1: this block has been through the layout move
	WXS_TXLOCK = 26,	// 1: the transmit lock is on (Settings > Transmit lock, the key action); 0 or anything else: off
	WXS_ZCARD = 27,		// 1: Settings > Display & sound > Zone name is Off (the Classic home card shows the zone over the channel name); 0: shown
	WXS_TALKB = 28		// 1: DUAL app > Talkaround on B is on (TX B talks on the receive frequency); 0 or anything else: off
};
void settings_load(void);		// from flash, or the defaults
void settings_dirty(void);		// something changed: saved a few seconds later
void settings_tick(uint32_t ms);
void settings_flush(void);		// now (power off)
int settings_state(uint32_t *count);	// -1 nothing saved since power-on, 1 the last save read back right, 0 it didn't; count: good saves
