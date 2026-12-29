// SPDX-License-Identifier: GPL-3.0-or-later
// dPMR (1.7): dpmrtx -> the physical layer's pace (a 144-symbol chunk every 30 ms, two idle slots first, idle where
// none is ready) -> 8 kHz audio -> the receiver (fsk4, dpmr.c). Checked: the transmission's layout against ETSI TS
// 102 658 (the header frame, whole superframes with frame numbers 0-3, FS2 / the channel code, the end frame), no
// underruns, the mic through the limiter (+12 dB); at the receiver the header (both IDs at once, the colour code),
// every voice frame in order, the IDs from the superframes, the end frame (the call ends at once). Then: an all call
// shaped as a dPMR radio sends it, upside down, a call heard from its middle (no header: the IDs from the
// superframes), colour code 28 (one symbol from FS3: no false end), two overs back to back, a weak signal, sixty weak
// calls with random IDs and colour codes (each one's header, IDs and end), and a minute of noise, which must start no
// call.
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <math.h>
#include "../src/dpmr.h"
#include "../src/dpmrtx.h"
#include "../src/dpmrfec.h"
#include "../src/fsk4.h"
#include "../src/codec.h"
#include "../src/ambe.h"

// the codec, as a made-up one: each 20 ms frame a different 49-bit pattern; what the receiver plays is logged
#define NLOG 2000
static uint8_t enc_log[NLOG][49], dec_log[NLOG][49];
static int enc_n, dec_n, vout, enc_peak, mic_level;
int codec_ready(void) { return 1; }
void codec_encode(const int16_t pcm[CODEC_FRAME], uint8_t bits[49])
{
	for (int i = 0; i < CODEC_FRAME; i++) { int a = pcm[i] < 0 ? -pcm[i] : pcm[i]; if (a > enc_peak) enc_peak = a; }
	uint32_t x = 0x9E3779B9u * (uint32_t)(enc_n + 1);
	for (int i = 0; i < 49; i++) { x ^= x << 13; x ^= x >> 17; x ^= x << 5; bits[i] = (uint8_t)(x & 1); }
	if (enc_n < NLOG) memcpy(enc_log[enc_n], bits, 49);
	enc_n++;
}
void codec_decode(const uint8_t bits[49], int16_t pcm[CODEC_FRAME]) { if (dec_n < NLOG) memcpy(dec_log[dec_n], bits, 49); dec_n++; memset(pcm, 0, 320); }
int voice_room(void) { return 1; }
int voice_room_frames(int frames) { (void)frames; return 1; }
void voice_out(const int16_t *p) { (void)p; vout++; }
void voice_idle_check(void) {}
static uint32_t tk; uint32_t board_ticks(void) { return tk; }

static int fails, checks;
#define CHECK(c, ...) do { checks++; if (c) printf("ok   "); else { printf("FAIL "); fails++; } printf(__VA_ARGS__); printf("\n"); } while (0)
static unsigned rnd = 1;
static double gauss(void) { double s = 0; for (int i = 0; i < 12; i++) { rnd = rnd * 1103515245u + 12345u; s += (rnd >> 16) / 65536.0; } return s - 6; }

// ---- the transmitter at the physical layer's pace: symbols (dibits) at 4800 a second ----
#define NSYM 400000
static uint8_t sym[NSYM]; static int ns;
static int underruns;
static void idle_slot(void) { for (int i = 0; i < 144 && ns < NSYM; i++) sym[ns++] = (uint8_t)((0x5F >> (6 - 2 * (i & 3))) & 3); }
static int transmit(const dpmrtx_cfg_t *cfg, int talk_ms)	// PTT for talk_ms; returns the symbol where the call starts
{
	static int16_t mic[80];
	int start = ns, first = 0, last = 0;
	for (int i = 0; i < 80; i++) mic[i] = (int16_t)(i & 1 ? mic_level : -mic_level);
	dpmrtx_start(cfg);
	idle_slot(); idle_slot();			// (phy.c: two idle slots while the RF comes up)
	for (int t = 0; t < 20000 && !last; t += 10) {
		dpmrtx_pcm(mic, 80);			// the microphone, 80 samples every 10 ms
		if (t == talk_ms) dpmrtx_stop();
		dpmrtx_poll();
		if (t % 30 == 0) {			// a slot
			uint8_t ch[36];
			int r = dpmrtx_chunk(ch);
			if (!r) { if (first) underruns++; idle_slot(); continue; }
			first = 1;
			for (int i = 0; i < 36; i++) for (int j = 0; j < 4; j++) sym[ns++] = (ch[i] >> (6 - 2 * j)) & 3;
			if (r == 2) { idle_slot(); last = 1; }	// one idle slot, then the PA off
		}
	}
	return start + 2 * 144;
}

