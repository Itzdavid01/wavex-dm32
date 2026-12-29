// SPDX-License-Identifier: GPL-3.0-or-later
// ---- Radio check (Apps > Tools > Radio check), the C twin of src/rust/radiochk.rs: what the chips report, for photos. The readings are
// ui's (mod_rc_get takes them at one moment); this is the screen: every line gathered and the card's inside painted once (issue #74).
// A module (mod.h) in its own file: the Rust one is the default, "make RADIOCHK=c" builds this one; tests/radiochk_app_test.sh compares the two.
#include <stdint.h>
#include <string.h>
#include "mod.h"
#include "ui.h"

static void rc_draw(int full)
{
	mod_rc_t r; mod_rc_get(&r);
	char t[96], *p;
	static const char hx[] = "0123456789ABCDEF";
	if (full) { mod_title("Radio check"); gfx_round(CARD_X, 48, CARD_W, 262, 14, C_CARD, C_BG); }
	gfx_item_t it[12]; char bf[12][96]; int ni = 0;
#define RC_ADD(f_, x_, y_, s_, c_) do { strncpy(bf[ni], s_, 95); bf[ni][95] = 0; it[ni] = (gfx_item_t){ f_, (int16_t)(x_), (int16_t)(y_), c_, bf[ni] }; ni++; } while (0)
#define RC_FIT(f_, x_, y_, s_, c_, r_) do { mod_fit_item(&it[ni], bf[ni], f_, x_, y_, s_, c_, r_); ni++; } while (0)
	int y = 52;
	p = mod_put_s(t, "RF section ");
	mod_put_s(p, r.section == 'A' ? "A  FD6818" : r.section == 'B' ? "B  FD6818B" : "- (no lock: no TX)");
	if (r.chip_id && r.chip_id != 0x4819 && r.chip_id != 0x4829) {
		char *q = t + strlen(t);
		q = mod_put_s(q, "  ID "); for (int k = 12; k >= 0; k -= 4) *q++ = hx[(r.chip_id >> k) & 15]; *q = 0;
	}
	RC_ADD(mod_small, 16, y, t, r.section == '-' ? C_RED : C_TEXT); y += 24;
	p = mod_put_s(t, "Signal "); p = mod_put_s(p, r.dbm < 0 ? "-" : ""); p = mod_put_u(p, (uint32_t)(r.dbm < 0 ? -r.dbm : r.dbm), 1, ' ');
	p = mod_put_s(p, "  quiet "); p = mod_put_s(p, r.quiet < 0 ? "-" : ""); p = mod_put_u(p, (uint32_t)(r.quiet < 0 ? -r.quiet : r.quiet), 1, ' ');
	p = mod_put_s(p, "  raw "); mod_put_u(p, (uint32_t)r.rssi_raw, 1, ' ');
	RC_FIT(mod_small, 16, y, t, C_TEXT, 206); y += 24;
	if (r.tone_on) {
		p = mod_put_s(t, "Nz "); p = mod_put_u(p, r.noise, 1, ' '); p = mod_put_s(p, r.open ? " open " : " shut ");
		for (int k = 12; k >= 0; k -= 4) *p++ = hx[(r.sub >> k) & 15];
		p = mod_put_s(p, " F"); p = mod_put_u(p, r.sub_found, 1, ' '); *p++ = '/'; p = mod_put_u(p, r.sub_n, 1, ' ');
		p = mod_put_s(p, " T"); p = mod_put_u(p, r.sub_tail, 1, ' '); *p = 0;
	} else { p = mod_put_s(t, "Noise "); p = mod_put_u(p, r.noise, 1, ' '); p = mod_put_s(p, r.open ? "  open" : "  closed"); p = mod_put_s(p, "  tails cut "); mod_put_u(p, r.ste_n, 1, ' '); }
	{ int sm = r.tone_on;
	  RC_FIT(sm ? mod_tiny : mod_small, sm ? 10 : 16, y + (sm ? 3 : 0), t, r.open ? C_GREEN : C_TEXT, 214); y += 24; }
	p = mod_put_s(t, "Flash ");
	for (int i = 20; i >= 0; i -= 4) *p++ = hx[(r.flash_id >> i) & 15];
	p = mod_put_s(p, "  IDs "); p = mod_put_u(p, r.ids, 1, ' ');
	*p = 0;
	RC_ADD(mod_small, 16, y, t, r.flash_id ? C_TEXT : C_RED); y += 24;
	p = mod_put_s(t, "Z"); p = mod_put_u(p, r.zfound, 1, ' ');
	if (r.cal_page) { p = mod_put_s(p, " Cal "); for (int i = 16; i >= 0; i -= 4) *p++ = hx[(r.cal_page >> i) & 15]; p = mod_put_s(p, " rx"); p = mod_put_u(p, r.cal_rx, 1, ' '); *p++ = '/'; mod_put_u(p, r.cal_txc, 1, ' '); }
	else mod_put_s(p, "  Cal: none");
	RC_FIT(mod_small, 16, y, t, r.cal_page ? C_TEXT : C_RED, 206); y += 24;
	if (r.tone_rx) {
		uint32_t v[3] = { r.reg0, r.reg1, r.reg2 };
		p = t;
		for (int i = 0; i < 3; i++) { *p++ = "89A"[i]; *p++ = ' '; for (int k = 12; k >= 0; k -= 4) *p++ = hx[(v[i] >> k) & 15]; *p++ = ' '; }
		int c = r.dcs_c;
		if (c) { *p++ = 'D'; *p++ = (char)('0' + (c >> 6)); *p++ = (char)('0' + ((c >> 3) & 7)); *p++ = (char)('0' + (c & 7)); *p++ = r.dcs_inv ? 'I' : 'N'; }
		else if (!(v[0] & 0x8000)) { uint32_t hz10 = r.hz10; p = mod_put_u(p, hz10 / 10, 1, ' '); *p++ = '.'; *p++ = (char)('0' + hz10 % 10); p = mod_put_s(p, "Hz"); }
		*p = 0;
	} else {
		p = mod_put_s(t, "PA L/M/H "); p = mod_put_u(p, r.pa0, 1, ' '); *p++ = '/'; p = mod_put_u(p, r.pa1, 1, ' '); *p++ = '/';
		mod_put_u(p, r.pa2, 1, ' ');
	}
	RC_ADD(mod_tiny, 16, y + 2, t, C_TEXT); y += 20;
	p = mod_put_s(t, "FM ");
	p = mod_put_s(p, r.fm_chip < 0 ? "-" : r.fm_chip ? "ok" : "none");
	p = mod_put_s(p, "  Cable "); p = mod_put_u(p, r.rx_count, 1, ' ');
	p = mod_put_s(p, " ok"); p = mod_put_u(p, r.frames_ok, 1, ' ');
	if (r.errors) { p = mod_put_s(p, " err"); p = mod_put_u(p, r.errors, 1, ' '); }
	if (r.uart_div != 45) { p = mod_put_s(p, " "); p = mod_put_u(p, r.sys_mhz, 1, ' '); p = mod_put_s(p, "/"); p = mod_put_u(p, r.uart_div, 1, ' '); }
	*p = 0;
	RC_FIT(mod_small, 16, y, t, r.fm_chip == 0 ? C_RED : r.uart_div != 45 || r.errors ? C_ORANGE : C_TEXT, 206); y += 24;
	if (r.p25mode) {
		p = mod_put_s(t, "DSP "); p = mod_put_u(p, r.dsp_load, 1, ' '); p = mod_put_s(p, "%  dem "); p = mod_put_u(p, r.p25_0, 1, ' ');
		p = mod_put_s(p, " fec "); p = mod_put_u(p, r.p25_1, 1, ' '); p = mod_put_s(p, " voc "); mod_put_u(p, r.p25_2, 1, ' ');
	} else {
		p = mod_put_s(t, "Battery ADC "); p = mod_put_u(p, (uint32_t)r.battery_raw, 1, ' ');
		p = mod_put_s(p, "  DSP "); p = mod_put_u(p, r.dsp_load, 1, ' '); mod_put_s(p, "%  ");
	}
	RC_ADD(mod_small, 16, y, t, C_TEXT); y += 24;
	p = mod_put_s(t, "Freq "); p = mod_put_freq(p, r.hz, 4); p = mod_put_s(p, "  no-lock "); p = mod_put_u(p, r.pll_fail, 1, ' ');
	if (r.chunks) { p = mod_put_s(p, "  TX late "); p = mod_put_u(p, r.underruns, 1, ' '); *p++ = '/'; p = mod_put_u(p, r.chunks, 1, ' '); }	// 1.8 (#175)
	if (r.ds_dev != 1000) { p = mod_put_s(p, "  DS "); mod_put_u(p, (uint32_t)r.ds_dev, 1, ' '); }	// a trimmed D-STAR deviation shows
	RC_FIT(mod_small, 16, y, t, r.underruns ? C_ORANGE : C_TEXT, 206); y += 24;
	{ char ct[80]; p = mod_put_s(ct, "Codec: "); strncpy(p, r.codec, 50); p[50] = 0;
	  RC_FIT(mod_tiny, 16, y + 2, ct, r.codec_ready ? C_GREEN : C_ORANGE, 206); }
	int st = r.st;
	p = mod_put_s(t, "Settings: ");
	if (r.crash_magic && r.crash_count) {
		p = mod_put_s(t, "Crash "); p = mod_put_u(p, r.crash_count, 1, ' '); p = mod_put_s(p, "x  v"); p = mod_put_u(p, r.vec, 1, ' '); p = mod_put_s(p, " at ");
		for (int i = 28; i >= 0; i -= 4) *p++ = hx[(r.pc >> i) & 15];
		*p = 0; st = 0;
	} else if (st < 0) mod_put_s(p, "loaded, none saved yet");
	else { p = mod_put_s(p, st ? "saved OK (" : "SAVE FAILED ("); p = mod_put_u(p, r.ns, 1, ' '); p = mod_put_s(p, ")"); }
	if (r.stack_low_warn) {
		p = t + strlen(t); p = mod_put_s(p, "  Stack low "); p = mod_put_u(p, r.stack_low, 1, ' '); mod_put_s(p, " B"); st = 0;
	} else if (!(r.crash_magic && r.crash_count) && r.stack_free) {
		p = t + strlen(t); p = mod_put_s(p, "  Stack "); p = mod_put_u(p, r.stack_free / 1024, 1, ' '); *p++ = '.'; p = mod_put_u(p, r.stack_free % 1024 * 10 / 1024, 1, '0'); mod_put_s(p, "k");
	}
	RC_ADD(mod_tiny, 16, y + 22, t, st == 0 ? C_RED : C_DIM);
	gfx_text_panel(10, 52, 204, y + 22 + mod_tiny_h() - 52, C_CARD, it, ni);
#undef RC_ADD
#undef RC_FIT
}
static void rc_key(int k)
{
	if (k == K_8) {		// 1.8 (GitHub #175): the D-STAR transmit deviation, for tests against a hotspot's BER
		static char m[40]; char *p = mod_put_s(m, "D-STAR TX dev "); p = mod_put_u(p, (uint32_t)mod_rc_dstar(), 1, ' '); mod_put_s(p, " Hz");
		ui_toast(m); rc_draw(1); return;
	}
	if (k == K_OK && mod_rc_selftest()) rc_draw(1);
}
const module_t radiochk_module = { .draw = rc_draw, .key = rc_key };
