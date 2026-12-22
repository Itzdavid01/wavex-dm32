// SPDX-License-Identifier: GPL-3.0-or-later
// WaveX DM-32: the call sign ID (callid.h). Pure logic: the host tests link this file with the clip table and the Codec 2 decoder.
#ifndef WAVEX_NO_CALLID		// (left out of this build)
#include "callid.h"
#include "callid_clips.h"
#include "c2/codec2_hifi_3200_dec.h"

_Static_assert(sizeof(struct codec2_hifi_dec) <= CID_DEC_BYTES, "CID_DEC_BYTES: the decoder's state is larger");

// ---------------------------------------------------------------- which call sign
int cid_gmrs_hz(uint32_t hz) { return (hz >= 462550000u && hz <= 462725000u) || (hz >= 467550000u && hz <= 467725000u); }
const char *cid_pick(uint32_t hz, const char *radio, const char *ham, const char *gmrs, const char *temp, int temp_gmrs)
{
	int g = cid_gmrs_hz(hz);
	if (temp && temp[0] && (temp_gmrs != 0) == g) return temp;	// (a temporary one is for the kind of frequency it was set on)
	if (g) return gmrs && gmrs[0] ? gmrs : "";			// GMRS: its own call sign or none, never the ham one
	return ham && ham[0] ? ham : radio ? radio : "";
}
int cid_method(int mode, uint32_t hz, int ham_band, const char **why)
{
	static const char *w; if (!why) why = &w;
	*why = "";
	if (mode == 8) { *why = "D-STAR: no voice ID yet"; return CID_NONE; }	// its coder holds the RAM the clips are decoded in
	if (mode >= 1 && mode <= 7) return CID_VOICE;
	if (mode != 0) { *why = "No ID in this mode"; return CID_NONE; }
	if (cid_gmrs_hz(hz)) { *why = "GMRS FM: no voice ID path yet"; return CID_NONE; }
	if (ham_band) return CID_CW;
	*why = "FM ID: ham bands only";
	return CID_NONE;
}

// ---------------------------------------------------------------- keeping a call sign
static int code_of(char c) { return c >= 'A' && c <= 'Z' ? 1 + c - 'A' : c >= 'a' && c <= 'z' ? 1 + c - 'a' : c >= '0' && c <= '9' ? 27 + c - '0' : 0; }
int cid_text_ok(const char *s)
{
	int n = 0;
	for (; s && s[n]; n++) if (!code_of(s[n]) || n >= CID_CALL_MAX) return 0;
	return n > 0;
}
void cid_pack(const char *s, int n, uint8_t *out, int bytes)
{
	uint64_t v = 0; int len = 0;
	while (s && len < n && s[len]) len++;		// (never reads past the end of the text)
	for (int i = n - 1; i >= 0; i--) v = v * 40 + (uint64_t)(i < len ? code_of(s[i]) : 0);
	for (int i = 0; i < bytes; i++) out[i] = (uint8_t)(v >> (8 * i));
}
void cid_unpack(const uint8_t *in, int bytes, char *out, int n)
{
	uint64_t v = 0; int k = 0;
	for (int i = bytes - 1; i >= 0; i--) v = v << 8 | in[i];
	for (int i = 0; i < n; i++) { int c = (int)(v % 40); v /= 40; if (!c || c > 36) break; out[k++] = (char)(c <= 26 ? 'A' + c - 1 : '0' + c - 27); }
	out[k] = 0;
}

// ---------------------------------------------------------------- the clock (one for each call sign)
static uint16_t cw_hz = CID_CW_HZ;
int cid_tone_hz(uint8_t b)
{
	int s = b & 15; if (s >= 8) s -= 16;
	int hz = CID_CW_HZ + s * CID_TONE_STEP;
	return hz < CID_TONE_MIN || hz > CID_TONE_MAX ? CID_CW_HZ : hz;
}
uint8_t cid_tone_byte(uint8_t old, int hz)
{
	if (hz < CID_TONE_MIN) hz = CID_TONE_MIN;
	if (hz > CID_TONE_MAX) hz = CID_TONE_MAX;
	int s = (hz - CID_CW_HZ + (hz >= CID_CW_HZ ? CID_TONE_STEP / 2 : -CID_TONE_STEP / 2)) / CID_TONE_STEP;	// (to the nearest step)
	return (uint8_t)((old & 0xF0) | (s & 15));
}
void cid_set_tone(int hz) { cw_hz = (uint16_t)(hz >= CID_TONE_MIN && hz <= CID_TONE_MAX ? hz : CID_CW_HZ); }
static struct { uint8_t armed; uint32_t since; } clk[2];
void cid_clock_reset(void) { clk[0].armed = clk[1].armed = 0; }
void cid_over_start(uint32_t now, int g) { g = g != 0; if (!clk[g].armed) { clk[g].armed = 1; clk[g].since = now; } }
static uint32_t span(int g) { return g ? CID_GMRS_MS : CID_HAM_MS; }
uint32_t cid_clock_left(uint32_t now, int g)
{
	g = g != 0;
	if (!clk[g].armed) return 0;
	uint32_t at = now - clk[g].since, due = span(g) - CID_MARGIN_MS;
	return at >= due ? 0 : due - at;
}
int cid_is_due(uint32_t now, int g, int when)
{
	g = g != 0;
	if (when == CID_OFF || !clk[g].armed) return 0;		// nothing was sent since the last ID: nothing to say
	return when == CID_EVERY || cid_clock_left(now, g) == 0;
}

