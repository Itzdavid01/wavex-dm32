// SPDX-License-Identifier: GPL-3.0-or-later
// The land map of the APRS map app (src/map.inc): an area is a box and rings of points. A point is two 16-bit numbers, 0..65535
// across the box (x west to east, y south to north), so any area at all, from any source, is the same structure with other numbers:
// the built-in Puerto Rico (src/mapdata_pr.c, made by tools/mapgen/mapgen.py) or, later, one chosen on the CPS and written to the radio.
#pragma once
#include <stdint.h>
typedef struct { uint16_t n; const uint16_t *xy; } map_ring_t;		// n points, x y x y ...
typedef struct {
	const char *name;
	int32_t south, north, west, east;		// the box, in 1e-5 degrees
	uint16_t rings; const map_ring_t *ring;
} map_area_t;
extern const map_area_t map_area_pr;
