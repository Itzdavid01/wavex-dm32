// SPDX-License-Identifier: GPL-3.0-or-later
// ---- WaveX DM-32 1.1: key actions and long presses, the channel editor, Find, your zones on the radio, the
// weather alert screen, the sleep timer, the satellite pass alarm, Tools > GPS track, Freq counter and VOR ident.
// Included by ui.c just before the key handling.

static int light_home; static void home_live(void);

// Quick settings (remko janse, PR #153): a short Settings page for the field, by a key action (SK2 held on a new radio):
// what the channel in use has of its own first (1.7: DMR talk group, timeslot and colour code; the talk group of a P25,
// NXDN or dPMR channel; an FM channel with a split: the repeater), then "More settings" (GPS, cable, power, width,
// backlight, auto off, brightness); with nothing of the channel's, that page at once. Back: the home screen
static void quick_open(void)
{
	if (set_grp != QGRP && set_grp != QGRP2) { quick_g = set_grp; quick_i = set_i; quick_t = set_top; }
	int v = radio_is_vfo(), d = radio_digital(); quick_n = 0;
	if (rv.mode == 1) { quick_rows[quick_n++] = v ? SET_TG : QV_TG; quick_rows[quick_n++] = v ? SET_TS : QV_TS; quick_rows[quick_n++] = v ? SET_CC : QV_CC; }
	else if (!v && chm_has_tg(d)) quick_rows[quick_n++] = QV_TG;
	else if (rv.mode == 0 && (radio_repeater_mode_get() || radio_tx_hz() != rv.hz)) quick_rows[quick_n++] = QV_RPT;
	if (quick_n) quick_rows[quick_n++] = QV_MORE;
	screen = S_SETTINGS; set_grp = quick_n ? QGRP : QGRP2; set_par = -1; set_i = set_top = 0; settings_draw();
}

