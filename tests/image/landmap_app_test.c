// SPDX-License-Identifier: GPL-3.0-or-later
// The map module as it is in the built radio image, from landmap_module down (its app code, the logic in Rust or C, fmath.c and the
// long decimal maths), beside src/landmap_app.c and src/landmap.c compiled for this PC. What each asks of the screen and of the APRS
// app is written down call by call, and must be the same.
#include <stddef.h>
#include "image.h"
#include "../../src/mod.h"
#include "../../src/aprs.h"
#include "../../src/gps.h"
#include "../../src/settings.h"
#include "../../src/ui.h"

enum { H_OPEN, H_DRAW, H_KEY };			// mod.h's module_t
extern const module_t landmap_module;
station_t stations[NSTATIONS]; int nstations; gps_t gps; saved_t saved;		// the PC's; copied to the image's
color_t gfx_pal[9];		// (the colours of the theme: any will do, as long as all differ)
static const font_t f[2]; const font_t *const mod_tiny = &f[0], *const mod_small = &f[1], *const mod_med = 0;
static char a[2][400000], *w = a[0]; static int sel, units;
#define SAY(...) (w += snprintf(w, 300, __VA_ARGS__))
static const char *text(uint32_t p) { return at(p, 1, 0); }
static int font(uint32_t p) { return p == W_(sym("mod_tiny")) ? 0 : p == W_(sym("mod_small")) ? 1 : 9; }

// ---- what the module asks for: the PC's, and the stand-ins for the image's
static char *add(char *p, const char *s) { strcpy(p, s); return p + strlen(s); }
static char *num(char *p, uint32_t v) { return p + sprintf(p, "%u", (unsigned)v); }
void mod_title(const char *s) { SAY("title %s\n", s); }
void gfx_fill(int x, int y, int ww, int h, color_t c) { SAY("fill %d %d %d %d %x\n", x, y, ww, h, c); }
int gfx_text_w(const font_t *t, const char *s) { return (int)strlen(s) * (t == mod_tiny ? 7 : 9); }
int gfx_text(const font_t *t, int x, int y, const char *s, color_t fg, color_t bg) { SAY("text %d %d %d %s %x %x\n", (int)(t - f), x, y, s, fg, bg); return 0; }
int gfx_text_c(const font_t *t, int x, int y, const char *s, color_t fg, color_t bg) { SAY("textc %d %d %d %s %x %x\n", (int)(t - f), x, y, s, fg, bg); return 0; }
void mod_circle(int x, int y, int d, color_t c) { SAY("circle %d %d %d %x\n", x, y, d, c); }
void mod_line(int x0, int y0, int x1, int y1, int t, color_t c) { SAY("line %d %d %d %d %d %x\n", x0, y0, x1, y1, t, c); }
int mod_units(void) { return units; }
const char *mod_unit(int u) { return u == 2 ? " mi" : u ? " nm" : " km"; }
char *mod_put_s(char *p, const char *s) { return add(p, s); }
char *mod_put_u(char *p, uint32_t v, int d, char pad) { (void)d; (void)pad; return num(p, v); }
char *mod_put_dist(char *p, int32_t la, int32_t lo) { return p + sprintf(p, "%d/%d", (int)la, (int)lo); }
int mod_station(void) { return sel; }
void mod_station_choose(int i) { sel = i; SAY("choose %d\n", i); }
void mod_station_card(void) { SAY("card\n"); }
void mod_station_list(void) { SAY("list\n"); }

#define S(i) ((int)W(R[14] + 4 * (i)))		// (the arguments after the fourth)
static uint32_t back(uint32_t p, const char *s) { size_t n = strlen(s); for (size_t i = 0; i <= n; i++) *(char *)at(p + (uint32_t)i, 1, 1) = s[i]; return p + (uint32_t)n; }
void stub_mod_title(void) { mod_title(text(R[0])); }
void stub_gfx_fill(void) { gfx_fill((int)R[0], (int)R[1], (int)R[2], (int)R[3], (color_t)S(0)); }
void stub_gfx_text_w(void) { R[0] = (uint32_t)gfx_text_w(&f[font(R[0])], text(R[1])); }
void stub_gfx_text(void) { gfx_text(&f[font(R[0])], (int)R[1], (int)R[2], text(R[3]), (color_t)S(0), (color_t)S(1)); }
void stub_gfx_text_c(void) { gfx_text_c(&f[font(R[0])], (int)R[1], (int)R[2], text(R[3]), (color_t)S(0), (color_t)S(1)); }
void stub_mod_circle(void) { mod_circle((int)R[0], (int)R[1], (int)R[2], (color_t)R[3]); }
void stub_mod_line(void) { mod_line((int)R[0], (int)R[1], (int)R[2], (int)R[3], S(0), (color_t)S(1)); }
void stub_mod_units(void) { R[0] = (uint32_t)units; }
void stub_mod_unit(void) { strcpy((char *)ram + (SPARE - RAM), mod_unit((int)R[0])); R[0] = SPARE; }
void stub_mod_put_s(void) { R[0] = back(R[0], text(R[1])); }
void stub_mod_put_u(void) { char t[16]; num(t, R[1]); R[0] = back(R[0], t); }
void stub_mod_put_dist(void) { char t[40]; mod_put_dist(t, (int32_t)R[1], (int32_t)R[2]); R[0] = back(R[0], t); }
void stub_mod_station(void) { R[0] = (uint32_t)sel; }
void stub_mod_station_choose(void) { mod_station_choose((int)R[0]); }
void stub_mod_station_card(void) { mod_station_card(); }
void stub_mod_station_list(void) { mod_station_list(); }

