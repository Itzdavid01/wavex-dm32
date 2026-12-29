// host test: fsk4_idle (upstream 1.8, #213): with the channel marked empty the demodulator does not hunt for a sync; marked busy it finds the frames.
// A made-up 4FSK stream at 2400 symbols/s (sps 10 at 24 kHz), sent at 8 kHz as the receive tap gives it.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../src/fsk4.h"
static int frames;
static void got(const int8_t *sym, int n) { (void)sym; (void)n; frames++; }
static const int8_t lv[4] = { -3, -1, 1, 3 };
static int8_t sync_[24];
static int16_t pcm[8000 * 3]; static int npcm;
static void make(void)		// 30 frames of 24 sync + 48 data symbols, a quiet gap of 40 symbols before each; low-passed a little
{
	static int8_t sym[30 * (40 + 72)]; int n = 0; srand(5);
	for (int f = 0; f < 30; f++) { for (int i = 0; i < 40; i++) sym[n++] = 0; for (int i = 0; i < 24; i++) sym[n++] = sync_[i]; for (int i = 0; i < 48; i++) sym[n++] = lv[rand() & 3]; }
	double prev = 0; npcm = 0;
	for (int k = 0; (double)k * 2400.0 / 8000.0 < n && npcm < (int)(sizeof pcm / sizeof pcm[0]); k++) {
		double v = 2800.0 * sym[(int)((double)k * 2400.0 / 8000.0)]; prev += 0.55 * (v - prev); pcm[npcm++] = (int16_t)prev;
	}
}
static fsk4_cfg_t cfg;
static int run(int idle)
{
	frames = 0; fsk4_syncs = 0; fsk4_start(&cfg); fsk4_idle(idle);
	for (int i = 0; i + 80 <= npcm; i += 80) fsk4_samples(pcm + i, 80);
	return frames;
}
int main(void)
{
	for (int i = 0; i < 24; i++) sync_[i] = (int8_t)((i * 7 + 3) % 5 < 2 ? 3 : -3);
	sync_[3] = 3; sync_[9] = -3; sync_[14] = 3;
	cfg.sps = 10; cfg.sync = sync_; cfg.nsync = 24; cfg.frame_syms = 72; cfg.frame = got;
	make();
	int busy = run(0), idle = run(1), again = run(0); int fails = 0;
	if (busy < 5) { printf("FAIL busy channel: only %d frames found (the stream should lock)\n", busy); fails++; }
	if (idle != 0) { printf("FAIL idle channel: %d frames found, the hunt should be off\n", idle); fails++; }
	if (again != busy) { printf("FAIL fsk4_start did not clear idle: %d frames the third time, %d the first\n", again, busy); fails++; }
	if (!fails) printf("ok: fsk4_idle: %d frames on a busy channel, none on an empty one, and fsk4_start clears it\n", busy);
	return fails != 0;
}
