// SPDX-License-Identifier: GPL-3.0-or-later
// ---- Call ID (WaveX Custom): the call sign said at the end of an over, or by a key. The logic is callid.c (host tested); this is
// the app (Settings of it, a temporary call sign), the hooks in PTT and the keys, and the one place that keys the radio down.
//  - After PTT is let go, when the clock of the call sign for the TRANSMIT frequency is due (10 minutes, 15 on GMRS; or at the
//    end of every over, as chosen), the radio stays keyed and says the call sign: the 36 coded clips through the voice coder
//    of a digital mode (mcw.c's place of the microphone), or Morse on an FM ham channel. Then it keys down.
//  - It never keeps the radio keyed past callid.h's CID_CAP_MS. Any key or PTT stops it at once, a channel change, a battery
//    below CID_LOW_PCT or the radio ending the transmission too. Whatever the cause, cid_finish() is the one way out.
//  - A key (Settings > Keys > "Call sign ID") or # in the app sends it as a transmission of its own, on the frequency in use.
// Kept in wxs[WXS_CID..+8] (settings.h): [0..4] the GMRS call sign (7 characters, 38 bits) and, in the top two bits of [4], when
// (0 off, 1 when due, 2 every over); [5..8] the call sign of your own, 6 characters (empty: the one in Settings). The Morse pitch
// (callid.h cid_tone_hz) is wxs[WXS_PITCH]; its high nibble is for the Morse / Voice choice.

#ifndef WAVEX_NO_CALLID		// (left out of this build)
#include <string.h>
#include "mini.h"
#include "mod.h"
#include "callid.h"
#include "radio.h"
#include "settings.h"
#include "board.h"
#include "ui.h"
#include "boot.h"
#include "c7000.h"
#include "codec.h"
#include "dvmem.h"
#include "mcw.h"
#include "voice.h"

static uint32_t cid_now, cid_end_ms;
static uint8_t cid_air;			// 0 nothing, 1 sounding, 2 keyed down and waiting for the over to end (the microphone stays replaced)
static uint8_t cid_meth, cid_live, cid_armed, cid_ptt_armed;	// how; a transmission of its own; a key pressed from now on stops it (not the one that started it); the same for PTT (with the PTT latch, the press that ends the over is still down as the ID starts)
static int cid_last_tone, ptt_held;
static char cid_tmp[CID_CALL_MAX + 1]; static uint8_t cid_tmp_g;	// the temporary call sign, and whether it is for GMRS: RAM only
static const char *cid_msg = "", *cid_told;
static uint8_t cid_row, cid_edit; static char cid_buf[CID_CALL_MAX + 1]; static int cid_tap = -1, cid_tapi; static uint32_t cid_tap_ms;

