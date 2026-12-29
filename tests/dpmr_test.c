// SPDX-License-Identifier: GPL-3.0-or-later
// dPMR on the PC (GitHub #83): the CCH's 12-bit halves make the called ID (frames 0 and 1) and the caller's own ID
// (frames 2 and 3), taken only from a CCH whose CRC is good and shown once both halves are in. 1.7: the shared coder
// (dpmrfec.c) against this test's own CCH coder, written apart from it from ETSI TS 102 658 clause 7; the channel
// code, the header (from before the first sync) and the end frame as the receiver reads them.
#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include "../src/dpmr.c"

// what dpmr.c calls besides the CCH
void conceal_reset(conceal_t *c) { (void)c; }
int conceal_ambe(conceal_t *c, uint8_t bits[49], int r, int e0) { (void)c; (void)bits; (void)r; (void)e0; return 0; }
void fsk4_start(const fsk4_cfg_t *c) { (void)c; }
void fsk4_samples(const int16_t *x, int n) { (void)x; (void)n; }
static int locked = 1, resyncs;
int fsk4_locked(void) { return locked; }
void fsk4_resync(void) { resyncs++; }
uint32_t fsk4_syncs, fsk4_lost;
static int8_t before[156]; static int have_before;	// what fsk4_span gives: the 156 symbols before the frame (none after)
int fsk4_span(int8_t *out, int from, int n, const int8_t *sync, int ns) { (void)sync; (void)ns; if (!have_before || from != -156 || n > 156) return 0; memcpy(out, before, (size_t)n); return n; }
int ambe_decode_e0(const uint8_t v[9], uint8_t bits[49], int *e0) { (void)v; (void)bits; *e0 = 0; return 0; }
void codec_decode(const uint8_t bits[49], int16_t pcm[CODEC_FRAME]) { (void)bits; (void)pcm; }
void voice_out(const int16_t *pcm) { (void)pcm; }
int voice_room(void) { return 1; }
int voice_room_frames(int frames) { (void)frames; return 1; }
void voice_idle_check(void) {}

static int fails, n;
static void check(int ok, const char *what) { n++; printf("%s %s\n", ok ? "ok  " : "FAIL", what); if (!ok) fails++; }

// a CCH on the air: 6 data bytes (frame number, 12 bits of an ID, mode 0 voice, the CRC-7 in the last 7 bits), each
// a Hamming (12,8) word, column interleaved, PN9 whitened
static void build(uint8_t air[9], int fn, uint16_t half, int bad_crc)
{
	static const uint8_t syn[12] = { 14, 7, 10, 5, 11, 12, 6, 3, 8, 4, 2, 1 };
	uint8_t d[6] = { 0 };
	d[0] = (uint8_t)(fn << 6 | (half >> 6));
	d[1] = (uint8_t)((half & 0x3F) << 2);		// mode bits 14-15 zero
	d[2] = 0x08;					// 1.7: format 01, peer to peer (bits 19-20)
	for (int c = 0; c < 128; c++) {			// the CRC field: bits 41-47 (the low 7 bits of d[5])
		d[5] = (uint8_t)((d[5] & 0x80) | c);
		uint8_t crc = 0;
		for (int i = 0; i < 6; i++) for (int j = 0; j < 8; j++) { int fb = ((crc >> 6) ^ (d[i] >> (7 - j))) & 1; crc = (uint8_t)(((crc << 1) & 0x7F) ^ (fb ? 0x09 : 0)); }
		if (crc == 0) break;
	}
	if (bad_crc) d[3] ^= 0x10;
	uint16_t w[6];
	for (int i = 0; i < 6; i++) { uint8_t p = 0; for (int j = 0; j < 8; j++) if (d[i] & (0x80 >> j)) p ^= syn[j]; w[i] = (uint16_t)(d[i] << 4 | p); }
	memset(air, 0, 9);
	uint16_t pn = 0x1FF;
	for (int i = 0; i < 72; i++) {
		unsigned bit = (w[i % 6] >> (11 - i / 6)) & 1u;
		bit ^= pn & 1u;
		pn = (uint16_t)((pn >> 1) | (((pn ^ (pn >> 4)) & 1u) << 8));
		air[i / 8] |= (uint8_t)(bit << (7 - i % 8));
	}
}
static int8_t lv(int d) { return (int8_t)(d == 1 ? 3 : d == 0 ? 1 : d == 2 ? -1 : -3); }
static void syms_of(const uint8_t *a, int nsym, int8_t *s) { for (int k = 0; k < nsym; k++) s[k] = lv((a[k >> 2] >> (6 - 2 * (k & 3))) & 3); }
static void cc_syms(int cc, int8_t *s) { uint32_t v = dpmr_cc24(cc); for (int k = 0; k < 12; k++) s[k] = lv((int)(v >> (22 - 2 * k)) & 3); }
// a 384-symbol block as the receiver gets it: frame fn (FS2) and fn + 1 (the channel code), the CCHs with an ID's halves
static void block(int8_t *s, int fn, uint32_t id, int cc)
{
	uint8_t air[9];
	memset(s, 1, 384);
	memcpy(s, dpmr_fs2, 12); build(air, fn, (uint16_t)(id >> 12), 0); syms_of(air, 36, s + 12);
	cc_syms(cc, s + 192); build(air, fn + 1, (uint16_t)(id & 0xFFF), 0); syms_of(air, 36, s + 204);
}

