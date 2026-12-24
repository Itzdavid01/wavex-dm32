// SPDX-License-Identifier: GPL-3.0-or-later
// landmap.h for tests/landmap_test.c, answered by the machine code of the built radio image (as callid_shim.c does for callid.h).
#include "image.h"
#include "../../src/landmap.h"
#define GO(name, ...) image_call(sym(name), (int)(sizeof((uint32_t[]){ __VA_ARGS__ }) / 4), (uint32_t[]){ __VA_ARGS__ })
#define LIST SPARE
#define OUT (SPARE + 0x200u)
#define AREA (SPARE + 0x400u)
static void *spare(uint32_t a) { return ram + (a - RAM); }
static uint32_t list(const lm_station_t *s, int n) { memcpy(spare(LIST), s, (size_t)n * sizeof *s); return LIST; }

void lm_open(const map_area_t *a, double c)
{
	uint32_t w[2], at_ = sym("map_area_pr"); memcpy(w, &c, 8);
	if (a != &map_area_pr) {			// (as a 32-bit CPU has it: the area, its rings, their points)
		at_ = AREA; uint32_t p = AREA + 0x100;
		W(AREA) = 0; W(AREA + 4) = (uint32_t)a->south; W(AREA + 8) = (uint32_t)a->north; W(AREA + 12) = (uint32_t)a->west; W(AREA + 16) = (uint32_t)a->east;
		W(AREA + 20) = a->rings | 0xA5A50000u; W(AREA + 24) = AREA + 0x40;
		for (uint32_t r = 0; r < a->rings; r++, p += 0x800) { W(AREA + 0x40 + 8 * r) = a->ring[r].n | 0x5A5A0000u; W(AREA + 0x44 + 8 * r) = p; memcpy(spare(p), a->ring[r].xy, a->ring[r].n * 4u); }
	}
	GO("lm_open", at_, w[0], w[1]);
}
int lm_zoom(int step) { return (int)GO("lm_zoom", (uint32_t)step); }
int lm_times(void) { return (int)GO("lm_times", 0); }
int lm_inside(int32_t la, int32_t lo) { return (int)GO("lm_inside", (uint32_t)la, (uint32_t)lo); }
int lm_first(const lm_station_t *s, int n, int from) { return (int)GO("lm_first", list(s, n), (uint32_t)n, (uint32_t)from); }
int lm_next(const lm_station_t *s, int n, int from, int back) { return (int)GO("lm_next", list(s, n), (uint32_t)n, (uint32_t)from, (uint32_t)back); }
void lm_view(const lm_station_t *s, int n, int chosen) { GO("lm_view", list(s, n), (uint32_t)n, (uint32_t)chosen); }
int lm_row(int y, lm_span_t *span) { int m = (int)GO("lm_row", (uint32_t)y, OUT); memcpy(span, spare(OUT), (size_t)m * sizeof *span); return m; }
int lm_you(int32_t la, int32_t lo, int *x, int *y) { W(OUT) = W(OUT + 4) = 0; int v = (int)GO("lm_you", (uint32_t)la, (uint32_t)lo, OUT, OUT + 4); if (v) { *x = (int)W(OUT); *y = (int)W(OUT + 4); } return v; }
int lm_stations(const lm_station_t *s, int n, int chosen, lm_dot_t *out)
{ int v = (int)GO("lm_stations", list(s, n), (uint32_t)n, (uint32_t)chosen, OUT); memcpy(out, spare(OUT), sizeof *out * (size_t)(n < LM_DOTS ? n : LM_DOTS)); return v; }
int lm_scale(int units, int *px) { int v = (int)GO("lm_scale", (uint32_t)units, OUT); *px = (int)W(OUT); return v; }
