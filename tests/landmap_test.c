// SPDX-License-Identifier: GPL-3.0-or-later
// The land map's logic (landmap.h), built once with src/landmap.c and once with src/rust/landmap.rs (tests/landmap_test.sh). The rules
// are checked here; everything either one answers is also written to the file named, so the two can be compared byte for byte.
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "landmap.h"
#ifndef ROUNDS
#define ROUNDS 1000
#endif
static FILE *out; static int n_ok, bad;
#define CHECK(c, ...) do { if (c) n_ok++; else { if (bad++ < 10) { printf("FAIL "); printf(__VA_ARGS__); printf("\n"); } } } while (0)
static uint32_t seed = 1; static uint32_t rnd(uint32_t n) { seed = seed * 1664525u + 1013904223u; return (uint32_t)(((uint64_t)(seed ^ seed >> 15) * n) >> 32); }
static void put(int v) { fprintf(out, "%d ", v); }
static uint16_t xy[3][2 * 300]; static map_ring_t ring[3]; static map_area_t made;
static double cosine(const map_area_t *a) { return cos((a->south + a->north) / 2e5 * 3.14159265358979323846 / 180.0); }
static const map_area_t *make(void)		// an area anywhere, of any size, with rings of any shape; now and then too many points
{
	do { made.name = "made"; made.south = (int32_t)rnd(12000000) - 6000000; made.west = (int32_t)rnd(30000000) - 15000000;
	made.north = made.south + 2000 + (int32_t)rnd(rnd(2) ? 100000 : 2000000); made.east = made.west + 2000 + (int32_t)rnd(rnd(2) ? 100000 : 2900000);
	} while (made.north - made.south > 3.9 * (made.east - made.west) * cosine(&made));	// (landmap.h: 4 times as tall as wide)
	made.rings = (uint16_t)rnd(4); made.ring = ring;
	for (int r = 0; r < made.rings; r++) { ring[r].n = (uint16_t)rnd(rnd(4) ? 60 : 300); ring[r].xy = xy[r]; for (int i = 0; i < 2 * ring[r].n; i++) xy[r][i] = (uint16_t)rnd(65536); }
	return &made;
}
static void view(const map_area_t *a, const lm_station_t *s, int n, int chosen, const char *what)
{
	lm_dot_t d[LM_DOTS]; lm_span_t span[LM_CROSS / 2]; int x = 0, y = 0, len, pos = 0;
	lm_view(s, n, chosen); put(lm_times());
	for (y = LM_Y0; y < LM_Y1; y++) {
		int m = lm_row(y, span), last = 0; put(m);
		for (int k = 0; k < m; k++) { put(span[k].x0); put(span[k].x1); CHECK(span[k].x0 >= last && span[k].x1 > span[k].x0 && span[k].x1 <= LM_W, "%s: row %d is in order and on the screen", what, y); last = span[k].x1; }
	}
	int heard = lm_stations(s, n, chosen, d), m = n < LM_DOTS ? n : LM_DOTS; put(heard);
	for (int i = 0; i < m; i++) pos += s[i].lat != LM_NOWHERE;
	CHECK(heard == pos, "%s: %d have a position, not %d", what, pos, heard);
	for (int i = 0; i < m; i++) {
		put(d[i].dot); put(d[i].name); if (d[i].dot) { put(d[i].x); put(d[i].y); } if (d[i].name) { put(d[i].name_x); put(d[i].name_y); }
		if (d[i].name) CHECK(d[i].dot, "%s: a name without its dot", what);
		if (d[i].dot) CHECK(lm_inside(s[i].lat, s[i].lon) && d[i].x >= 3 && d[i].x <= LM_W - 3 && d[i].y >= LM_Y0 && d[i].y <= LM_Y1, "%s: dot %d is on the map", what, i);
		if (i == chosen) { CHECK(d[i].name == d[i].dot, "%s: the chosen station's name always shows", what); continue; }
		int bx = d[i].name_x, w = s[i].name_w, room = 0;
		if (d[i].name) CHECK(bx >= 0 && bx + w <= LM_W, "%s: name %d is on the screen", what, i);
		for (int side = 0; d[i].dot && side < 2; side++) {	// the names that show cover nothing; one left out had no room
			if (d[i].name && side) break;
			int nx = d[i].name ? bx : side ? d[i].x - 8 - w : d[i].x + 8, ny = d[i].y - 6, hit = nx < 0 || nx + w > LM_W || ny < LM_Y0 - 4 || ny > LM_Y1 - 8;
			for (int k = 0; k < m; k++) if (k != i) {
				hit |= d[k].dot && abs(2 * d[k].x - 2 * nx - w) < w + 20 && d[k].y > ny - 10 && d[k].y < ny + 22;
				hit |= d[k].name && d[k].name_x < nx + w + 2 && d[k].name_x + s[k].name_w > nx - 2 && abs(d[k].name_y - ny) < 13;
			}
			if (d[i].name) CHECK(!hit, "%s: name %d covers something", what, i); else room |= !hit;
		}
		if (d[i].dot && !d[i].name) CHECK(!room, "%s: name %d had room and is left out", what, i);
	}
	for (int u = 0; u < 3; u++) { int v = lm_scale(u, &len); put(v); put(len); CHECK(v >= 1, "%s: the scale says %d", what, v); }
	int32_t la = a->south + (int32_t)rnd((uint32_t)(a->north - a->south) * 5 / 4), lo = a->west + (int32_t)rnd((uint32_t)(a->east - a->west) * 5 / 4);
	x = y = -1; int on = lm_you(la, lo, &x, &y); put(on); if (on) { put(x); put(y); CHECK(x > 3 && x < LM_W - 3 && y > LM_Y0 && y < LM_Y1, "%s: you are on the screen", what); }
}
static void stations(const map_area_t *a, lm_station_t *s, int n)
{
	int close = rnd(3) == 0; int32_t la = a->south, lo = a->west, h = a->north - a->south, w = a->east - a->west;
	if (close) { la += (int32_t)rnd((uint32_t)h); lo += (int32_t)rnd((uint32_t)w); h /= 12; w /= 12; }
	for (int i = 0; i < n; i++) {
		s[i] = (lm_station_t){ la + (int32_t)rnd((uint32_t)h + 1), lo + (int32_t)rnd((uint32_t)w + 1), (int16_t)(8 + rnd(60)) };
		if (rnd(6) == 0) s[i].lat = LM_NOWHERE; else if (rnd(8) == 0) s[i].lat = (int32_t)rnd(18000000) - 9000000;
	}
}
int main(int c, char **v)
{
	out = fopen(c > 1 ? v[1] : "/dev/null", "w"); if (!out) return 2;
	lm_station_t s[LM_DOTS + 4];
	// Puerto Rico: known answers
	lm_open(&map_area_pr, cosine(&map_area_pr)); CHECK(lm_times() == 1, "it opens whole");
	CHECK(lm_inside(1846500, -6610000) && !lm_inside(4073300, -7391600), "San Juan is on it, New York isn't");
	CHECK(!lm_zoom(-1) && lm_zoom(1) && lm_zoom(1) && lm_zoom(1) && lm_times() == 8 && !lm_zoom(1) && lm_times() == 8, "zoom: 1x to 8x and no further");
	lm_station_t pr[5] = { { LM_NOWHERE, 0, 40 }, { 4073300, -7391600, 40 }, { 1844200, -6615000, 45 }, { 1798300, -6668300, 30 }, { 1820000, -6705000, 42 } };
	CHECK(lm_first(pr, 5, 0) == 2 && lm_first(pr, 5, 3) == 3 && lm_first(pr, 2, 1) == 1, "the first station on the map is chosen; none: as it was");
	CHECK(lm_next(pr, 5, 4, 0) == 1 && lm_next(pr, 5, 1, 1) == 4 && lm_next(pr, 1, 0, 0) == 0, "next and before: round the end, only those with a position");
	lm_open(&map_area_pr, cosine(&map_area_pr)); lm_view(pr, 5, 2);
	lm_dot_t d[LM_DOTS]; lm_stations(pr, 5, 2, d);
	CHECK(!d[0].dot && !d[1].dot && d[2].name && d[3].name && d[4].name, "stations far apart: every name shows");
	for (int z = 0; z < 4; z++) { for (int k = 0; k < 5; k++) view(&map_area_pr, pr, 5, k, "Puerto Rico"); lm_zoom(1); }
	for (int r = 0; r < ROUNDS; r++) {
		const map_area_t *a = rnd(4) ? make() : &map_area_pr; int n = (int)rnd(LM_DOTS + 1), chosen = (int)rnd(LM_DOTS + 2);
		lm_open(a, cosine(a)); stations(a, s, n);
		for (int z = (int)rnd(4); z; z--) lm_zoom(1);
		int f = lm_first(s, n, chosen), q = lm_next(s, n, chosen, 0), b = lm_next(s, n, chosen, 1); put(f); put(q); put(b);
		CHECK(n == 0 || q == chosen || (q < n && s[q].lat != LM_NOWHERE), "next: one with a position");
		view(a, s, n, chosen, "made");
	}
	fclose(out);
	printf(bad ? "FAIL landmap: %d of %d checks\n" : "ok   landmap: %d failed, %d checks\n", bad, n_ok + bad);
	return bad != 0;
}
