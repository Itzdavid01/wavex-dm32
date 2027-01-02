// SPDX-License-Identifier: GPL-3.0-or-later
// WaveX DM-32 1.7 (GitHub #167): waypoints in their own flash sector (waypts.h)
#include "waypts.h"
#include "flash.h"
#include "settings.h"
#include "mini.h"

#define WP_HDR 16
#define WP_REC 24
static waypt_t wp[WP_MAX];
static int nwp;
static uint8_t s[WP_HDR + WP_MAX * WP_REC];	// the sector's used part, for reading and writing (never both at once)

int waypts_valid(int32_t lat, int32_t lon)
{
	return lat >= -9000000 && lat <= 9000000 && lon >= -18000000 && lon <= 18000000 && (lat || lon);
}
static int32_t g32(const uint8_t *b) { return (int32_t)((uint32_t)b[0] | (uint32_t)b[1] << 8 | (uint32_t)b[2] << 16 | (uint32_t)b[3] << 24); }
static void p32(uint8_t *b, int32_t v) { for (int k = 0; k < 4; k++) b[k] = (uint8_t)((uint32_t)v >> (8 * k)); }
static void point_name(char *o, int n) { memcpy(o, "Point ", 6); if (n >= 10) { o[6] = (char)('0' + n / 10 % 10); o[7] = (char)('0' + n % 10); o[8] = 0; } else { o[6] = (char)('0' + n); o[7] = 0; } }
static int save(void)
{
	memset(s, 0xFF, sizeof s);
	memcpy(s, "WXWP", 4); s[4] = (uint8_t)nwp; s[5] = 0;
	for (int i = 0; i < nwp; i++) {
		uint8_t *r = s + WP_HDR + WP_REC * i;
		p32(r, wp[i].lat); p32(r + 4, wp[i].lon);
		memset(r + 8, 0, WP_NAME); memcpy(r + 8, wp[i].name, strlen(wp[i].name) > WP_NAME ? WP_NAME : strlen(wp[i].name));
		r[20] = wp[i].flags; r[21] = r[22] = r[23] = 0;
	}
	return flash_save(FLASH_WAYPT, s, sizeof s);
}
void waypts_load(void)
{
	nwp = 0;
	if (flash_read(FLASH_WAYPT, s, sizeof s) && !memcmp(s, "WXWP", 4)) {
		for (int i = 0; i < WP_MAX; i++) {
			const uint8_t *r = s + WP_HDR + WP_REC * i;
			int32_t la = g32(r), lo = g32(r + 4);
			{ int erased = 1; for (int j = 0; j < WP_REC; j++) if (r[j] != 0xFF) { erased = 0; break; } if (erased) continue; }	// 1.8: a latitude of -1 starts with FF FF FF FF too
			if (!waypts_valid(la, lo)) continue;
			waypt_t *w = &wp[nwp++];
			w->lat = la; w->lon = lo; w->flags = r[20] == 0xFF ? 0 : r[20];
			int n = 0;
			for (; n < WP_NAME && r[8 + n] && r[8 + n] != 0xFF; n++) w->name[n] = r[8 + n] >= ' ' && r[8 + n] <= '~' ? (char)r[8 + n] : '?';
			w->name[n] = 0;
			if (!n) point_name(w->name, nwp);
		}
		return;
	}
	// before 1.7: three points in the settings (saved.x[230..253], 8 bytes each), brought over once
	for (int i = 0; i < 3; i++) {
		const uint8_t *b = &saved.x[230 + 8 * i];
		int32_t la = g32(b), lo = g32(b + 4);
		if (la == -1 || !waypts_valid(la, lo)) continue;
		waypt_t *w = &wp[nwp++];
		w->lat = la; w->lon = lo; w->flags = 0;
		point_name(w->name, i + 1);
	}
	if (nwp) save();
}
int waypts_count(void) { return nwp; }
const waypt_t *waypts_get(int i) { return i >= 0 && i < nwp ? &wp[i] : 0; }
int waypts_add(const waypt_t *w)
{
	if (nwp >= WP_MAX || !waypts_valid(w->lat, w->lon)) return -1;
	wp[nwp] = *w; wp[nwp].name[WP_NAME] = 0;
	nwp++;
	if (!save()) { nwp--; return -1; }
	return nwp - 1;
}
int waypts_set(int i, const waypt_t *w)
{
	if (i < 0 || i >= nwp || !waypts_valid(w->lat, w->lon)) return 0;
	waypt_t was = wp[i];
	wp[i] = *w; wp[i].name[WP_NAME] = 0;
	if (!save()) { wp[i] = was; return 0; }
	return 1;
}
int waypts_del(int i)
{
	if (i < 0 || i >= nwp) return 0;
	waypt_t was = wp[i];
	for (int k = i; k + 1 < nwp; k++) wp[k] = wp[k + 1];
	nwp--;
	if (!save()) { for (int k = nwp; k > i; k--) wp[k] = wp[k - 1]; wp[i] = was; nwp++; return 0; }
	return 1;
}
