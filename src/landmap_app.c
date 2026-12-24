// SPDX-License-Identifier: GPL-3.0-or-later
// ---- MAP (WaveX Custom): the stations heard on a land map ---- a module (mod.h) inside the APRS app, which keeps the stations, the
// frequency and the decoder: the MAP tile opens that app with this on the screen. Here: the drawing and the keys. Where everything
// goes is worked out in landmap.h (Rust, or its C twin).
// It opens on Puerto Rico, built in, with no GPS fix and no station heard. North up. Up Dn zoom 1x 2x 4x 8x: at 1x the whole area,
// zoomed the view is centred on the chosen station.
#ifndef WAVEX_NO_MAP		// (left out of this build)
#include "mod.h"
#include "aprs.h"
#include "fmath.h"
#include "gps.h"
#include "ui.h"
#include "landmap.h"
#include "mini.h"
#include "settings.h"
#define LAND RGB(46, 82, 58)
_Static_assert(LM_W == SAFE_W && LM_DOTS == NSTATIONS, "landmap.h");
static const map_area_t *const area = &map_area_pr;

static const char *name_of(int i, char t[8]) { strncpy(t, stations[i].call, 7); t[7] = 0; return t; }
static int list(lm_station_t s[LM_DOTS])
{
	int n = nstations < LM_DOTS ? nstations : LM_DOTS; char t[8];
	for (int i = 0; i < n; i++) s[i] = (lm_station_t){ stations[i].lat_e5, stations[i].lon_e5, (int16_t)gfx_text_w(mod_tiny, name_of(i, t)) };
	return n;
}
static void map_open(void)		// the first station on the area is the chosen one
{
	lm_station_t s[LM_DOTS]; int n = list(s);
	lm_open(area, m_cos((area->south + area->north) / 2e5 * M_PI_D / 180.0));
	if (n) mod_station_choose(lm_first(s, n, mod_station()));
}
static void map_draw(int full)
{
	lm_station_t s[LM_DOTS]; lm_dot_t d[LM_DOTS]; lm_span_t land[LM_CROSS / 2];
	int n = list(s), sel = mod_station(), x, y; char t[80], *p;
	(void)full;
	mod_title(area->name);
	gfx_fill(0, 52, SAFE_W, 268, C_BG);
	lm_view(s, n, sel);
	for (y = LM_Y0; y < LM_Y1; y++) for (int k = 0, m = lm_row(y, land); k < m; k++) gfx_fill(land[k].x0, y, land[k].x1 - land[k].x0, 1, LAND);
	if ((gps.fix || saved.last_lat != LM_NOWHERE) && lm_you(gps.fix ? gps.lat_e5 : saved.last_lat, gps.fix ? gps.lon_e5 : saved.last_lon, &x, &y)) mod_circle(x, y, 7, C_CYAN);
	int heard = lm_stations(s, n, sel, d);
	for (int i = 0; i < n; i++) if (d[i].name) gfx_text(mod_tiny, d[i].name_x, d[i].name_y, name_of(i, t), i == sel ? C_TEXT : C_DIM, C_BG);
	for (int i = 0; i < n; i++) if (d[i].dot && i != sel) mod_circle(d[i].x, d[i].y, 6, stations[i].flags & ST_EMERG ? C_RED : C_GREEN);	// the dots over the names, the chosen one on top
	if (sel < n && d[sel].dot) mod_circle(d[sel].x, d[sel].y, 8, stations[sel].flags & ST_EMERG ? C_RED : C_ORANGE);
	int u = mod_units(), v = lm_scale(u, &x);
	mod_line(6, LM_Y1 - 4, 6 + x, LM_Y1 - 4, 2, C_TEXT);
	mod_put_s(mod_put_u(t, (uint32_t)v, 1, ' '), mod_unit(u));
	gfx_text(mod_tiny, 6 + x + 5, LM_Y1 - 11, t, C_DIM, C_BG);
	mod_put_s(mod_put_u(t, (uint32_t)lm_times(), 1, ' '), "x");
	gfx_text(mod_tiny, SAFE_W - 6 - gfx_text_w(mod_tiny, t), LM_Y1 - 11, t, C_DIM, C_BG);
	if (sel < n && s[sel].lat != LM_NOWHERE) {	// what is chosen, and the keys
		p = mod_put_s(t, stations[sel].call);
		if (!lm_inside(s[sel].lat, s[sel].lon)) mod_put_s(p, "  (outside this map)");
		else if (gps.fix) mod_put_dist(mod_put_s(p, "  "), s[sel].lat, s[sel].lon);
		gfx_text_c(mod_small, SAFE_W / 2, 262, t, stations[sel].flags & ST_EMERG ? C_RED : C_TEXT, C_BG);
	} else gfx_text_c(mod_small, SAFE_W / 2, 262, heard ? "No station chosen" : "No positions heard yet", C_DIM, C_BG);
	gfx_text_c(mod_tiny, SAFE_W / 2, 281, "P1 P2: station   Up Dn: zoom", C_DIM, C_BG);
	gfx_text_c(mod_tiny, SAFE_W / 2, 296, "OK: details   0: list   Back: exit", C_DIM, C_BG);
}
static void map_key(int k)
{
	lm_station_t s[LM_DOTS]; int n = list(s);
	if (k == K_UP || k == K_DOWN) { if (lm_zoom(k == K_UP ? 1 : -1)) map_draw(1); }
	else if ((k == K_P1 || k == K_P2) && n) { mod_station_choose(lm_next(s, n, mod_station(), k == K_P1)); map_draw(1); }
	else if (k == K_OK && mod_station() < n) mod_station_card();
	else if (k == K_0) mod_station_list();
}
const module_t landmap_module = { .open = map_open, .draw = map_draw, .key = map_key };
#endif
