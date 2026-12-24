// SPDX-License-Identifier: GPL-3.0-or-later
// The land map's logic in C (landmap.h): the twin of src/rust/landmap.rs, for "make LANDMAP=c", the web emulator and the tests.
// It is Test's map (aprs_ui.inc of 09b3bf7) with the drawing taken out; the numbers are the same,
// but for one fix: a name is checked against the other dots, not its own (there, it left out every name but the chosen one).
#ifndef WAVEX_NO_MAP		// (left out of this build)
#include "landmap.h"
static const map_area_t *area;
static double cphi;
static uint8_t zoom;				// 0..3: 1x, 2x, 4x, 8x
static int uc, vc, kx, ky;			// the view: its centre in the area's units (0..65535), pixels per full width, 16ths of a pixel per full height
static int16_t px[LM_PTS * 2]; static int np;	// the area's points on the screen

void lm_open(const map_area_t *a, double cos_lat) { area = a; cphi = cos_lat; zoom = 0; }
int lm_zoom(int step) { int z = zoom + step; if (z < 0 || z > 3) return 0; zoom = (uint8_t)z; return 1; }
int lm_times(void) { return 1 << zoom; }
int lm_inside(int32_t lat, int32_t lon) { return lat >= area->south && lat <= area->north && lon >= area->west && lon <= area->east; }
int lm_first(const lm_station_t *s, int n, int from)
{
	for (int k = 0; k < n; k++) { int j = (from + k) % n; if (s[j].lat != LM_NOWHERE && lm_inside(s[j].lat, s[j].lon)) return j; }
	return from;
}
int lm_next(const lm_station_t *s, int n, int from, int back)
{
	for (int k = 1; k <= n; k++) { int j = (from + (back ? n * 2 - k : k)) % n; if (s[j].lat != LM_NOWHERE) return j; }
	return from;
}
static int unit_x(int32_t lon) { return (int)((int64_t)(lon - area->west) * 65535 / (area->east - area->west)); }
static int unit_y(int32_t lat) { return (int)((int64_t)(lat - area->south) * 65535 / (area->north - area->south)); }
static int screen_x(int u) { return LM_W / 2 + ((((u - uc) >> 2) * kx) >> 14); }
static int screen_y(int v) { return (LM_Y0 + LM_Y1) / 2 - ((((v - vc) >> 2) * ky) >> 18); }
void lm_view(const lm_station_t *s, int n, int chosen)
{
	uc = vc = 32768;			// the middle at 1x, the chosen station zoomed
	if (zoom && chosen < n && s[chosen].lat != LM_NOWHERE && lm_inside(s[chosen].lat, s[chosen].lon)) { uc = unit_x(s[chosen].lon); vc = unit_y(s[chosen].lat); }
	kx = LM_W << zoom;
	ky = (int)(kx * ((double)(area->north - area->south) / ((double)(area->east - area->west) * cphi)) * 16 + 0.5);
	np = 0;
	for (int r = 0; r < area->rings; r++)
		for (int i = 0; i < area->ring[r].n && np < LM_PTS; i++, np++) {
			px[2 * np] = (int16_t)screen_x(area->ring[r].xy[2 * i]);
			px[2 * np + 1] = (int16_t)screen_y(area->ring[r].xy[2 * i + 1]);
		}
}
int lm_row(int y, lm_span_t span[LM_CROSS / 2])	// even-odd over the rings
{
	int xs[LM_CROSS], nx = 0, base = 0, m = 0;
	for (int r = 0; r < area->rings; r++) {
		int n = area->ring[r].n; if (base + n > np) break;
		for (int i = 0; i < n; i++) {
			int j = i + 1 < n ? i + 1 : 0, x0 = px[2 * (base + i)], y0 = px[2 * (base + i) + 1], x1 = px[2 * (base + j)], y1 = px[2 * (base + j) + 1];
			if ((y0 <= y) == (y1 <= y)) continue;			// the edge doesn't cross this row
			int x = x0 + (y - y0) * (x1 - x0) / (y1 - y0);
			if (nx < LM_CROSS) { int k = nx++; while (k && xs[k - 1] > x) { xs[k] = xs[k - 1]; k--; } xs[k] = x; }
		}
		base += n;
	}
	for (int k = 0; k + 1 < nx; k += 2) {
		int a = xs[k] < 0 ? 0 : xs[k], b = xs[k + 1] > LM_W ? LM_W : xs[k + 1];
		if (b > a) { span[m].x0 = (int16_t)a; span[m++].x1 = (int16_t)b; }
	}
	return m;
}
int lm_you(int32_t lat, int32_t lon, int *x, int *y)
{
	if (!lm_inside(lat, lon)) return 0;
	*x = screen_x(unit_x(lon)); *y = screen_y(unit_y(lat));
	return *x > 3 && *x < LM_W - 3 && *y > LM_Y0 && *y < LM_Y1;
}
int lm_stations(const lm_station_t *s, int n, int chosen, lm_dot_t out[LM_DOTS])
{
	int heard = 0;
	if (n > LM_DOTS) n = LM_DOTS;
	for (int i = 0; i < n; i++) {
		out[i].dot = out[i].name = 0;
		if (s[i].lat == LM_NOWHERE) continue;
		heard++;
		if (!lm_inside(s[i].lat, s[i].lon)) continue;
		int x = screen_x(unit_x(s[i].lon)), y = screen_y(unit_y(s[i].lat));
		if (x < 3 || x > LM_W - 3 || y < LM_Y0 || y > LM_Y1) continue;
		out[i].x = (int16_t)x; out[i].y = (int16_t)y; out[i].dot = 1;
	}
	// the names: the chosen one always; the others only where there is room (not on a dot, not on another name), else the dot alone
	for (int pass = 0; pass < 2; pass++)
		for (int i = 0; i < n; i++) {
			if (!out[i].dot || (pass == 0) != (i == chosen)) continue;
			int w = s[i].name_w, x = out[i].x, y = out[i].y, found = 0, bx = 0, by = 0;
			for (int side = 0; side < (pass ? 2 : 4) && !found; side++) {	// right of the dot, then left (the chosen one: then above, below)
				bx = side == 1 ? x - 8 - w : side >= 2 ? x - w / 2 : x + 8; by = side == 2 ? y - 20 : side == 3 ? y + 9 : y - 6;
				found = bx >= 0 && bx + w <= LM_W && by >= LM_Y0 - 4 && by <= LM_Y1 - 8;
				for (int k = 0; found && k < n; k++) {
					if (k != i && out[k].dot && out[k].x + 9 > bx - 1 && out[k].x - 9 < bx + w + 1 && out[k].y + 9 > by - 1 && out[k].y - 9 < by + 13) found = 0;	// (its circle is 9 px wide each way)
					if (out[k].name && out[k].name_x < bx + w + 2 && out[k].name_x + s[k].name_w > bx - 2 && out[k].name_y < by + 13 && out[k].name_y + 13 > by) found = 0;
				}
			}
			if (!found && pass) continue;
			if (!found) { bx = x + 8 + w > LM_W ? x - 8 - w : x + 8; by = y - 6; }	// the chosen one with no free place: beside its dot all the same
			out[i].name_x = (int16_t)bx; out[i].name_y = (int16_t)by; out[i].name = 1;
		}
	return heard;
}
int lm_scale(int units, int *len)
{
	static const uint8_t km[] = { 1, 2, 5, 10, 20, 50, 100 };
	double per_px = (area->east - area->west) / 1e5 * 111.32 * cphi / (LM_W << zoom);
	int b = 0; for (int i = 0; i < 7; i++) if (km[i] / per_px <= 70) b = i;
	*len = (int)(km[b] / per_px);
	int v = units == 2 ? km[b] * 621 / 1000 : units == 1 ? km[b] * 540 / 1000 : km[b];
	return v ? v : 1;
}
#endif