// ---------------------------------------------------------------- the player
enum { P_IDLE, P_RUN };
static struct {
	uint8_t st, method, gmrs, ok, mode, nclip, nseg;
	uint32_t t0, deadline, hz, planned;
	uint8_t clip[CID_CALL_MAX];
	uint16_t seg[160];			// Morse: tone and silence lengths in ms, tone first
	struct codec2_hifi_dec *dec;
	int level;
	uint32_t frame, frames;		// voice: the frame being made, the frames in all (lead, words, gaps, tail)
	uint16_t fstart[CID_CALL_MAX + 1];	// the frame each word starts on
	uint16_t tone;				// Morse: the pitch it was started with
	uint8_t fin, pv;			// pv: played here through the speaker, the radio never keyed
	uint32_t lead; int pos; int16_t buf[160];	// voice: the frame being given out, and where in it
} P;
static const char *why = "";

static const char *const cw[36] = { ".-", "-...", "-.-.", "-..", ".", "..-.", "--.", "....", "..", ".---", "-.-", ".-..", "--", "-.", "---", ".--.", "--.-",
	".-.", "...", "-", "..-", "...-", ".--", "-..-", "-.--", "--..", "-----", ".----", "..---", "...--", "....-", ".....", "-....", "--...", "---..", "----." };
int cid_speak(const char *s, uint8_t *o, int max)
{
	int n = 0;
	for (; s && s[n]; n++) {
		int c = code_of(s[n]);
		if (!c || n >= max) return -1;
		o[n] = (uint8_t)(c <= 26 ? c - 1 : 26 + c - 27);
	}
	return n;
}
uint32_t cid_voice_ms(const char *call, uint32_t lead)
{
	uint8_t k[CID_CALL_MAX]; int n = cid_speak(call, k, CID_CALL_MAX);
	if (n <= 0) return 0;
	uint32_t ms = lead / 20 * 20 + CID_TAIL_MS + (uint32_t)(n - 1) * CID_GAP_MS;
	for (int i = 0; i < n; i++) ms += (uint32_t)(callid_off[k[i] + 1] - callid_off[k[i]]) * 20u;
	return ms;
}
static int cw_plan(const char *call, uint16_t *seg, int max, uint32_t *ms, uint32_t lead)
{
	uint32_t dot = CID_CW_DOT_MS, t = lead; int n = 0;
	for (int i = 0; call[i]; i++) {
		int c = code_of(call[i]); if (!c) return 0;
		const char *e = cw[c <= 26 ? c - 1 : 26 + c - 27];
		if (i) { if (n < 1 || n >= max) return 0; seg[n - 1] = (uint16_t)(seg[n - 1] + dot * 2); t += dot * 2; }	// (the gap after a letter: 3 dots, one is there)
		for (; *e; e++) {
			uint32_t on = *e == '-' ? dot * 3 : dot;
			if (n + 2 > max) return 0;
			seg[n++] = (uint16_t)on; seg[n++] = (uint16_t)dot; t += on + dot;
		}
	}
	if (ms) *ms = t + CID_CW_TAIL_MS;
	return n;
}
uint32_t cid_cw_ms(const char *call, uint32_t lead) { uint16_t s[160]; uint32_t ms; return cw_plan(call, s, 160, &ms, lead) ? ms : 0; }
uint32_t cid_planned_ms(void) { return P.planned; }
const char *cid_why(void) { return why; }
int cid_active(void) { return P.st == P_RUN; }
int cid_done_ok(void) { return P.ok; }
static void stop(const char *w, int ok) { P.st = P_IDLE; P.ok = (uint8_t)ok; why = w; P.fin = 0; if (ok) clk[P.gmrs != 0].armed = 0; }	// said whole: that call sign's clock starts again
void cid_abort(const char *w) { if (P.st == P_RUN) stop(w, 0); }

