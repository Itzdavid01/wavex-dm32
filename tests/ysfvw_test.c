// SPDX-License-Identifier: GPL-3.0-or-later
// 1.7: YSF VW over the air (symbols, FICH, DCH and interleave): our VW transmission as Yaesu radios send it
// (RadioFoundry's ysf-air.md 8.3: header FN 0 / FT 0, the CSD3 frame FN 0 / FT 1, FN 1 / FT 1, then FN 0 / FT 0, the
// terminator), read back by ysf.c: VW (DT 3) every frame, the callsign from the header, CSD3 a good 160-bit unit in
// payload bits 0-359 with 72 zero bits after it, and every full-rate code word back in order, bit for bit. The code
// words are numbered patterns here: p25tx.c makes the real ones (P25's, checked on air)
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "../src/ysf.c"
#include "../src/ysftx.h"
int voice_room(void) { return 1; }
int voice_room_frames(int frames) { (void)frames; return 1; }
void voice_out(const int16_t *p) { (void)p; }
void voice_idle_check(void) {}
void codec_decode(const uint8_t *bits, int16_t *pcm) { (void)bits; memset(pcm, 0, 320); }
void imbe_init(void) {}
void imbe_decode(int16_t *v, int16_t *pcm) { (void)v; memset(pcm, 0, 320); }
static uint8_t got[200][144]; static int ngot;
int p25_codeword_vector(const uint8_t *cw, int16_t *v, int *e0) { if (ngot < 200) memcpy(got[ngot], cw, 144); ngot++; memset(v, 0, 16); *e0 = 0; return 0; }
int p25_codeword_vector_soft(const uint8_t *cw, const uint8_t *r, int16_t *v, int *e0) { (void)r; return p25_codeword_vector(cw, v, e0); }
const uint8_t *fsk4_rel_of(const int8_t *s) { (void)s; return 0; }
void fsk4_start(const fsk4_cfg_t *c) { (void)c; }
void fsk4_samples(const int16_t *x, int n) { (void)x; (void)n; }
int fsk4_locked(void) { return 1; }
int codec_ready(void) { return 1; }
static int dn_enc;
void codec_encode(const int16_t *pcm, uint8_t *bits) { (void)pcm; memset(bits, 0, 49); dn_enc++; }
// the full-rate code words: numbered patterns
static uint8_t sent[200][18]; static int nsent, began;
void p25tx_vw_begin(void) { began++; }
void p25tx_vw_frame(int16_t *pcm, uint8_t cw[18]) { (void)pcm; for (int i = 0; i < 18; i++) cw[i] = (uint8_t)(nsent * 37 + i * 11 + 5); if (nsent < 200) memcpy(sent[nsent], cw, 18); nsent++; }
void p25tx_vw_silence(uint8_t cw[18]) { memset(cw, 0xA5, 18); }

