// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// ---- Picture receive: SSTV and SSDV (Images), the C twin of src/rust/sstv.rs ----
// SSTV: the picture (sstv.c) is drawn line by line as it comes, 220 x 176 below the title; it isn't kept in RAM, so it stays only while the app is open.
// Digits type another frequency, OK keeps it, # opens the send page. SSDV: pictures sent in FSK by the APRS LoRa+ tracker (UKHAS SSDV packets), each packet
// decoded straight to the screen, the last image's packets kept in flash. The receivers, the decoders, the keys' work and the send page are the firmware's
// (mod_sstv_*, mod_ssdv_*); this is the text round the picture. Modules (mod.h): the Rust ones are the default, "make SSTV=c" builds these;
// tests/sstv_app_test.sh compares the two.
#include <stdint.h>
#include <string.h>
#include "mod.h"
#include "ui.h"
#include "sstv.h"

#define SSTV_Y 52
#define SV_X 0
#define SV_Y 48
#define SV_W SAFE_W
#define SV_H 165
static void sstv_status(const mod_sstv_t *r)		// below the picture: the mode and progress, the frequency or the typing
{
	if (r->sx) return;			// (1.5: the send page has that place)
	gfx_fill(0, SSTV_Y + SSTV_H, SAFE_W, 277 - SSTV_Y - SSTV_H, C_BG);
	if (r->typing) {
		gfx_text_c(mod_med, SAFE_W / 2, 236, r->status, C_TEXT, C_BG);
		gfx_text_c(mod_tiny, SAFE_W / 2, 262, "*: point  OK: keep  Back: erase", C_DIM, C_BG);
		return;
	}
	gfx_text_c(mod_small, SAFE_W / 2, 236, r->status, r->busy ? C_GREEN : C_TEXT, C_BG);
	gfx_text_c(mod_tiny, SAFE_W / 2, 262, r->line2, C_DIM, C_BG);
}
static void send_draw(int full)
{
	static mod_sx_t s;
	mod_sx_get(&s, full);
	if (s.redo) { mod_app_title("SSTV send"); mod_sx_preview(); }
	else { gfx_fill(0, 0, SAFE_W, SSTV_Y, C_BG); mod_status_bar(); gfx_text_c(mod_big, SAFE_W / 2, 19, "SSTV send", C_TEXT, C_BG); }
	gfx_fill(0, SSTV_Y + SSTV_H, SAFE_W, SAFE_H - SSTV_Y - SSTV_H, C_BG);
	gfx_text(mod_small, 8, 231, s.name, C_TEXT, C_BG);
	gfx_text_r(mod_small, SAFE_W - 8, 231, s.secs, C_DIM, C_BG);
	int x = gfx_text(mod_small, 8, 250, s.pic, C_TEXT, C_BG);
	if (x + 8 + gfx_text_w(mod_small, s.call) <= SAFE_W - 8) gfx_text_r(mod_small, SAFE_W - 8, 250, s.call, C_DIM, C_BG);
	mod_text_fit(mod_tiny, 8, 271, s.msg, s.orange ? C_ORANGE : C_TEXT, C_BG, SAFE_W - 8);
	gfx_text_c(mod_tiny, SAFE_W / 2, 289, "Up Dn: mode  *: picture  OK #: send", C_DIM, C_BG);
}
static void sstv_draw(int full)
{
	static mod_sstv_t r;
	if (full == 3 || full == 4) { send_draw(full == 3); return; }
	mod_sstv_get(&r);
	if (full == 2) { sstv_status(&r); return; }
	if (r.sx) { send_draw(0); return; }	// 1.5
	if (mod_sstv_fresh()) {			// on opening: the whole page (the picture area too)
		mod_app_title("SSTV");
		gfx_fill(0, SSTV_Y, SSTV_W, SSTV_H, RGB(0, 0, 0));
		gfx_text_c(mod_small, SAFE_W / 2, SSTV_Y + 70, "The picture shows here", C_DIM, RGB(0, 0, 0));
		gfx_text_c(mod_tiny, SAFE_W / 2, SSTV_Y + 96, "Martin, Scottie, PD, Robot, SC2, B&W", C_DIM, RGB(0, 0, 0));
	} else {				// later (a toast gone): all but the picture
		gfx_fill(0, 0, SAFE_W, SSTV_Y, C_BG); mod_status_bar();
		gfx_text_c(mod_big, SAFE_W / 2, 19, "SSTV", C_TEXT, C_BG);
		gfx_fill(0, 277, SAFE_W, SAFE_H - 277, C_BG);
	}
	gfx_text_c(mod_tiny, SAFE_W / 2, 282, "#: send a picture", C_DIM, C_BG);	// 1.5
	sstv_status(&r);
}
static void sstv_open(void) { mod_sstv_open(); }
const module_t sstv_module = { .open = sstv_open, .draw = sstv_draw };

static void sv_info(void)
{
	static mod_ssdv_t r;
	mod_ssdv_get(&r);
	gfx_fill(0, SV_Y + SV_H + 2, SAFE_W, 320 - (SV_Y + SV_H + 2), C_BG);
	if (r.on) {
		gfx_text_c(mod_small, SAFE_W / 2, SV_Y + SV_H + 6, r.l1, C_TEXT, C_BG);
		gfx_text_c(mod_tiny, SAFE_W / 2, SV_Y + SV_H + 28, r.l2, r.done ? C_GREEN : C_DIM, C_BG);
	} else gfx_text_c(mod_small, SAFE_W / 2, SV_Y + SV_H + 6, "Listening for SSDV pictures", C_DIM, C_BG);
	gfx_text_c(mod_tiny, SAFE_W / 2, 262, r.l3, C_CYAN, C_BG);
	gfx_text_c(mod_tiny, SAFE_W / 2, 280, "P1 P2: frequency   *: 4800 / 2400 Bd", C_DIM, C_BG);
	gfx_text_c(mod_tiny, SAFE_W / 2, 296, "0: clear the picture", C_DIM, C_BG);
}
static void sv_whole(void)
{
	mod_app_title("SSDV");
	gfx_fill(SV_X, SV_Y, SV_W, SV_H, C_CARD);
	if (!mod_ssdv_replay()) gfx_text_c(mod_small, SV_X + SV_W / 2, SV_Y + SV_H / 2 - 8, "No picture yet", C_DIM, C_CARD);
	sv_info();
}
static void ssdv_draw(int full)
{
	if (full == 2) { sv_info(); return; }
	mod_ssdv_start(); sv_whole();
}
static void ssdv_key(int k) { int r = mod_ssdv_key(k); if (r == 1) sv_info(); else if (r == 2) sv_whole(); }
const module_t ssdv_module = { .draw = ssdv_draw, .key = ssdv_key };
