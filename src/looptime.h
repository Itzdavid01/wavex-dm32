// SPDX-License-Identifier: GPL-3.0-or-later
// WaveX DM-32: a stopwatch for the main loop (build switch WAVEX_LOOPTIME; without it nothing of this is in the firmware).
// For each part of the loop: the longest time it took and how many rounds fell in each time band. And one more thing the
// firmware keeps over a restart, like the crash log: which part was running, and which app was open, when the radio last
// stopped, so a crash or a freeze can be named. Read over the cable with 't' (read only).
#pragma once
#include <stdint.h>
#ifdef WAVEX_LOOPTIME
enum { LT_GPS_POLL, LT_PORT_POLL, LT_GPS_TICK, LT_RADIO, LT_UI, LT_BATT, LT_SETTINGS, LT_KEYS, LT_REST, LT_ROUND, LT_N };
#define LT_BANDS 6			// under 0.1 ms, 1 ms, 10 ms, 50 ms, 250 ms, and 250 ms or more
void lt_begin(int part);		// a part starts (and the app open now is noted)
void lt_end(void);
void lt_round_end(void);		// the round (everything past the 10 ms gate) ended			// it ended: the time is counted; nothing is "running" any more
void lt_boot(void);			// once at start: keeps what the last run was doing when it stopped, then starts clean
int lt_report(uint8_t *o);		// the answer to 't' (one frame, below)
#define LT_B(p) lt_begin(p)
#define LT_E() lt_end()
#define LT_RE() lt_round_end()
#else
#define LT_B(p) ((void)0)
#define LT_E() ((void)0)
#define LT_RE() ((void)0)
#endif
// 't' answer: [0] 1 (this layout), [1] LT_N, [2] LT_BANDS, [3] 0, then the part that was running at the last stop + 1 (0: none) and the app open
// then (-1 Home, -2 another screen, else the app number; one byte each), the part and app now, the uptime in ms (u32), then for each part:
// the longest time in microseconds (u32), then LT_BANDS counts (u16 each, stopping at 65535).
