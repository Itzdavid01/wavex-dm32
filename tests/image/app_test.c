// SPDX-License-Identifier: GPL-3.0-or-later
// The call sign ID module as it is in the built radio image, from the firmware's hooks (callid_module) down: its app code, the logic
// (Rust or C), the clip decoder and mcw.c, all in the image's own machine code. The radio, the screen and the keys are stand-ins.
// Every sample for the voice coder, every Morse tone and the moment it lets go are compared with src/callid.c compiled for this PC.
#include "image.h"
#include "../../src/ui.h"
#include "../../src/callid.h"
#include "../../src/mcw.h"

enum { H_ACTION = 4, H_TICK, H_KEY_RAW, H_KEY_FIRST, H_PTT, H_TX_BEGIN, H_TX_END };	// mod.h's module_t
static int n, bad;
#define CHECK(c, ...) do { n++; if (!(c)) { bad++; printf("FAIL line %d: ", __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)
static uint32_t hz; static int mode, ham, key, stops, starts; static uint32_t tone; static char said[80];
static radio_view_t *rv_(void) { return (radio_view_t *)(ram + (sym("rv") - RAM)); }
static uint32_t call(uint32_t f, uint32_t a, uint32_t b) { return image_call(f, 2, (uint32_t[]){ a, b }); }
static uint32_t hook(int h, uint32_t a) { return call(W_(sym("callid_module") + (uint32_t)h * 4), a, 0); }

// ---- stand-ins
void stub_radio_tx_hz(void) { R[0] = hz; }
void stub_radio_digital(void) { R[0] = (uint32_t)mode; }
void stub_radio_ham_tx(void) { R[0] = (uint32_t)ham; }
void stub_codec_ready(void) { R[0] = 1; }
void stub_mod_tx_start(void) { starts++; rv_()->tx = 1; R[0] = 0; }
void stub_mod_tx_stop(void) { stops++; }
void stub_mod_key_down(void) { R[0] = (uint32_t)key; }
void stub_mod_app_open(void) { R[0] = 0; }
void stub_mod_home_refresh(void) {}
void stub_ui_toast(void) { strncpy(said, at(R[0], 1, 0), sizeof said - 1); }
void stub_beep_quick(void) {}
void stub_c7_tone(void) { tone = R[0]; }
void stub_settings_dirty(void) {}
void stub_mod_title(void) {}
void stub_gfx_fill(void) {}
void stub_gfx_round(void) {}
void stub_gfx_text(void) { R[0] = 0; }
void stub_gfx_text_c(void) { R[0] = 0; }
void stub_gfx_text_r(void) { R[0] = 0; }
void stub_voice_init(void) {}
void stub_voice_room(void) { R[0] = 1; }
void stub_voice_out(void) {}
void stub_voice_stop(void) {}

