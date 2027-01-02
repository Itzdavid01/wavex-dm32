// SPDX-License-Identifier: GPL-3.0-or-later
// WaveX DM-32: host helper of tools/gen_callid.py. Codec 2 3200 bit/s, with the same integer coder and decoder the radio runs.
//   callid_enc enc < pcm.raw > bits.bin    8 kHz, 16-bit, little-endian, whole 160-sample frames in, 8 bytes a frame out
//   callid_enc dec < bits.bin > pcm.raw    and back (to check a clip)
// Build (gen_callid.py does): gcc -O2 -w -Isrc -o build/callid_enc tools/callid_enc.c src/c2/codec2_fixed_3200.c
//   src/c2/codec2_hifi_3200_dec.c src/c2/pack.c -lm
#include <stdio.h>
#include <string.h>
#include "c2/codec2_fixed_3200.h"
#include "c2/codec2_hifi_3200_dec.h"
int main(int argc, char **argv)
{
	if (argc < 2) return 2;
	if (!strcmp(argv[1], "enc")) {
		static struct CODEC2 c; short pcm[160]; unsigned char bits[8];
		codec2_fixed_3200_init(&c);
		while (fread(pcm, 2, 160, stdin) == 160) { codec2_fixed_3200_encode(&c, bits, pcm); fwrite(bits, 1, 8, stdout); }
		return 0;
	}
	if (!strcmp(argv[1], "dec")) {
		static struct codec2_hifi_dec d; short pcm[160]; unsigned char bits[8];
		codec2_hifi_3200_dec_init(&d);
		while (fread(bits, 1, 8, stdin) == 8) { codec2_hifi_3200_decode(&d, pcm, bits); fwrite(pcm, 2, 160, stdout); }
		return 0;
	}
	return 2;
}
