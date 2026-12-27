// SPDX-License-Identifier: GPL-3.0-or-later
// WaveX DM-32: the main loop's stopwatch (looptime.h). All of it is out unless WAVEX_LOOPTIME.
#ifdef WAVEX_LOOPTIME
#include <stdint.h>
#include <string.h>
#include "looptime.h"
#include "board.h"
extern int ui_app_open(void);
typedef struct { uint32_t magic; uint8_t where, app; } lt_log_t;
#define LT_MAGIC 0x4C54A501u
static lt_log_t lt_log __attribute__((section(".noinit")));		// kept over a restart (crash, watchdog, X, power knob), lost at power-off
static uint8_t last_where, last_app;					// what the last run was doing when it stopped
static struct { uint32_t max; uint16_t band[LT_BANDS]; } st[LT_N];
static uint32_t t0[LT_N]; static int cur = -1;
void lt_boot(void)
{
	if (lt_log.magic == LT_MAGIC) { last_where = lt_log.where; last_app = lt_log.app; } else { last_where = 0; last_app = 0; }
	lt_log.magic = LT_MAGIC; lt_log.where = 0; lt_log.app = 0;
}
void lt_begin(int part)
{
	if (part == LT_ROUND) { t0[LT_ROUND] = board_ticks(); return; }		// the round holds the parts: it is only timed
	cur = part; t0[part] = board_ticks();
	lt_log.where = (uint8_t)(part + 1); lt_log.app = (uint8_t)ui_app_open();
}
static void count(int p)
{
	uint32_t d = board_ticks() - t0[p], us = d / (TICK_MS / 1000u);
	if (us > st[p].max) st[p].max = us;
	int b = us < 100 ? 0 : us < 1000 ? 1 : us < 10000 ? 2 : us < 50000 ? 3 : us < 250000 ? 4 : 5;
	if (st[p].band[b] < 65535) st[p].band[b]++;
}
void lt_end(void)
{
	if (cur < 0) return;
	count(cur); lt_log.where = 0; cur = -1;
}
void lt_round_end(void) { count(LT_ROUND); }
int lt_report(uint8_t *o)
{
	int n = 0;
	o[n++] = 1; o[n++] = LT_N; o[n++] = LT_BANDS; o[n++] = 0;
	o[n++] = last_where; o[n++] = last_app; o[n++] = lt_log.where; o[n++] = lt_log.app;
	uint32_t ms = millis(); memcpy(o + n, &ms, 4); n += 4;
	for (int p = 0; p < LT_N; p++) {
		memcpy(o + n, &st[p].max, 4); n += 4;
		for (int b = 0; b < LT_BANDS; b++) { memcpy(o + n, &st[p].band[b], 2); n += 2; }
	}
	return n;
}
#endif
