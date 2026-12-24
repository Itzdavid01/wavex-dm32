// SPDX-License-Identifier: GPL-3.0-or-later
// The land map's logic (the MAP tile): the view and its zoom, the land row by row, where each station and its name goes, the scale.
// No drawing, no keys, no radio in here. Two twins behind this header: src/rust/landmap.rs (the default) and src/landmap.c
// (make LANDMAP=c). The app that draws it is landmap_app.c.
#pragma once
#include <stdint.h>
#include "map.h"
// An area is at most 4 times as tall as it is wide on the ground (more would overflow at 8x), and at most LM_PTS points
#define LM_W	220			// the map's band on the screen: 0..LM_W across, LM_Y0..LM_Y1 down
#define LM_Y0	54
#define LM_Y1	256
#define LM_PTS	400			// points of one area that can be drawn (Puerto Rico: 279)
#define LM_DOTS	16			// stations
#define LM_CROSS	48		// edges of the land across one row
#define LM_NOWHERE	0x7FFFFFFF	// a station's lat with no position

typedef struct { int32_t lat, lon; int16_t name_w; } lm_station_t;	// 1e-5 degrees; how wide its name is, in pixels
typedef struct { int16_t x, y, name_x, name_y; uint8_t dot, name; } lm_dot_t;	// what shows: its dot, its name (name_x, name_y: top left)
typedef struct { int16_t x0, x1; } lm_span_t;

void lm_open(const map_area_t *a, double cos_lat);	// an area, whole; the cosine of its middle latitude
int lm_zoom(int step);					// +1 in, -1 out: 1 = it changed (1x 2x 4x 8x)
int lm_times(void);					// 1, 2, 4 or 8
int lm_inside(int32_t lat, int32_t lon);		// 1 = in the area
int lm_first(const lm_station_t *s, int n, int from);	// the station chosen when the map opens: the first in the area, from on; from if none
int lm_next(const lm_station_t *s, int n, int from, int back);	// the next one with a position, or the one before; from if none
void lm_view(const lm_station_t *s, int n, int chosen);	// before the rest: the view, centred on the chosen station when zoomed
int lm_row(int y, lm_span_t span[LM_CROSS / 2]);	// the land on row y of the screen, how many pieces
int lm_you(int32_t lat, int32_t lon, int *x, int *y);	// where you are: 1 = on the screen
int lm_stations(const lm_station_t *s, int n, int chosen, lm_dot_t out[LM_DOTS]);	// how many have a position (on the map or not)
int lm_scale(int units, int *px);			// the scale bar: its length in pixels, and in the units (0 km, 1 nm, 2 miles)
