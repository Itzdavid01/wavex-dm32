// 1.8: a waypoint at latitude -0.00001 (stored FF FF FF FF) is kept over a reload; only an all-FF record is free
#include <stdio.h>
#include <string.h>
#include "waypts.h"
#include "settings.h"
#include "flash.h"
saved_t saved;
static uint8_t sector[4096];
int flash_read(uint32_t a, void *b, uint32_t n) { if (a != FLASH_WAYPT || n > sizeof sector) return 0; memcpy(b, sector, n); return 1; }
int flash_save(uint32_t a, const void *b, uint32_t n) { if (a != FLASH_WAYPT || n > sizeof sector) return 0; memset(sector, 0xFF, sizeof sector); memcpy(sector, b, n); return 1; }
static int fails, checks;
#define CHECK(c, m) do { checks++; if (c) printf("ok   %s\n", m); else { printf("FAIL %s\n", m); fails++; } } while (0)
int main(void)
{
	memset(sector, 0xFF, sizeof sector); memset(&saved, 0xFF, sizeof saved); waypts_load();
	CHECK(waypts_count() == 0, "an empty sector: none");
	waypt_t pts[] = { { -1, 123456, "Equator", 0 }, { -1, -1, "SW", 0 }, { 0, -123456, "West", 0 }, { 12345, -1, "North", 0 } };
	int ok = 1;
	for (int i = 0; i < 4; i++) if (waypts_add(&pts[i]) != i) ok = 0;
	CHECK(ok, "four added");
	waypts_load();
	CHECK(waypts_count() == 4, "all four back after a reload (latitude -0.00001 too)");
	ok = waypts_count() == 4;
	for (int i = 0; ok && i < 4; i++) { const waypt_t *p = waypts_get(i); if (!p || p->lat != pts[i].lat || p->lon != pts[i].lon || strcmp(p->name, pts[i].name)) ok = 0; }
	CHECK(ok, "the same places and names");
	CHECK(waypts_del(0), "one deleted");
	waypts_load();
	CHECK(waypts_count() == 3 && !strcmp(waypts_get(0)->name, "SW"), "three after a reload");
	printf("waypts_test: %d checks, %d failed\n", checks, fails);
	return fails != 0;
}