static int cid_when(void) { int m = wxs[WXS_CID + 4] >> 6; return m == 0 ? CID_OFF : m == 2 ? CID_EVERY : CID_CLOCK; }
static void cid_get(char *ham, char *gmrs)	// ham: 7 chars room, gmrs: 8
{
	uint8_t b[5]; memcpy(b, wxs + WXS_CID, 5); b[4] &= 0x3F;
	cid_unpack(b, 5, gmrs, 7); cid_unpack(wxs + WXS_CID + 5, 4, ham, 6);
}
static void cid_put(const char *ham, const char *gmrs, int when)
{
	uint8_t b[5]; cid_pack(gmrs, 7, b, 5); b[4] = (uint8_t)((b[4] & 0x3F) | when << 6);
	memcpy(wxs + WXS_CID, b, 5); cid_pack(ham, 6, wxs + WXS_CID + 5, 4); settings_dirty();
}
static const char *cid_call_for(uint32_t hz)	// the call sign for a transmission on hz
{
	static char ham[8], gm[8], rad[CID_CALL_MAX + 1];
	cid_get(ham, gm);
	int n = 0; while (n < CID_CALL_MAX && saved.call[n] && n < (int)sizeof saved.call) { rad[n] = saved.call[n]; n++; }	// (an APRS call sign with a - or a / is not said: cid_speak says no)
	rad[n] = 0;
	return cid_pick(hz, rad, ham, gm, cid_tmp, cid_tmp_g);
}
static int cid_method_now(uint32_t hz, const char **why)
{
	int mode = radio_digital(), m = cid_method(mode, hz, radio_ham_tx(), why);
	if (m != CID_VOICE) return m;
	if (DVMEM_N < CID_DEC_BYTES) { *why = "No room for the voice in this build"; return CID_NONE; }
	if ((mode == 1 || mode == 2 || mode == 4 || mode == 5 || mode == 6) && !codec_ready()) { *why = "No voice codec installed"; return CID_NONE; }	// (as the Morse app: those PTTs don't ask)
	return m;
}
static int cid_begin(int live)		// start the player (before the radio is keyed, for a live one): 1 started, else cid_msg says why
{
	uint32_t hz = radio_tx_hz(); int mode = radio_digital(); const char *w = "";
	const char *call = cid_call_for(hz);
	cid_set_tone(cid_tone_hz(wxs[WXS_PITCH]));
	cid_msg = "";
	if (!call[0]) { cid_msg = cid_gmrs_hz(hz) ? "No GMRS call sign set" : "No call sign set"; return 0; }
	int m = cid_method_now(hz, &w);
	if (m == CID_NONE) { cid_msg = w; return 0; }
	if (m == CID_VOICE) dvmem_owner = DV_CALLID;		// the receivers that share this RAM start clean after it (dvmem.h)
	if (!cid_start(cid_now, call, m, hz, mode, rv.battery_mv ? (int)rv.battery : -1, m == CID_VOICE ? (void *)dvmem : 0, mode == 3 ? MCW_P25 : MCW_LEVEL, live ? CID_LEAD_LIVE_MS : CID_LEAD_MS)) { cid_msg = cid_why(); return 0; }
	if (m == CID_VOICE) mcw_start_src(cid_fill);		// before PTT on a live one: not a moment of microphone
	cid_air = 1; cid_meth = (uint8_t)m; cid_live = (uint8_t)live; cid_armed = !live; cid_ptt_armed = !ptt_held; cid_last_tone = 0; cid_end_ms = 0;
	return 1;
}
static void cid_finish(void)		// the one way out: the tone off, the radio keyed down, the microphone back once the over is out
{
	const char *why = cid_why();
	if (cid_meth == CID_CW) { c7_tone(0); cid_last_tone = 0; }
	if (rv.tx) mod_tx_stop();
	if (rv.tx && cid_meth == CID_VOICE) { cid_air = 2; cid_end_ms = 0; }	// the end of the over is still going out: silence, not the microphone
	else { cid_air = 0; mcw_off(); }
	if (!why[0] && cid_done_ok()) ui_toast(cid_live ? "Call sign sent" : "ID sent");
	else if (why[0]) { char t[64], *p = mod_put_s(t, "ID stopped:\n"); mod_put_s(p, why); ui_toast(t); }
	mod_home_refresh();
}
static void callid_stop(const char *why)	// a key, PTT: at once. (The key that started a live ID doesn't count until it is let go)
{
	if (cid_air != 1) return;
	if (!cid_armed) return;
	cid_abort(why); cid_finish();
}
static void callid_raw(int k) { if (cid_air != 1) return; if (k == K_NONE) cid_armed = 1; else if (k != K_PTT || cid_ptt_armed) callid_stop("Stopped"); }	// every change of the key in hand (also with the screen dark or the keys locked)
static int cid_release(void)		// PTT let go (ui_ptt): 1 = an ID follows and the radio stays keyed
{
	int when = cid_when();
	if (cid_air || when == CID_OFF) return 0;
	if (!cid_is_due(cid_now, cid_gmrs_hz(radio_tx_hz()), when)) return 0;
	if (!cid_begin(0)) { if (cid_msg[0] && cid_msg != cid_told) ui_toast(cid_msg); cid_told = cid_msg; return 0; }	// (said once, not at every over)
	cid_told = 0;
	beep_quick(1000, 60);			// a short warning: the radio keeps sending a few seconds more
	return 1;
}
static void cid_over_begins(void) { if (cid_when() != CID_OFF) cid_over_start(cid_now, cid_gmrs_hz(radio_tx_hz())); }	// PTT down
static void callid_live(void)		// the key: the call sign now, on the frequency in use
{
	if (cid_air) return;
	if (rv.tx) { ui_toast("Let go of PTT first"); return; }
	if (!cid_begin(1)) { ui_toast(cid_msg); return; }
	const char *w = mod_tx_start();
	if (w) { cid_abort("Not sent"); cid_air = 0; mcw_off(); ui_toast(w); return; }
	ui_toast("Sending the call sign\nAny key stops it");
	mod_home_refresh();
}
// ---- "hear it first" (0 in the app): the same call sign, the same way (the 36 clips on a digital mode, Morse on an FM ham channel),
// through the speaker, the radio never keyed. It uses the player (callid.c, cid_set_preview): it never keys, starts no clock and
// is never "sent". Any key or PTT stops it at once (PTT then works as usual), so do leaving the app, a channel change, a call coming
// in (the speaker and the shared digital RAM are the receiver's) and the transmitter going up.
static uint8_t cid_pv, cid_pv_armed, cid_pv_pttarm, cid_pv_meth; static uint32_t cid_pv_t0, cid_pv_pushed; static uint16_t cid_pv_ph;
static void callid_draw(int full);
static void cid_pv_end(const char *why, int cut)
{
	if (!cid_pv) return;
	cid_abort(why); cid_pv = 0;
	if (cut) voice_stop();
	if (mod_app_open(&callid_module) && !cid_edit) callid_draw(1);
}
static void cid_pv_start(void)
{
	if (cid_air || cid_pv) return;
	if (rv.tx) { ui_toast("Let go of PTT first"); return; }
	if (rv.rx) { ui_toast("A call is coming in"); return; }
	uint32_t hz = radio_tx_hz(); const char *w = "", *call = cid_call_for(hz);
	if (!call[0]) { ui_toast(cid_gmrs_hz(hz) ? "No GMRS call sign set" : "No call sign set"); return; }
	int m = cid_method_now(hz, &w);
	if (m == CID_NONE) { ui_toast(w); return; }
	if (m == CID_VOICE) dvmem_owner = DV_CALLID;
	cid_set_tone(cid_tone_hz(wxs[WXS_PITCH]));
	if (!cid_start(cid_now, call, m, hz, radio_digital(), -1, m == CID_VOICE ? (void *)dvmem : 0, 20000, CID_LEAD_MS)) { ui_toast(cid_why()); return; }
	cid_set_preview(); voice_init();
	cid_pv = 1; cid_pv_meth = (uint8_t)m; cid_pv_armed = 0; cid_pv_pttarm = !ptt_held; cid_pv_t0 = cid_now; cid_pv_pushed = 0; cid_pv_ph = 0;
	ui_toast("Playing here, not on air\nAny key stops it");
}
static void cid_pv_tick(void)
{
	if (!mod_app_open(&callid_module)) { cid_pv_end("Stopped", 1); return; }
	if (rv.rx) { cid_pv_end("A call came in", 1); return; }
	if (mod_key_down() == K_NONE) cid_pv_armed = 1;
	if (!ptt_held) cid_pv_pttarm = 1;
	cid_in_t in = { (uint8_t)(rv.tx != 0), (uint8_t)(cid_pv_armed && mod_key_down() != K_NONE && (mod_key_down() != K_PTT || cid_pv_pttarm)), (uint8_t)(cid_pv_pttarm && ptt_held), (uint8_t)radio_digital(), radio_tx_hz(), -1 };
	if (cid_tick(cid_now, &in) == CID_UNKEY) { int whole = !cid_why()[0]; cid_pv = 0; if (!whole) voice_stop(); if (mod_app_open(&callid_module) && !cid_edit) callid_draw(1); return; }
	uint32_t due = (cid_now - cid_pv_t0) / 20u + 3u;		// frames of 20 ms, a little ahead of the clock
	while (cid_pv_pushed < due && voice_room()) {
		int16_t f[160];
		if (cid_pv_meth == CID_VOICE) cid_fill(f, 160);
		else {
			int hz = cid_tone(cid_pv_t0 + cid_pv_pushed * 20u + 10u), on = hz != 0;	// the pitch set for it (cid_start took it)
			for (int i = 0; i < 160; i++) { cid_pv_ph = (uint16_t)(cid_pv_ph + (uint16_t)((uint32_t)(on ? hz : CID_CW_HZ) * 65536u / 8000u)); int v = cid_pv_ph < 32768 ? cid_pv_ph - 16384 : 49152 - cid_pv_ph; f[i] = on ? (int16_t)(v / 4) : 0; }
		}
		voice_out(f); cid_pv_pushed++;
	}
}
static void cid_tick_ui(uint32_t ms)
{
	cid_now += ms; cid_tap_ms += ms;
	if (cid_air == 2) {			// keyed down, the over still going out: ask again until it is out
		if (!rv.tx) { mcw_off(); cid_air = 0; }
		else if ((cid_end_ms += ms) >= 500) { cid_end_ms = 0; mod_tx_stop(); }
		return;
	}
	if (cid_pv) { cid_pv_tick(); return; }
	if (!cid_air) {
		static uint32_t every; if (mod_app_open(&callid_module) && (every += ms) >= 1000) { every = 0; if (!cid_edit) callid_draw(0); }
		return;
	}
	if (mod_key_down() == K_NONE) cid_armed = 1;
	if (!ptt_held) cid_ptt_armed = 1;
	cid_in_t in = { (uint8_t)(rv.tx != 0), (uint8_t)(cid_armed && mod_key_down() != K_NONE && (mod_key_down() != K_PTT || cid_ptt_armed)), (uint8_t)(cid_ptt_armed && ptt_held), (uint8_t)radio_digital(), radio_tx_hz(), (int8_t)(rv.battery_mv ? (int)rv.battery : -1) };
	if (cid_tick(cid_now, &in) == CID_UNKEY) { cid_finish(); return; }
	if (cid_meth == CID_CW) { int t = cid_tone(cid_now); if (t != cid_last_tone) { c7_tone((uint32_t)t); cid_last_tone = t; } }
}
void ui_demo_cid(int when, const char *ham, const char *gmrs, const char *tmp)	// tests: the settings of the app (tmp: a temporary one, for the kind of frequency in use)
{
	if (when >= 0) cid_put(ham, gmrs, when);
	strncpy(cid_tmp, tmp, CID_CALL_MAX); cid_tmp[CID_CALL_MAX] = 0; cid_tmp_g = (uint8_t)cid_gmrs_hz(radio_tx_hz());
}
int ui_cid(int what)	// tests: 0 sounding (1) or ending (2), 1 the method, 2 the Morse tone now, 3 planned ms, 4 clock left (ms), 5 said whole
{
	switch (what) { case 0: return cid_air; case 1: return cid_meth; case 2: return cid_last_tone; case 3: return (int)cid_planned_ms();
		case 4: return (int)cid_clock_left(cid_now, cid_gmrs_hz(radio_tx_hz())); default: return cid_done_ok(); }
}
const char *ui_cid_why(void) { return cid_why()[0] ? cid_why() : cid_msg; }	// tests
const char *ui_cid_call(void) { return cid_call_for(radio_tx_hz()); }	// tests: the call sign for a transmission on this frequency

