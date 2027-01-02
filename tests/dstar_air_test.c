// Copyright (C) 2026 Manuel - EA7JRS. SPDX-License-Identifier: GPL-3.0-or-later
// D-STAR voice over the air, on the PC: a transmission made here (preamble, frame sync, header, then superframes of 21
// frames: 72 voice bits and 24 slow-data bits each), each voice frame's two Golay words carrying its number and a
// number made from it; GMSK (BT 0.5, +-1.2 kHz), white noise at a carrier-to-noise ratio in 6.25 kHz, then the radio's
// way: a channel filter, an FM discriminator, 3.4 kHz audio, 8 kHz; into the receiver (dstar.c). Counted: the frames
// whose words came out right (after the frame's own Golay decoding, as the vocoder gets them), and the frames the
// decoder took as good that were wrong (they would play as wrong sound). With noise alone: nothing heard.
// Usage: dstar_air_test [cn_db ...]   or   dstar_air_test -c (make test)
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <math.h>
#include "../src/dstar.h"
#include "../src/mbe/golay.h"		// (the Golay words as the transmitter makes them)
#include "../src/mbe/mbe2400.h"

int voice_room(void) { return 1; }
int voice_room_frames(int frames) { (void)frames; return 1; }
void voice_idle_check(void) {}
void voice_out(const int16_t *p) { (void)p; }
static uint32_t tk; uint32_t board_ticks(void) { return tk; }

#define NF 1050				// voice frames sent (50 superframes, 21 s)
static uint32_t d1_of(uint32_t k) { return (k * 2654435761u >> 20) & 0xFFF; }
static uint8_t got[NF]; static long right, wrong_good, seen;
static uint16_t f_d0(const uint16_t *b) { return (uint16_t)(((b[0] >> 1) & 63) << 6 | ((b[2] >> 2) & 15) << 2 | ((b[3] >> 7) & 3)); }
static uint16_t f_d1(const uint16_t *b) { return (uint16_t)(((b[3] >> 2) & 31) << 7 | ((b[4] >> 2) & 31) << 2 | ((b[5] >> 2) & 3)); }
void dstar_test_voice(const uint8_t *v)
{
	uint16_t b[MBE2400_FIELDS]; uint8_t e = mbe2400_frame_unpack(v, b);
	uint32_t d0 = f_d0(b), d1 = f_d1(b);
	int ok = d0 < NF && d1 == d1_of(d0);
	seen++;
	if (ok && !MBE2400_ERRS_BAD(e) && !got[d0]) { got[d0] = 1; right++; }
	if (!ok && !MBE2400_ERRS_BAD(e)) wrong_good++;
}

// the transmission, bit by bit (least significant bit of each byte first, as dstar.c sends)
static uint8_t *bits; static int nb;
static void bit(int b) { bits[nb++] = (uint8_t)b; }
static void bytes_lsb(const uint8_t *p, int n) { for (int i = 0; i < n; i++) bit((p[i >> 3] >> (i & 7)) & 1); }
static const uint8_t VW[12] = { 0, 2, 1, 0, 1, 0, 2, 1, 2, 1, 0, 2 }, VB[12] = { 2, 3, 3, 3, 1, 1, 2, 2, 0, 0, 0, 1 };
static uint32_t whit(uint32_t d0) { uint32_t x = d0 << 4, m = 0; for (int s = 23; s >= 0; s--) { x = (173u * x + 13849u) & 0xFFFFu; m |= (x >> 15) << s; } return m; }
static uint32_t g24(uint32_t d) { return fec_golay24_encode((uint16_t)d); }
static void make(void)
{
	nb = 0;
	for (int k = 0; k < 128; k++) bit(!(k & 1));
	for (int k = 14; k >= 0; k--) bit((0x7650 >> k) & 1);
	uint8_t h[41], air[83]; dstar_header_make(h, "N0CALL", "", "CQCQCQ", "DIRECT", "DIRECT"); dstar_header_encode(h, air); bytes_lsb(air, 660);
	static const uint8_t sync[3] = { 0x55, 0x2D, 0x16 };
	unsigned rnd = 7;
	for (uint32_t k = 0; k < NF; k++) {
		uint32_t w[3]; w[0] = g24(k); w[1] = g24(d1_of(k)) ^ whit(k); rnd = rnd * 1103515245u + 12345u; w[2] = (rnd >> 8) & 0xFFFFFF;
		uint8_t v[9] = { 0 };
		for (int a = 0; a < 72; a++) { int blk = a / 24, p = (a % 24) >> 1, hh = a & 1; v[a >> 3] |= (uint8_t)(((w[VW[p]] >> (8 - 4 * blk + VB[p] + 12 * hh)) & 1) << (a & 7)); }
		bytes_lsb(v, 72);
		uint8_t sd[3]; if (k % 21 == 0) memcpy(sd, sync, 3); else { sd[0] = 0x16; sd[1] = 0x29; sd[2] = 0xF5; }
		bytes_lsb(sd, 24);
	}
	static const uint8_t end[6] = { 0x55, 0x55, 0x55, 0x55, 0xC8, 0x7A };
	bytes_lsb(end, 48);
}