// ---- key actions (Settings > Keys): what SK1, and SK1 / SK2 / P1 / P2 held, do ----
void cy_step(int dir); void cy_pick_open(void);	// (pick_app.c / pick.rs)
enum { PK_TS, PK_CC, PK_RAN }; void pk_open(int what);	// (pick_app.c / pick.rs)
static void key_action(int a)
{
	switch (a) {
	case 1: fm_button(); return;
	case 2: light_home = screen == S_HOME; open_app(A_LIGHT); return;
	case 3: radio_monitor(!radio_monitoring()); toast(radio_monitoring() ? "Monitor on" : "Monitor off"); if (screen == S_HOME) home_pills(); return;
	case 4: if (screen != S_HOME) { screen = S_HOME; home_draw(); } radio_scan(!radio_scanning()); home_live(); return;
	case 5: open_app(A_CALL); return;
	case 6: open_app(A_SMETER); return;
	case 7: { int was = radio_is_vfo() ? 0 : vfo_clean(); radio_toggle_vfo(); if (screen == S_HOME) home_draw(); vfo_clean_note(was); return; }	// (1.3: the VFO comes up clean)
	case 8: case 17: { int z = radio_zone(), zc = zone_count();	// next zone, prev zone (17: 16 is 1.7's Quick settings): the next one with channels
		for (int k = 0; k < zc; k++) { z = (z + (a == 8 ? 1 : zc - 1)) % zc; if (zone_len(z)) break; }
		radio_select(z, 0); { char t[80], *p = put_s(t, "Zone "); strncpy(p, zone_name(z), 16); p[16] = 0; toast(t); }
		if (screen == S_HOME) home_draw();
		return; }
	case 28: {	// Set NAC: opens the P25 app's NAC entry for the channel or VFO in use
		if (radio_digital() != 3) { toast("Set NAC: on a P25 channel\nor the VFO set to P25"); return; }
		open_app(A_P25); if (mod_of(A_P25)) { p25_edit(2); mod_of(A_P25)->draw(1); } return; }
	case 30: {	// Talkaround (30; 29 is PTT B, the hold keys only): each press steps talkaround, reverse, normal
		if (!radio_has_split()) { toast("No repeater split here"); return; }
		int m = radio_repeater_mode_get(), n = m == 0 ? 2 : m == 2 ? 1 : 0;
		radio_repeater_mode(n);
		toast(n == 2 ? "Talkaround on" : n == 1 ? "Reverse on" : "Repeater normal");
		if (screen == S_HOME) home_draw();
		return; }
	case 21: open_app(A_QMENU); return;	// test build: the quick menu
	case 23: pk_open(PK_TS); return;	// test build: Pick time slot, color code, RAN (pickq.inc)
	case 24: pk_open(PK_CC); return;
	case 25: pk_open(PK_RAN); return;
	case 22: return;	// test build: Do nothing (SK1 / SK2 / P1 / P2, short or held): the key is taken and nothing happens
	case 9: settings[SET_POWER].v = (uint8_t)((settings[SET_POWER].v + 1) % 3); settings_apply(SET_POWER);
		{ char t[80], *p = put_s(t, "TX power "); put_s(p, v_pow[settings[SET_POWER].v]); toast(t); }
		if (screen == S_HOME) home_pills();	// test build: the tile screen's POWER tile now (the classic screen shows it in its pills too)
		return;
	case 10: key_lock = !key_lock; status_bar(); toast(key_lock ? "Keys locked: hold Back or this key to unlock" : "Keys unlocked"); return;	// 1.5: the same key unlocks
	case 11: dual_set(!radio_dual_on()); toast(radio_dual_on() ? "Dual watch on" : "Dual watch off"); if (screen == S_HOME) home_draw(); return;
	case 12: open_app(A_TEXT); return;
	case 13: open_app(A_GPS); return;
	case 14: open_app(A_WEATHER); return;
	case 15: open_app(A_FIND); return;
	case 16: quick_open(); return;	// (PR #153)
	case 18: case 19: cy_step(a == 18 ? 1 : -1); return;	// Next / Previous contact (cycle.inc)
	case 20: cy_pick_open(); return;
	case 27: ui_txlock_set(!rf_tx_locked(), 1); toast(rf_tx_locked() ? "Transmit lock ON\nnothing transmits" : "Transmit lock OFF\nthe radio can transmit"); if (screen == S_HOME) home_pills(); return;	// Transmit lock (27: appended after Call sign ID, so saved choices keep their meaning)
	default: mods_action(a); return;	// a module's (mod.inc; not in this build: nothing)
	}
}
static int pend_key, pend_fired, k11_bypass;
static uint32_t pend_ms;
static int long_setting(int k)
{
	if (k == K_SK1) return SET_SK1L;
	if (k == K_SK2) return SET_SK2L;
	if (screen != S_HOME) return -1;	// P1 / P2 held: only on the home screen (lists use them)
	return k == K_P1 ? SET_P1L : k == K_P2 ? SET_P2L : -1;
}
static void ui_key2(int k);
static int keys11_key(int k)		// 1: this key is handled (or waits to see whether it is held)
{
	if (k11_bypass) return 0;
	if (pend_key) return k == pend_key;	// its auto-repeat while held
	int ls = long_setting(k);
	if (ls >= 0 && settings[ls].v) { pend_key = k; pend_fired = 0; pend_ms = 0; return 1; }
	// 1.3: SK1 held with no hold job set. On the VFO: straight back to the channels, from any mode. On a channel, with
	// another zone in channel mode to go to: that zone (zone to zone without stepping through every channel). The
	// press then acts when the key is let go; with nothing to hold for it acts at once, as before
	if (k == K_SK1 && ls >= 0 && screen == S_HOME && (radio_is_vfo() || radio_zone_ch_other()) && !settings[SET_SK1K].v && !entry[0] && !chn_entry[0]) { pend_key = k; pend_fired = 0; pend_ms = 0; return 1; }
	if (k == K_SK1 && settings[SET_SK1K].v && screen == S_HOME) { key_action(settings[SET_SK1K].v); return 1; }
	return 0;
}
static void pttb_begin(void);
static void pttb_end(void);
static void keys11_tick(uint32_t ms)
{
	if (!pend_key) return;
	if (raw_key == pend_key) {
		pend_ms += ms;
		if (pend_ms >= 700 && !pend_fired) {
			int ls = long_setting(pend_key); pend_fired = 1;
			if ((pend_key == K_SK1 || pend_key == K_SK2) && ls >= 0 && settings[ls].v == ACT_PTTB) pttb_begin();	// 1.8 (PR #204)
			else if (ls >= 0 && settings[ls].v) key_action(settings[ls].v);
			else if (pend_key == K_SK1 && screen == S_HOME && radio_is_vfo()) { if (rv.scan) radio_scan(0); to_channels(); home_draw(); if (!radio_is_vfo()) ch_note(); }	// 1.3
			else if (pend_key == K_SK1 && screen == S_HOME && radio_zone_ch_jump()) { home_draw(); ch_note(); }
		}
		return;
	}
	int k = pend_key; pend_key = 0;
	if (pend_fired) {
		int ls = long_setting(k);
		if ((k == K_SK1 || k == K_SK2) && ls >= 0 && settings[ls].v == ACT_PTTB) pttb_end();
		return;
	}
	// 1.1.2: a quick SK1 press does the "SK1 key" action when one is set, also with an "SK1 hold" action (it fell back
	// to the default job then, whatever SK1 key said)
	if (k == K_SK1 && settings[SET_SK1K].v && screen == S_HOME) { key_action(settings[SET_SK1K].v); return; }
	k11_bypass = 1; ui_key2(k); k11_bypass = 0;	// let go quickly: the key's normal job
}

