// SPDX-License-Identifier: GPL-3.0-or-later
// WaveX DM-32: the two receive voice decoders whose memory was moved (Codec 2 3200: M17 and the call sign ID; IMBE: P25
// and YSF VW) still give, bit for bit, the sound they gave before: 20,000 frames each, noise, held pitches and repeated
// frames, against sums made with the code of build 8c6303d
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "c2/codec2_hifi_3200_dec.h"
void imbe_init(void); void imbe_decode(int16_t *fv, int16_t *snd);
static uint32_t s = 1; static uint32_t rnd(void) { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
static uint64_t h; static void add(const int16_t *x, int n) { for (int i = 0; i < n; i++) { h ^= (uint16_t)x[i]; h *= 1099511628211ull; } }
#define GOLD_C2 0xa707e388acf24ae3ull
#define GOLD_IMBE 0x7feebbd3189539a8ull
int main(void)
{
	static struct codec2_hifi_dec d; static int16_t pcm[160]; uint8_t b[8] = { 0 }; int bad = 0, loud = 0;
	h = 14695981039346656037ull; codec2_hifi_3200_dec_init(&d);
	for (int f = 0; f < 20000; f++) {
		if (f % 5000 == 4999) codec2_hifi_3200_dec_init(&d);
		if (f % 7) for (int i = 0; i < 8; i++) if (f % 3 || i > 1) b[i] = (uint8_t)rnd();
		if ((f / 50) & 1) b[0] |= 0xC0;			// voiced
		codec2_hifi_3200_decode(&d, pcm, b); add(pcm, 160); loud += pcm[80] > 500;
	}
	printf("codec2 %016llx loud %d\n", (unsigned long long)h, loud); bad |= h != GOLD_C2 || !loud;
	h = 14695981039346656037ull; loud = 0; imbe_init(); static const uint8_t w[8] = { 12, 12, 12, 12, 11, 11, 11, 7 }; int16_t fv[8] = { 0 };
	for (int f = 0; f < 20000; f++) {
		if (f % 5000 == 4999) imbe_init();
		if (f % 7) for (int i = 0; i < 8; i++) fv[i] = (int16_t)(rnd() & ((1u << w[i]) - 1));
		int16_t t[8]; memcpy(t, fv, sizeof t); imbe_decode(t, pcm); add(pcm, 160); loud += pcm[80] > 500;
	}
	printf("imbe %016llx loud %d\n", (unsigned long long)h, loud); bad |= h != GOLD_IMBE || !loud;
	if (bad) { printf("FAIL: a voice decoder's sound changed\n"); return 1; }
	printf("c2dec_gold: ok\n"); return 0;
}
