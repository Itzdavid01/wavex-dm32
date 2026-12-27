// SPDX-License-Identifier: GPL-3.0-or-later
// ---- Network (the C twin of src/rust/net.rs): the radio as a tiny IP host on the cable (net.h). OK sets Cable port to Network.
// A module (mod.h) in its own file: the Rust one is the default, "make NET=c" builds this one (after a make clean).
// tests/net_test.sh compares the two.
#include <stdint.h>
#include "mod.h"
#include "ui.h"

static uint32_t net_seen = 0xFFFFFFFF; static int net_was = -1;
static void net_draw(int full)
{
	char t[80], *p;
	if (full) {
		mod_title("Network");
		gfx_round(CARD_X, 160, CARD_W, 98, 14, C_CARD, C_BG);
		gfx_text(mod_tiny, 14, 166, "ON THE COMPUTER", C_DIM, C_CARD);
		gfx_text(mod_tiny, 14, 184, "pppd <port> 115200 noauth local", C_TEXT, C_CARD);
		gfx_text(mod_tiny, 14, 200, "Browser: http://10.73.0.1", C_TEXT, C_CARD);
		gfx_text(mod_tiny, 14, 216, "Hamlib: NET rigctl 10.73.0.1:4532", C_TEXT, C_CARD);
		gfx_text(mod_tiny, 14, 232, "Full guide: the WaveX install page", C_DIM, C_CARD);
		gfx_text_c(mod_tiny, SAFE_W / 2, 268, "OK: Cable port to Network", C_DIM, C_BG);
	}
	int on = mod_net_on(), up = on && mod_net_up();
	gfx_round(CARD_X, 52, CARD_W, 98, 14, C_CARD, C_BG);
	gfx_text(mod_tiny, 14, 58, "LINK", C_DIM, C_CARD);
	gfx_text(mod_med, 14, 74, !on ? "Cable: not Network" : up ? "Connected" : "Waiting for PC", !on ? C_DIM : up ? C_GREEN : C_ORANGE, C_CARD);
	p = mod_put_s(t, "Radio 10.73.0.1   "); mod_put_s(p, up ? "PC .2" : "");
	gfx_text(mod_small, 14, 102, t, C_TEXT, C_CARD);
	p = mod_put_s(t, "Requests "); mod_put_u(p, mod_net_hits(), 1, ' ');
	gfx_text(mod_small, 14, 124, t, C_DIM, C_CARD);
	net_seen = mod_net_hits(); net_was = up;
}
static void net_key(int k)
{
	if (k == K_OK && !mod_net_on()) { mod_net_enable(); ui_toast("Cable port: Network"); net_draw(0); }
}
static void net_tick(uint32_t ms)		// redrawn when the requests or the link change
{
	extern const module_t net_module;
	(void)ms;
	if (mod_app_open(&net_module) && !mod_toast_on() && (mod_net_hits() != net_seen || (int)(mod_net_on() && mod_net_up()) != net_was)) net_draw(0);
}
const module_t net_module = { .draw = net_draw, .key = net_key, .tick = net_tick };