// ---- the app ----
static const char *const cid_whens[3] = { "Off", "When due", "Every over" };
static void cid_time(char *p, uint32_t ms) { p = mod_put_u(p, ms / 60000u, 1, ' '); *p++ = ':'; mod_put_u(p, ms / 1000u % 60u, 2, '0'); }
static void callid_draw(int full)
{
	char t[80], ham[8], gm[8], *p; uint32_t hz = radio_tx_hz();
	cid_get(ham, gm);
	if (cid_edit) {
		p = mod_put_s(t, cid_buf); mod_put_s(p, "_");
		mod_title(cid_edit == 1 ? "Your call sign" : cid_edit == 2 ? "GMRS call sign" : "Temporary");
		gfx_round(CARD_X, 70, CARD_W, 70, 14, C_CARD, C_BG);
		gfx_text_c(mod_med, SAFE_W / 2, 94, t, C_TEXT, C_CARD);
		if (cid_edit == 1) gfx_text_c(mod_tiny, SAFE_W / 2, 120, "empty: the one in Settings", C_DIM, C_CARD);
		else if (cid_edit == 3) gfx_text_c(mod_tiny, SAFE_W / 2, 120, cid_gmrs_hz(hz) ? "for GMRS, until power off" : "for this band, until power off", C_DIM, C_CARD);
		gfx_text_c(mod_tiny, SAFE_W / 2, 262, "0-9: letters   #: delete", C_DIM, C_BG);
		gfx_text_c(mod_tiny, SAFE_W / 2, 278, "OK: save   Back: leave it", C_DIM, C_BG);
		return;
	}
	if (full) {
		mod_title("Call ID");
		gfx_round(CARD_X, 52, CARD_W, 93, 14, C_CARD, C_BG);
		gfx_round(CARD_X, 150, CARD_W, 92, 14, C_CARD, C_BG);
		gfx_text_c(mod_tiny, SAFE_W / 2, 250, "Up Dn: row   OK P1 P2: change", C_DIM, C_BG);
		gfx_text_c(mod_tiny, SAFE_W / 2, 266, "0: hear it here   #: send on air", C_DIM, C_BG);
		gfx_text_c(mod_tiny, SAFE_W / 2, 282, "*: clear temporary  any key stops", C_DIM, C_BG);
	}
	static const char *const lab[5] = { "When", "Your call", "GMRS call", "Temporary", "Morse tone" };
	for (int i = 0; i < 5; i++) {
		int y = 56 + i * 17, sel = i == cid_row; color_t bg = sel ? (SEL_ON ? C_SELBG : C_GROUP) : C_CARD;
		gfx_fill(12, y, 198, 17, bg);
		gfx_text(mod_small, 16, y, lab[i], SEL_TX(C_DIM, sel), bg);
		if (i == 0) mod_put_s(t, cid_whens[cid_when()]);
		else if (i == 1) { if (ham[0]) mod_put_s(t, ham); else { p = mod_put_s(t, "Settings: "); mod_put_s(p, saved.call[0] ? saved.call : "none"); } }
		else if (i == 2) mod_put_s(t, gm[0] ? gm : "not set");
		else if (i == 4) { p = mod_put_u(t, (uint32_t)cid_tone_hz(wxs[WXS_PITCH]), 1, ' '); mod_put_s(p, " Hz"); }
		else if (cid_tmp[0]) { p = mod_put_s(t, cid_tmp); mod_put_s(p, cid_tmp_g ? " (GMRS)" : " (ham)"); } else mod_put_s(t, "none");
		gfx_text_r(mod_small, 204, y, t, SEL_TX(i == 0 && cid_when() ? C_GREEN : C_TEXT, sel), bg);
	}
	// what would be said now, on the frequency in use, and when
	gfx_fill(12, 154, 198, 84, C_CARD);
	const char *w = "", *call = cid_call_for(hz); int g = cid_gmrs_hz(hz);
	int m = cid_method_now(hz, &w);
	p = mod_put_s(t, g ? "GMRS " : "Ham "); p = mod_put_u(p, hz / 1000000u, 1, ' '); *p++ = '.'; p = mod_put_u(p, hz % 1000000u / 1000u, 3, '0'); mod_put_s(p, " MHz");
	gfx_text(mod_small, 16, 158, t, C_DIM, C_CARD);
	if (!call[0]) mod_put_s(t, g ? "No GMRS call sign" : "No call sign");
	else mod_put_s(t, call);
	gfx_text(mod_med, 16, 176, t, call[0] ? C_TEXT : C_ORANGE, C_CARD);
	if (m == CID_NONE) { gfx_text(mod_tiny, 16, 204, w, C_ORANGE, C_CARD); }
	else {
		uint32_t pl = m == CID_VOICE ? cid_voice_ms(call, CID_LEAD_MS) : cid_cw_ms(call, CID_LEAD_MS);
		p = mod_put_s(t, m == CID_VOICE ? "Voice, " : "Morse, "); p = mod_put_u(p, (pl + 500) / 1000u, 1, ' '); mod_put_s(p, " s");
		if (!pl) mod_put_s(t, "Can't be said");
		gfx_text(mod_small, 16, 200, t, pl ? C_TEXT : C_ORANGE, C_CARD);
	}
	if (cid_when() == CID_OFF) mod_put_s(t, "Off");
	else if (cid_when() == CID_EVERY) mod_put_s(t, "After every over");
	else { uint32_t left = cid_clock_left(cid_now, g); if (!(cid_is_due(cid_now, g, CID_CLOCK) || left)) mod_put_s(t, "Clock starts at your next over"); else if (!left) mod_put_s(t, "Due at the end of this over"); else { p = mod_put_s(t, "Due in "); cid_time(p, left); } }
	gfx_text(mod_small, 16, 222, t, C_DIM, C_CARD);
}
static void callid_edit_open(int what)
{
	char ham[8], gm[8]; cid_get(ham, gm);
	cid_edit = (uint8_t)what; cid_tap = -1;
	strcpy(cid_buf, what == 1 ? ham : what == 2 ? gm : cid_tmp);
	callid_draw(1);
}
static void callid_edit_save(void)
{
	char ham[8], gm[8]; cid_get(ham, gm);
	for (char *q = cid_buf; *q; q++) if (*q >= 'a' && *q <= 'z') *q = (char)(*q - 32);
	if (cid_buf[0] && !cid_text_ok(cid_buf)) { ui_toast("Letters and digits only"); return; }
	if (cid_edit == 1) { strncpy(ham, cid_buf, 6); ham[6] = 0; }
	else if (cid_edit == 2) { strncpy(gm, cid_buf, 7); gm[7] = 0; }
	else { strcpy(cid_tmp, cid_buf); cid_tmp_g = (uint8_t)cid_gmrs_hz(radio_tx_hz()); }
	if (cid_edit != 3) cid_put(ham, gm, cid_when());
	cid_edit = 0; callid_draw(1);
}
static void callid_key(int k)
{
	if (cid_edit) {
		int n = (int)strlen(cid_buf), lim = cid_edit == 1 ? 6 : cid_edit == 2 ? 7 : CID_CALL_MAX;
		if (k >= K_0 && k <= K_9) {
			static const char *const nt[10] = { "0", "1", "ABC2", "DEF3", "GHI4", "JKL5", "MNO6", "PQRS7", "TUV8", "WXYZ9" };
			int d = k - K_0, m = (int)strlen(nt[d]);
			if (d == cid_tap && cid_tap_ms < 1000 && n) { cid_tapi = (cid_tapi + 1) % m; cid_buf[n - 1] = nt[d][cid_tapi]; }
			else if (n < lim) { cid_tapi = 0; cid_buf[n] = nt[d][0]; cid_buf[n + 1] = 0; }
			cid_tap = d; cid_tap_ms = 0;
		} else if (k == K_HASH) { if (n) cid_buf[n - 1] = 0; cid_tap = -1; }
		else if (k == K_OK) { callid_edit_save(); return; }
		else return;
		callid_draw(1);
		return;
	}
	if (k == K_UP || k == K_DOWN) { cid_row = (uint8_t)((cid_row + (k == K_DOWN ? 1 : 4)) % 5); callid_draw(0); return; }
	if (k == K_HASH) { callid_live(); return; }
	if (k == K_0) { cid_pv_start(); return; }
	if (k == K_STAR) { cid_tmp[0] = 0; callid_draw(0); ui_toast("Temporary call sign cleared"); return; }
	if (k == K_OK || k == K_P1 || k == K_P2) {
		if (cid_row == 0) {
			int w = cid_when(); char ham[8], gm[8]; cid_get(ham, gm);
			w = (w + (k == K_P1 ? 2 : 1)) % 3;
			cid_put(ham, gm, w); cid_clock_reset(); callid_draw(0); return;
		}
		if (cid_row == 4) {		// the Morse pitch: 400..1000 Hz in 50 Hz steps, round at the ends; 0 plays it here
			int hz = cid_tone_hz(wxs[WXS_PITCH]) + (k == K_P1 ? -CID_TONE_STEP : CID_TONE_STEP);
			if (hz > CID_TONE_MAX) hz = CID_TONE_MIN; else if (hz < CID_TONE_MIN) hz = CID_TONE_MAX;
			wxs[WXS_PITCH] = cid_tone_byte(wxs[WXS_PITCH], hz); settings_dirty(); callid_draw(0); return;
		}
		if (k == K_OK) callid_edit_open(cid_row);
	}
}
static int callid_back(void) { if (!cid_edit) return 0; cid_edit = 0; callid_draw(1); return 1; }	// Back: a call sign half typed is left
static void callid_open(void) { cid_edit = 0; cid_row = 0; cid_told = 0; callid_draw(1); }

// ---- the firmware's calls (mod.h) ----
static int callid_first(void)		// any key stops an ID or a preview and does nothing else
{
	if (cid_air) { callid_stop("Stopped"); return 1; }
	if (!cid_pv) return 0;
	if (cid_pv_armed) cid_pv_end("Stopped", 1);	// (the key that started it doesn't count until it is let go)
	return 1;
}
static int callid_ptt(int down)
{
	ptt_held = down; if (!down) cid_ptt_armed = 1;
	if (down) cid_pv_end("Stopped", 1);		// a preview ends and PTT goes on as usual
	if (!cid_air) return 0;
	if (down) { cid_armed = 1; callid_stop("Stopped"); }	// PTT stops an ID, press again to talk (never held back by it)
	return 1;
}
const module_t callid_module = {
	.open = callid_open, .draw = callid_draw, .key = callid_key, .back = callid_back, .action = callid_live, .tick = cid_tick_ui,
	.key_raw = callid_raw, .key_first = callid_first, .ptt = callid_ptt, .tx_begin = cid_over_begins, .tx_end = cid_release };
#endif
