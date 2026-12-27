// SPDX-License-Identifier: GPL-3.0-or-later
// The main loop's stopwatch (src/looptime.c), on a fake clock: the bands, the longest time, what was running at a stop, the 't' answer.
#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include "looptime.h"
#include "board.h"
static uint32_t ticks, ms; static int app = -1;
uint32_t board_ticks(void) { return ticks; }
uint32_t millis(void) { return ms; }
int ui_app_open(void) { return app; }
static int fails;
#define CHECK(c, what) do { if (c) printf("ok   %s\n", what); else { printf("FAIL %s\n", what); fails++; } } while (0)
static void run(int part, uint32_t us) { lt_begin(part); ticks += us * (TICK_MS / 1000u); lt_end(); }
static uint32_t u32(const uint8_t *p) { uint32_t v; memcpy(&v, p, 4); return v; }
static uint16_t u16(const uint8_t *p) { uint16_t v; memcpy(&v, p, 2); return v; }
int main(void)
{
	uint8_t o[8 + 4 + LT_N * 16]; int n;
	lt_boot();
	run(LT_RADIO, 50); run(LT_RADIO, 500); run(LT_RADIO, 5000); run(LT_RADIO, 20000); run(LT_RADIO, 100000); run(LT_RADIO, 300000);
	ms = 123456; n = lt_report(o);
	CHECK(n == 12 + LT_N * 16, "the answer's length");
	CHECK(o[0] == 1 && o[1] == LT_N && o[2] == LT_BANDS, "version, parts, bands");
	const uint8_t *r = o + 12 + LT_RADIO * 16;
	CHECK(u32(r) == 300000, "the longest time is kept, in microseconds");
	int ok = 1; for (int b = 0; b < LT_BANDS; b++) ok &= u16(r + 4 + 2 * b) == 1;
	CHECK(ok, "each of the six bands counted once (50 us, 0.5, 5, 20, 100, 300 ms)");
	CHECK(u32(o + 8) == 123456, "the uptime");
	CHECK(o[6] == 0, "nothing is running between parts");
	// a part still running when the radio stops: the next run names it, with the app that was open
	app = 14; lt_begin(LT_UI);
	CHECK(lt_report(o) > 0 && o[6] == LT_UI + 1 && (int8_t)o[7] == 14, "while it runs: the part and the app are kept");
	lt_boot();					// (the restart: the log in RAM is kept, the counts start again)
	n = lt_report(o);
	CHECK(o[4] == LT_UI + 1 && (int8_t)o[5] == 14, "after the restart: the part and app it stopped in");
	CHECK(u32(o + 12 + LT_RADIO * 16) == 300000, "(this test keeps the counts: only the log is under test)");
	// an app number of Home and of another screen
	app = -2; lt_begin(LT_KEYS); lt_end(); lt_begin(LT_REST); lt_boot(); lt_report(o);
	CHECK(o[4] == LT_REST + 1 && (int8_t)o[5] == -2, "another screen is -2");
	// a clean stop: nothing named
	lt_boot(); lt_report(o);
	CHECK(o[4] == 0, "stopped between parts: none named");
	// the round is timed but is not a "running" part
	lt_begin(LT_ROUND); ticks += 12000u * (TICK_MS / 1000u); lt_round_end(); lt_report(o);
	CHECK(o[6] == 0 && u32(o + 12 + LT_ROUND * 16) == 12000 && u16(o + 12 + LT_ROUND * 16 + 4 + 2 * 3) == 1, "a round of 12 ms: longest 12000 us, in the 10-50 ms band, no part running");
	printf(fails ? "%d FAILED\n" : "looptime_test: all passed\n", fails); return fails != 0;
}
