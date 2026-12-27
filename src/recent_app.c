// SPDX-License-Identifier: GPL-3.0-or-later
// ---- Recent (the C twin of src/rust/recent.rs): every signal heard, newest first. OK goes to that frequency (or its channel), # calls
// the DMR ID. A module (mod.h) in its own file: the Rust one is the default, "make RECENT=c" builds this one (after a make clean).
// tests/recent_test.sh compares the two. The list itself (the rows, the scrolling) is the firmware's: mod_list_*.
#include <stdint.h>
#include <string.h>
#include "mod.h"
#include "ui.h"
#include "icons.h"

static void recent_row(int i, char *a, char *b)
{
	mod_recent_t r; mod_recent(i, &r);
	int h = r.hour;
	if (!mod_hours24()) h = h % 12 ? h % 12 : 12;
	char *p = mod_put_u(a, (uint32_t)h, 1, ' '); *p++ = ':'; p = mod_put_u(p, r.minute, 2, '0'); *p++ = ' ';
	strncpy(p, r.name, 12); p[12] = 0;
	p = mod_put_freq(b, r.hz, 3);
	// how long it was heard, when the name still fits beside it ("12:30 2M CA..  146.520 1s")
	char d[12], *q = mod_put_s(d, " "); q = mod_put_u(q, r.secs, 1, ' '); mod_put_s(q, "s");
	if (gfx_text_w(mod_small, a) + gfx_text_w(mod_small, b) + gfx_text_w(mod_small, d) + 10 <= 188) mod_put_s(p, d);
}
static const char *recent_hint(void)
{
	mod_recent_t r;
	if (!mod_recent_n()) return "";
	mod_recent(mod_list_sel(), &r);
	return r.src ? "OK: go there   #: call this ID" : "OK: go to that frequency";
}
static void recent_open(void) { mod_list_set(mod_recent_n(), 0, recent_row); mod_list_small(1); }
static void recent_draw(int full)
{
	(void)full;
	mod_list_draw("Recent", recent_hint());
	if (!mod_recent_n()) mod_list_empty(IC_RECENT, C_ORANGE, "Nothing heard yet", "Signals the radio hears show here");
}
static void recent_key(int k)
{
	if (k == K_OK && mod_list_n()) { mod_recent_t r; mod_recent(mod_list_sel(), &r); mod_goto_hz(r.hz); return; }
	if (k == K_HASH && mod_list_n()) { mod_recent_t r; mod_recent(mod_list_sel(), &r); if (r.src) { mod_call_id(r.src); return; } }
	if (mod_list_key(k)) mod_list_hint(recent_hint());
}
const module_t recent_module = { .open = recent_open, .draw = recent_draw, .key = recent_key };
