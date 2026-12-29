// SPDX-License-Identifier: GPL-3.0-or-later
// ---- Clock (Apps > Clock), the C twin of src/rust/clock.rs: the time, the date and a stopwatch or a timer ----
// (Copyright (C) 2026 Manuel - EA7JRS.) Seconds, the day of the week, UTC beside the local time, where the time comes from and how long ago,
// a page to type the time when there is no GPS (Down) and one for the radio's own clock (Up, Eric, PR #157). The readings (mod_ck_get), the time
// zone, the radio's clock and the timer's and the stopwatch's counting are ui's; this is the three pages and their keys. A module (mod.h): the Rust one is
// the default, "make CLOCK=c" builds this one; tests/clock_app_test.sh compares the two.
#include <stdint.h>
#include <string.h>
#include "mod.h"
#include "ui.h"

static uint8_t ck_set, ck_n; static char ck_dig[11];
static void line_c(const font_t *f, int py, int ph, int ty, const char *t, color_t fg) { gfx_text_box(f, 0, py, SAFE_W, ph, (SAFE_W - gfx_text_w(f, t)) / 2, ty - py, t, fg, C_BG); }
static void set_draw(int full)
{
	char t[24];
	if (full) {
		mod_title("Set the time");
		gfx_round(CARD_X, 56, CARD_W, 116, 14, C_CARD, C_BG);
		gfx_text_c(mod_tiny, SAFE_W / 2, 182, "Your local time, then the date:", C_DIM, C_BG);
		gfx_text_c(mod_tiny, SAFE_W / 2, 198, "hour, minute, day, month, year", C_DIM, C_BG);
		gfx_text_c(mod_tiny, SAFE_W / 2, 222, "OK: set (the time alone will do)", C_DIM, C_BG);
		gfx_text_c(mod_tiny, SAFE_W / 2, 238, "*: delete   Up: back to the clock", C_DIM, C_BG);
		gfx_text_c(mod_tiny, SAFE_W / 2, 270, "The GPS sets it by itself", C_DIM, C_BG);
		gfx_text_c(mod_tiny, SAFE_W / 2, 286, "when it has the time", C_DIM, C_BG);
	}
	char d[16];
	for (int i = 0; i < 4; i++) t[i + (i >= 2)] = i < ck_n ? ck_dig[i] : '-';
	t[2] = ':'; t[5] = 0;
	for (int i = 0; i < 6; i++) d[i + i / 2] = 4 + i < ck_n ? ck_dig[4 + i] : '-';
	d[2] = d[5] = '/'; d[8] = 0;
	{ static const char dmy[] = "day / month / year";
	  gfx_item_t it[3] = { { mod_freq, (int16_t)(SAFE_W / 2 - gfx_text_w(mod_freq, t) / 2), 66, ck_n >= 4 ? C_TEXT : C_ORANGE, t },
			       { mod_med, (int16_t)(SAFE_W / 2 - gfx_text_w(mod_med, d) / 2), 122, ck_n > 4 ? (ck_n == 10 ? C_TEXT : C_ORANGE) : C_DIM, d },
			       { mod_tiny, (int16_t)(SAFE_W / 2 - gfx_text_w(mod_tiny, dmy) / 2), 150, C_DIM, dmy } };
	  gfx_text_panel(12, 60, 198, 108, C_CARD, it, 3); }
}
static const char *const mon[12] = { "Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec" };
static void rtc_draw(int full, const mod_ck_t *c)
{
	char t[40], *p;
	if (full) {
		mod_title("Radio's clock");
		line_c(mod_tiny, 236, 16, 238, "It keeps the time while the radio is off", C_DIM);
		line_c(mod_tiny, 258, 24, 262, "OK: set it from the GPS   Back: cancel", C_DIM);
	}
	if (c->time_known) { p = mod_put_u(t, (uint32_t)c->hour, 2, '0'); *p++ = ':'; p = mod_put_u(p, (uint32_t)c->minute, 2, '0'); *p++ = ':'; mod_put_u(p, (uint32_t)c->second, 2, '0'); } else mod_put_s(t, "--:--:--");
	line_c(mod_freq, 52, 44, 56, t, C_TEXT);
	if (c->lt_day) { p = mod_put_u(t, (uint32_t)c->lt_day, 1, ' '); *p++ = ' '; p = mod_put_s(p, mon[(c->lt_month + 11) % 12]); *p++ = ' '; mod_put_u(p, 2000u + (uint32_t)c->lt_year, 4, '0'); } else mod_put_s(t, "No date yet");
	line_c(mod_small, 96, 20, 96, t, C_TEXT);
	line_c(mod_tiny, 116, 20, 118, c->gps_ready ? "Local time from the GPS" : "Waiting for the GPS time", c->gps_ready ? C_GREEN : C_ORANGE);
	int ok = c->rtc_date;
	if (ok) { p = mod_put_u(t, (uint32_t)c->rtc_h, 2, '0'); *p++ = ':'; p = mod_put_u(p, (uint32_t)c->rtc_m, 2, '0'); *p++ = ':'; mod_put_u(p, (uint32_t)c->rtc_s, 2, '0'); } else mod_put_s(t, "--:--:--");
	line_c(mod_freq, 140, 44, 144, t, ok ? C_TEXT : C_DIM);
	if (ok) { p = mod_put_u(t, (uint32_t)c->rtc_d, 1, ' '); *p++ = ' '; p = mod_put_s(p, mon[(c->rtc_mo + 11) % 12]); *p++ = ' '; mod_put_u(p, (uint32_t)c->rtc_y, 4, '0'); } else mod_put_s(t, c->rtc_read ? "Not set" : "Can't be read");
	line_c(mod_small, 184, 20, 184, t, ok ? C_TEXT : C_DIM);
	line_c(mod_tiny, 204, 20, 206, "In the radio's clock now", C_TEAL);
}
static void part(int full)
{
	char t[80], *p; mod_ck_t c;
	mod_ck_get(&c);
	if (c.confirm) { if (full) mod_ck_rtc_read(), mod_ck_get(&c); rtc_draw(full, &c); return; }
	if (ck_set) { set_draw(full); return; }
	if (full) mod_title("Clock");
	strcpy(t, c.text);
	int w = gfx_text_w(mod_freq, t), x0 = (SAFE_W - w - (c.time_known ? 30 : 0)) / 2;
	char sx[4] = ""; if (c.time_known) *mod_put_u(sx, (uint32_t)c.second, 2, '0') = 0;
	{ gfx_item_t it[3] = { { mod_freq, (int16_t)x0, 56, C_TEXT, t }, { mod_small, (int16_t)(x0 + w + 6), 74, C_DIM, sx }, { mod_tiny, (int16_t)(x0 + w + 7), 60, C_DIM, c.hour < 12 ? "AM" : "PM" } };
	  gfx_text_panel(0, 56, SAFE_W, 44, C_BG, it, c.time_known ? (c.hours24 ? 2 : 3) : 1); }
	if (c.time_known) {
		static const char *const wd[7] = { "Sat", "Sun", "Mon", "Tue", "Wed", "Thu", "Fri" };
		p = t;
		if (c.lt_day) {
			p = mod_put_s(p, wd[c.wd]); *p++ = ' ';
			p = mod_put_u(p, (uint32_t)c.lt_day, 1, ' '); *p++ = ' '; p = mod_put_s(p, mon[(c.lt_month + 11) % 12]); p = mod_put_s(p, " 20"); p = mod_put_u(p, (uint32_t)c.lt_year, 2, '0'); p = mod_put_s(p, "  ");
		} else p = mod_put_s(p, "No date yet  ");
		mod_put_s(p, c.tz);
		line_c(mod_small, 100, 21, 102, t, C_DIM);
		p = mod_put_s(t, "UTC "); p = mod_put_u(p, (uint32_t)c.utc_h, 2, '0'); *p++ = ':'; p = mod_put_u(p, (uint32_t)c.utc_m, 2, '0'); *p++ = ':'; *mod_put_u(p, (uint32_t)c.utc_s, 2, '0') = 0;
		line_c(mod_small, 121, 20, 121, t, C_TEXT);
		static const char *const src[6] = { "", "From the GPS", "From another station", "Set by hand", "From the radio's clock", "From FM radio (RDS)" };
		p = mod_put_s(t, src[c.src >= 0 && c.src < 6 ? c.src : 0]);
		uint32_t a = c.age_s;
		if (c.src == 1 && a < 3) p = mod_put_s(p, ", in step");
		else if (a < 90) { p = mod_put_s(p, ", "); p = mod_put_u(p, a, 1, ' '); p = mod_put_s(p, " s ago"); }
		else if (a < 5400) { p = mod_put_s(p, ", "); p = mod_put_u(p, a / 60, 1, ' '); p = mod_put_s(p, " min ago"); }
		else { p = mod_put_s(p, ", "); p = mod_put_u(p, a / 3600, 1, ' '); p = mod_put_s(p, " h ago"); }
		*p = 0;
		line_c(mod_tiny, 141, 15, 141, t, c.src == 1 && a < 3 ? C_GREEN : C_ORANGE);
	} else {
		line_c(mod_small, 100, 21, 102, "No time yet", C_DIM);
		line_c(mod_tiny, 121, 20, 124, "It comes from the GPS,", C_DIM);
		line_c(mod_tiny, 141, 15, 141, "or press Down to type it", C_DIM);
	}
	if (full) {
		gfx_round(CARD_X, 162, CARD_W, 90, 14, C_CARD, C_BG);
		gfx_text(mod_small, 16, 168, c.tm_mode ? "TIMER" : "STOPWATCH", C_DIM, C_CARD);
		gfx_text_c(mod_tiny, SAFE_W / 2, 260, c.tm_mode ? "0-9: minutes  OK: start/stop  *: clear" : "OK: start / stop   *: reset   #: timer", C_DIM, C_BG);
		gfx_text_c(mod_tiny, SAFE_W / 2, 278, c.tm_mode ? "#: stopwatch   Down: set the time" : "Down: set the time by hand", C_DIM, C_BG);
		gfx_text_c(mod_tiny, SAFE_W / 2, 294, "Up: the radio's clock from the GPS", C_DIM, C_BG);
	}
	gfx_item_t sw = { mod_freq, 16, 190, C_TEXT, t };
	if (c.tm_mode) {
		uint32_t s = (c.tm_run || c.tm_ms) ? (c.tm_ms + 999) / 1000 : c.tm_set * 60;
		p = mod_put_u(t, s / 60, 2, '0'); *p++ = ':'; mod_put_u(p, s % 60, 2, '0');
		sw.fg = c.tm_alarm ? C_RED : c.tm_run ? C_GREEN : C_TEXT;
	} else {
		uint32_t s = c.sw_ms / 1000;
		p = mod_put_u(t, s / 60, 2, '0'); *p++ = ':'; p = mod_put_u(p, s % 60, 2, '0'); *p++ = '.'; mod_put_u(p, (c.sw_ms % 1000) / 100, 1, '0');
		sw.fg = c.sw_run ? C_GREEN : C_TEXT;
	}
	gfx_text_panel(16, 190, 190, 46, C_CARD, &sw, 1);
}
static void clk_draw(int full) { part(full); }
static void clk_key(int k)
{
	mod_ck_t c; mod_ck_get(&c);
	if (c.confirm) {		// the radio's clock page: OK sets it from the GPS, Back leaves
		const char *tst;
		mod_ck_rtc_key(k, &tst);
		part(1);
		if (k == K_OK && tst) ui_toast(tst);
		return;
	}
	if (ck_set) {			// the time typed
		if (k >= K_0 && k <= K_9 && ck_n < 10) ck_dig[ck_n++] = (char)('0' + k - K_0);
		else if (k == K_STAR && ck_n) ck_n--;
		else if (k == K_UP || k == K_DOWN) { ck_set = 0; part(1); return; }
		else if (k == K_OK) { if (mod_ck_set_apply(ck_dig, ck_n)) { ck_set = 0; part(1); ui_toast("Time set"); return; } ui_toast(ck_n == 4 || ck_n == 10 ? "Not a time or a date" : "Type 4 or 10 digits"); }
		part(0);
		return;
	}
	if (k == K_UP) { mod_ck_confirm(1); part(1); return; }
	if (k == K_DOWN) { ck_set = 1; ck_n = 0; part(1); return; }
	part(mod_ck_key(k));
}
const module_t clock_module = { .draw = clk_draw, .key = clk_key };
