// SPDX-License-Identifier: GPL-3.0-or-later
// WaveX DM-32: Morse as a keyed audio tone, in place of the microphone of a digital voice mode: the FM tone
// generator is not heard there, so the samples go through the voice encoder. Sends in the background.
#pragma once
#include <stdint.h>
#define MCW_MAX 48
typedef const char *(*mcw_code_t)(char c);	// a character's dots and dashes, 0 if it has none

#define MCW_P25 5000		// the tone's peak: P25's encoder adds 12 dB to its microphone
#define MCW_LEVEL 10000		// the others'
void mcw_start(const char *text, int wpm, mcw_code_t code, int level);	// before the transmission starts
void mcw_fill(int16_t *x, int n);		// the next 8 kHz samples, whole 20 ms frames (silence before and after the text)
int mcw_dot_ms(int wpm);			// the dot as sent: whole voice frames
void mcw_stop(void);				// silence from here on: mcw_done()
int mcw_done(void);				// the text and the silence after it are out
int mcw_on(void);				// the microphone is replaced (until mcw_off)
void mcw_off(void);				// the microphone again: only once the transmission is over
void mcw_start_src(void (*fill)(int16_t *x, int n));	// the call sign ID: the microphone is replaced by what fill gives (mcw_fill calls it)