static uint32_t now;				// the module's clock: it counts the ticks
static void tick(void) { now += 10; hook(H_TICK, 10); }
static void setup(const char *own, const char *gmrs, int when)
{
	uint8_t *w = ram + (sym("wxs") - RAM);
	cid_pack(gmrs, 7, w, 5); w[4] = (uint8_t)((w[4] & 0x3F) | when << 6); cid_pack(own, 6, w + 5, 4);
	rv_()->battery_mv = 7400; rv_()->battery = 80; rv_()->tx = 0; stops = starts = 0; tone = 0; key = K_NONE; said[0] = 0;
}
static uint8_t dec[CID_DEC_BYTES] __attribute__((aligned(8)));
enum { BY_KEY, AFTER_OVER };
enum { WHOLE, A_KEY, PTT, STALLED, NO_TX };
// One ID, the image beside the reference. how it starts, what cuts it (at cut_at ms)
static void id(const char *what, const char *own, const char *gmrs, int start, int cut, int cut_at)
{
	const char *cs = cid_gmrs_hz(hz) ? gmrs : own, *w; int m = cid_method(mode, hz, ham, &w), first = bad;
	setup(own, gmrs, CID_EVERY);
	if (start == BY_KEY) { key = K_P1; hook(H_KEY_RAW, K_P1); hook(H_ACTION, 0); CHECK(starts == 1, "%s: keys the radio", what); }
	else { hook(H_PTT, 1); rv_()->tx = 1; hook(H_TX_BEGIN, 0); tick(); hook(H_PTT, 0); CHECK(hook(H_TX_END, 0) == 1, "%s: holds the radio", what); }
	int s = cid_start(now, cs, m, hz, mode, 80, dec, mode == 3 ? MCW_P25 : MCW_LEVEL, start == BY_KEY ? CID_LEAD_LIVE_MS : CID_LEAD_MS);
	CHECK(s, "%s: the reference starts (%s)", what, cid_why());
	key = K_NONE; hook(H_KEY_RAW, K_NONE);
	long sound = 0; unsigned samples = 0, tones = 0; int ms;
	for (ms = 0; ms < 12000 && !stops; ms += 10) {
		cid_in_t in = { 1, 0, 0, (uint8_t)mode, hz, 80 };
		if (ms == cut_at) {
			if (cut == A_KEY) CHECK(hook(H_KEY_FIRST, 0) == 1, "%s: the key is taken", what);
			if (cut == PTT) CHECK(hook(H_PTT, 1) == 1, "%s: PTT is taken", what);
			if (cut == A_KEY || cut == PTT) { cid_abort("Stopped"); break; }
			if (cut == NO_TX) in.tx = rv_()->tx = 0;
		}
		tick();
		int r = cid_tick(now, &in);
		CHECK((r == CID_UNKEY) == (stops > 0 || !rv_()->tx), "%s: lets go at the same moment (%d ms)", what, ms);
		if (r == CID_UNKEY) break;
		if (m == CID_CW) { CHECK(tone == (uint32_t)cid_tone(now), "%s: the tone at %d ms: %u, not %d", what, ms, (unsigned)tone, cid_tone(now)); tones += tone != 0; }
		else if (ms % 20 == 0 && !(cut == STALLED && ms >= cut_at)) {
			int16_t x[160]; cid_fill(x, 160);
			CHECK(call(sym("mcw_on"), 0, 0) == 1, "%s: the microphone is replaced", what);
			call(sym("mcw_fill"), SPARE, 160);
			CHECK(!memcmp(x, at(SPARE, 4, 0), sizeof x), "%s: the samples at %d ms", what, ms);
			for (int i = 0; i < 160; i++) sound += abs(x[i]);
			samples += 160;
		}
	}
	CHECK(stops == (cut != NO_TX), "%s: keyed down once (%d)", what, stops);
	CHECK(ms <= (int)CID_CAP_MS, "%s: inside the cap (%d ms)", what, ms);
	CHECK(call(sym("cid_done_ok"), 0, 0) == (uint32_t)(cut == WHOLE) && cid_done_ok() == (cut == WHOLE), "%s: said whole or not", what);
	CHECK(tone == 0, "%s: no tone is left on", what);
	if (m == CID_VOICE && cut != NO_TX) { tick(); CHECK(call(sym("mcw_on"), 0, 0) == 1, "%s: no microphone while the over ends", what); }
	rv_()->tx = 0; tick(); tick();
	CHECK(call(sym("mcw_on"), 0, 0) == 0, "%s: then the microphone is back", what);
	if (cut == PTT) hook(H_PTT, 0);
	printf("%s %s: %d ms, %u samples and %u ms of tone the same, \"%s\"\n", bad == first ? "ok  " : "FAIL", what, ms, samples, tones * 10, strncmp(said, "ID stopped:\n", 12) ? said : said + 12);
	(void)sound; CHECK(cut != WHOLE || m != CID_VOICE || sound > 100000, "%s: there is speech (%ld)", what, sound);
}
int main(void)
{
	hz = 438000000; ham = 1; mode = 3; id("P25, by a key", "N0CALL", "", BY_KEY, WHOLE, -1);
	mode = 1; id("DMR, after an over", "W1ABC", "", AFTER_OVER, WHOLE, -1);
	hz = 467700000; ham = 0; mode = 2; id("GMRS call sign", "W1ABC", "WRAB123", AFTER_OVER, WHOLE, -1);
	hz = 146520000; ham = 1; mode = 0; id("Morse on FM, by a key", "W1AW", "", BY_KEY, WHOLE, -1);
	id("Morse after an over", "N0CALL", "", AFTER_OVER, WHOLE, -1);
	id("Morse, a key stops it", "N0CALL", "", BY_KEY, A_KEY, 1500);
	id("Morse, PTT stops it", "N0CALL", "", AFTER_OVER, PTT, 700);
	hz = 438000000; mode = 3;
	id("voice, a key stops it", "N0CALL", "", BY_KEY, A_KEY, 1500);
	id("voice, PTT stops it", "N0CALL", "", AFTER_OVER, PTT, 700);
	id("voice, the transmitter drops", "N0CALL", "", AFTER_OVER, NO_TX, 900);
	id("voice, the coder stalls: the 8 s cap", "N0CALL", "", BY_KEY, STALLED, 1000);
	printf("%d checks, %d failed\n", n, bad);
	return bad != 0;
}
