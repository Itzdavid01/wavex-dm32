// SPDX-License-Identifier: GPL-3.0-or-later
// ---- DMR check (Apps > Digital > DMR check), the C twin of src/rust/dmrchk.rs: what this radio's DMR modem received and sent, for photos.
// The counters, the modem and its keys are ui's (mod_dc_get takes the readings); this is the two pages (key 0: the last data packet and
// control messages in hex) and the keys. A module (mod.h) in its own file: the Rust one is the default, "make DMRCHK=c" builds this one;
// tests/dmrchk_app_test.sh compares the two.
#include <stdint.h>
#include <string.h>
#include "mod.h"
#include "ui.h"

static uint8_t dck_page;
static char *put_phase(char *p, uint32_t ph)
{
	int hi = (int)((ph >> 16) & 0x3FFF), lo = (int)(ph & 0x3FFF);
	if (hi & 0x2000) hi -= 0x4000;
	if (lo & 0x2000) lo -= 0x4000;
	*p++ = hi < 0 ? '-' : '+'; p = mod_put_u(p, (uint32_t)(hi < 0 ? -hi : hi), 1, ' ');
	*p++ = ' '; *p++ = lo < 0 ? '-' : '+'; p = mod_put_u(p, (uint32_t)(lo < 0 ? -lo : lo), 1, ' ');
	return p;
}
static char *put_hex(char *p, uint32_t v, int digits) { static const char hx[] = "0123456789ABCDEF"; for (int i = 4 * (digits - 1); i >= 0; i -= 4) *p++ = hx[(v >> i) & 15]; *p = 0; return p; }
static char *put_hexb(char *p, const uint8_t *b, int n) { for (int i = 0; i < n; i++) p = put_hex(p, b[i], 2); *p = 0; return p; }
static void dck_line(int *y, const char *t, color_t c, int tiny)
{
	gfx_item_t it; char b[64];
	if (tiny || 16 + gfx_text_w(mod_small, t) > 210) mod_fit_item(&it, b, mod_tiny, 12, *y + (tiny ? 1 : 3), t, c, 212);
	else mod_fit_item(&it, b, mod_small, 16, *y, t, c, 999);
	gfx_text_panel(8, *y, 204, tiny ? 18 : 22, C_CARD, &it, 1);
	*y += tiny ? 19 : 23;
}
static void cap_draw(const mod_dc_t *c)
{
	char t[96], *p; int y = 52;
	const char *st = c->cap_shown ? "read" : c->cap_crc_bad ? "CRC bad" : c->cap_n ? "not read" : "no blocks";
	int have = c->hdr[0] || c->hdr[1] || c->hdr[2] || c->hdr[5];
	if (have) {
		p = mod_put_s(t, "Data DPF "); p = mod_put_u(p, c->hdr[0] & 0x0F, 1, ' '); p = mod_put_s(p, " SAP "); p = mod_put_u(p, c->hdr[1] >> 4, 1, ' ');
		p = mod_put_s(p, " blk "); p = mod_put_u(p, c->hdr[8] & 0x7F, 1, ' '); p = mod_put_s(p, "  "); mod_put_s(p, st);
	} else mod_put_s(t, "Data: none yet");
	dck_line(&y, t, !have ? C_DIM : c->cap_shown ? C_GREEN : C_ORANGE, 0);
	if (have) {
		p = mod_put_s(t, (c->hdr[0] & 0x80) ? "TG " : "to "); p = mod_put_u(p, (uint32_t)c->hdr[2] << 16 | c->hdr[3] << 8 | c->hdr[4], 1, ' ');
		p = mod_put_s(p, " from "); p = mod_put_u(p, (uint32_t)c->hdr[5] << 16 | c->hdr[6] << 8 | c->hdr[7], 1, ' ');
		p = mod_put_s(p, " len "); mod_put_u(p, c->cap_n, 1, ' ');
	} else t[0] = 0;
	dck_line(&y, t, C_TEXT, 0);
	p = mod_put_s(t, "H  "); if (have) put_hexb(p, c->hdr, 10); else *p = 0;
	dck_line(&y, have ? t : "", C_TEXT, 1);
	for (int off = 0; off < 48; off += 10) {
		int k = (int)c->cap_n > off ? ((int)c->cap_n - off < 10 ? (int)c->cap_n - off : 10) : 0;
		if (off + k > 48) k = 48 - off;
		if (k) { p = mod_put_u(t, (uint32_t)off, 2, '0'); p = mod_put_s(p, " "); put_hexb(p, c->pkt + off, k); } else t[0] = 0;
		dck_line(&y, t, C_TEXT, 1);
	}
	for (int i = 0; i < 3; i++) {
		if (i < c->cap_ncsbk) { p = mod_put_s(t, "C"); p = mod_put_u(p, (uint32_t)i + 1, 1, ' '); p = mod_put_s(p, " "); put_hexb(p, c->csbk[i], 10); } else t[0] = 0;
		dck_line(&y, t, C_TEXT, 1);
	}
}
static void dc_draw(int full)
{
	mod_dc_t r; mod_dc_get(&r);
	char t[96], *p;
	if (full) { mod_title("DMR check"); gfx_round(CARD_X, 48, CARD_W, 262, 14, C_CARD, C_BG); }
	if (dck_page) { cap_draw(&r); if (full) gfx_text_c(mod_tiny, SAFE_W / 2, 291, "0 back to the counters   OK clear", C_DIM, C_CARD); return; }
	int y = 52, on = r.on;
	p = mod_put_s(t, "RF "); *p++ = (char)r.section; *p = 0;
	if (on) {
		p = mod_put_s(p, "  CC"); p = mod_put_u(p, (uint32_t)r.cc, 1, ' '); p = mod_put_s(p, " TS"); p = mod_put_u(p, (uint32_t)r.ts, 1, ' ');
		p = mod_put_s(p, r.any ? "  any CC" : "  CC match"); if (r.cc_auto) mod_put_s(p, " (auto)");
	} else mod_put_s(p, "  not on DMR (SK1 sets it)");
	dck_line(&y, t, on ? C_TEXT : C_ORANGE, 0);
	p = mod_put_s(t, "RX slots "); p = mod_put_u(p, r.def, 1, ' '); p = mod_put_s(p, "  good "); mod_put_u(p, r.use, 1, ' ');
	dck_line(&y, t, r.use ? C_GREEN : r.def ? C_RED : C_TEXT, 0);
	p = mod_put_s(t, "voice "); p = mod_put_u(p, r.voice, 1, ' '); p = mod_put_s(p, "  LC "); p = mod_put_u(p, r.lc, 1, ' ');
	p = mod_put_s(p, "  end "); p = mod_put_u(p, r.term, 1, ' '); p = mod_put_s(p, "  fec "); mod_put_u(p, r.fec, 1, ' ');
	dck_line(&y, t, C_TEXT, 0);
	p = mod_put_s(t, "from "); p = mod_put_u(p, r.call_src, 1, ' '); p = mod_put_s(p, r.call_group ? " > TG " : " > ID "); p = mod_put_u(p, r.call_dst, 1, ' ');
	p = mod_put_s(p, "  cc"); mod_put_u(p, r.call_cc, 1, ' ');
	dck_line(&y, t, r.call_active ? C_GREEN : C_DIM, 0);
	p = mod_put_s(t, "AF burst "); p = put_phase(p, r.phase); p = mod_put_s(p, "  bad "); p = put_phase(p, r.phase_bad); *p = 0;
	dck_line(&y, t, C_TEXT, 1);
	{ uint32_t m = r.rfmode;
	  p = mod_put_s(t, "AF now "); p = put_phase(p, r.phase_now); p = mod_put_s(p, " g"); p = put_hex(p, (m >> 16) & 0xFF, 2);
	  if (on && r.bset) { p = mod_put_s(p, " s"); *p++ = (char)('0' + r.bset); *p++ = r.bset_kept ? 'k' : 'a'; *p = 0; }
	  if (on && r.bset) { int l = r.lvl; *p++ = ' '; if (l < 0) { *p++ = '-'; l = -l; } p = mod_put_u(p, (uint32_t)l, 1, ' '); *p = 0; } }
	dck_line(&y, t, C_TEXT, 1);
	p = put_hex(t, r.info, 8); *p++ = ' '; p = put_hex(p, r.info_bad, 8); p = mod_put_s(p, " err "); p = mod_put_u(p, r.err >> 24, 1, ' '); *p++ = '/'; mod_put_u(p, r.err & 0xFF, 1, ' ');
	dck_line(&y, t, C_TEXT, 1);
	p = mod_put_s(t, "TX slots "); p = mod_put_u(p, r.tk, 1, ' '); p = mod_put_s(p, "  sent "); mod_put_u(p, r.sent, 1, ' ');
	dck_line(&y, t, r.tx && !r.tk ? C_RED : r.tx ? C_ORANGE : C_TEXT, 0);
	p = mod_put_s(t, "rf "); p = mod_put_u(p, r.rfn, 1, ' '); p = mod_put_s(p, "  pa "); p = mod_put_u(p, r.pa, 1, ' '); p = mod_put_s(p, "  no-lock "); mod_put_u(p, r.pll_fail, 1, ' ');
	dck_line(&y, t, r.sent && (!r.rfn || !r.pa) ? C_RED : C_TEXT, 0);
	p = mod_put_s(t, "rst "); p = mod_put_u(p, r.restarts, 1, ' '); p = mod_put_s(p, " stall "); p = mod_put_u(p, r.stalls, 1, ' ');
	p = mod_put_s(p, " lost "); p = mod_put_u(p, r.stuck, 1, ' '); p = mod_put_s(p, " stale "); p = mod_put_u(p, r.stale, 1, ' ');
	if (r.bset) { p = mod_put_s(p, " ns "); p = mod_put_u(p, r.nosync, 1, ' '); *p++ = '/'; mod_put_u(p, r.moves, 1, ' '); }
	dck_line(&y, t, r.stalls || r.stuck ? C_ORANGE : C_TEXT, 1);
	p = mod_put_s(t, "ints "); p = mod_put_u(p, r.sys_ints, 1, ' '); p = mod_put_s(p, " slots "); p = mod_put_u(p, r.ticks, 1, ' '); p = mod_put_s(p, " m "); put_hex(p, r.rfmode, 8);
	dck_line(&y, t, C_TEXT, 1);
	if (full) gfx_text_c(mod_tiny, SAFE_W / 2, 291, "5 CC 1/3 gain 7 pol 9 set OK clr 0 raw", C_DIM, C_CARD);
}
static void dc_key(int k)
{
	if (k == K_0) { dck_page ^= 1; dc_draw(1); return; }
	if (dck_page) { if (k == K_OK) { mod_dc_clearcap(); dc_draw(0); } return; }
	if (k == K_OK) { mod_dc_reset(); dc_draw(0); return; }
	const char *tst;
	if (!mod_dc_key(k, &tst)) return;
	dc_draw(0);
	if (tst) ui_toast(tst);
}
const module_t dmrchk_module = { .draw = dc_draw, .key = dc_key };
