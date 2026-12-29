// SPDX-License-Identifier: GPL-3.0-or-later
// Morse on P25, the whole way on the PC: mcw.c's tone, the transmitter (p25tx.c, the IMBE encoder), C4FM without noise,
// the receiver (fsk4.c, p25.c) and its IMBE decoder, then the sound is read back as Morse.
// Usage: mcw_p25_test            the checks (make test)
//        mcw_p25_test WPM TEXT out.raw   the received sound, 8 kHz 16-bit mono, to listen to
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "mcw.h"
#include "p25tx.h"
#include "p25.h"
#include "p25fec.h"
#include "imbe/typedef.h"
#include "imbe/imbe_state.h"

#include "mcw_read.h"
uint32_t board_ticks(void) { static uint32_t t; return t += 84; }
void voice_out(const int16_t *p) { hear(p); }
int voice_room(void) { return 1000; } void voice_idle_check(void) {}
int voice_room_frames(int frames) { (void)frames; return 1; }
uint32_t rf_rx_max(void) { return 0xFFFFFFFFu; }

static double c4fm[81];			// as p25_air_test.c: TIA-102.BAAA's pulse at 10 samples a symbol
static void c4fm_make(void)
{
	for (int k = 0; k <= 80; k++) { double t = (k - 40) / 48000.0, h = 0;
		for (double f = 0.25; f < 2880; f += 0.5) { double H = f < 1920 ? 1 : 0.5 * (1 + cos(M_PI * (f - 1920) / 960)), x = M_PI * f / 4800; h += H * x / sin(x) * cos(2 * M_PI * f * t) * 0.5; }
		c4fm[k] = h; }
	double a = 0; for (int k = 35; k <= 45; k++) a += (k == 35 || k == 45 ? 0.5 : 1) * c4fm[k];
	for (int k = 0; k <= 80; k++) c4fm[k] /= a / 10;
}
static void air(int dibit)		// one symbol to the receiver: the discriminator's output at 8 kHz
{
	static double h[8]; static int dec, on; static int16_t out[64];
	memmove(h, h + 1, 7 * sizeof h[0]);
	h[7] = (dibit == 1 ? 3 : dibit == 0 ? 1 : dibit == 2 ? -1 : -3) * 600.0;
	for (int s = 0; s < 10; s++) {
		double f = 0;
		for (int j = 0; j < 8; j++) { int i = s + (int)((3.5 - j) * 10) + 40; if (i >= 0 && i <= 80) f += h[j] * c4fm[i]; }
		if (++dec == 6) { dec = 0; out[on++] = (int16_t)(f * 4); if (on == 64) { p25_samples(out, 64); p25_poll(); on = 0; } }
	}
}
static int over(const char *text, int wpm, int stop_ms)	// one transmission; its length in ms
{
	p25tx_cfg_t c = { 0x054, 100, 2321234, 1, 2 };
	uint8_t ch[36]; int16_t pcm[80] = { 0 }; int r = 0, ms = 0, stopped = 0;
	nheard = 0; memset(&p25, 0, sizeof p25); p25_start(); imbe_init();
	for (int i = 0; i < 400; i++) air(rand() & 3);
	mcw_start(text, wpm, code, MCW_P25); p25tx_start(&c);
	while (r != 2 && ms < 110000) {
		for (int b = 0; b < 3; b++) p25tx_pcm(pcm, 80);
		p25tx_poll(); p25tx_poll();
		if (stop_ms && ms >= stop_ms) mcw_stop();
		if (mcw_done() && !stopped) { stopped = 1; p25tx_stop(); }
		ms += 30;
		if ((r = p25tx_chunk(ch))) for (int i = 0; i < 144; i++) air(ch[i >> 2] >> (6 - 2 * (i & 3)) & 3);
	}
	for (int i = 0; i < 1500; i++) air(rand() & 3);
	mcw_off();
	return r == 2 ? ms : -1;
}
int main(int argc, char **argv)
{
	int fails = 0; char got[400];
	fec_init(); c4fm_make();
	if (argc == 4) {
		int ms = over(argv[2], atoi(argv[1]), 0); read_back(atoi(argv[1]), got);
		FILE *f = fopen(argv[3], "wb"); if (!f) return 1;
		fwrite(heard, 2, (size_t)nheard, f); fclose(f);
		printf("%d ms on the air, %d ms heard, read back: \"%s\"\n", ms, nheard / 8, got); return 0;
	}
	const char *t = "CQ DE N0CALL 0123456789 PARIS K";
	for (int w = 5; w <= 30; w++) {
		int ms = over(t, w, 0); read_back(w, got);
		int ok = ms > 0 && !strcmp(got, t) && p25.nac == 0x054 && p25.tg == 100 && p25.src == 2321234; fails += !ok;
		printf("%s Morse on P25 at %2d wpm: \"%s\", NAC %03X TG %u ID %u, %d ms, worst length error %.0f %% of a dot\n", ok ? "ok  " : "FAIL", w, got, p25.nac, p25.tg, (unsigned)p25.src, ms, 100 * worst_on);
	}
	int ms = over(t, 15, 3000), ok = ms > 0 && ms < 4200; fails += !ok;
	printf("%s stopped after 3 s: the over ends by itself at %d ms\n", ok ? "ok  " : "FAIL", ms);
	return fails != 0;
}