// ---- the layout on the air (TS 102 658 4.2.2), read straight from the symbols (each dPMR symbol is two) ----
static int8_t lvl(int d) { return (int8_t)(d == 1 ? 3 : d == 0 ? 1 : d == 2 ? -1 : -3); }
static void take(int at, int n, int8_t *s) { for (int k = 0; k < n; k++) s[k] = lvl(sym[at + 2 * k]); }
static void packs(const int8_t *s, int n, uint8_t *b)
{
	memset(b, 0, (size_t)(n + 3) / 4);
	for (int k = 0; k < n; k++) { int d = s[k] == 3 ? 1 : s[k] == 1 ? 0 : s[k] == -1 ? 2 : 3; b[k >> 2] |= (uint8_t)(d << (6 - 2 * (k & 3))); }
}
static int layout(int at, uint32_t own, uint32_t dst, int cc, int *nframes)	// 1: as the standard says
{
	int8_t s[200]; uint8_t a[40], d[10]; int ok = 1;
	// the header frame: 72 symbols of preamble (5F: +3 +3 -3 -3), FS1, HI, CC, HI
	take(at, 72, s);
	for (int k = 0; k < 72; k++) if (s[k] != ((k & 3) < 2 ? 3 : -3)) { printf("     preamble symbol %d is %d\n", k, s[k]); ok = 0; break; }
	at += 2 * 72;
	take(at, 156, s);
	if (dpmr_sync_errs(s, dpmr_fs1, 24)) { printf("     no FS1\n"); ok = 0; }
	packs(s + 24, 60, a);
	if (dpmr_decode(a, 10, 1, d) != 0 || dpmr_crc8(d, 72) != d[9]) { printf("     header: Hamming or CRC-8 fails\n"); ok = 0; }
	if (dpmr_field(d, 0, 4) != 0 || dpmr_field(d, 4, 24) != dst || dpmr_field(d, 28, 24) != own || dpmr_field(d, 52, 3) != 0 ||
	    dpmr_field(d, 55, 2) != 0 || dpmr_field(d, 57, 2) != 1 || dpmr_field(d, 59, 13) != 0) { printf("     header fields wrong\n"); ok = 0; }
	uint32_t c24 = 0; for (int k = 0; k < 12; k++) c24 = c24 << 2 | (s[84 + k] > 0 ? 1u : 3u);
	if (c24 != dpmr_cc24(cc)) { printf("     header colour code %06X, not %06X\n", c24, dpmr_cc24(cc)); ok = 0; }
	for (int k = 0; k < 60; k++) if (s[24 + k] != s[96 + k]) { printf("     HI1 is not HI0\n"); ok = 0; break; }
	at += 2 * 156;
	// superframes: 192-symbol frames numbered 0-3, until FS3
	int n = 0;
	for (;; n++) {
		take(at, 12, s);
		if (!dpmr_sync_errs(s, dpmr_fs3, 12) && n % 4 == 0) break;
		if (n > 1000) { printf("     no end frame\n"); return 0; }
		if (n & 1) { uint32_t v = 0; for (int k = 0; k < 12; k++) v = v << 2 | (s[k] > 0 ? 1u : 3u); if (v != dpmr_cc24(cc)) { printf("     frame %d: not the colour code\n", n); ok = 0; } }
		else if (dpmr_sync_errs(s, dpmr_fs2, 12)) { printf("     frame %d: no FS2\n", n); ok = 0; }
		take(at + 24, 36, s); packs(s, 36, a);
		if (dpmr_decode(a, 6, 1, d) != 0 || dpmr_crc7(d, 41) != (d[5] & 0x7F)) { printf("     frame %d: CCH fails\n", n); ok = 0; }
		uint32_t half = (n % 4 < 2 ? dst : own) >> (n & 1 ? 0 : 12) & 0xFFF;
		if (dpmr_field(d, 0, 2) != (uint32_t)(n % 4) || dpmr_field(d, 2, 12) != half || dpmr_field(d, 14, 5) != 0 || dpmr_field(d, 19, 2) != 1 ||
		    dpmr_field(d, 21, 20) != 0) { printf("     frame %d: CCH fields wrong\n", n); ok = 0; }
		at += 2 * 192;
	}
	if (n % 4) { printf("     %d frames: not whole superframes\n", n); ok = 0; }
	// the end frame: FS3, then the end information twice, the same bits
	take(at + 24, 36, s);
	for (int k = 0; k < 18; k++) if (s[k] != s[18 + k]) { printf("     END1 is not END0\n"); ok = 0; break; }
	packs(s, 18, a);
	if (dpmr_decode(a, 3, 0, d) != 0 || dpmr_crc7(d, 17) != (d[2] & 0x7F) || dpmr_field(d, 0, 17)) { printf("     end information wrong\n"); ok = 0; }
	*nframes = n;
	return ok;
}

