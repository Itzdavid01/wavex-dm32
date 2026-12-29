// SPDX-License-Identifier: GPL-3.0-or-later
// Morse on the other digital voice modes, on the PC. M17 and D-STAR the whole way: mcw.c's tone, the transmitter with its
// own voice coder, the air without noise, the receiver and its decoder, the sound read back as Morse. NXDN and YSF use the
// radio's AMBE+2 coder, which can't run here: what the coder is given is read back, and every frame of it must be sent.
// Usage: mcw_modes_test   or   mcw_modes_test m17|dstar WPM TEXT out.raw (8 kHz, 16 bit, mono)
#include <stdio.h>
#include <stdlib.h>
#include "mcw.h"
#include "m17.h"
#include "dstar.h"
#include "nxdntx.h"
#include "ysftx.h"
#include "codec.h"
#include "mcw_read.h"
uint32_t board_ticks(void) { static uint32_t t; return t += 84; }
void voice_out(const int16_t *p) { hear(p); }
int voice_room(void) { return 1000; } void voice_idle_check(void) {}
int voice_room_frames(int frames) { (void)frames; return 1; }
int codec_ready(void) { return 1; }
static int given;
void codec_encode(const int16_t *pcm, uint8_t *bits) { hear(pcm); given++; memset(bits, 0, 49); }
void codec_decode(const uint8_t *bits, int16_t *pcm) { (void)bits; memset(pcm, 0, 320); }
void p25tx_vw_begin(void) {}	// 1.7: YSF VW voice (p25tx.c), not tested here (DN is)
void p25tx_vw_frame(int16_t *pcm, uint8_t cw[18]) { (void)pcm; memset(cw, 0, 18); }
void p25tx_vw_silence(uint8_t cw[18]) { memset(cw, 0, 18); }

enum { M17, DSTAR, NXDN, NXDN96, YSF, MODES };
static const char *const name[MODES] = { "M17", "D-STAR", "NXDN", "NXDN96", "YSF" };
static void tx_start(int m)
{
	nxdntx_cfg_t n = { 1234, 31672, 1, 1, (uint8_t)(m == NXDN96) }; ysftx_cfg_t y; memset(&y, 0, sizeof y); memcpy(y.call, "N0CALL", 6);
	if (m == M17) m17tx_start("N0CALL", "@ALL", 0); else if (m == DSTAR) dstartx_start("N0CALL", "CQCQCQ", "TEST"); else if (m == YSF) ysftx_start(&y); else nxdntx_start(&n);
}
static void tx_pcm(int m, const int16_t *x, int n) { if (m == M17) m17tx_pcm(x, n); else if (m == DSTAR) dstartx_pcm(x, n); else if (m == YSF) ysftx_pcm(x, n); else nxdntx_pcm(x, n); }
static void tx_poll(int m) { if (m == M17) m17tx_poll(); else if (m == DSTAR) dstartx_poll(); else if (m == YSF) ysftx_poll(); else nxdntx_poll(); }
static void tx_stop(int m) { if (m == M17) m17tx_stop(); else if (m == DSTAR) dstartx_stop(); else if (m == YSF) ysftx_stop(); else nxdntx_stop(); }
static int tx_chunk(int m, uint8_t *c) { return m == M17 ? m17tx_chunk(c) : m == DSTAR ? dstartx_chunk(c) : m == YSF ? ysftx_chunk(c) : nxdntx_chunk(c); }

