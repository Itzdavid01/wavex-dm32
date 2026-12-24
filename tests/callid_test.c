// SPDX-License-Identifier: GPL-3.0-or-later
// The call sign ID's logic on the PC (src/callid.c, no radio): the call sign by the transmit frequency, the two clocks, the
// clips, and above all the player's one promise: the radio is never kept keyed past its cap, and any key, PTT, channel change,
// low battery or a stuck source stops it on the very next turn.
// Build and run: see the callid_test rule in the Makefile.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../src/callid.h"
#include "../src/callid_clips.h"
#include "../src/c2/codec2_hifi_3200_dec.h"

static int n, bad;
#define CHECK(c, ...) do { n++; if (!(c)) { bad++; printf("FAIL line %d: ", __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)
static uint8_t dec[CID_DEC_BYTES] __attribute__((aligned(8)));
static cid_in_t ok_in(uint32_t hz, int mode) { cid_in_t i = { 1, 0, 0, (uint8_t)mode, hz, 80 }; return i; }

static void t_gmrs(void)
{
	static const struct { uint32_t hz; int g; } c[] = {
		{ 462550000, 1 }, { 462562500, 1 }, { 462725000, 1 }, { 462549999, 0 }, { 462725001, 0 }, { 462537500, 0 },
		{ 467550000, 1 }, { 467700000, 1 }, { 467725000, 1 }, { 467549999, 0 }, { 467725001, 0 },
		{ 146520000, 0 }, { 446000000, 0 }, { 151820000, 0 }, { 0, 0 } };
	for (unsigned i = 0; i < sizeof c / sizeof *c; i++) CHECK(cid_gmrs_hz(c[i].hz) == c[i].g, "gmrs_hz(%u) = %d", (unsigned)c[i].hz, cid_gmrs_hz(c[i].hz));
	// a GMRS repeater: listen on 462.700, transmit on 467.700 (the caller gives the TRANSMIT frequency)
	CHECK(!strcmp(cid_pick(467700000, "N0CALL", "", "WRAB123", "", 0), "WRAB123"), "repeater input is GMRS");
	CHECK(!strcmp(cid_pick(462700000, "N0CALL", "", "WRAB123", "", 0), "WRAB123"), "simplex GMRS");
	CHECK(!strcmp(cid_pick(146520000, "N0CALL", "", "WRAB123", "", 0), "N0CALL"), "2 m: the radio's call sign");
	CHECK(!strcmp(cid_pick(146520000, "N0CALL", "W1ABC", "WRAB123", "", 0), "W1ABC"), "typed ham call sign beats the radio's");
	CHECK(!strcmp(cid_pick(462700000, "N0CALL", "W1ABC", "", "", 0), ""), "GMRS with no GMRS call sign: none, never the ham one");
	CHECK(!strcmp(cid_pick(467700000, "", "", "", "", 0), ""), "nothing set: none");
	CHECK(!strcmp(cid_pick(146520000, "N0CALL", "W1ABC", "WRAB123", "K9XYZ", 0), "K9XYZ"), "temporary ham one");
	CHECK(!strcmp(cid_pick(462700000, "N0CALL", "W1ABC", "WRAB123", "K9XYZ", 0), "WRAB123"), "a temporary ham call sign is not said on GMRS");
	CHECK(!strcmp(cid_pick(462700000, "N0CALL", "W1ABC", "WRAB123", "WQZZ999", 1), "WQZZ999"), "temporary GMRS one on GMRS");
	CHECK(!strcmp(cid_pick(146520000, "N0CALL", "W1ABC", "WRAB123", "WQZZ999", 1), "W1ABC"), "a temporary GMRS call sign is not said on 2 m");
}
static void t_method(void)
{
	const char *w;
	for (int m = 1; m <= 7; m++) CHECK(cid_method(m, 438000000, 1, &w) == CID_VOICE, "mode %d voice", m);
	CHECK(cid_method(8, 438000000, 1, &w) == CID_NONE && w[0], "D-STAR: none, says why");
	CHECK(cid_method(0, 146520000, 1, &w) == CID_CW, "FM ham band: Morse");
	CHECK(cid_method(0, 462700000, 0, &w) == CID_NONE && w[0], "GMRS FM: none (no voice path), says why");
	CHECK(cid_method(0, 151820000, 0, &w) == CID_NONE, "FM elsewhere: none");
	CHECK(cid_method(9, 438000000, 1, &w) == CID_NONE, "unknown mode: none");
}
static void t_pack(void)
{
	static const char *const s[] = { "W1ABC", "WRAB123", "KD2XYZ", "A", "Z9", "0", "ZZZZZZZ", "9999999" };
	for (unsigned i = 0; i < sizeof s / sizeof *s; i++) {
		uint8_t b[5]; char o[9];
		cid_pack(s[i], 7, b, 5); cid_unpack(b, 5, o, 7); CHECK(!strcmp(o, s[i]), "7: %s -> %s", s[i], o);
		if (strlen(s[i]) <= 6) { cid_pack(s[i], 6, b, 4); cid_unpack(b, 4, o, 6); CHECK(!strcmp(o, s[i]), "6: %s -> %s", s[i], o); }
	}
	uint8_t b[5]; char o[9];
	cid_pack("wrab123", 7, b, 5); cid_unpack(b, 5, o, 7); CHECK(!strcmp(o, "WRAB123"), "lower case is kept upper");
	cid_pack("", 7, b, 5); cid_unpack(b, 5, o, 7); CHECK(!o[0] && !b[0] && !b[4], "empty");
	cid_pack("AB", 7, b, 5); cid_unpack(b, 5, o, 7); CHECK(!strcmp(o, "AB"), "short text in a long field");
	memset(b, 0xFF, 5); cid_unpack(b, 5, o, 7); CHECK(strlen(o) <= 7, "erased flash (all 1s) gives a string, not a crash: '%s'", o);
	CHECK(cid_text_ok("W1ABC") && cid_text_ok("wrab123") && !cid_text_ok("") && !cid_text_ok("W1/ABC") && !cid_text_ok("W1-9") && !cid_text_ok("ABCDEFGHI") && !cid_text_ok("A B"), "text_ok");
}
static void t_speak(void)
{
	uint8_t k[8];
#ifndef IMAGE_TEST	// (inlined in the radio image: cid_voice_ms and cid_start go through it there)
	CHECK(cid_speak("WRAB123", k, 8) == 7 && k[0] == 22 && k[1] == 17 && k[2] == 0 && k[3] == 1 && k[4] == 27 && k[5] == 28 && k[6] == 29, "WRAB123 -> Whiskey Romeo Alpha Bravo One Two Three");
	CHECK(cid_speak("w1abc", k, 8) == 5 && k[0] == 22 && k[1] == 27, "lower case");
	CHECK(cid_speak("W0Z9", k, 8) == 4 && k[1] == 26 && k[3] == 35, "zero and nine");
	CHECK(cid_speak("W1/P", k, 8) == -1, "a slash can't be said: refused, not said wrong");
	CHECK(cid_speak("W1ABC-9", k, 8) == -1, "an SSID can't be said");
	CHECK(cid_speak("ABCDEFGHI", k, 8) == -1, "too long");
	CHECK(cid_speak("", k, 8) == 0, "empty");
#endif
	static const char *const w[] = { "Whiskey", "Romeo" };
	CHECK(!strcmp(callid_word[22], w[0]) && !strcmp(callid_word[17], w[1]) && !strcmp(callid_word[26], "Zero") && !strcmp(callid_word[35], "Niner"), "word table order");
}
static void t_clips(void)
{
	CHECK(CALLID_CLIPS == 36 && callid_off[0] == 0, "36 clips");
	CHECK(sizeof callid_bits == (size_t)callid_off[CALLID_CLIPS] * 8, "table size matches its offsets");
	static struct codec2_hifi_dec d; 
	for (int c = 0; c < CALLID_CLIPS; c++) {
		int f = callid_off[c + 1] - callid_off[c];
		CHECK(f >= 10 && f <= 45, "clip %d (%s) is %d frames", c, callid_word[c], f);
		codec2_hifi_3200_dec_init(&d);
		long peak = 0; short pcm[160];
		for (int i = 0; i < f; i++) { codec2_hifi_3200_decode(&d, pcm, callid_bits + (callid_off[c] + i) * 8); for (int j = 0; j < 160; j++) if (abs(pcm[j]) > peak) peak = abs(pcm[j]); }
		CHECK(peak > 8000 && peak < 32000, "clip %d (%s) decodes to a peak of %ld", c, callid_word[c], peak);
	}
}
static void t_clock(void)
{
	cid_clock_reset();
	CHECK(!cid_is_due(1000000, 0, CID_CLOCK) && !cid_is_due(1000000, 0, CID_EVERY), "nothing sent: nothing to say");
	cid_over_start(1000, 0);
	CHECK(!cid_is_due(1000 + 539999, 0, CID_CLOCK), "ham: not due yet at 8:59.999");
	CHECK(cid_is_due(1000 + 540000, 0, CID_CLOCK), "ham: due at 9:00 (the 10 minutes less the margin)");
	CHECK(cid_clock_left(1000, 0) == 540000 && cid_clock_left(1000 + 600000, 0) == 0, "time left");
	CHECK(cid_is_due(2000, 0, CID_EVERY) && !cid_is_due(2000, 0, CID_OFF), "every over / off");
	CHECK(!cid_is_due(1000 + 600000, 1, CID_EVERY), "the GMRS clock is another one");
	cid_over_start(5000, 0);
	CHECK(cid_clock_left(1000, 0) == 540000, "a second over doesn't restart the clock");
	cid_over_start(100000, 1);
	CHECK(!cid_is_due(100000 + 839999, 1, CID_CLOCK) && cid_is_due(100000 + 840000, 1, CID_CLOCK), "GMRS: due at 14:00 (15 less the margin)");
	CHECK(cid_is_due(1000 + 540000, 0, CID_CLOCK), "ham still due");
	// the clock across the 32-bit millisecond counter's wrap (49 days)
	cid_clock_reset(); cid_over_start(0xFFFFFFFFu - 1000, 0);
	CHECK(!cid_is_due(0xFFFFFFFFu - 1000 + 539999u, 0, CID_CLOCK) && cid_is_due(0xFFFFFFFFu - 1000 + 540000u, 0, CID_CLOCK), "wrap of the counter");
}
// A radio's encoder: asks for a frame every 20 ms while keyed. Returns the ms keyed after PTT was let go, and how it ended.
typedef struct { uint32_t keyed_ms; int ok; const char *why; long energy; int lead_silent; int frames; } run_t;
static run_t run(const char *call, int method, uint32_t hz, int mode, int batt, int stall_after_ms, int key_at, int hz_change_at, int batt_drop_at, int tx_lost_at)
{
	run_t r = { 0, 0, "", 0, 1, 0 };
	cid_clock_reset(); cid_over_start(1000, cid_gmrs_hz(hz));
	uint32_t t0 = 100000;
	if (!cid_start(t0, call, method, hz, mode, batt, dec, 10000, CID_LEAD_MS)) { r.why = cid_why(); return r; }
	for (uint32_t ms = 0; ms < 60000; ms += 10) {
		uint32_t now = t0 + ms;
		cid_in_t in = ok_in(hz, mode);
		if (key_at >= 0 && (int)ms >= key_at) in.key = 1;
		if (hz_change_at >= 0 && (int)ms >= hz_change_at) in.hz = hz + 12500;
		if (batt_drop_at >= 0 && (int)ms >= batt_drop_at) in.battery = 5;
		if (tx_lost_at >= 0 && (int)ms >= tx_lost_at) in.tx = 0;
		if (cid_tick(now, &in) == CID_UNKEY) { r.keyed_ms = ms; r.ok = cid_done_ok(); r.why = cid_why(); return r; }
		if (method == CID_VOICE && ms % 20 == 0 && (stall_after_ms < 0 || (int)ms < stall_after_ms)) {
			int16_t x[160]; cid_fill(x, 160); r.frames++;
			for (int i = 0; i < 160; i++) { r.energy += abs(x[i]); if (ms < CID_LEAD_MS && x[i]) r.lead_silent = 0; }
		}
	}
	r.keyed_ms = 60000; r.why = "NEVER UNKEYED";
	return r;
}
static void t_play(void)
{
	run_t r = run("WRAB123", CID_VOICE, 462700000, 3, 80, -1, -1, -1, -1, -1);
	CHECK(r.ok && r.keyed_ms <= CID_CAP_MS && r.keyed_ms >= 3000, "voice WRAB123: said whole in %u ms (%s)", (unsigned)r.keyed_ms, r.why);
	CHECK(r.keyed_ms <= cid_voice_ms("WRAB123", CID_LEAD_MS) + 20 && r.keyed_ms + 20 >= cid_voice_ms("WRAB123", CID_LEAD_MS) - 20, "its length is what was planned: %u vs %u", (unsigned)r.keyed_ms, (unsigned)cid_voice_ms("WRAB123", CID_LEAD_MS));
	CHECK(r.energy > 100000 && r.lead_silent, "speech came out (%ld), after a silent lead", r.energy);
	CHECK(!cid_is_due(100000 + 10000, 1, CID_EVERY), "said whole: that clock starts again");
	printf("     voice ID of WRAB123: %u ms; of W1ABC: %u ms; longest 7 (XRAY...): %u ms\n", (unsigned)cid_voice_ms("WRAB123", CID_LEAD_MS), (unsigned)cid_voice_ms("W1ABC", CID_LEAD_MS), (unsigned)cid_voice_ms("XJXJXJX", CID_LEAD_MS));
	r = run("W1ABC", CID_CW, 146520000, 0, 80, -1, -1, -1, -1, -1);
	CHECK(r.ok && r.keyed_ms <= CID_CAP_MS, "Morse W1ABC: sent whole in %u ms (%s)", (unsigned)r.keyed_ms, r.why);
	r = run("W1ABC", CID_VOICE, 438000000, 1, -1, -1, -1, -1, -1, -1);
	CHECK(r.ok, "battery not known: plays");
	// refusals
	CHECK(!cid_start(0, "", CID_VOICE, 438000000, 1, 80, dec, 10000, CID_LEAD_MS) && cid_why()[0], "no call sign");
	CHECK(!cid_start(0, "W1ABC", CID_VOICE, 438000000, 1, 10, dec, 10000, CID_LEAD_MS) && !cid_active(), "battery at 10%%: refused");
	CHECK(!cid_start(0, "W1ABC", CID_VOICE, 438000000, 1, 0, dec, 10000, CID_LEAD_MS), "battery at 0%%: refused");
	CHECK(cid_start(0, "W1ABC", CID_VOICE, 438000000, 1, 11, dec, 10000, CID_LEAD_MS), "battery at 11%%: plays"); cid_abort("x");
	CHECK(!cid_start(0, "W1ABC", CID_NONE, 438000000, 1, 80, dec, 10000, CID_LEAD_MS), "no method");
	CHECK(!cid_start(0, "W1/ABC", CID_VOICE, 438000000, 1, 80, dec, 10000, CID_LEAD_MS), "unspeakable");
	CHECK(!cid_start(0, "W1ABC", CID_VOICE, 438000000, 1, 80, 0, 10000, CID_LEAD_MS), "no decoder RAM");
	// (no 8-character call sign of this table is over the cap: the longest words, X-ray and Juliet, say in under 8 s. If a new
	// table ever makes one so, cid_start refuses it whole instead of cutting it: that path is the check below)
	CHECK(cid_voice_ms("XJXJXJXJ", CID_LEAD_MS) < CID_CAP_MS && cid_voice_ms("XJXJXJXJ", CID_LEAD_MS) > 0, "the worst call sign of 8 says in %u ms, under the cap", (unsigned)cid_voice_ms("XJXJXJXJ", CID_LEAD_MS));
	cid_abort("test");
	CHECK(cid_tick(0, &(cid_in_t){ 1, 0, 0, 1, 438000000, 80 }) == CID_UNKEY, "no player: UNKEY");
}
static int stream(const char *call, int chunk, uint32_t lead, int16_t *out, int max)
{
	cid_clock_reset();
	if (!cid_start(5000, call, CID_VOICE, 438000000, 3, 80, dec, 10000, lead)) return -1;
	int n = 0;
	while (n + chunk <= max) {
		cid_fill(out + n, chunk); n += chunk;
		if (cid_tick(5000 + (uint32_t)n / 8, &(cid_in_t){ 1, 0, 0, 3, 438000000, 80 }) == CID_UNKEY) break;
	}
	return n;
}
static void t_chunks(void)
{
	// the coders ask for 160 samples a frame, the simulator's physical layer for 80: the same sound either way, no sample lost or doubled
	static int16_t a[8000 * 9], b[8000 * 9];
	int na = stream("WRAB123", 160, CID_LEAD_MS, a, (int)(sizeof a / 2));
	CHECK(na > 0 && na == (int)(cid_voice_ms("WRAB123", CID_LEAD_MS) * 8) , "160 at a time: %d samples (%u planned)", na, (unsigned)(cid_voice_ms("WRAB123", CID_LEAD_MS) * 8));
	static const int sizes[] = { 80, 53, 1, 400 };
	for (unsigned i = 0; i < sizeof sizes / sizeof *sizes; i++) {
		int nb = stream("WRAB123", sizes[i], CID_LEAD_MS, b, (int)(sizeof b / 2));
		CHECK(nb >= na && !memcmp(a, b, (size_t)na * 2), "%d at a time: same samples (%d vs %d)", sizes[i], nb, na);
	}
	// a transmission of its own: a longer lead, and still inside the cap with the whole of WRAB123
	CHECK(cid_voice_ms("WRAB123", CID_LEAD_LIVE_MS) <= 7000 && cid_voice_ms("WRAB123", CID_LEAD_LIVE_MS) > cid_voice_ms("WRAB123", CID_LEAD_MS), "live ID of WRAB123: %u ms", (unsigned)cid_voice_ms("WRAB123", CID_LEAD_LIVE_MS));
	{	// the longest the app takes: the 8 longest clips as a temporary call sign (a woman's voice is slower than the first one), live
		int order[CALLID_CLIPS]; for (int i = 0; i < CALLID_CLIPS; i++) order[i] = i;
		for (int i = 0; i < CALLID_CLIPS; i++) for (int j = i + 1; j < CALLID_CLIPS; j++)
			if (callid_off[order[j] + 1] - callid_off[order[j]] > callid_off[order[i] + 1] - callid_off[order[i]]) { int t = order[i]; order[i] = order[j]; order[j] = t; }
		char w8[CID_CALL_MAX + 1], w6[7]; for (int i = 0; i < CID_CALL_MAX; i++) w8[i] = (char)(order[i] < 26 ? 'A' + order[i] : '0' + order[i] - 26); w8[CID_CALL_MAX] = 0;
		memcpy(w6, w8, 6); w6[6] = 0;
		CHECK(cid_voice_ms(w8, CID_LEAD_LIVE_MS) <= CID_CAP_MS, "the 8 longest clips (%s), live: %u ms in the %u ms cap", w8, (unsigned)cid_voice_ms(w8, CID_LEAD_LIVE_MS), (unsigned)CID_CAP_MS);
		CHECK(cid_voice_ms(w6, CID_LEAD_LIVE_MS) <= CID_CAP_MS - 1000, "the 6 longest (a ham call sign), live: %u ms", (unsigned)cid_voice_ms(w6, CID_LEAD_LIVE_MS));
	}
	int nl = stream("WRAB123", 160, CID_LEAD_LIVE_MS, b, (int)(sizeof b / 2)); int sil = 1;
	for (int i = 0; i < (int)(CID_LEAD_LIVE_MS * 8) - 160; i++) if (b[i]) sil = 0;
	CHECK(nl > 0 && sil, "live lead is silent");
	cid_abort("x");
}
static void t_abort(void)
{
	// every cause, at every moment of the ID: the very next turn says UNKEY, and the clock is not reset
	static const struct { const char *name; int key, hz, batt, tx; } c[] = { { "key/PTT", 1, -1, -1, -1 }, { "channel change", -1, 1, -1, -1 }, { "battery low", -1, -1, 1, -1 }, { "radio ended TX", -1, -1, -1, 1 } };
	for (int m = 0; m < 2; m++) for (unsigned k = 0; k < sizeof c / sizeof *c; k++) for (int at = 0; at <= 4000; at += 10) {
		int method = m ? CID_CW : CID_VOICE;
		run_t r = run("WRAB123", method, m ? 146520000 : 467700000, m ? 0 : 7, 80, -1, c[k].key >= 0 ? at : -1, c[k].hz >= 0 ? at : -1, c[k].batt >= 0 ? at : -1, c[k].tx >= 0 ? at : -1);
		if (!(r.keyed_ms <= (uint32_t)at + 10 && !r.ok)) { CHECK(0, "%s at %d ms (%s): unkeyed after %u ms, ok=%d", c[k].name, at, m ? "CW" : "voice", (unsigned)r.keyed_ms, r.ok); break; }
		CHECK(cid_is_due(100000, cid_gmrs_hz(m ? 146520000 : 467700000), CID_EVERY), "an ID that was cut off is still due");
	}
	// PTT / a key read by the tick AND by the abort call: after cid_abort the tick says UNKEY and fill gives silence
	cid_clock_reset(); cid_over_start(0, 0);
	CHECK(cid_start(1000, "W1ABC", CID_VOICE, 438000000, 1, 80, dec, 10000, CID_LEAD_MS), "start");
	int16_t x[160]; cid_fill(x, 160); cid_abort("Stopped");
	CHECK(!cid_active() && cid_tick(1010, &(cid_in_t){ 1, 0, 0, 1, 438000000, 80 }) == CID_UNKEY, "after abort: UNKEY");
	cid_fill(x, 160); int s = 0; for (int i = 0; i < 160; i++) s |= x[i]; CHECK(!s, "after abort: silence from the coder");
	CHECK(!strcmp(cid_why(), "Stopped") && cid_is_due(2000, 0, CID_EVERY), "reason kept, still due");
	cid_abort("again"); CHECK(!strcmp(cid_why(), "Stopped"), "a second abort changes nothing");
}
static void t_cap(void)
{
	// the source stops giving frames (a stuck encoder, a stalled queue): the cap still unkeys, at exactly the cap
	for (int stall = 0; stall <= 3000; stall += 100) {
		run_t r = run("W1ABC", CID_VOICE, 438000000, 3, 80, stall, -1, -1, -1, -1);
		CHECK(!r.ok && r.keyed_ms == CID_CAP_MS && !strcmp(r.why, "Time limit"), "stall at %d ms: unkeyed after %u ms (%s)", stall, (unsigned)r.keyed_ms, r.why);
	}
	// the main loop itself stalls: the first tick after the cap says UNKEY, whenever it comes
	CHECK(cid_start(500, "W1ABC", CID_VOICE, 438000000, 3, 80, dec, 10000, CID_LEAD_MS), "start");
	CHECK(cid_tick(500 + CID_CAP_MS - 1, &(cid_in_t){ 1, 0, 0, 3, 438000000, 80 }) == CID_KEEP, "1 ms before the cap: still keyed");
	CHECK(cid_tick(500 + CID_CAP_MS, &(cid_in_t){ 1, 0, 0, 3, 438000000, 80 }) == CID_UNKEY, "at the cap: UNKEY");
	CHECK(cid_start(500, "W1ABC", CID_VOICE, 438000000, 3, 80, dec, 10000, CID_LEAD_MS), "start");
	CHECK(cid_tick(500 + 7 * CID_CAP_MS, &(cid_in_t){ 1, 0, 0, 3, 438000000, 80 }) == CID_UNKEY, "long after the cap: UNKEY");
	// the cap across the 32-bit millisecond counter's wrap
	CHECK(cid_start(0xFFFFFFFFu - 2000, "W1ABC", CID_VOICE, 438000000, 3, 80, dec, 10000, CID_LEAD_MS), "start near the wrap");
	CHECK(cid_tick(0xFFFFFFFFu - 1000, &(cid_in_t){ 1, 0, 0, 3, 438000000, 80 }) == CID_KEEP, "before the wrap: keyed");
	CHECK(cid_tick(CID_CAP_MS - 2002, &(cid_in_t){ 1, 0, 0, 3, 438000000, 80 }) == CID_KEEP, "after the wrap, 1 ms inside the cap: keyed");
	CHECK(cid_tick(CID_CAP_MS - 2001, &(cid_in_t){ 1, 0, 0, 3, 438000000, 80 }) == CID_UNKEY, "after the wrap, at the cap: UNKEY");
	// the cap is the cap of the player, no matter how it was planned
	CHECK(CID_CAP_MS <= 8000, "cap");
}
#ifndef STRESS
#define STRESS 20000	// (fewer where it runs on translated machine code: tests/image)
#endif
static void t_stress(void)
{
	// random call signs, methods and interference, STRESS runs: the invariants of the one promise
	srand(7);
	static const char al[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789";
	int started = 0, kept_too_long = 0, kept_after_unkey = 0, kept_with_cause = 0;
	for (int it = 0; it < STRESS; it++) {
		char call[9]; int len = 1 + rand() % 8; for (int i = 0; i < len; i++) call[i] = al[rand() % 36]; call[len] = 0;
		int method = rand() % 2 ? CID_VOICE : CID_CW; uint32_t hz = rand() % 2 ? 467700000u : 146520000u, t0 = (uint32_t)rand() * 7919u + (uint32_t)rand();
		if (!cid_start(t0, call, method, hz, 3, 20 + rand() % 80, dec, 10000, CID_LEAD_MS)) continue;
		started++;
		int cause_at = rand() % 12000, cause = rand() % 6, stalled = 0, unkeyed = 0; uint32_t t = t0;
		for (int step = 0; step < 1500; step++) {
			t += (uint32_t)(1 + rand() % 40);		// a main loop that runs unevenly, 1..40 ms a turn
			cid_in_t in = ok_in(hz, 3);
			int caused = (int)(t - t0) >= cause_at;
			if (caused) switch (cause) { case 0: in.key = 1; break; case 1: in.ptt = 1; break; case 2: in.hz += 25000; break; case 3: in.battery = 3; break; case 4: in.tx = 0; break; case 5: stalled = 1; break; }
			int a = cid_tick(t, &in);
			if (unkeyed && a == CID_KEEP) kept_after_unkey++;
			if (a == CID_UNKEY) unkeyed = 1;
			if (a == CID_KEEP && (t - t0) >= CID_CAP_MS) kept_too_long++;
			if (a == CID_KEEP && caused && cause != 5) kept_with_cause++;
			if (method == CID_VOICE && !stalled && !unkeyed) { int16_t x[160]; cid_fill(x, 160); }
			if (unkeyed) break;
		}
		if (!unkeyed) { kept_too_long++; cid_abort("test"); }
		CHECK(!cid_active(), "not active after UNKEY");
	}
	CHECK(started > STRESS / 4, "stress started %d", started);
	CHECK(!kept_too_long && !kept_after_unkey && !kept_with_cause, "stress: kept past the cap %d, kept after UNKEY %d, kept with a cause present %d", kept_too_long, kept_after_unkey, kept_with_cause);
	printf("     stress: %d IDs started of %d tries, all unkeyed inside the cap\n", started, STRESS);
}
static void t_tone(void)
{
	CHECK(cid_tone_hz(0) == 700, "an unset byte (or an older radio's) reads 700 Hz");
	CHECK(cid_tone_hz(cid_tone_byte(0, 400)) == 400 && cid_tone_hz(cid_tone_byte(0, 1000)) == 1000, "the range ends, 400 and 1000, come back");
	CHECK(cid_tone_hz(cid_tone_byte(0, 100)) == 400 && cid_tone_hz(cid_tone_byte(0, 5000)) == 1000, "past the ends it is held at them");
	CHECK(cid_tone_byte(0x30, 700) == 0x30 && cid_tone_byte(0xA5, 700) == 0xA0, "700 is step 0; the high nibble (the Morse / Voice choice) is kept");
	for (int hz = 400; hz <= 1000; hz += 50) CHECK(cid_tone_hz(cid_tone_byte(0, hz)) == hz, "each step comes back: %d", hz);
	CHECK(cid_tone_hz(cid_tone_byte(0, 724)) == 700 && cid_tone_hz(cid_tone_byte(0, 726)) == 750, "between steps: the nearest");
	CHECK(cid_tone_hz(7) == 700 && cid_tone_hz(8) == 700 && cid_tone_hz(9) == 700, "steps out of the range (+7, -8, -7) read 700");
	CHECK(cid_tone_hz(0x16) == 1000 && cid_tone_hz(0xFA) == 400, "only the low nibble counts (the high one is kept for the other setting)");
	cid_set_tone(400);
	CHECK(cid_start(0, "E", CID_CW, 146520000, 0, 80, 0, 0, CID_LEAD_MS), "start E at 400");
	int hz = 0; for (uint32_t t = 0; t < 2000; t++) if (cid_tone(t)) hz = cid_tone(t);
	CHECK(hz == 400, "the tone is the pitch set: %d", hz);
	cid_set_tone(1000);	// changed while it runs: the one running keeps its own
	hz = 0; for (uint32_t t = 0; t < 2000; t++) if (cid_tone(t)) hz = cid_tone(t);
	CHECK(hz == 400, "a running ID keeps the pitch it started with: %d", hz); cid_abort("x");
	cid_set_tone(399); CHECK(cid_start(0, "E", CID_CW, 146520000, 0, 80, 0, 0, CID_LEAD_MS), "start"); hz = 0; for (uint32_t t = 0; t < 2000; t++) if (cid_tone(t)) hz = cid_tone(t);
	CHECK(hz == 700, "out of range: 700"); cid_abort("x"); cid_set_tone(700);
}
static void t_cw(void)
{
	CHECK(cid_start(0, "E", CID_CW, 146520000, 0, 80, 0, 0, CID_LEAD_MS), "start E");
	int on = 0; for (uint32_t t = 0; t < 2000; t++) if (cid_tone(t) == CID_CW_HZ) on++;
	CHECK(on == (int)CID_CW_DOT_MS, "one dot of tone: %d ms", on); cid_abort("x");
	CHECK(cid_tone(100) == 0, "no tone when not running");
	CHECK(cid_start(0, "T", CID_CW, 146520000, 0, 80, 0, 0, CID_LEAD_MS), "start T");
	on = 0; for (uint32_t t = 0; t < 2000; t++) if (cid_tone(t) == CID_CW_HZ) on++;
	CHECK(on == 3 * (int)CID_CW_DOT_MS, "a dash is 3 dots: %d ms", on);
	// the speed as sent: 47 CFR 97.119 caps an automatic Morse ID at 20 wpm. PARIS is 50 dots with its word gap: 44 up to the end of the last dot's gap
	CHECK(CID_CW_WPM <= 20 && CID_CW_DOT_MS * 20u >= 1200u, "a dot of %u ms is 20 wpm or slower", (unsigned)CID_CW_DOT_MS);
	CHECK(cid_cw_ms("PARIS", 0) - CID_CW_TAIL_MS == 44u * CID_CW_DOT_MS, "PARIS is 44 dots to the last gap: %u ms", (unsigned)(cid_cw_ms("PARIS", 0) - CID_CW_TAIL_MS));
	CHECK((60000u * 1000u) / (50u * CID_CW_DOT_MS) <= 20000u, "50 dots a word: %u.%03u wpm", (unsigned)(60000u / (50u * CID_CW_DOT_MS)), (unsigned)((60000u * 1000u / (50u * CID_CW_DOT_MS)) % 1000u));
	// the longest ham call sign the app takes is 6 characters: sent as its own transmission (900 ms lead) it fits the 8 s cap with up to 3 digits as long as a 0
	CHECK(cid_cw_ms("0Q0J0Y", CID_LEAD_LIVE_MS) <= CID_CAP_MS, "6 characters, 3 zeros, live: %u ms in %u", (unsigned)cid_cw_ms("0Q0J0Y", CID_LEAD_LIVE_MS), (unsigned)CID_CAP_MS);
	CHECK(cid_cw_ms("WA6ABC", CID_LEAD_LIVE_MS) <= CID_CAP_MS && cid_cw_ms("VK2ABCD", CID_LEAD_LIVE_MS) <= CID_CAP_MS, "real call signs fit live (WA6ABC %u ms, VK2ABCD %u ms)", (unsigned)cid_cw_ms("WA6ABC", CID_LEAD_LIVE_MS), (unsigned)cid_cw_ms("VK2ABCD", CID_LEAD_LIVE_MS));
	CHECK(!cid_start(0, "000000", CID_CW, 146520000, 0, 80, 0, 0, CID_LEAD_LIVE_MS) && cid_why()[0], "000000 live is too long for the cap: refused with a reason (%s), the cap stays", cid_why()); cid_abort("x");
	CHECK(cid_tone(CID_LEAD_MS - 1) == 0, "starts after the lead");
	CHECK(cid_cw_ms("W1ABC", CID_LEAD_MS) > 0 && cid_cw_ms("W1ABC", CID_LEAD_MS) < CID_CAP_MS && cid_cw_ms("WRAB123", CID_LEAD_MS) < CID_CAP_MS, "Morse of a call sign fits the cap (W1ABC %u ms, WRAB123 %u ms)", (unsigned)cid_cw_ms("W1ABC", CID_LEAD_MS), (unsigned)cid_cw_ms("WRAB123", CID_LEAD_MS));
	CHECK(cid_cw_ms("W/1", CID_LEAD_MS) == 0, "can't send a slash");
}
int main(void)
{
	t_gmrs(); t_method(); t_pack(); t_speak(); t_clips(); t_clock(); t_play(); t_chunks(); t_abort(); t_cap(); t_tone(); t_cw(); t_stress();
	printf("%d checks, %d failed\n", n, bad);
	return bad != 0;
}