static void hook(int h, int x) { image_call(W_(sym("landmap_module") + (uint32_t)h * 4), 1, (uint32_t[]){ (uint32_t)x }); }
static void copy(const char *name, const void *p, size_t n) { memcpy(ram + (sym(name) - RAM), p, n); }
static void list_out(void)		// (a station has one pointer, 4 bytes on the radio: the rest goes around it)
{
	enum { P = offsetof(station_t, dev), Q = offsetof(station_t, lat_e5), N = sizeof(station_t) - Q };
	for (uint32_t i = 0, a = sym("stations") - RAM; i < NSTATIONS; i++, a += P + 4 + N) { memcpy(ram + a, &stations[i], P); memset(ram + a + P, 0, 4); memcpy(ram + a + P + 4, (char *)&stations[i] + Q, N); }
}
static uint32_t seed = 5; static uint32_t rnd(uint32_t n) { seed = seed * 1664525u + 1013904223u; return (uint32_t)(((uint64_t)(seed ^ seed >> 15) * n) >> 32); }
int main(void)
{
	int bad = 0, screens = 0, dots = 0;
	for (unsigned i = 0; i < sizeof gfx_pal / sizeof *gfx_pal; i++) ((color_t *)gfx_pal)[i] = (color_t)(0x100 + i);
	copy("gfx_pal", gfx_pal, sizeof gfx_pal);
	for (int r = 0; r < 150 && !bad; r++) {
		static const int keys[] = { K_UP, K_DOWN, K_P1, K_P2, K_P2, K_OK, K_0, K_UP };
		nstations = (int)rnd(NSTATIONS + 1); units = (int)rnd(3); int start = rnd(5) ? 0 : (int)rnd(20), k = 0;
		memset(stations, 0, sizeof stations); memset(&gps, 0, sizeof gps); memset(&saved, 0, sizeof saved);
		for (int i = 0; i < nstations; i++) {
			sprintf(stations[i].call, "KP%u%c%c-%u", (unsigned)rnd(10), 'A' + (int)rnd(26), 'A' + (int)rnd(26), (unsigned)rnd(16));
			stations[i].lat_e5 = rnd(7) ? 1780000 + (int32_t)rnd(90000) : rnd(2) ? 0x7FFFFFFF : 4073300; stations[i].lon_e5 = -6750000 + (int32_t)rnd(240000); stations[i].flags = rnd(6) ? 0 : ST_EMERG;
		}
		gps.fix = rnd(2); gps.lat_e5 = 1820000 + (int32_t)rnd(40000); gps.lon_e5 = -6640000 + (int32_t)rnd(60000);
		saved.last_lat = rnd(3) ? 1790000 + (int32_t)rnd(80000) : 0x7FFFFFFF; saved.last_lon = -6700000 + (int32_t)rnd(160000);
		list_out(); copy("nstations", &nstations, 4); copy("gps", &gps, sizeof gps); copy("saved", &saved, sizeof saved);
		uint32_t s0 = seed;
		for (int side = 0; side < 2; side++) {
			seed = s0; sel = start; w = a[side]; *w = 0;
			if (side) hook(H_OPEN, 0); else landmap_module.open();
			if (side) hook(H_DRAW, 1); else landmap_module.draw(1);
			for (int i = 0; i < 4; i++) { k = keys[rnd(8)]; if (side) hook(H_KEY, k); else landmap_module.key(k); }
		}
		if (strcmp(a[0], a[1])) { size_t i = 0; while (a[0][i] == a[1][i]) i++; while (i && a[0][i - 1] != '\n') i--; printf("FAIL round %d: the PC \"%.60s\", the image \"%.60s\"\n", r, a[0] + i, a[1] + i); bad++; }
		for (const char *p = a[1]; (p = strstr(p, "title ")); p++) screens++;
		for (const char *p = a[1]; (p = strstr(p, "circle ")); p++) dots++;
	}
	printf("%s the map module: %d screens drawn the same by the image and the PC (%d dots)\n", bad ? "FAIL" : "ok  ", screens, dots);
	return bad != 0;
}