// ---- multi-tap letters (names, Find) ----
static int mt_tap = -1, mt_i; static uint32_t mt_ms;
static void multitap_reset(void) { mt_tap = -1; }	// (the next tap on the same key starts again)
static void multitap(char *s, int max, int k)
{
	static const char *const nt[10] = { " 0", "-/1", "ABC2", "DEF3", "GHI4", "JKL5", "MNO6", "PQRS7", "TUV8", "WXYZ9" };
	int n = (int)strlen(s), d = k - K_0, m = (int)strlen(nt[d]);
	if (d == mt_tap && mt_ms < 1000 && n) { mt_i = (mt_i + 1) % m; s[n - 1] = nt[d][mt_i]; }
	else if (n < max) { mt_i = 0; s[n] = nt[d][0]; s[n + 1] = 0; }
	mt_tap = d; mt_ms = 0;
}

// the channel editor (chedit_app.c, chedit.rs) and the rest share these
static char *put_tone(char *p, uint16_t t)
{
	if (!t) return put_s(p, "Off");
	if (t & 0x8000) { *p++ = 'D'; *p++ = (char)('0' + ((t >> 6) & 7)); *p++ = (char)('0' + ((t >> 3) & 7)); *p++ = (char)('0' + (t & 7)); *p++ = t & 0x4000 ? 'I' : 'N'; *p = 0; return p; }
	p = put_u(p, t / 10, 1, ' '); *p++ = '.'; return put_u(p, t % 10, 1, ' ');
}
static uint32_t ed_parse_mhz(const char *b)	// "14652" -> 146.520 MHz; "*" is the decimal point; 3 digits of MHz otherwise
{
	uint32_t mhz = 0, frac = 0; int fd = 0, dot = -1, nd = 0;
	for (int i = 0; b[i]; i++) if (b[i] == '.') dot = i;
	for (int i = 0; b[i]; i++) {
		if (b[i] == '.') continue;
		int d = b[i] - '0';
		int in_mhz = dot >= 0 ? i < dot : nd < 3;
		if (in_mhz) mhz = mhz * 10 + (uint32_t)d; else if (fd < 6) { frac = frac * 10 + (uint32_t)d; fd++; }
		nd++;
	}
	while (fd < 6) { frac *= 10; fd++; }
	return mhz * 1000000u + frac;
}

static char *put_hex3(char *p, int v) { static const char hx[] = "0123456789ABCDEF"; *p++ = hx[(v >> 8) & 15]; *p++ = hx[(v >> 4) & 15]; *p++ = hx[v & 15]; *p = 0; return p; }


