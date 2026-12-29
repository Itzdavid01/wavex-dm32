// SPDX-License-Identifier: GPL-3.0-or-later
// 1.7: YSF DG-ID on receive: a channel with DG-ID RX n plays only calls sent with DG-ID n (00 / open: all).
// (from ysfvw_test.c) 1.7: YSF VW over the air (symbols, FICH, DCH and interleave): our VW transmission as Yaesu radios send it
// (RadioFoundry's ysf-air.md 8.3: header FN 0 / FT 0, the CSD3 frame FN 0 / FT 1, FN 1 / FT 1, then FN 0 / FT 0, the
// terminator), read back by ysf.c: VW (DT 3) every frame, the callsign from the header, CSD3 a good 160-bit unit in
// payload bits 0-359 with 72 zero bits after it, and every full-rate code word back in order, bit for bit. The code
// words are numbered patterns here: p25tx.c makes the real ones (P25's, checked on air)
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "../src/ysf.c"
#include "../src/ysftx.h"
int (*voice_gate)(void);
static int rx_dgid;
static int gate(void) { return !rx_dgid || ysf.dgid == rx_dgid; }	/* radio.c dv_gate_fn, case 6 */
int voice_room(void) { return 1; }
int voice_room_frames(int frames) { (void)frames; return 1; }
static int outs;
void voice_out(const int16_t *p) { (void)p; outs++; }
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
static int take(int chunks)
{
	uint8_t o[36]; int r = 0;
	for (int k = 0; k < chunks && (r = ysftx_chunk(o)) != 0; k++) { for (int i = 0; i < 144 && nair < (int)sizeof air; i++) air[nair++] = sym[(o[i >> 2] >> (6 - 2 * (i & 3))) & 3]; if (r == 2) break; }
	return r;
}
static void send(int dgid, int vw)
{
	ysftx_cfg_t c; memset(&c, 0, sizeof c); strcpy(c.call, "N0CALL"); c.dgid = (uint8_t)dgid; c.vw = (uint8_t)vw;
	static int16_t pcm[160];
	nair = 0; ysftx_start(&c);
	for (int t = 0; t < 600; t++) { if (t < 100) ysftx_pcm(pcm, 160); if (t == 100) ysftx_stop(); ysftx_poll(); if (t % 3 == 2 && take(2) == 2) break; }
}
static int hear(int rx, int *heard_dgid)	// voice frames played by a receiver whose channel has DG-ID RX rx
{
	ysf_start(); rx_dgid = rx; outs = 0;
	int nfr = (nair - 240) / 480;
	for (int f = 0; f < nfr; f++) { frame(air + 240 + 480 * f, 480); if (f == 1) *heard_dgid = ysf.dgid; for (int k = 0; k < 5; k++) ysf_poll(); }
	return outs;
}
int main(void)
{
	voice_gate = gate;
	char d[120]; int dg = -1, o;
	for (int vw = 0; vw < 2; vw++) {
		const char *m = vw ? "VW" : "DN";
		send(15, vw);
		o = hear(12, &dg); snprintf(d, sizeof d, "%s: sent DG-ID 15, heard as %d; RX DG-ID 12 plays nothing (%d frames)", m, dg, o); check(d, dg == 15 && o == 0);
		o = hear(15, &dg); snprintf(d, sizeof d, "%s: RX DG-ID 15 plays it (%d frames)", m, o); check(d, o > 50);
		o = hear(0, &dg); snprintf(d, sizeof d, "%s: RX open (00) plays it (%d frames)", m, o); check(d, o > 50);
		send(12, vw);
		o = hear(15, &dg); snprintf(d, sizeof d, "%s: sent DG-ID 12; RX DG-ID 15 plays nothing (%d frames)", m, o); check(d, dg == 12 && o == 0);
	}
	printf(fails ? "FAILED: %d of %d\n" : "all %d checks passed\n", fails ? fails : n, n);
	return fails != 0;
}