static double gauss(void) { double u = (rand() + 1.0) / (RAND_MAX + 2.0), v = (rand() + 1.0) / (RAND_MAX + 2.0); return sqrt(-2 * log(u)) * cos(2 * M_PI * v); }
typedef struct { int n; double h[257], zr[257], zi[257]; int p; } fir_t;
static void fir_make(fir_t *f, int n, double fc, double fs)
{
	f->n = n; f->p = 0; double s = 0;
	for (int i = 0; i < n; i++) { double t = i - (n - 1) / 2.0, x = 2 * fc / fs;
		f->h[i] = (t == 0 ? x : sin(M_PI * x * t) / (M_PI * t)) * (0.54 - 0.46 * cos(2 * M_PI * i / (n - 1))); s += f->h[i]; }
	for (int i = 0; i < n; i++) f->h[i] /= s;
	memset(f->zr, 0, sizeof f->zr); memset(f->zi, 0, sizeof f->zi);
}
static void fir_run(fir_t *f, double *re, double *im)
{
	f->zr[f->p] = *re; f->zi[f->p] = im ? *im : 0;
	double a = 0, b = 0; int k = f->p;
	for (int i = 0; i < f->n; i++) { a += f->h[i] * f->zr[k]; b += f->h[i] * f->zi[k]; if (--k < 0) k = f->n - 1; }
	if (++f->p >= f->n) f->p = 0;
	*re = a; if (im) *im = b;
}
static int noise_only, skip_bits;	// skip_bits: the receiver joins that far in (no header, no first sync)
static double run(double cn_db, int seed, int quiet)
{
	srand(seed);
	const double fs = 48000, rs = 4800, dev = 1200, bw = 3125, bt = 0.5;
	double noise = sqrt(pow(10, -cn_db / 10) * fs / (2 * bw) / 2), ph = 0, lr = 1, li = 0;
	double sg = sqrt(log(2)) / (2 * M_PI * bt);		// the Gaussian filter's spread, in symbols
	fir_t ch, au; fir_make(&ch, 129, bw, fs); fir_make(&au, 97, 3400, fs);
	memset(got, 0, sizeof got); right = wrong_good = seen = 0;
	dstar_start();
	int16_t out[80]; int on = 0, dec = 0, total = (int)(nb * fs / rs) + 4800;
	for (int n = 0; n < total; n++) {
		double t = n * rs / fs, f = 0; int k0 = (int)t;
		for (int k = k0 - 4; k <= k0 + 4; k++) {	// each bit's +-1 rectangle through the Gaussian filter
			if (k < skip_bits || k >= nb) continue;
			double a = (t - k - 0.5) / (sqrt(2) * sg), b = (t - k + 0.5) / (sqrt(2) * sg);
			f += (bits[k] ? 1 : -1) * 0.5 * (erf(b) - erf(a));
		}
		ph += 2 * M_PI * f * dev / fs;
		double re = noise_only ? 0 : cos(ph), im = noise_only ? 0 : sin(ph);
		re += noise_only ? gauss() : noise * gauss(); im += noise_only ? gauss() : noise * gauss();
		fir_run(&ch, &re, &im);
		double d = atan2(im * lr - re * li, re * lr + im * li) * fs / (2 * M_PI); lr = re; li = im;
		fir_run(&au, &d, 0);
		if (++dec == 6) { dec = 0; double v = d * 6; out[on++] = (int16_t)(v > 32767 ? 32767 : v < -32768 ? -32768 : v);
			if (on == 80) { dstar_samples(out, on); tk += 840000; dstar_poll(); on = 0; } }
	}
	double pct = 100.0 * right / NF;
	if (!quiet) printf("  D-STAR  C/N %5.1f dB: voice frames right %4ld of %d (%5.1f %%), wrong ones taken as good %ld (of %ld heard), radio header %s\n", cn_db, right, NF, pct, wrong_good, seen, dstar.rf_headers ? dstar.my : "-");
	return pct;
}
int main(int argc, char **argv)
{
	bits = malloc(200000); make();
	if (argc > 1 && !strcmp(argv[1], "-c")) {
		int fails = 0;
		// (before the sync every third chunk: a superframe whose sync was missed lost the lock; 7 dB 63 %, 5 dB 36 %)
		// (EA7JRS: with the radio header read at the start, the first superframe plays: 98.6 % clean before)
		double c = run(30, 101, 0); if (c < 100 || dstar.rf_headers != 1 || strcmp(dstar.my, "N0CALL")) { printf("FAIL clean: %.1f %% (under 100 %%), radio header %u '%s'\n", c, (unsigned)dstar.rf_headers, dstar.my); fails++; }
		skip_bits = 128 + 15 + 660 + 96 * 30;		// joined in the middle: no header there, as before
		double j = run(30, 106, 0); skip_bits = 0;
		if (j < 90 || dstar.rf_headers) { printf("FAIL joined late: %.1f %% (under 90 %%), radio headers %u (0 wanted)\n", j, (unsigned)dstar.rf_headers); fails++; }
		double a = run(7, 102, 0); long wa = wrong_good;
		if (a < 95 || wa > 8) { printf("FAIL C/N 7 dB: %.1f %% (under 95 %%), %ld wrong taken as good (over 8)\n", a, wa); fails++; }
		double b = (run(5, 103, 0) + run(5, 105, 0) + run(5, 107, 0)) / 3;
		if (b < 75) { printf("FAIL C/N 5 dB: %.1f %% on average (under 75 %%)\n", b); fails++; }
		noise_only = 1; run(0, 104, 1); noise_only = 0;
		printf("  noise alone, %d s: %ld voice frames heard\n", NF / 50, seen);
		if (seen) { printf("FAIL noise alone: %ld frames heard (a sync from noise taken)\n", seen); fails++; }
		printf("%d failed\n", fails);
		return fails != 0;
	}
	if (argc <= 1) for (double c = 3; c <= 11; c += 1) run(c, 100 + (int)c, 0);
	for (int i = 1; i < argc; i++) run(atof(argv[i]), 100 + i, 0);
	return 0;
}
