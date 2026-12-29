// SPDX-License-Identifier: GPL-3.0-or-later
// ---- P25 (Digital > P25 trunking), the C twin of src/rust/p25.rs: a live monitor of the receiver (conventional and trunked) ----
// What PTT sends (NAC, talk group, ID), the frequency and what is heard, the three last calls and the receiver's numbers; the keys type a talk group (*) or a
// NAC (#), turn trunking on (0), filter (1), set the systems (2 3), skip (4) and hold (5) a talk group. The readings (mod_p25_get), the recent calls' log and what the
// keys do to the radio and the settings are ui's (mod_p25_key); this is the screen. A module (mod.h): the Rust one is the default, "make P25=c" builds this one;
// tests/p25_app_test.sh compares the two.
#include <stdint.h>
#include <string.h>
#include "mod.h"
#include "ui.h"

static char *put_hex3(char *p, uint32_t v) { static const char hx[] = "0123456789ABCDEF"; for (int i = 8; i >= 0; i -= 4) *p++ = hx[(v >> i) & 15]; return p; }
static void p25_draw(int full)
{
	char t[96], *p; mod_p25_t r;
	mod_p25_get(&r);
	if (r.gone) full = 1;
	static const char hx[] = "0123456789ABCDEF";
	int on = r.on;
	if (full) {
		mod_title("P25");
		gfx_text_c(mod_tiny, SAFE_W / 2, 278, r.editing == 2 ? "NAC: P1 P2 for A-F   # heard   OK sets" : on ? "*: TG   #: NAC   0: trunking   1: filter" : "OK: listen to P25 here", C_DIM, C_BG);
		if (on) gfx_text_c(mod_tiny, SAFE_W / 2, 293, "2 3: systems   4: skip TG   5: hold TG", C_DIM, C_BG);
	}
	gfx_item_t it[6]; char bf[6][96]; int ni;
#define P_ADD(f_, x_, y_, s_, c_) do { strncpy(bf[ni], s_, 95); bf[ni][95] = 0; it[ni] = (gfx_item_t){ f_, (int16_t)(x_), (int16_t)(y_), c_, bf[ni] }; ni++; } while (0)
#define P_ADDC(f_, y_, s_, c_) P_ADD(f_, SAFE_W / 2 - gfx_text_w(f_, s_) / 2, y_, s_, c_)
	ni = 0;
	p = mod_put_s(t, r.tx ? "SENDING  NAC " : "TX  NAC ");
	if (r.editing == 2) { for (int i = (int)r.nac_n * 4 - 4; i >= 0; i -= 4) *p++ = hx[(r.nac_edit >> i) & 15]; *p++ = '_'; }
	else p = put_hex3(p, r.nac_now);
	p = mod_put_s(p, "  TG ");
	if (r.editing == 1) { p = mod_put_u(p, r.tg_edit, 1, ' '); *p++ = '_'; *p = 0; }
	else p = mod_put_u(p, r.tg_now, 1, ' ');
	p = mod_put_s(p, "  ID ");
	if (r.id_now) mod_put_u(p, r.id_now, 1, ' '); else mod_put_s(p, "not set");
	P_ADDC(mod_tiny, 262, t, r.tx ? C_RED : r.editing ? C_ORANGE : C_TEXT);
	gfx_text_panel(0, 260, SAFE_W, 16, C_BG, it, ni);
	if (full) gfx_round(CARD_X, 46, CARD_W, 92, 14, C_CARD, C_BG);
	ni = 0;
	p = mod_put_freq(t, r.hz, 4); mod_put_s(p, " MHz");
	P_ADD(mod_med, 14, 52, t, C_TEXT);
	if (!on) { p = mod_put_s(t, "Off: the radio is on "); mod_put_s(p, r.mode_name); }
	else if (r.trunking) {
		if (r.tvoice) { p = mod_put_s(t, r.rx ? "TRUNK CALL  " : "TRUNK  "); p = mod_put_freq(p, r.thz, 4); }
		else if (r.cc_lost) mod_put_s(t, "Control ch. lost: trying");
		else if (r.t_seen) { p = mod_put_s(t, "Control ch.  sys "); p = put_hex3(p, r.t_sysid); p = mod_put_s(p, " site "); mod_put_u(p, r.t_site, 1, ' '); }
		else mod_put_s(t, "Trunk: finding control ch.");
	}
	else if (r.rx) mod_put_s(t, "IN CALL");
	else mod_put_s(t, "Listening");
	P_ADD(mod_small, 14, 76, t, !on ? C_DIM : r.rx ? C_GREEN : r.trunking ? C_PURPLE : C_TEXT);
	if (on) {
		char nac[12]; p = mod_put_s(nac, "NAC "); p = put_hex3(p, r.p_nac); *p = 0;
		if (r.lc_ok) { if (r.group) strcpy(t, r.tgline); else { p = mod_put_s(t, "To "); mod_put_u(p, r.dst, 1, ' '); } }
		else strcpy(t, nac);
		mod_fit_item(&it[ni], bf[ni], mod_small, 14, 96, t, C_CYAN, 200); ni++;
		if (r.es_ok && r.alg != 0x80) { p = mod_put_s(t, "Encrypted (alg "); *p++ = hx[r.alg >> 4]; *p++ = hx[r.alg & 15]; p = mod_put_s(p, ")"); }
		else if (r.prot) p = mod_put_s(t, "Encrypted");
		else if (r.lc_ok && r.src) { p = mod_put_s(t, "From "); p = mod_put_u(p, r.src, 1, ' '); }
		else p = mod_put_s(t, r.ldus ? "Clear voice" : "No P25 heard yet");
		if (r.lc_ok && 14 + gfx_text_w(mod_small, t) + gfx_text_w(mod_small, "   ") + gfx_text_w(mod_small, nac) <= 200) { p = mod_put_s(p, "   "); mod_put_s(p, nac); }
		P_ADD(mod_small, 14, 116, t, r.encrypted ? C_ORANGE : C_TEXT);
	}
	gfx_text_panel(12, 50, 198, 85, C_CARD, it, ni);
	if (full) gfx_round(CARD_X, 144, CARD_W, 86, 14, C_CARD, C_BG);
	ni = 0;
	P_ADD(mod_tiny, 14, 148, "RECENT CALLS", C_DIM);
	if (!r.nlog) P_ADD(mod_small, 14, 168, "None yet", C_DIM);
	for (int i = 0; i < (int)r.nlog && ni < 6; i++) P_ADD(mod_small, 14, 166 + i * 20, r.logt[i], i ? C_DIM : C_TEXT);
	gfx_text_panel(12, 146, 197, 79, C_CARD, it, ni);
	ni = 0;
	if (on) {
		if (r.trunking) {
			if (r.oob && (r.grants <= r.oob + r.phase2 + r.t_enc)) { p = mod_put_s(t, "Calls on "); p = mod_put_freq(p, r.oob_hz, 3); mod_put_s(p, ": out of range"); }
			else if (r.phase2 && (r.grants <= r.oob + r.phase2 + r.t_enc)) { p = mod_put_s(t, "Phase 2: can't follow TG "); mod_put_u(p, r.phase2_tg, 1, ' '); }
			else {
				p = mod_put_s(t, "Blocks "); p = mod_put_u(p, r.tsbks, 1, ' '); p = mod_put_s(p, "  calls "); p = mod_put_u(p, r.grants, 1, ' ');
				if (r.t_enc) { p = mod_put_s(p, "  enc "); p = mod_put_u(p, r.t_enc, 1, ' '); }
				if (r.lockouts) { p = mod_put_s(p, "  skip "); p = mod_put_u(p, r.lockouts, 1, ' '); }
				if (r.system) { p = mod_put_s(p, "  sys "); p = mod_put_u(p, r.system, 1, ' '); }
				p = mod_put_s(p, r.filter_tg ? "  TG only" : "");
			}
		} else {
			p = mod_put_s(t, "Frames "); p = mod_put_u(p, r.ldus, 1, ' '); p = mod_put_s(p, "  errors "); p = mod_put_u(p, r.bad, 1, ' ');
			p = mod_put_s(p, "  LC "); p = mod_put_u(p, r.lc_ok, 1, ' '); p = mod_put_s(p, "  DSP "); p = mod_put_u(p, r.dsp, 1, ' '); mod_put_s(p, "%");
		}
		P_ADDC(mod_tiny, 240, t, r.trunking && r.phase2 ? C_ORANGE : C_DIM);
	}
	gfx_text_panel(0, 236, SAFE_W, 20, C_BG, it, ni);
#undef P_ADD
#undef P_ADDC
}
static void p25_key(int k)
{
	const char *after;
	int r = mod_p25_key(k, &after);
	if (!r) return;
	p25_draw(r == 2);
	if (after) ui_toast(after);
}
static int p25_back(void)
{
	int r = mod_p25_back();
	if (!r) return 0;
	p25_draw(r == 2);
	return 1;
}
const module_t p25_module = { .draw = p25_draw, .key = p25_key, .back = p25_back };
