// SPDX-License-Identifier: GPL-3.0-or-later
// ---- Number entry (opened from Settings), the C twin of src/rust/nument.rs: a custom repeater offset (kHz, # for + / -), a custom DMR talk group,
// the UTC offset (1.3, Up / Down step through the offsets in use, 1.5: GitHub #75), the APRS frequency (1.5.1, GitHub #111) and a talk group on this
// channel (Quick settings, PR #153). Where it starts and what OK saves are ui's (mod_ne_*); this is the screen and the digits. A module (mod.h): the Rust
// one is the default, "make NUMENT=c" builds this one; tests/nument_app_test.sh compares the two.
#include <stdint.h>
#include <string.h>
#include "mod.h"
#include "ui.h"

static int ne_kind, ne_neg, ne_nd, ne_fresh; static uint32_t ne_val;
static const int16_t utc_offs[] = { -720, -660, -600, -570, -540, -480, -420, -360, -300, -240, -210, -180, -120, -60, 0, 60, 120, 180,
	210, 240, 270, 300, 330, 345, 360, 390, 420, 480, 525, 540, 570, 600, 630, 660, 720, 765, 780, 840 };
static int ne_minutes(void) { return (int)(ne_val / 100 * 60 + (ne_val % 100 > 59 ? 59 : ne_val % 100)) * (ne_neg ? -1 : 1); }
static void ne_set_minutes(int m) { ne_neg = m < 0; if (m < 0) m = -m; ne_val = (uint32_t)(m / 60 * 100 + m % 60); }
static void ne_draw(int full)
{
	(void)full;
	char t[32], *p;
	mod_title(ne_kind == 1 ? "Custom offset" : ne_kind == 3 ? "UTC offset" : ne_kind == 4 ? "APRS frequency" : "Talk group");
	gfx_round(CARD_X, 70, CARD_W, 110, 14, C_CARD, C_BG);
	p = t;
	if (ne_kind == 1) { *p++ = ne_neg ? '-' : '+'; p = mod_put_u(p, ne_val / 1000, 1, ' '); *p++ = '.'; p = mod_put_u(p, ne_val % 1000, 3, '0'); mod_put_s(p, " MHz"); }
	else if (ne_kind == 3) { p = mod_put_s(p, "UTC"); *p++ = ne_neg ? '-' : '+'; p = mod_put_u(p, ne_val / 100, 1, ' '); *p++ = ':'; mod_put_u(p, ne_val % 100, 2, '0'); }
	else if (ne_kind == 4) {
		char d[7]; uint32_t v = ne_val; for (int k = ne_nd - 1; k >= 0; k--) { d[k] = (char)('0' + v % 10); v /= 10; }
		for (int k = 0; k < 6; k++) { if (k == 3) *p++ = '.'; *p++ = k < ne_nd ? d[k] : '_'; }
		mod_put_s(p, " MHz");
	}
	else { if (ne_val) mod_put_u(p, ne_val, 1, ' '); else mod_put_s(p, "_"); }
	gfx_text_c(mod_big, SAFE_W / 2, ne_kind == 3 ? 82 : 104, t, C_TEXT, C_CARD);
	if (ne_kind == 3) {
		int uh, um, h24;
		if (mod_ne_time(&uh, &um, &h24)) {
			int lm = ((uh * 60 + um + ne_minutes()) % 1440 + 1440) % 1440, h = lm / 60;
			p = mod_put_s(t, "Local time "); if (!h24) h = h % 12 ? h % 12 : 12;
			p = mod_put_u(p, (uint32_t)h, 1, ' '); *p++ = ':'; p = mod_put_u(p, (uint32_t)(lm % 60), 2, '0');
			p = mod_put_s(p, "   UTC "); p = mod_put_u(p, (uint32_t)uh, 2, '0'); *p++ = ':'; mod_put_u(p, (uint32_t)um, 2, '0');
			gfx_text_c(mod_small, SAFE_W / 2, 126, t, C_TEXT, C_CARD);
		} else gfx_text_c(mod_small, SAFE_W / 2, 126, "No time yet (GPS)", C_DIM, C_CARD);
		gfx_text_c(mod_tiny, SAFE_W / 2, 152, "Up Dn: change   or type 545 = 5:45", C_DIM, C_CARD);
	}
	else if (ne_kind == 4) {
		gfx_text_c(mod_tiny, SAFE_W / 2, 136, "Type 144630 for 144.630 MHz", C_DIM, C_CARD);
		gfx_text_c(mod_tiny, SAFE_W / 2, 154, "144.000 to 148.000 MHz", C_DIM, C_CARD);
	}
	else gfx_text_c(mod_tiny, SAFE_W / 2, 150, ne_kind == 1 ? "Type kHz: 7600 = 7.6 MHz" : ne_kind == 5 ? "On this channel until you change it" : "Any DMR talk group number", C_DIM, C_CARD);
	gfx_text_c(mod_tiny, SAFE_W / 2, 262, ne_kind == 1 || ne_kind == 3 ? "#: + / -   OK: save   Back: delete" : "OK: save   Back: delete", C_DIM, C_BG);
}
static void ne_open(void)
{
	mod_ne_t s; mod_ne_init(&s);
	ne_kind = s.kind; ne_neg = s.neg; ne_nd = s.nd; ne_fresh = s.fresh; ne_val = s.val;
	ne_draw(1);
}
static void ne_key(int k)
{
	if (ne_kind == 4) {
		if (k >= K_0 && k <= K_9) { if (ne_fresh) ne_val = 0, ne_nd = 0, ne_fresh = 0; if (ne_nd < 6) { ne_val = ne_val * 10 + (uint32_t)(k - K_0); ne_nd++; } ne_draw(1); return; }
		if (k == K_BACK && ne_nd) { ne_val /= 10; ne_nd--; ne_fresh = 0; ne_draw(1); return; }
		if (k == K_OK) { if (!mod_ne_ok(ne_kind, ne_val, ne_neg, ne_nd)) return; }
		else if (k != K_BACK) return;
		mod_ne_leave(ne_kind);
		return;
	}
	if (k >= K_0 && k <= K_9) { uint32_t m = ne_kind == 1 ? 99999 : ne_kind == 3 ? 1400 : 16777215; uint32_t v = ne_val * 10 + (uint32_t)(k - K_0); if (v <= m) ne_val = v; ne_draw(1); return; }
	if (k == K_HASH && (ne_kind == 1 || ne_kind == 3)) { ne_neg = !ne_neg; ne_draw(1); return; }
	if ((k == K_UP || k == K_DOWN) && ne_kind == 3) {
		int m = ne_minutes(), n = (int)(sizeof utc_offs / sizeof utc_offs[0]), j;
		if (k == K_UP) { for (j = 0; j < n && utc_offs[j] <= m; j++) ; if (j < n) ne_set_minutes(utc_offs[j]); }
		else { for (j = n - 1; j >= 0 && utc_offs[j] >= m; j--) ; if (j >= 0) ne_set_minutes(utc_offs[j]); }
		ne_draw(1); return;
	}
	if (k == K_BACK && ne_val) { ne_val /= 10; ne_draw(1); return; }
	if (k == K_OK || k == K_BACK) {
		if (k == K_OK && !mod_ne_ok(ne_kind, ne_val, ne_neg, ne_nd)) return;
		mod_ne_leave(ne_kind);
	}
}
const module_t nument_module = { .open = ne_open, .draw = ne_draw, .key = ne_key };
