// SPDX-License-Identifier: GPL-3.0-or-later
#include "mcw.h"

#define MS 8			// samples in a millisecond
#define LEAD (1000 * MS)	// a receiver opens during it (WaveX plays D-STAR from the second superframe on, 0.3 s in)
#define TAIL (500 * MS)		// what still waits to go out is silence when the over ends (DMR drops it: up to 24 frames)
#define EDGE 40			// 5 ms raised-cosine edges: no key clicks
#define STEP 7			// 700 Hz, in steps of 100 Hz (80 samples hold a whole number of cycles)

static const int16_t quarter[21] = { 0, 1285, 2563, 3825, 5063, 6270, 7438, 8561, 9630, 10641, 11585, 12458, 13255,
	13970, 14598, 15137, 15582, 15931, 16182, 16333, 16384 };	// a quarter sine, Q14
static int sine(int k)		// k: 80ths of a turn
{
	k %= 80;
	int s = k >= 40; if (s) k -= 40;
	int v = quarter[k > 20 ? 40 - k : k];
	return s ? -v : v;
}

static char text[MCW_MAX + 1];
static const char *at, *el;	// the next character, the next dot or dash of this one
static mcw_code_t code_of;
static int level, dot, left, len, tone, gap, phase, ending;
static volatile uint8_t on, done;
static void (*src)(int16_t *x, int n);	// not 0: another source in the microphone's place (the call sign ID)

// The vocoder works in frames of 20 ms. A tone that starts or ends inside one comes out with a wrong level, louder or
// missing (at 25 wpm nothing could be read on the PC), so every dot is a whole number of frames and the edges fall
// between them: the speed is the nearest of 5, 6, 7, 8, 9, 10, 12, 15, 20 and 30 wpm
int mcw_dot_ms(int wpm)
{
	if (wpm < 5) wpm = 5;
	if (wpm > 30) wpm = 30;
	int ms = (1200 / wpm + 10) / 20 * 20;
	return ms;
}
void mcw_start(const char *s, int wpm, mcw_code_t code, int lvl)
{
	int n = 0;
	on = 0; src = 0; level = lvl;
	while (s[n] && n < MCW_MAX) { text[n] = s[n]; n++; }
	text[n] = 0;
	at = text; el = ""; code_of = code; dot = mcw_dot_ms(wpm) * MS;
	tone = 0; left = len = LEAD; gap = 0; phase = 0; ending = 0; done = 0;
	on = 1;
}
static void next(void)		// the next stretch of tone or silence
{
	tone = 0;
	if (gap) { left = gap; gap = 0; return; }
	while (!*el) {
		char c = *at;
		if (!c) { if (ending) done = 1; ending = 1; left = TAIL; return; }
		at++;
		if (c == ' ') { left = 4 * dot; return; }	// (with the 3 after the letter: 7)
		el = code_of(c);
		if (!el) el = "";
	}
	tone = 1; phase = 0;
	left = len = *el++ == '-' ? 3 * dot : dot;
	gap = *el ? dot : 3 * dot;
}
void mcw_fill(int16_t *x, int n)
{
	if (src) { src(x, n); return; }
	for (int i = 0; i < n; i++) {
		if (done) { x[i] = 0; continue; }
		while (!left && !done) next();
		if (done) { x[i] = 0; continue; }
		if (!tone) x[i] = 0;
		else {
			int e = len - left < left - 1 ? len - left : left - 1;	// to the nearer end
			int32_t v = sine(phase) * level >> 14;
			if (e < EDGE) v = v * (16384 - sine(e + 20)) >> 15;	// (1 - cos) / 2
			x[i] = (int16_t)v;
			phase = (phase + STEP) % 80;
		}
		left--;
	}
}
void mcw_stop(void) { done = 1; }
int mcw_done(void) { return done; }
int mcw_on(void) { return on; }
void mcw_off(void) { on = 0; src = 0; }
void mcw_start_src(void (*fill)(int16_t *x, int n)) { on = 0; done = 0; src = fill; on = 1; }
