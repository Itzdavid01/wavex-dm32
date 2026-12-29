// SPDX-License-Identifier: GPL-3.0-or-later
// WaveX DM-32 1.7: dPMR transmit, Mode 1 voice (ETSI TS 102 658 4.2.3.1, 10.1.2.1: header, superframes, end frame).
//  - The header frame (4.2.2.1, 11.5): the preamble (5F 5F ..., 6.1.6: 72 bits at least; 144 here), FS1, the
//    Communications_Start header (5.2.1: MT 0000, the called ID, our own ID, mode 000 voice, version 00, format 01
//    peer to peer, CRC-8; coded as dpmrfec.h says), the channel code, the same 120 bits again.
//  - Superframes (4.2.2.2, 11.1): four 80 ms frames, numbered 0-3 (FN). Frames 0 and 2 begin with FS2, 1 and 3 with the
//    channel code; then the CCH (5.2.1.1: the frame number, 12 bits of the called ID (frames 0, 1) or ours (2, 3),
//    mode, version, format, CRC-7) and four 72-bit AMBE+2 voice frames, put in as the vocoder gives them: the same
//    frames DMR carries (ambe.c), with no further interleaving or scrambling. A call is a whole number of superframes.
//  - The end frame (4.2.2.4, 11.6): FS3, then the end information (end type 00 normal, no ACK asked, no wait time,
//    CRC-7: 7.7) twice.
// 2400 symbols a second, +-1050 Hz at +-3 and +-350 Hz at +-1 (14.2, table 14.1); each goes twice to the physical layer.
#include "mcw.h"
#include "dpmrtx.h"
#include "dpmrfec.h"
#include "codec.h"
#include "ambe.h"
#include "mini.h"

dpmrtx_stats_t dpmrtx_stats;
static dpmrtx_cfg_t c;
#define PRE 72				// preamble symbols (144 bits)

// ---- symbols for the physical layer (4800/s) ----
#include "txq.h"
#define QN TXQ_N
#define q txq		// shared with the other digital transmitters (txq.h)
#define pend txpend
static volatile uint32_t q_head, q_tail, q_last;
static void sym(int d) { for (int r = 0; r < 2; r++) { q[q_head % QN] = (uint8_t)d; WX_SYNC(); q_head++; } }	// (the symbol before the count, as nxdntx.c)
static void syms(const int8_t *s, int n) { for (int k = 0; k < n; k++) sym(s[k] > 0 ? 1 : 3); }
static void bits(const uint8_t *a, int n) { for (int i = 0; i < n; i += 2) sym((a[i >> 3] >> (6 - (i & 7))) & 3); }
static void cc_out(void) { uint32_t v = dpmr_cc24(c.cc); for (int k = 22; k >= 0; k -= 2) sym((int)((v >> k) & 3)); }

// ---- voice frames ----
#define FQ 16
static uint8_t fq[FQ][9];
static volatile uint32_t f_head, f_tail;
static const uint8_t silence[9] = { 0xB9, 0xE8, 0x81, 0x52, 0x61, 0x73, 0x00, 0x2A, 0x6B };
static volatile uint32_t p_head, p_tail;
void dpmrtx_pcm(const int16_t *x, int n)
{
	for (int i = 0; i < n; i++) pend[(p_head + (uint32_t)i) & 1023] = x[i];
	WX_SYNC(); p_head += (uint32_t)n;
	if (p_head - p_tail > 1024) p_tail = p_head - 1024;
}

enum { S_HEAD, S_SF, S_END, S_DONE };
static int state, fn, want_end;
static uint8_t head_air[15];		// the coded header (sent twice)

