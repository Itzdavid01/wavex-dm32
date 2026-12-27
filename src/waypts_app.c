// SPDX-License-Identifier: GPL-3.0-or-later
// ---- Waypoints (the C twin of src/rust/waypts_app.rs) (1.7, GitHub #167): up to 20 named places (waypts.h), saved where you are, typed
// in, or from the PC. The list says how far and which way each is; OK opens one: the rose points at it, with the distance, the
// bearing, where you are and when you are there; # GO TO (with turn and time left). 1.6 had three, in the settings.
// A module (mod.h) in its own file: the Rust one is the default, "make WAYPTS=c" builds this one (after a make clean).
// tests/waypts_test.sh compares the two. The rose (the trigonometry: no float in the Rust build) is the firmware's: mod_wp_rose.
#include <stdint.h>
#include <string.h>
#include "mod.h"
#include "ui.h"
#include "gps.h"
#include "geo.h"
#include "waypts.h"

// ---- Waypoints (the C twin of src/rust/waypts_app.rs) (1.7, GitHub #167): up to 20 named places (waypts.h), saved where you are, typed in, or from the PC.
// The list says how far and which way each is; OK opens one: the rose points at it, with the distance, the bearing,
// where you are and when you are there; # GO TO (with turn and time left). 1.6 had three, in the settings ----
static uint32_t wp_key = 0xFFFFFFFFu;
static uint8_t wp_there;
static int wp_bearing(int32_t la, int32_t lo) { return geo_bearing_e5(gps.lat_e5, gps.lon_e5, la, lo); }	// degrees from north, 0-359 (great circle, geo.h)
static int wp_i;			// the point open (its index in waypts.c)
static uint8_t wp_v;			// 0 the list, 1 a point, 2 typing a position (latitude, then longitude), 3 typing a name
static uint8_t wp_field;		// typing: 0 latitude, 1 longitude
static char wp_buf[14]; static uint8_t wp_neg; static int32_t wp_lat;
static uint32_t wp_del_ms, wp_move_ms;	// '*' (delete) and OK (move here) want a second press within 3 s
static const char *dir16(int b) { static const char *const n[16] = { "N", "NNE", "NE", "ENE", "E", "ESE", "SE", "SSE", "S", "SSW", "SW", "WSW", "W", "WNW", "NW", "NNW" }; return n[((b * 10 + 112) / 225) % 16]; }
static char *put_dist_m(char *p, uint32_t m)	// 1.5: metres (feet) when close, else as put_dist10
{
	int u = mod_units();
	if (u != 2 && m < 1000) { p = mod_put_u(p, m, 1, ' '); return mod_put_s(p, " m"); }
	if (u == 2 && m < 300) { p = mod_put_u(p, m * 328 / 100, 1, ' '); return mod_put_s(p, " ft"); }
	return mod_put_dist10(p, (m + 50) / 100);
}
static void wp_row(int i, char *a, char *b)
{
	if (i == 0) { mod_put_s(a, "Save where you are"); mod_put_s(b, gps.fix ? "+" : ""); return; }
	if (i == 1) { mod_put_s(a, "Type a position"); mod_put_s(b, ">"); return; }
	const waypt_t *w = waypts_get(i - 2);
	if (!w) { a[0] = b[0] = 0; return; }
	mod_put_s(a, w->name);
	if (gps.fix) { uint32_t m = geo_metres_e5(gps.lat_e5, gps.lon_e5, w->lat, w->lon); char *p = put_dist_m(b, m); if (m >= 30) { p = mod_put_s(p, " "); mod_put_s(p, dir16(wp_bearing(w->lat, w->lon))); } }
	else mod_put_s(b, ">");
}
static const char *wp_hint(void)
{
	if (wp_del_ms) return "* again: delete this waypoint";
	if (mod_list_sel() >= 2) return "OK: open   #: GO TO   *: delete   0: rename";
	if (waypts_count() >= WP_MAX) return "20 waypoints: delete one to add";
	return mod_list_sel() == 0 && !gps.fix ? "Needs a GPS fix (outside)" : "OK: add one";
}
static void wp_list(int sel) { mod_list_set(2 + waypts_count(), sel, wp_row); mod_list_draw("Waypoints", wp_hint()); }
// 1.5 (GitHub #75: "only a point and a line"): an arrow with a head, the four points of the compass, the distance and
// the bearing in large, where you are, and when you are there; the rose is drawn again only when what it shows changes
static void wp_card(const char *title, const char *big, const char *help, const char *keys)	// typing a position or a name
{
	mod_title(title);
	gfx_round(CARD_X, 80, CARD_W, 60, 14, C_CARD, C_BG);
	gfx_text_c(gfx_text_w(mod_big, big) <= CARD_W - 16 ? mod_big : mod_med, SAFE_W / 2, 94, big, C_TEXT, C_CARD);
	gfx_text_c(mod_small, SAFE_W / 2, 160, help, C_DIM, C_BG);
	gfx_text_c(mod_small, SAFE_W / 2, 184, keys, C_DIM, C_BG);
}
static void waypt_draw(int full)
{
	char t[80], *p;
	if (wp_v == 0) { if (full) { mod_list_refresh(2 + waypts_count(), wp_row); mod_list_draw("Waypoints", wp_hint()); } else mod_list_rows(); return; }
	if (wp_v == 2) {
		p = t; if (wp_neg) *p++ = '-'; p = mod_put_s(p, wp_buf); mod_put_s(p, "_");
		mod_clear(C_BG);
		wp_card(wp_field ? "Longitude" : "Latitude", t, wp_field ? "Degrees, -180 to 180" : "Degrees, -90 to 90", wp_field ? "*: decimal point   #: E / W" : "*: decimal point   #: N / S");
		gfx_text_c(mod_small, SAFE_W / 2, 208, wp_field ? "OK: save   Back: delete" : "OK: next   Back: delete", C_DIM, C_BG);
		return;
	}
	if (wp_v == 3) {
		p = mod_put_s(t, wp_buf); mod_put_s(p, "_");
		mod_clear(C_BG);
		wp_card("Name", t, "0-9: letters (12 at most)", "Back: delete    OK: save");
		return;
	}
	const waypt_t *w = waypts_get(wp_i);
	if (!w) { wp_v = 0; waypt_draw(1); return; }
	const int cx = SAFE_W / 2, cy = 162, r = 50;
	int fix = gps.fix;
	int32_t la = w->lat, lo = w->lon;
	uint32_t m = fix ? geo_metres_e5(gps.lat_e5, gps.lon_e5, la, lo) : 0;
	int there = fix && m < 30, b = fix && !there ? wp_bearing(la, lo) : -1;
	int course = fix && gps.speed_kmh10 >= 30 && gps.hdg_conf ? (gps.hdg10 + 5) / 10 % 360 : -1;	// moving: your course as a thin line
	uint32_t key = (uint32_t)wp_i | (uint32_t)fix << 5 | (uint32_t)there << 6 | (uint32_t)(b + 1) << 7 | (uint32_t)(course + 1) << 16;
	if (full) {
		mod_clear(C_BG);
		mod_title(w->name);
		gfx_round(CARD_X, 50, CARD_W, 212, 14, C_CARD, C_BG);
		gfx_text_c(mod_tiny, SAFE_W / 2, 270, "P1 P2: other   #: GO TO   0: rename", C_DIM, C_BG);
		gfx_text_c(mod_tiny, SAFE_W / 2, 286, "OK twice: move it here   * twice: delete", C_DIM, C_BG);
		wp_key = 0xFFFFFFFFu;
		p = mod_put_coord(t, la, 0); p = mod_put_s(p, "  "); mod_put_coord(p, lo, 1);
		gfx_text_box(mod_tiny, CARD_X + 4, 60, CARD_W - 8, 16, (CARD_W - 8 - gfx_text_w(mod_tiny, t)) / 2, 1, t, C_DIM, C_CARD);
	}
	if (key != wp_key) {					// the rose: north up, the arrow points at the waypoint
		mod_wp_rose(cx, cy, r, fix, there, b, course);
		wp_key = key;
	}
	// the figures, in panels (no flicker when they change)
	if (!fix) mod_put_s(t, "Waiting for the GPS");
	else { p = put_dist_m(t, m); if (b >= 0) { p = mod_put_s(p, "   "); p = mod_put_u(p, (uint32_t)b, 1, ' '); p = mod_put_s(p, " deg "); mod_put_s(p, dir16(b)); } }
	gfx_text_box(fix ? mod_med : mod_small, CARD_X + 4, 216, CARD_W - 8, 24, (CARD_W - 8 - gfx_text_w(fix ? mod_med : mod_small, t)) / 2, fix ? 0 : 4, t, fix ? C_TEXT : C_DIM, C_CARD);
	color_t c2 = C_DIM;
	if (there) { mod_put_s(t, mod_units() == 2 ? "You are there (within 100 ft)" : "You are there (within 30 m)"); c2 = C_GREEN; }
	else if (fix) { p = mod_put_s(t, "You "); p = mod_put_coord(p, gps.lat_e5, 0); p = mod_put_s(p, " "); mod_put_coord(p, gps.lon_e5, 1); }
	else mod_put_s(t, "Outside, with a view of the sky");
	gfx_text_box(mod_tiny, CARD_X + 4, 242, CARD_W - 8, 16, (CARD_W - 8 - gfx_text_w(mod_tiny, t)) / 2, 2, t, c2, C_CARD);
	if (there && !wp_there) ui_toast("You have arrived");
	wp_there = (uint8_t)(fix && m < 60 ? (there || wp_there) : 0);	// (again only after 60 m away)
}
static void wp_open(int i) { wp_i = i; wp_v = 1; wp_del_ms = wp_move_ms = 0; wp_there = 0; waypt_draw(1); }
static void waypt_open(void) { wp_v = 0; wp_del_ms = wp_move_ms = 0; mod_list_set(2 + waypts_count(), 0, wp_row); }	// (open_app draws it)
static void wp_type_start(void) { wp_v = 2; wp_field = 0; wp_buf[0] = 0; wp_neg = 0; waypt_draw(1); }
static int32_t wp_parse(const char *s, int neg, int32_t max, int *ok)	// "45.12345" to 1e-5 degree
{
	int32_t whole = 0, frac = 0; int nf = 0, dot = 0, any = 0;
	for (; *s; s++) {
		if (*s == '.') { if (dot) { *ok = 0; return 0; } dot = 1; continue; }
		any = 1;
		if (!dot) { whole = whole * 10 + (*s - '0'); if (whole > 180) { *ok = 0; return 0; } }
		else if (nf < 5) { frac = frac * 10 + (*s - '0'); nf++; }
	}
	while (nf < 5) { frac *= 10; nf++; }
	int32_t v = whole * 100000 + frac;
	*ok = any && v <= max;
	return neg ? -v : v;
}
static void waypt_key(int k)
{
	int dig = k >= K_0 && k <= K_9 ? k - K_0 : -1;
	if (wp_v == 2) {					// typing a position
		int n = (int)strlen(wp_buf);
		if (dig >= 0 && n < 9) { wp_buf[n] = (char)('0' + dig); wp_buf[n + 1] = 0; }
		else if (k == K_STAR && n < 9) { int dot = 0; for (int i = 0; i < n; i++) dot |= wp_buf[i] == '.'; if (!dot) { wp_buf[n] = '.'; wp_buf[n + 1] = 0; } }
		else if (k == K_HASH) wp_neg = !wp_neg;
		else if (k == K_OK) {
			int ok = 0; int32_t v = wp_parse(wp_buf, wp_neg, wp_field ? 18000000 : 9000000, &ok);
			if (!ok) { ui_toast(wp_field ? "Longitude: -180 to 180" : "Latitude: -90 to 90"); return; }
			if (!wp_field) { wp_lat = v; wp_field = 1; wp_buf[0] = 0; wp_neg = 0; }
			else {
				waypt_t w; memset(&w, 0, sizeof w); w.lat = wp_lat; w.lon = v;
				if (!waypts_valid(w.lat, w.lon)) { ui_toast("Not a position"); return; }
				char *p = mod_put_s(w.name, "Point "); mod_put_u(p, (uint32_t)waypts_count() + 1, 1, ' ');
				int i = waypts_add(&w);
				if (i < 0) { ui_toast(waypts_count() >= WP_MAX ? "20 waypoints: delete one first" : "Not saved: flash busy"); return; }
				wp_i = i; wp_v = 3; strcpy(wp_buf, w.name); mod_tap_reset();	// then its name
				waypt_draw(1); ui_toast("Saved: now its name"); return;
			}
		}
		else return;
		waypt_draw(1); return;
	}
	if (wp_v == 3) {					// typing a name
		if (dig >= 0) { mod_multitap(wp_buf, WP_NAME, k); waypt_draw(1); return; }
		if (k == K_OK) {
			const waypt_t *o = waypts_get(wp_i); if (!o) { wp_v = 0; waypt_draw(1); return; }
			waypt_t w = *o; int n = 0; while (wp_buf[n] == ' ') n++;
			if (!wp_buf[n]) { ui_toast("Type a name"); return; }
			memset(w.name, 0, sizeof w.name); strncpy(w.name, wp_buf + n, WP_NAME);
			if (!waypts_set(wp_i, &w)) { ui_toast("Not saved: flash busy"); return; }
			wp_open(wp_i); ui_toast("Saved"); return;
		}
		return;
	}
	if (wp_v == 1) {					// a point
		const waypt_t *w = waypts_get(wp_i); if (!w) { wp_v = 0; waypt_draw(1); return; }
		if (k != K_STAR) wp_del_ms = 0;
		if (k != K_OK) wp_move_ms = 0;
		if (k == K_P1 || k == K_P2 || k == K_UP || k == K_DOWN) { int n = waypts_count(); wp_open((wp_i + (k == K_P2 || k == K_DOWN ? 1 : n - 1)) % n); return; }
		if (k == K_HASH) { mod_nav_goto(2, w->name, w->lat, w->lon); return; }
		if (k == K_0) { strcpy(wp_buf, w->name); mod_tap_reset(); wp_v = 3; waypt_draw(1); return; }
		if (k == K_STAR) {
			if (!wp_del_ms) { wp_del_ms = 1; ui_toast("* again: delete it"); return; }
			wp_del_ms = 0;
			if (!waypts_del(wp_i)) { ui_toast("Not saved: flash busy"); return; }
			wp_v = 0; wp_list(wp_i + 2 < 2 + waypts_count() ? wp_i + 2 : 1 + waypts_count()); ui_toast("Deleted"); return;
		}
		if (k == K_OK) {
			if (!gps.fix) { ui_toast("No GPS fix yet"); return; }
			if (!wp_move_ms) { wp_move_ms = 1; ui_toast("OK again: move it to where you are"); return; }
			wp_move_ms = 0;
			waypt_t m = *w; gps_best(&m.lat, &m.lon);
			if (!waypts_set(wp_i, &m)) { ui_toast("Not saved: flash busy"); return; }
			wp_open(wp_i); ui_toast(gps.avg_n >= 10 ? "Moved here (averaged)" : "Moved here"); return;
		}
		return;
	}
	// the list
	if (mod_list_key(k)) { wp_del_ms = 0; mod_list_hint(wp_hint()); return; }
	if (k != K_STAR) { int was = wp_del_ms != 0; wp_del_ms = 0; if (was) mod_list_hint(wp_hint()); }
	int pi = mod_list_sel() - 2;
	if (k == K_OK) {
		if (mod_list_sel() == 0) {
			if (!gps.fix) { ui_toast("No GPS fix yet"); return; }
			waypt_t w; memset(&w, 0, sizeof w); gps_best(&w.lat, &w.lon);
			char *p = mod_put_s(w.name, "Point "); mod_put_u(p, (uint32_t)waypts_count() + 1, 1, ' ');
			int i = waypts_add(&w);
			if (i < 0) { ui_toast(waypts_count() >= WP_MAX ? "20 waypoints: delete one first" : "Not saved: flash busy"); return; }
			wp_list(i + 2); ui_toast(gps.avg_n >= 10 ? "Saved here (averaged)   0: name it" : "Saved here   0: name it"); return;
		}
		if (mod_list_sel() == 1) { if (waypts_count() >= WP_MAX) { ui_toast("20 waypoints: delete one first"); return; } wp_type_start(); return; }
		wp_open(pi); return;
	}
	if (pi < 0 || !waypts_get(pi)) return;
	if (k == K_HASH) { const waypt_t *w = waypts_get(pi); mod_nav_goto(2, w->name, w->lat, w->lon); return; }
	if (k == K_0) { wp_i = pi; strcpy(wp_buf, waypts_get(pi)->name); mod_tap_reset(); wp_v = 3; waypt_draw(1); return; }
	if (k == K_STAR) {
		if (!wp_del_ms) { wp_del_ms = 1; mod_list_hint(wp_hint()); return; }
		wp_del_ms = 0;
		if (!waypts_del(pi)) { ui_toast("Not saved: flash busy"); return; }
		wp_list(mod_list_sel() < 2 + waypts_count() ? mod_list_sel() : 1 + waypts_count()); ui_toast("Deleted"); return;
	}
}
static int waypt_back(void)		// Back inside the app: typing deletes, then out to the list
{
	if (wp_v == 2) { int n = (int)strlen(wp_buf); if (n) { wp_buf[n - 1] = 0; waypt_draw(1); return 1; } if (wp_field) { wp_field = 0; waypt_draw(1); return 1; } wp_v = 0; wp_list(1); return 1; }
	if (wp_v == 3) { int n = (int)strlen(wp_buf); if (n) { wp_buf[n - 1] = 0; waypt_draw(1); return 1; } wp_open(wp_i); return 1; }
	if (wp_v == 1) { wp_v = 0; wp_list(wp_i + 2); return 1; }
	return 0;
}
static void waypt_tick(uint32_t ms)	// the distances and the rose follow you
{
	extern const module_t waypts_module;
	if (!mod_app_open(&waypts_module)) return;
	static uint32_t acc; static uint8_t last_del;
	if (wp_del_ms && (wp_del_ms += ms) > 3000) { wp_del_ms = 0; if (wp_v == 0) mod_list_hint(wp_hint()); }
	if (wp_move_ms && (wp_move_ms += ms) > 3000) wp_move_ms = 0;
	(void)last_del;
	if ((acc += ms) < 2000 || mod_toast_on()) return;
	acc = 0;
	if (wp_v == 0 && gps.fix) mod_list_rows(); else if (wp_v == 1) waypt_draw(0);
}

const module_t waypts_module = { .open = waypt_open, .draw = waypt_draw, .key = waypt_key, .back = waypt_back, .tick = waypt_tick };
