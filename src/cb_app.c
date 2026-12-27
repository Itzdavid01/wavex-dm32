// SPDX-License-Identifier: GPL-3.0-or-later
// ---- CB (Apps > CB): the 40 US channels, receive only (the radio may not transmit there), AM like most CB traffic; # AM / FM. The C twin of
// src/rust/cb.rs, a module (mod.h) in its own file: "make CB=c" builds this one; tests/cb_test.sh compares the two.
// 1.1.3: Settings > CB channels: the same 40 in AM or FM, Poland's "zeros" (5 kHz lower), or the UK's 27/81 band in FM (mod_cb_hz).
#include <stdint.h>
#include "mod.h"
#include "ui.h"

static void cb_row(int i, char *a, char *b)
{
	char *p = mod_put_s(a, "CH "); p = mod_put_u(p, (uint32_t)i + 1, 1, ' ');
	if (mod_cb_region() != 4) { if (i == 8) mod_put_s(p, "  emergency"); else if (i == 18) mod_put_s(p, "  highway"); }
	uint32_t hz = mod_cb_hz(i);
	p = mod_put_u(b, hz / 1000000u, 1, ' '); *p++ = '.'; p = mod_put_u(p, hz / 1000u % 1000u, 3, '0');
	if (hz % 1000u) mod_put_u(p, hz % 1000u / 10u, 2, '0');
}
static int cb_i = 18;
static void cb_open(void) { mod_list_set(40, cb_i, cb_row); }
static void cb_draw(int full)
{
	(void)full;
	mod_list_draw(mod_cb_is_fm() ? "CB radio  FM" : "CB radio  AM", mod_cb_is_fm() ? "OK: listen (receive only)  #: AM" : "OK: listen (receive only)  #: FM");
}
static void cb_key(int k)
{
	mod_list_key(k);
	cb_i = mod_list_sel();
	if (k == K_OK) { mod_cb_listen(mod_cb_hz(cb_i)); return; }
	if (k == K_HASH) { mod_cb_toggle(); cb_draw(1); ui_toast(mod_cb_is_fm() ? "CB in FM" : "CB in AM"); }
}
const module_t cb_module = { .open = cb_open, .draw = cb_draw, .key = cb_key };