// ---- symbols to 8 kHz audio and through the receiver ----
#define NAU 4000000
#ifndef WEAK
#define WEAK 1800		// noise that leaves about 3 % of the symbols wrong (a CCH in six or seven fails)
#endif
static int16_t au[NAU]; static int na;
static void noise(double secs, double sd) { for (int n = 0; n < (int)(secs * 8000) && na < NAU; n++) au[na++] = (int16_t)(gauss() * sd); }
static double rrc(double t)	// root raised cosine, roll-off 0.2, t in symbols
{
	const double a = 0.2;
	if (fabs(t) < 1e-9) return 1 - a + 4 * a / M_PI;
	if (fabs(fabs(4 * a * t) - 1) < 1e-9) return a / sqrt(2) * ((1 + 2 / M_PI) * sin(M_PI / (4 * a)) + (1 - 2 / M_PI) * cos(M_PI / (4 * a)));
	return (sin(M_PI * t * (1 - a)) + 4 * a * t * cos(M_PI * t * (1 + a))) / (M_PI * t * (1 - 16 * a * a * t * t));
}
// the discriminator's audio, 8 kHz, with noise. std 0: as WaveX sends, each symbol twice at 4800 a second through the
// modulator's root raised cosine (0.2) as DMR's; std 1: as the standard has a dPMR radio send (2400 a second, root
// raised cosine 0.2: TS 102 658 14.2.2.2). (A plain smoothing of the levels, as nxdn_loop has, leaves about 5 % of the
// symbols wrong through the receiver's matched filter even with no noise)
static void audio(int from, int to, double amp, double sd, int std)
{
	int n0 = (int)((double)from * 8000 / 4800), n1 = (int)((double)to * 8000 / 4800);
	for (int n = n0; n < n1 && na < NAU; n++) {
		double v = 0, ts = n * 4800.0 / 8000;
		if (!std) { int k0 = (int)ts; for (int k = k0 - 8; k <= k0 + 8; k++) if (k >= from && k < to) v += lvl(sym[k]) * rrc(ts - k - 0.5); }
		else { ts /= 2; int k0 = (int)ts; for (int k = k0 - 8; k <= k0 + 8; k++) if (2 * k >= from && 2 * k < to) v += lvl(sym[2 * k]) * rrc(ts - k - 0.5); }
		au[na++] = (int16_t)(v * amp + gauss() * sd);
	}
}
typedef struct { int head_ms, both_ms, end_ms, calls, cc; uint32_t to, id; } rx_t;
static rx_t receive(int call_at, int call_end)	// call_at / call_end: audio samples where the call starts and its carrier ends
{
	rx_t r; memset(&r, 0, sizeof r); r.head_ms = r.both_ms = r.end_ms = -1; r.cc = -1;
	int was = 0;
	for (int n = 0; n < na; n += 80) {
		dpmr_samples(au + n, na - n < 80 ? na - n : 80); tk += 840000; dpmr_poll();
		if (dpmr.active && !was) r.calls++;
		if (dpmr.active && dpmr.to && dpmr.id) {
			if (r.both_ms < 0) r.both_ms = (n - call_at) / 8;
			r.to = dpmr.to; r.id = dpmr.id; r.cc = dpmr.cc;
		}
		if (dpmr.heads && r.head_ms < 0) r.head_ms = (n - call_at) / 8;
		if (was && !dpmr.active && r.end_ms < 0 && n > call_at) r.end_ms = (n - call_end) / 8;
		was = dpmr.active;
	}
	return r;
}
static int voice_ok(int late)	// every voice frame sent was played, in order (silence frames aside)
{
	static const uint8_t silence[9] = { 0xB9, 0xE8, 0x81, 0x52, 0x61, 0x73, 0x00, 0x2A, 0x6B };
	uint8_t sb[49]; int e0; ambe_decode_e0(silence, sb, &e0);
	int j = -1, played = 0;
	for (int i = 0; i < dec_n && i < NLOG; i++) {
		if (!memcmp(dec_log[i], sb, 49)) continue;
		if (j < 0) { for (j = 0; j < enc_n && memcmp(enc_log[j], dec_log[i], 49); j++) {} if (j == enc_n) return -1; if (!late && j) return -2; }
		else if (j >= enc_n || memcmp(enc_log[j], dec_log[i], 49)) return -3;
		j++; played++;
	}
	return late ? played : played == enc_n ? played : -4;
}