static void head(void)
{
	for (int i = 0; i < PRE; i += 4) { sym(1); sym(1); sym(3); sym(3); }	// 5F: +3 +3 -3 -3
	syms(dpmr_fs1, 24);
	bits(head_air, 120);
	cc_out();
	bits(head_air, 120);
	dpmrtx_stats.frames++;
}
static void sf_frame(void)
{
	uint8_t m[6] = { 0 }, a[9];
	uint32_t id = fn < 2 ? c.dst : c.own;
	if (fn & 1) cc_out(); else syms(dpmr_fs2, 12);
	dpmr_bits(m, 0, 2, (uint32_t)fn);
	dpmr_bits(m, 2, 12, fn & 1 ? id & 0xFFF : (id >> 12) & 0xFFF);
	dpmr_bits(m, 19, 2, 1);				// format 01, peer to peer; mode, version, emergency, slow data 0
	dpmr_bits(m, 41, 7, dpmr_crc7(m, 41));
	dpmr_code(m, 6, 1, a);
	bits(a, 72);
	for (int v = 0; v < 4; v++) {
		if (f_head == f_tail) { bits(silence, 72); dpmrtx_stats.silence++; continue; }
		bits(fq[f_tail % FQ], 72);
		WX_SYNC(); f_tail++; dpmrtx_stats.voice++;
	}
	dpmrtx_stats.frames++;
	fn = (fn + 1) & 3;
	if (want_end && f_head == f_tail && !fn) state = S_END;	// (a whole superframe: the end comes after frame 3)
}
static void end(void)
{
	uint8_t m[3] = { 0 }, a[5];
	dpmr_bits(m, 17, 7, dpmr_crc7(m, 17));		// end type, ARQ, wait, status, reserved: all 0
	dpmr_code(m, 3, 0, a);
	syms(dpmr_fs3, 12);
	bits(a, 36); bits(a, 36);			// (each copy scrambled from the start: the same bits, 11.6)
	dpmrtx_stats.frames++;
}
static void build(void)
{
	if (state == S_HEAD) { head(); state = S_SF; fn = 0; }
	else if (state == S_SF) sf_frame();
	else if (state == S_END) { end(); state = S_DONE; }
}

// 1.7 (GitHub #168): the mic's PCM reaches the AMBE+2 encoder about 13 dB low; +12 dB with the peak limiter, as the
// other AMBE+2 modes (nxdntx.c) and P25 (miclimit.h, header only)
#include "mbe/miclimit.h"
static miclimit_t mic_lim;
#define MIC_GAIN_Q8 511u	/* +6 dB (1.8, Discord "12 dB distortion": 1.7 had +12 dB, too hot for many; 1.6 had none) */
void dpmrtx_start(const dpmrtx_cfg_t *cfg)
{
	c = *cfg; c.own &= 0xFFFFFF; c.dst &= 0xFFFFFF; c.cc &= 63;
	q_head = q_tail = q_last = 0; f_head = f_tail = 0; p_head = p_tail = 0;
	memset(&dpmrtx_stats, 0, sizeof dpmrtx_stats); miclimit_reset(&mic_lim, MIC_GAIN_Q8);
	uint8_t m[10] = { 0 };				// the Communications_Start header (MT 0000)
	dpmr_bits(m, 4, 24, c.dst);
	dpmr_bits(m, 28, 24, c.own);
	dpmr_bits(m, 57, 2, 1);				// format 01; mode, version, emergency, PM, MI type and detail 0
	m[9] = dpmr_crc8(m, 72);
	dpmr_code(m, 10, 1, head_air);
	state = S_HEAD; fn = 0; want_end = 0;
	build();					// the header now
}
void dpmrtx_stop(void) { want_end = 1; }

void dpmrtx_poll(void)
{
	for (int ne = 0; ne < 3 && state != S_DONE && !want_end && p_head - p_tail >= CODEC_FRAME && f_head - f_tail < FQ; ne++) {	// 20 ms blocks (none after PTT up, as nxdntx.c)
		static int16_t pcm[CODEC_FRAME];
		static uint8_t b[49];
		for (int i = 0; i < CODEC_FRAME; i++) pcm[i] = pend[(p_tail + (uint32_t)i) & 1023];
		WX_SYNC(); p_tail += CODEC_FRAME;
		if (mcw_on()) mcw_fill(pcm, CODEC_FRAME);	// the Morse app's tone instead of the microphone (no mic gain on it)
		else miclimit_block(&mic_lim, MIC_GAIN_Q8, pcm, pcm, CODEC_FRAME);
		codec_encode(pcm, b);
		ambe_encode(b, fq[f_head % FQ]);
		WX_SYNC(); f_head++;
	}
	if (state == S_DONE) return;
	uint32_t queued = q_head - q_tail;
	// a frame (384 symbols to the layer) when its four voice frames are in, or the queue runs low (silence fills in)
	if (QN - queued > 2 * 192 && (f_head - f_tail >= 4 || queued < 2 * 144 || state != S_SF || want_end))
		build();
	if (state == S_DONE && !q_last) {		// pad to a whole slot with the deviation pattern
		while (q_head % 144) { q[q_head % QN] = (uint8_t)((q_head & 2) ? 3 : 1); WX_SYNC(); q_head++; }
		q_last = q_head;
	}
}

int dpmrtx_chunk(uint8_t out[36])
{
	if (q_head - q_tail < 144) return 0;
	for (int i = 0; i < 36; i++) {
		uint8_t b = 0;
		for (int j = 0; j < 4; j++) b = (uint8_t)(b << 2 | q[(q_tail + (uint32_t)(4 * i + j)) % QN]);
		out[i] = b;
	}
	WX_SYNC(); q_tail += 144;
	return q_last && q_tail >= q_last ? 2 : 1;
}
