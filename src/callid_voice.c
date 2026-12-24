// SPDX-License-Identifier: GPL-3.0-or-later
// WaveX DM-32: the call sign ID's 36 clips and their Codec 2 decoder, for the Rust logic (src/rust/callid.rs). A clip or a frame that doesn't exist gives nothing.
#ifndef WAVEX_NO_CALLID		// (left out of this build)
#include "callid.h"
#include "callid_clips.h"
#include "c2/codec2_hifi_3200_dec.h"

_Static_assert(sizeof(struct codec2_hifi_dec) <= CID_DEC_BYTES, "CID_DEC_BYTES: the decoder's state is larger");

uint32_t cid_clip_frames(int k) { return k >= 0 && k < CALLID_CLIPS ? (uint32_t)(callid_off[k + 1] - callid_off[k]) : 0; }
void cid_clip_init(void *dec) { codec2_hifi_3200_dec_init(dec); }
void cid_clip_pcm(void *dec, int k, uint32_t frame, int16_t *pcm)
{
	if (frame < cid_clip_frames(k)) codec2_hifi_3200_decode(dec, pcm, callid_bits + (callid_off[k] + frame) * 8);
}
#endif