int main(void)
{
	uint8_t air[9], fn;
	const uint32_t called = 0x123456, own = 0x0ABCDE;
	dpmr_start();
	build(air, 0, called >> 12, 0); check(cch(air, &fn) == 1 && fn == 0, "frame 0 decodes, frame number 0");
	check(dpmr.to == 0 && dpmr.id == 0, "half an ID: nothing shown yet");
	build(air, 1, called & 0xFFF, 0); cch(air, &fn);
	check(dpmr.to == called, "frames 0 + 1: the called ID");
	check(dpmr.id == 0, "the caller's own ID not yet");
	build(air, 2, 0x777, 1); check(cch(air, &fn) == 0, "a CCH with a bad CRC is refused");
	check(dpmr.id == 0, "and gives no half");
	build(air, 2, own >> 12, 0); cch(air, &fn);
	build(air, 3, own & 0xFFF, 0); cch(air, &fn);
	check(dpmr.id == own, "frames 2 + 3: the caller's own ID");
	build(air, 0, 0x0FF, 1); cch(air, &fn);
	check(dpmr.to == called && dpmr.id == own, "a damaged frame later changes neither");
	dpmr.active = 1; dpmr_poll();			// (fsk4_locked() is 1 here: still in the call)
	check(dpmr.id == own, "still the same call: kept");
	dpmr_start();
	check(dpmr.id == 0 && dpmr.to == 0, "a new start: cleared");

	// 1.7: dpmrfec.c's coder gives this test's bits; one bit wrong in each word is put right, two in one are refused
	{
		int same = 1;
		for (int f = 0; f < 4; f++) for (uint32_t h = 0; h < 4096; h += 97) {
			uint8_t m[6] = { 0 }, a[9];
			dpmr_bits(m, 0, 2, (uint32_t)f); dpmr_bits(m, 2, 12, h); dpmr_bits(m, 19, 2, 1); dpmr_bits(m, 41, 7, dpmr_crc7(m, 41));
			dpmr_code(m, 6, 1, a); build(air, f, (uint16_t)h, 0);
			if (memcmp(a, air, 9)) same = 0;
		}
		check(same, "the CCH as dpmrfec.c codes it is this test's, bit for bit");
		uint8_t d[10], m[10], a[15]; int ok1 = 1, ok2 = 1;
		for (int i = 0; i < 10; i++) m[i] = (uint8_t)(0x37 * i + 5);
		dpmr_code(m, 10, 1, a);
		for (int w = 0; w < 10; w++) { uint8_t b[15]; memcpy(b, a, 15); b[(w + 10 * 7) >> 3] ^= (uint8_t)(0x80 >> ((w + 70) & 7)); if (dpmr_decode(b, 10, 1, d) != 1 || memcmp(d, m, 10)) ok1 = 0; }
		for (int w = 0; w < 10; w++) { uint8_t b[15]; memcpy(b, a, 15); b[w >> 3] ^= (uint8_t)(0x80 >> (w & 7)); b[(w + 20) >> 3] ^= (uint8_t)(0x80 >> ((w + 20) & 7)); if (dpmr_decode(b, 10, 1, d) >= 0 && !memcmp(d, m, 10)) ok2 = 0; }
		check(ok1, "the header block: one bit wrong in a word is put right");
		check(ok2, "two wrong in one word are never taken for the data");
		m[0] = 0; m[1] = 0; m[2] = 0; dpmr_bits(m, 17, 7, dpmr_crc7(m, 17));
		check(m[2] == 0, "a normal end's information and CRC are all zero bits");
	}
	// the channel code: each read as itself, with one symbol wrong too; two wrong are not taken
	{
		int ok = 1, ok2 = 1;
		for (int cc = 0; cc < 64; cc++) {
			int8_t s[12]; cc_syms(cc, s); dpmr.cc = -1; cc_take(s); if (dpmr.cc != cc) ok = 0;
			s[cc % 12] = (int8_t)-s[cc % 12]; dpmr.cc = -1; cc_take(s); if (dpmr.cc != cc) ok = 0;
			s[(cc + 5) % 12] = (int8_t)-s[(cc + 5) % 12]; dpmr.cc = -1; cc_take(s); if (dpmr.cc == cc) ok2 = 0;
		}
		check(ok, "colour codes 0-63 read, one symbol wrong put right");
		check(ok2, "two symbols wrong: not taken as the code sent");
	}
	// a block through the receiver: the IDs' halves, the colour code from the second frame
	{
		static int8_t s[384];
		dpmr_start(); fsk4_syncs++;
		block(s, 0, called, 9); frame(s, 384);
		check(dpmr.to == called && dpmr.cc == 9 && dpmr.active && dpmr.voice == 8, "frames 0 and 1: the called ID, colour code 9, eight voice frames");
		block(s, 2, own, 9); frame(s, 384);
		check(dpmr.id == own && dpmr.fmt == 1, "frames 2 and 3: our own ID; format peer to peer");
		check(dpmr.heads == 0, "no header (nothing before the first frame)");
		// the end frame where the next superframe would begin: FS3, the end information twice
		uint8_t m[3] = { 0 }, a[5]; dpmr_code(m, 3, 0, a);
		memset(s, 1, 384); memcpy(s, dpmr_fs3, 12); syms_of(a, 18, s + 12); syms_of(a, 18, s + 30);
		int r0 = resyncs; frame(s, 384);
		check(dpmr.ends == 1 && !dpmr.active && resyncs == r0 + 1 && !dpmr.to && !dpmr.id, "the end frame: the call is over at once, the IDs go, the hunt goes on");
		// a CCH that fails in the call: its voice still taken, two frames at most
		dpmr_start(); fsk4_syncs++;
		block(s, 0, called, 9); frame(s, 384);
		uint32_t v0 = dpmr.voice; block(s, 2, own, 9); s[20] = (int8_t)-s[20]; s[21] = (int8_t)-s[21]; s[22] = (int8_t)-s[22]; s[23] = (int8_t)-s[23];
		s[212] = (int8_t)-s[212]; s[213] = (int8_t)-s[213]; s[214] = (int8_t)-s[214]; s[215] = (int8_t)-s[215];
		frame(s, 384);
		check(dpmr.bad == 2 && dpmr.voice == v0 + 8, "two CCHs lost in a call: their voice still taken");
		block(s, 0, called, 9); s[20] = (int8_t)-s[20]; s[21] = (int8_t)-s[21]; s[22] = (int8_t)-s[22]; s[23] = (int8_t)-s[23];
		vf_tail = vf_head; v0 = dpmr.voice; frame(s, 384);	// (the voice ring emptied, as dpmr_poll would)
		check(dpmr.voice == v0 + 4, "a third lost in a row: no more (its frame 1, good, plays)");
		// the colour code next to FS3 (28) where the second frame begins: not an end
		dpmr_start(); fsk4_syncs++; block(s, 0, called, 28); frame(s, 384);
		check(dpmr.ends == 0 && dpmr.cc == 28 && dpmr.active, "colour code 28 is not taken for an end frame");
	}
	// the header, from the 156 symbols before the first frame: FS1, HI, the channel code, HI
	{
		static int8_t s[384]; uint8_t m[10] = { 0 }, a[15];
		dpmr_bits(m, 4, 24, 0xF833A6); dpmr_bits(m, 28, 24, 0x1B91FD); dpmr_bits(m, 57, 2, 1); m[9] = dpmr_crc8(m, 72);
		dpmr_code(m, 10, 1, a);
		memcpy(before, dpmr_fs1, 24); syms_of(a, 60, before + 24); cc_syms(33, before + 84); syms_of(a, 60, before + 96);
		have_before = 1;
		dpmr_start(); fsk4_syncs++; block(s, 0, 0xF833A6, 33); frame(s, 384);
		check(dpmr.heads == 1 && dpmr.to == 0xF833A6 && dpmr.id == 0x1B91FD && dpmr.cc == 33, "the header: both IDs at once (the all call from 1234567), colour code 33");
		for (int k = 30; k < 50; k++) before[k] = (int8_t)-before[k];	// (40 bits in a row: four in every word)
		dpmr_start(); fsk4_syncs++; frame(s, 384);
		check(dpmr.heads == 1 && dpmr.id == 0x1B91FD, "the first copy damaged: the second read");
		before[2] = (int8_t)-before[2]; before[5] = (int8_t)-before[5]; before[9] = (int8_t)-before[9]; before[14] = (int8_t)-before[14];
		dpmr_start(); fsk4_syncs++; frame(s, 384);
		check(dpmr.heads == 0 && !dpmr.id, "no FS1 there: no header");
		have_before = 0;
	}
	printf("%d checks, %d failed\n", n, fails);
	return fails != 0;
}