int cid_start(uint32_t now, const char *call, int method, uint32_t hz, int mode, int battery, void *dec, int level, uint32_t lead)
{
	P.st = P_IDLE; P.ok = 0; P.pv = 0; why = "";
	if (!call || !call[0]) { why = "No call sign set"; return 0; }
	if (battery >= 0 && battery <= CID_LOW_PCT) { why = "Battery low: no ID"; return 0; }
	P.nclip = 0; P.nseg = 0; P.frame = P.frames = 0; P.fin = 0; P.dec = 0;
	if (method == CID_VOICE) {
		int n = cid_speak(call, P.clip, CID_CALL_MAX);
		if (n <= 0) { why = "Call sign can't be said"; return 0; }
		if (!dec) { why = "No room for the voice"; return 0; }
		P.nclip = (uint8_t)n; P.planned = cid_voice_ms(call, lead);
		uint32_t f = lead / 20;
		for (int i = 0; i < n; i++) {
			P.fstart[i] = (uint16_t)f;
			f += (uint32_t)(callid_off[P.clip[i] + 1] - callid_off[P.clip[i]]) + (i + 1 < n ? CID_GAP_MS / 20 : 0);
		}
		P.fstart[n] = (uint16_t)f; P.frames = f + CID_TAIL_MS / 20;
		P.dec = (struct codec2_hifi_dec *)dec; codec2_hifi_3200_dec_init(P.dec);
	} else if (method == CID_CW) {
		uint32_t ms; int n = cw_plan(call, P.seg, 160, &ms, lead);
		if (!n) { why = "Call sign can't be sent"; return 0; }
		P.nseg = (uint8_t)n; P.planned = ms;
	} else { why = "No ID here"; return 0; }
	if (P.planned > CID_CAP_MS) { why = "Call sign too long to say in time"; return 0; }
	P.method = (uint8_t)method; P.mode = (uint8_t)mode; P.hz = hz; P.level = level;
	P.tone = cw_hz;
	P.t0 = now; P.deadline = now + CID_CAP_MS; P.lead = lead; P.pos = 160;
	P.gmrs = (uint8_t)cid_gmrs_hz(hz);
	P.st = P_RUN;
	return 1;
}
void cid_set_preview(void) { if (P.st == P_RUN) P.pv = 1; }	// right after cid_start: this one is only played here
static void pv_stop(const char *w) { P.st = P_IDLE; P.ok = 0; why = w; P.fin = 0; }	// (a preview ends without touching either call sign's clock)
int cid_tick(uint32_t now, const cid_in_t *in)
{
	if (P.st != P_RUN) return CID_UNKEY;			// nothing running: never keep the radio keyed
	if ((int32_t)(now - P.deadline) >= 0) { if (P.pv) pv_stop("Time limit"); else stop("Time limit", 0); return CID_UNKEY; }
	if (P.pv) {					// a preview: the radio must NOT be keyed (tx is a reason to stop), a key or PTT stops it
		if (!in || in->tx) { pv_stop("Transmitting"); return CID_UNKEY; }
		if (in->key || in->ptt) { pv_stop("Stopped"); return CID_UNKEY; }
		if (in->hz != P.hz || in->mode != P.mode) { pv_stop("Channel changed"); return CID_UNKEY; }
		if (P.method == CID_CW ? now - P.t0 >= P.planned : P.fin) { pv_stop(""); return CID_UNKEY; }	// played whole
		return CID_KEEP;
	}
	if (!in || !in->tx) { stop("Transmission ended", 0); return CID_UNKEY; }
	if (in->key || in->ptt) { stop("Stopped", 0); return CID_UNKEY; }
	if (in->hz != P.hz || in->mode != P.mode) { stop("Channel changed", 0); return CID_UNKEY; }
	if (in->battery >= 0 && in->battery <= CID_LOW_PCT) { stop("Battery low", 0); return CID_UNKEY; }
	if (P.method == CID_CW ? now - P.t0 >= P.planned : P.fin) { stop("", 1); return CID_UNKEY; }	// said whole
	return CID_KEEP;
}
int cid_tone(uint32_t now)
{
	if (P.st != P_RUN || P.method != CID_CW) return 0;
	uint32_t t = now - P.t0;
	if (t < P.lead) return 0;
	t -= P.lead;
	for (int i = 0; i < P.nseg; i++) { if (t < P.seg[i]) return i % 2 ? 0 : P.tone; t -= P.seg[i]; }
	return 0;
}
static void next_frame(void)		// the next 20 ms: silence (lead, gaps, tail) or a word's frame, decoded
{
	uint32_t f = P.frame++;
	for (int i = 0; i < 160; i++) P.buf[i] = 0;
	for (int w = 0; w < P.nclip; w++) {
		uint32_t a = P.fstart[w], len = (uint32_t)(callid_off[P.clip[w] + 1] - callid_off[P.clip[w]]);
		if (f < a || f >= a + len) continue;
		int16_t pcm[160];
		codec2_hifi_3200_decode(P.dec, pcm, callid_bits + (callid_off[P.clip[w]] + (f - a)) * 8);
		for (int i = 0; i < 160; i++) P.buf[i] = (int16_t)((int32_t)pcm[i] * P.level / 20000);
	}
}
void cid_fill(int16_t *x, int n)
{
	for (int i = 0; i < n; i++) {
		x[i] = 0;
		if (P.st != P_RUN || P.method != CID_VOICE) continue;
		if (P.pos >= 160) {
			if (P.frame >= P.frames) { P.fin = 1; continue; }
			next_frame(); P.pos = 0;
		}
		x[i] = P.buf[P.pos++];
		if (P.pos >= 160 && P.frame >= P.frames) P.fin = 1;	// the last sample of the tail is out
	}
}
#endif