// ---- Find: type part of a name (letters on 2-9); every zone is searched ----
#define NFOUND 40
static char fd_q[13]; static int fd_n; static uint8_t fd_z[NFOUND]; static uint16_t fd_i[NFOUND]; static int fd_dirty;
static int has_text(const char *s, const char *q)
{
	for (; *s; s++) {
		int i = 0;
		while (q[i] && s[i]) { char a = s[i], b = q[i]; if (a >= 'a' && a <= 'z') a = (char)(a - 32); if (a != b) break; i++; }
		if (!q[i]) return 1;
	}
	return 0;
}
static void find_run(void)
{
	fd_n = 0;
	if (!fd_q[0]) return;
	for (int z = 0; z < zone_count() && fd_n < NFOUND; z++)
		for (int i = 0, n = zone_len(z); i < n && fd_n < NFOUND; i++)
			if (has_text(zone_chan(z, i)->name, fd_q)) { fd_z[fd_n] = (uint8_t)z; fd_i[fd_n] = (uint16_t)i; fd_n++; }
}
static void find_row(int i, char *a, char *b)
{
	const chan_t *c = zone_chan(fd_z[i], fd_i[i]);
	strncpy(a, c->name, 12); a[12] = 0;
	put_freq(b, c->rx, 3);
}
// ---- the weather alert: a full screen, a chime every 3 s, any key ends it ----
static uint32_t wxa_chime;
static void wxalert_draw(void)
{
	const same_msg_t *m = wx_alert_msg();	// what its SAME header said (weather.inc), when one came
	if (m) {
		color_t c = wx_level_col(same_event_level(m->ev)); if (c == C_DIM) c = C_ORANGE;
		gfx_clear(C_BG);
		gfx_round(CARD_X, 40, CARD_W, 222, 18, c, C_BG);
		gfx_icon(SAFE_W / 2 - 15, 50, icons[IC_WEATHER], ICON_SIZE, C_WHITE, c);
		wx_alert_body(m, wx_hist_mine[0], 92, C_WHITE, c);
		char t[48], *p = put_s(t, "NOAA "); p = put_freq(p, radio_wx_alert_hz(), 3);
		gfx_text_c(&f_tiny, SAFE_W / 2, 242, t, C_WHITE, c);
		gfx_text_c(&f_tiny, SAFE_W / 2, 270, "Listening now. Any key: back", C_DIM, C_BG);
		return;
	}
	gfx_clear(C_BG);
	gfx_round(CARD_X, 40, CARD_W, 210, 18, C_ORANGE, C_BG);
	gfx_icon(SAFE_W / 2 - 15, 56, icons[IC_WEATHER], ICON_SIZE, C_WHITE, C_ORANGE);
	gfx_text_c(&f_big, SAFE_W / 2, 100, "WEATHER", C_WHITE, C_ORANGE);
	gfx_text_c(&f_big, SAFE_W / 2, 134, "ALERT", C_WHITE, C_ORANGE);
	char t[80], *p = put_s(t, "NOAA "); p = put_freq(p, radio_wx_alert_hz(), 3);
	gfx_text_c(&f_small, SAFE_W / 2, 178, t, C_WHITE, C_ORANGE);
	gfx_text_c(&f_small, SAFE_W / 2, 204, "1050 Hz alert tone heard", C_WHITE, C_ORANGE);
	gfx_text_c(&f_tiny, SAFE_W / 2, 270, "Listening now. Any key: back", C_DIM, C_BG);
}
static void wxalert_tick(uint32_t ms)
{
	static int was;
	int on = radio_wx_alert();
	if (on && !was) { backlight(1); screen = S_APP; app_id = A_WXALERT; wxalert_draw(); wxa_chime = 3000; }
	was = on;
	if (on && (wxa_chime += ms) >= 3000) { wxa_chime = 0; beep_tone(1050, 300); beep_tone(0, 100); beep_tone(1050, 300); beep_done(); }
}

// ---- the satellite pass alarm: a chime and a note this long before a pass begins ----
#ifndef WAVEX_NO_SAT
static double pa_said[MAXSATS];
static void pass_alarm_tick(uint32_t ms)
{
	static uint32_t t;
	if (!settings[SET_SATALARM].v || !gps.have_time || !have_pos() || (t += ms) < 200) return;
	t = 0;
	if (!(screen == S_APP && app_id == A_SAT)) sats_step(jd_now(), obs_lat(), obs_lon(), 1);
	double now = jd_now(), lead = (settings[SET_SATALARM].v == 1 ? 5.0 : 10.0) / 1440.0;
	for (int i = 0; i < NSATS; i++) {
		double r = passes[i].rise_jd;
		if (r > now && r - now <= lead && pa_said[i] != r && passes[i].max_el >= 10.0) {
			pa_said[i] = r;
			char t2[80], *p = put_s(t2, satdefs[i].name); p = put_s(p, " pass in "); put_u(p, (uint32_t)((r - now) * 1440.0 + 0.5), 1, ' '); p = t2 + strlen(t2); put_s(p, " min");
			backlight(1); toast(t2); beep_tone(880, 120); beep_tone(0, 60); beep_tone(1175, 160); beep_done();
		}
	}
}
#else
static void pass_alarm_tick(uint32_t ms) {}
#endif

// ---- Tools > GPS track ----
static uint32_t tr_clear_ms = 999999;
#ifndef WAVEX_NO_VOR
#include "vor.inc"	// Tools > VOR
#endif

// ---- 1.1: typing a custom repeater offset (kHz, # for + / -) or a custom DMR talk group, from Settings ----
// (1.3: the UTC offset; 1.5.1 (GitHub #111): kind 4, the APRS frequency, six digits, 144630 = 144.630 MHz; kind 5: a talk group on this channel)
// The screen and its keys are nument_app.c / rust/nument.rs; what they read and save is here (mod_ne_*, modlist.inc).
static int ne_kind_req;			// the kind asked for: mod_ne_init says where it starts
static void nument_open(int kind)
{
	ne_kind_req = kind;
	screen = S_APP; app_id = A_NUMENT; mod_of(A_NUMENT)->open();
}