static double shape(int m, double x)	// a symbol's pulse, x symbols from its centre
{
	if (m == DSTAR) { double a = 2.668; return 0.5 * (erf(a * (x + 0.5)) - erf(a * (x - 0.5))); }	// GMSK, BT 0.5
	double a = 0.5; if (fabs(x) < 1e-6) return 1 - a + 4 * a / M_PI;			// M17: root raised cosine
	if (fabs(fabs(x) - 0.5) < 1e-6) return a / sqrt(2) * (1 + 2 / M_PI);
	return (sin(M_PI * x * (1 - a)) + 4 * a * x * cos(M_PI * x * (1 + a))) / (M_PI * x * (1 - 16 * a * a * x * x));
}
static uint8_t *sym; static int ns;
static int over(int m, const char *text, int wpm, int stop_ms)	// one transmission; its length in ms, -1 never ended
{
	uint8_t ch[36]; int16_t pcm[80] = { 0 }; int r = 0, ms = 0, stopped = 0;
	if (!sym) sym = malloc(4800 * 130);
	nheard = ns = given = 0;
	// (the same noise before every over: now and then noise looks like D-STAR's sync, the receiver holds on to it for
	// 1.7 s and the first letters are lost, as a voice's first words would be)
	srand(1);
	for (int i = 0; i < 600; i++) sym[ns++] = (uint8_t)(rand() & 1 ? 1 : 3);
	mcw_start(text, wpm, code, MCW_LEVEL); tx_start(m);
	while (r != 2 && ms < 110000) {
		for (int b = 0; b < 3; b++) tx_pcm(m, pcm, 80);
		for (int k = 0; k < 3; k++) tx_poll(m);
		if (stop_ms && ms >= stop_ms) mcw_stop();
		if (mcw_done() && !stopped) { stopped = 1; tx_stop(m); }
		ms += 30;
		if ((r = tx_chunk(m, ch))) for (int i = 0; i < 144; i++) sym[ns++] = ch[i >> 2] >> (6 - 2 * (i & 3)) & 3;
	}
	for (int i = 0; i < 1500; i++) sym[ns++] = (uint8_t)(rand() & 1 ? 1 : 3);
	mcw_off();
	if (m == M17 || m == DSTAR) {
		static const double lv[4] = { 1, 3, -1, -3 };
		static int16_t au[80]; int na = (int)((double)ns * 8000 / 4800);
		nheard = 0;
		if (m == M17) m17_start(); else dstar_start();
		for (int n = 0; n < na; n++) {
			double t = n * 0.6, v = 0; int k0 = (int)t;
			for (int k = k0 - 6; k <= k0 + 6; k++) if (k >= 0 && k < ns) v += lv[sym[k]] * shape(m, t - k);
			au[n % 80] = (int16_t)(v * (m == M17 ? 1800 : 1600));
			if (n % 80 == 79) { if (m == M17) { m17_samples(au, 80); m17_poll(); } else { dstar_samples(au, 80); dstar_poll(); } }
		}
	}
	return r == 2 ? ms : -1;
}
int main(int argc, char **argv)
{
	int fails = 0; char got[400]; const char *t = "CQ DE N0CALL 0123456789 PARIS K";
	if (argc == 5) {
		int m = !strcmp(argv[1], "m17") ? M17 : DSTAR, w = atoi(argv[2]), ms = over(m, argv[3], w, 0); read_back(w, got);
		FILE *f = fopen(argv[4], "wb"); if (!f) return 1;
		fwrite(heard, 2, (size_t)nheard, f); fclose(f);
		int pk = 0; for (int i = 0; i < nheard; i++) if (abs(heard[i]) > pk) pk = abs(heard[i]);
		printf("%s %2d wpm: %d ms on the air, %d ms heard, peak %d, read back: \"%s\"\n", name[m], w, ms, nheard / 8, pk, got); return 0;
	}
	for (int m = 0; m < MODES; m++) {
		int bad = 0; double worst = 0;
		for (int w = 5; w <= 30; w++) {
			int ms = over(m, t, w, 0); read_back(w, got); if (worst_on > worst) worst = worst_on;
			if (ms < 0 || strcmp(got, t)) { bad++; printf("     %s at %2d wpm: \"%s\", %d ms\n", name[m], w, got, ms); }
		}
		fails += !!bad;
		printf("%s Morse on %s, 5 to 30 wpm: %d of 26 speeds read back right%s, worst length error %.0f %% of a dot\n", bad ? "FAIL" : "ok  ", name[m], 26 - bad, m >= NXDN ? " (at the coder)" : "", 100 * worst);
		int ms = over(m, t, 15, 3000), ok = ms > 0 && ms < 4500; fails += !ok;
		printf("%s   stopped after 3 s: the over ends by itself at %d ms\n", ok ? "ok  " : "FAIL", ms);
	}
	return fails != 0;
}