int main(void)
{
	// the tables as the standard prints them (TS 102 658 6.1, table 6.1)
	{
		static const char *fs1 = "57FF5F75D577", *fs2 = "5FF77D", *fs3 = "7DDFF5";
		const char *h[3] = { fs1, fs2, fs3 }; const int8_t *s[3] = { dpmr_fs1, dpmr_fs2, dpmr_fs3 }; int ok = 1;
		for (int i = 0; i < 3; i++) for (int k = 0; h[i][k]; k++) {
			int v = (int)strtol((char[]){ h[i][k], 0 }, 0, 16);
			for (int j = 0; j < 2; j++) { int dbit = (v >> (2 - 2 * j)) & 3; if (lvl(dbit) != s[i][2 * k + j]) ok = 0; }
		}
		CHECK(ok, "FS1, FS2, FS3 are 57FF5F75D577, 5FF77D, 7DDFF5");
		CHECK(dpmr_cc24(0) == 0x575F77 && dpmr_cc24(1) == 0x577577 && dpmr_cc24(32) == 0xD755F7 && dpmr_cc24(63) == 0xFDFD77, "channel codes 0, 1, 32, 63 as table 6.1");
		int all = 1; for (int c = 0; c < 64; c++) { int e; if (dpmr_cc_find(dpmr_cc24(c), &e) != c || e) all = 0; }
		CHECK(all, "each channel code is found as itself");
	}
	dpmrtx_cfg_t c = { 0x1B91FD, 0xAAFDBB, 5 };	// 1234567 calls 7654321 (made-up IDs), colour code 5
	int nf = 0;
	// ---- an individual call, 3 s ----
	ns = 0; underruns = 0; enc_n = 0;
	int at = transmit(&c, 3000), end_sym = ns;
	CHECK(layout(at, c.own, c.dst, c.cc, &nf), "the transmission as the standard lays it out: header, %d frames (%d superframes), end frame", nf, nf / 4);
	CHECK(underruns == 0, "no slot went without symbols (%d underruns)", underruns);
	printf("     sent: %u frames (header and end included), %u voice frames + %u silence; %d encoded\n", dpmrtx_stats.frames, dpmrtx_stats.voice, dpmrtx_stats.silence, enc_n);
	CHECK(dpmrtx_stats.voice == (uint32_t)enc_n && dpmrtx_stats.silence < 16, "every voice frame went out, little silence (%u)", dpmrtx_stats.silence);
	{	// 1.7 (GitHub #168): the mic through the limiter, +12 dB, as the other AMBE+2 modes; a shout held under the ceiling
		dpmrtx_cfg_t m = c; int keep = ns;
		mic_level = 1000; enc_peak = 0; transmit(&m, 200); int quiet = enc_peak;
		mic_level = 20000; enc_peak = 0; transmit(&m, 200); int loud = enc_peak;
		mic_level = 0; ns = keep;
		CHECK(quiet >= 1950 && quiet <= 2010 && loud <= 28000 && loud >= 27000, "the mic: +6 dB to the encoder (1.8) (1000 -> %d), a loud one limited (20000 -> %d)", quiet, loud);
		enc_n = 150;			// (those two overs' frames aside)
	}
	na = 0; noise(0.5, 4000); int call_at = na; audio(0, end_sym, 2400, 300, 0); int call_end = na; noise(1.0, 4000);
	dpmr_start(); dec_n = vout = 0;
	rx_t r = receive(call_at, call_end);
	printf("     received: header at %d ms, both IDs at %d ms, end %d ms after the carrier, %u frames, %u voice, %u bad CCH, %u headers, %u ends\n",
		r.head_ms, r.both_ms, r.end_ms, dpmr.frames, dpmr.voice, dpmr.bad, dpmr.heads, dpmr.ends);
	CHECK(dpmr.heads == 1 && r.calls == 1, "one call, its header read");
	CHECK(r.to == c.dst && r.id == c.own && r.cc == 5, "the IDs and colour code (to %06X from %06X, CC %d)", r.to, r.id, r.cc);
	CHECK(r.both_ms >= 0 && r.both_ms < 500, "both IDs with the first frames, from the header (%d ms)", r.both_ms);
	CHECK(dpmr.ends == 1 && r.end_ms >= 0 && r.end_ms < 250, "the end frame ends the call at once (%d ms after the carrier)", r.end_ms);
	int v = voice_ok(0);
	CHECK(v == enc_n, "every voice frame played, in order (%d of %d)", v, enc_n);
	CHECK(dpmr.voice == 4u * (uint32_t)nf, "every frame's voice taken (%u of %d)", dpmr.voice, 4 * nf);

	// ---- an all call ("*******" F833A6), colour code 0, as a dPMR radio shapes it; the audio upside down ----
	dpmrtx_cfg_t a = { 0x1B91FD, 0xF833A6, 0 };
	ns = 0; underruns = 0; enc_n = 0;
	at = transmit(&a, 1500); end_sym = ns;
	CHECK(layout(at, a.own, a.dst, a.cc, &nf) && underruns == 0, "an all call laid out right (%d frames)", nf);
	na = 0; noise(0.3, 4000); call_at = na; audio(0, end_sym, -2400, 300, 1); call_end = na; noise(1.0, 4000);
	dpmr_start(); dec_n = 0;
	r = receive(call_at, call_end);
	CHECK(dpmr.heads == 1 && r.to == 0xF833A6 && r.id == 0x1B91FD && r.cc == 0 && dpmr.ends == 1, "upside down: the header, the all call's IDs, CC 0, the end");
	v = voice_ok(0);
	CHECK(v == enc_n, "upside down: every voice frame (%d of %d)", v, enc_n);

	// ---- heard from the middle: no header; the IDs from the superframes ----
	ns = 0; enc_n = 0;
	at = transmit(&c, 3000); end_sym = ns;
	na = 0; noise(0.2, 4000); call_at = na; audio(at + 2 * (72 + 156) + 2 * 192 * 5 + 300, end_sym, 2400, 300, 0); call_end = na; noise(1.0, 4000);
	dpmr_start(); dec_n = 0;
	r = receive(call_at, call_end);
	printf("     late: both IDs at %d ms, %u voice, %u headers\n", r.both_ms, dpmr.voice, dpmr.heads);
	CHECK(dpmr.heads == 0 && r.to == c.dst && r.id == c.own && r.cc == 5 && r.both_ms < 1200 && dpmr.ends == 1, "heard late: no header, the IDs and colour code from the superframes, the end");
	v = voice_ok(1);
	CHECK(v > 100, "heard late: the voice from there on, in order (%d frames)", v);

	// ---- colour code 28, one symbol from FS3: no false end; two overs back to back ----
	dpmrtx_cfg_t k = { 0x0002C00B, 0x0002C00A, 28 };	// 0123460 calls 012345* (made-up)
	ns = 0; enc_n = 0;
	at = transmit(&k, 2000); int at2 = transmit(&k, 1000); end_sym = ns;
	CHECK(layout(at, k.own, k.dst, k.cc, &nf) && layout(at2, k.own, k.dst, k.cc, &nf), "colour code 28: both overs laid out right");
	na = 0; noise(0.3, 4000); call_at = na; audio(0, end_sym, 2400, 300, 0); call_end = na; noise(1.0, 4000);
	dpmr_start(); dec_n = 0;
	r = receive(call_at, call_end);
	CHECK(dpmr.heads == 2 && dpmr.ends == 2 && r.calls == 2 && r.cc == 28 && r.to == k.dst && r.id == k.own, "two calls, two headers, two ends, CC 28 (calls %d, ends %u)", r.calls, dpmr.ends);
	v = voice_ok(0);
	CHECK(v == enc_n, "both overs' voice, in order (%d of %d)", v, enc_n);

	// ---- a weak signal: more noise ----
	ns = 0; enc_n = 0;
	at = transmit(&c, 3000); end_sym = ns; layout(at, c.own, c.dst, c.cc, &nf);
	na = 0; noise(0.3, 4000); call_at = na; audio(0, end_sym, 2400, WEAK, 0); call_end = na; noise(1.0, 4000);
	dpmr_start(); dec_n = 0;
	r = receive(call_at, call_end);
	// (the vocoder's FEC guards bits 0-23, C0 and C1; C2 and C3 go as they are, so a frame can arrive with a stray low bit)
	int intact = 0, guarded = 0;
	for (int i = 0, j = 0; i < dec_n && i < NLOG && j < enc_n; i++) for (int t = j; t < enc_n && t < j + 8; t++) if (!memcmp(dec_log[i], enc_log[t], 24)) { guarded++; intact += !memcmp(dec_log[i], enc_log[t], 49); j = t + 1; break; }
	printf("     weak: %u voice frames taken, %u bad CCH, %d played; of %d sent %d with their guarded bits right, %d whole; header %u, end %u\n",
		dpmr.voice, dpmr.bad, dec_n, enc_n, guarded, intact, dpmr.heads, dpmr.ends);
	CHECK(dpmr.bad > 0 && r.to == c.dst && r.id == c.own && dpmr.heads == 1 && dpmr.ends == 1, "weak: some CCH lost, yet the header, the IDs and the end");
	CHECK(dpmr.voice == 4u * (uint32_t)nf && guarded >= enc_n * 95 / 100, "weak: the voice through the lost CCHs (%d of %d frames' guarded bits right)", guarded, enc_n);

	// ---- sixty calls, random IDs and colour codes, as a dPMR radio shapes them, about 1.6 % of the symbols wrong ----
	{
		int heads = 0, ends = 0, ids = 0; long got = 0, sent = 0; unsigned sd = 12345;
		for (int t = 0; t < 60; t++) {
			sd = sd * 1103515245u + 12345u; uint32_t own = (sd >> 3) % 0xDF6768u; sd = sd * 1103515245u + 12345u; uint32_t dst = (sd >> 3) % 0xDF6768u;
			sd = sd * 1103515245u + 12345u; dpmrtx_cfg_t x = { own, dst, (uint8_t)((sd >> 16) & 63) };
			ns = 0; enc_n = 0; rnd = sd | 1;
			transmit(&x, 1000); end_sym = ns;
			na = 0; noise(0.2 + (sd % 100) / 1000.0, 4000); call_at = na; audio(0, end_sym, 2400, 1500, 1); call_end = na; noise(0.6, 4000);
			dpmr_start(); dec_n = 0;
			r = receive(call_at, call_end);
			heads += dpmr.heads == 1; ends += dpmr.ends == 1; ids += r.to == dst && r.id == own && r.cc == x.cc;
			for (int i = 0, j = 0; i < dec_n && i < NLOG && j < enc_n; i++) for (int u = j; u < enc_n && u < j + 8; u++) if (!memcmp(dec_log[i], enc_log[u], 24)) { got++; j = u + 1; break; }
			sent += enc_n;
		}
		printf("     sixty calls: %d headers, %d ends, %d with the IDs and colour code right; %ld of %ld voice frames' guarded bits right\n", heads, ends, ids, got, sent);
		CHECK(heads == 60 && ends == 60 && ids == 60 && got * 100 >= sent * 99, "sixty calls, weak: every header, end, ID and colour code; 99 %% of the voice");
	}

	// ---- a minute of noise only: no call, no voice, nothing shown ----
	dpmr_start(); dec_n = 0; vout = 0;
	uint32_t calls = 0; int was = 0;
	for (int s = 0; s < 60 * 100; s++) {
		static int16_t nz[80]; for (int i = 0; i < 80; i++) nz[i] = (int16_t)(gauss() * 5000);
		dpmr_samples(nz, 80); tk += 840000; dpmr_poll();
		if (dpmr.active && !was) calls++;
		was = dpmr.active;
	}
	printf("     a minute of noise: %u frames looked at, %u voice frames, %u calls, %u headers, %u ends\n", dpmr.frames, dpmr.voice, calls, dpmr.heads, dpmr.ends);
	CHECK(calls == 0 && dpmr.voice == 0 && !dpmr.to && !dpmr.id && dpmr.heads == 0 && dpmr.ends == 0 && vout == 0, "noise starts no call, plays no voice and shows nothing");
	printf("%d checks, %s\n", checks, fails ? "FAILED" : "all passed");
	return fails != 0;
}