static const int8_t sym[4] = { 1, 3, -1, -3 };
static int8_t air[200000]; static int nair;
static int fails, n;
static void check(const char *what, int ok) { n++; printf("%s %s\n", ok ? "ok  " : "FAIL", what); if (!ok) fails++; }
static int take(int chunks)	// the physical layer's pace: 144 symbols a 30 ms slot
{
	uint8_t o[36]; int r = 0;
	for (int k = 0; k < chunks && (r = ysftx_chunk(o)) != 0; k++) { for (int i = 0; i < 144 && nair < (int)sizeof air; i++) air[nair++] = sym[(o[i >> 2] >> (6 - 2 * (i & 3))) & 3]; if (r == 2) return 2; }
	return r;
}
int main(void)
{
	ysf_start();
	ysftx_cfg_t c; memset(&c, 0, sizeof c); strcpy(c.call, "N0CALL"); c.dgid = 0; c.vw = 1; c.gps = 1;
	ysftx_start(&c);
	static int16_t pcm[160];
	int frames = 0;
	for (int t = 0; t < 600; t++) {			// 2 s of speech, 20 ms at a time; two slots go every 60 ms
		if (t < 100) { ysftx_pcm(pcm, 160); }
		if (t == 100) ysftx_stop();
		ysftx_poll();
		if (t % 3 == 2 && take(2) == 2) break;
	}
	check("VW: the encoder started, no DN encoding", began == 1 && dn_enc == 0);
	// the air: 240 symbols of preamble, then frames of 480
	check("VW: preamble then whole frames", nair > 240 && (nair - 240) % 480 < 144);
	int nfr = (nair - 240) / 480, fnft[64][3], dts = 0, voiced = 0; char d0[100];
	char src[11] = "";
	for (int f = 0; f < nfr && f < 64; f++) {
		const int8_t *s = air + 240 + 480 * f;
		frame(s, 480);
		fnft[f][0] = ysf.fi; fnft[f][1] = ysf.fn; fnft[f][2] = ysf.ft;
		if (ysf.dt == 3) dts++;
		if (f == 0) strcpy(src, ysf.src);
		frames++;
		if (f == 1) {				// the CSD3 frame: payload bits 0-359 one 160-bit unit, then 72 zero bits
			static uint8_t b[120]; memset(b, 0, sizeof b);
			for (int k = 0; k < 480; k++) b[k >> 2] |= (uint8_t)(dibit(s[k]) << (6 - 2 * (k & 3)));
			uint8_t d[20]; int ok = dch(b + 30, 20, 1, d), sp = 1, z = 1;
			for (int i = 0; i < 20; i++) if (d[i] != ' ') sp = 0;
			for (int i = 45; i < 54; i++) if (b[30 + i]) z = 0;
			check("VW: CSD3 in payload bits 0-359 decodes (CRC good), four radio IDs of spaces", ok && sp);
			check("VW: 72 zero bits after CSD3", z);
		}
		for (int k = 0; k < 5; k++) ysf_poll();	// (the voice queue drained as the speaker would)
		voiced = ngot;
	}
	snprintf(d0, sizeof d0, "VW: every frame FICH good, DT 3 (%d of %d)", dts, nfr);
	check(d0, dts == nfr && nfr >= 22);
	check("VW: the callsign from the header", !strcmp(src, "N0CALL"));
	int seq = fnft[0][0] == 0 && fnft[0][1] == 0 && fnft[0][2] == 0
		&& fnft[1][0] == 1 && fnft[1][1] == 0 && fnft[1][2] == 1
		&& fnft[2][0] == 1 && fnft[2][1] == 1 && fnft[2][2] == 1;
	for (int f = 3; f < nfr - 1; f++) if (fnft[f][0] != 1 || fnft[f][1] != 0 || fnft[f][2] != 0) seq = 0;
	if (fnft[nfr - 1][0] != 2 || fnft[nfr - 1][1] != 0 || fnft[nfr - 1][2] != 0) seq = 0;
	char d[160]; snprintf(d, sizeof d, "VW: header 0/0, CSD3 frame 0/1, then 1/1, then 0/0, terminator 0/0 (%d frames: %d/%d %d/%d %d/%d %d/%d ... last FI %d)", nfr,
		fnft[0][1], fnft[0][2], fnft[1][1], fnft[1][2], fnft[2][1], fnft[2][2], fnft[3][1], fnft[3][2], fnft[nfr - 1][0]);
	check(d, seq);
	// every code word back: 2 in the CSD3 frame, 5 in each after it
	int same = voiced >= 100, k;
	for (k = 0; k < 100 && k < voiced; k++) for (int i = 0; i < 144; i++) if (got[k][i] != ((sent[k][i >> 3] >> (7 - (i & 7))) & 1)) same = 0;
	snprintf(d, sizeof d, "VW: all %d code words back in order, bit for bit (%d sent, %d heard)", 100, nsent, voiced);
	check(d, same && nsent == 100);
	// DN still as before: the mic chain and the AMBE encoder, the header DT 2
	ysf_start(); nair = 0; ngot = 0; dn_enc = 0;
	c.vw = 0; c.gps = 0; ysftx_start(&c);
	for (int t = 0; t < 300; t++) { if (t < 20) ysftx_pcm(pcm, 160); if (t == 20) ysftx_stop(); ysftx_poll(); if (t % 3 == 2 && take(2) == 2) break; }
	frame(air + 240, 480);
	int hdt = ysf.dt, hft = ysf.ft;
	frame(air + 240 + 480, 480);
	check("DN: header DT 2 FT 7, voice DT 2, the AMBE encoder ran", hdt == 2 && hft == 7 && ysf.dt == 2 && dn_enc == 20);
	printf(fails ? "FAILED: %d of %d\n" : "all %d checks passed\n", fails ? fails : n, n);
	return fails != 0;
}
