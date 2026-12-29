// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// WaveX DM-32: Tools > VOR, as the VOR list of the APRS LoRa+ app. The VOR nearest to you (OurAirports, src/vor_db.h)
// with distance, bearing and whether it is over the radio horizon; OK tunes one (AM, the air band) with the Morse
// decoder on; its page compares the ident heard with the one expected, draws the expected one in dots and dashes, and
// gives the radial you are on and the way to it, worked out from the GPS (the radio can't measure a radial: that needs
// the 30 Hz tone and the 9960 Hz subcarrier, which its 8 kHz voice-filtered audio doesn't carry). # sends the compass
// there (GO TO). Without a position: the ident heard on the frequency tuned, as before. Included by ui.c.
// The screen is vor_app.c / rust/vor.rs; this is what it reads and the keys' work (mod_vor_*).
#include "vor_rec.h"
#define VOR_NEAR 20
static int16_t vor_near[VOR_NEAR];	// the nearest, nearest first
static uint8_t vor_nn, vor_page;	// how many; 0 the list, 1 a VOR's page
static int vor_sel = -1;		// the VOR on its page (an index into vor_db), -1: none known
static int32_t vor_at_la = 0x7FFFFFFF, vor_at_lo;	// where the list was made
static uint32_t vor_seq;
static int vor_pos(int32_t *la, int32_t *lo)
{
	if (gps.fix) { *la = gps.lat_e5; *lo = gps.lon_e5; return 1; }
	if (saved.last_lat != 0x7FFFFFFF) { *la = saved.last_lat; *lo = saved.last_lon; return 1; }
	return 0;
}
static void vor_find(void)		// the nearest VOR (vor_rec.h)
{
	int32_t la, lo;
	vor_nn = 0;
	if (!vor_pos(&la, &lo)) return;
	vor_at_la = la; vor_at_lo = lo;
	vor_nn = (uint8_t)vor_nearest(la, lo, (int32_t)(m_cos(la / 1e5 * 0.017453293) * 1024.0), vor_near, VOR_NEAR);
	vor_sort_exact(la, lo, vor_near, vor_nn, geo_metres_e5);
}
static int vor_horizon_km(const vor_t *v)	// smooth earth, 4/3 radius: 4.12 (sqrt h1 + sqrt h2) km, heights in metres
{
	double h1 = gps.fix && gps.alt_ok && gps.alt_dm > 20 ? gps.alt_dm / 10.0 : 2.0, h2 = v->elev_m + 10.0;
	return (int)(4.12 * (m_sqrt(h1) + m_sqrt(h2)));
}
static void vor_row(int i, char *a, char *b)
{
	vor_t v; int32_t la, lo;
	vor_get(vor_near[i], &v);
	char *p = put_s(a, v.id); p = put_s(p, v.id[2] ? "  " : "   "); put_freq(p, v.hz, 2);
	if (!vor_pos(&la, &lo)) { put_s(b, "--"); return; }
	uint32_t m = geo_metres_e5(la, lo, v.la, v.lo);
	int far = (int)(m / 1000) > vor_horizon_km(&v);
	p = b; if (far) *p++ = '(';
	p = put_dist10(p, (m + 50) / 100 > 99999 ? 99999 : (m + 50) / 100);	// (put_dist10 drops the tenth over 100)
	if (far) { *p++ = ')'; *p = 0; }
	else { *p++ = ' '; *put_u(p, (uint32_t)geo_bearing_e5(la, lo, v.la, v.lo), 3, '0') = 0; }
}
static const char *vor_morse(char c) { return c >= 'A' && c <= 'Z' ? mo_code[c - 'A'] : c >= '0' && c <= '9' ? mo_code[26 + c - '0'] : ""; }
static int vor_heard_has(const char *id)	// the ident in what the decoder wrote
{
	int n = (int)strlen(id);
	for (const char *s = an_heard.cw; *s; s++) { int k = 0; while (k < n && s[k] == id[k]) k++; if (k == n) return 1; }
	return 0;
}
static void vor_list_set(int sel) { list_set(vor_nn, sel, vor_row); lst_small = 1; }
static uint32_t vor_key_now(const vor_t *v, int have, int32_t la, int32_t lo)	// what the page shows changed (redrawn only on a change)
{
	return an_heard.seq * 4u + (uint32_t)rv.rx * 2u + (rv.hz != (have ? v->hz : rv.hz)) + (uint32_t)(la / 500 + lo / 500) * 131u;
}
void mod_vor_get(mod_vor_t *r)
{
	char *p;
	vor_t v; int32_t la = 0, lo = 0;
	memset(r, 0, sizeof *r);
	int have = vor_sel >= 0, pos = vor_pos(&la, &lo);
	if (have) vor_get(vor_sel, &v);
	r->page = vor_page; r->have = have; r->pos = pos; r->rx = rv.rx;
	r->in_band = rv.hz >= 108000000 && rv.hz < 118000000;
	p = put_freq(r->freq, rv.hz, 2); put_s(p, " MHz");
	if (have) {
		strcpy(r->id, v.id);
		char *d = r->dits;	// the ident in dots and dashes, a space between letters
		for (const char *q = v.id; *q && d < r->dits + sizeof r->dits - 8; q++) { for (const char *m = vor_morse(*q); *m; m++) *d++ = *m; *d++ = ' '; }
		*d = 0;
	}
	int n = (int)strlen(an_heard.cw); const char *s = n > 12 ? an_heard.cw + n - 12 : an_heard.cw;
	strcpy(r->heard, s[0] ? s : "-");
	if (have) {
		const char *st; int c;
		if (vor_heard_has(v.id)) { st = "Ident matches"; c = 1; }
		else if (n >= 4) { p = put_s(r->st, "Not "); p = put_s(p, v.id); put_s(p, ": another VOR?"); st = r->st; c = 2; }
		else { st = rv.hz == v.hz ? "Listening for the ident" : "Not tuned to it (OK)"; c = 0; }
		if (st != r->st) strcpy(r->st, st);
		r->st_col = c;
	}
	if (have && pos) {			// where you are from it: radial (magnetic, WMM at the VOR) and distance; the way to it
		uint32_t m = geo_metres_e5(la, lo, v.la, v.lo);
		double y = gps.have_time ? wmm_year(2000 + gps.year, gps.month, gps.day) : 2027.0;
		int from = geo_bearing_e5(v.la, v.lo, la, lo), d = (int)(wmm_declination(v.la / 1e5, v.lo / 1e5, 0, y) + (wmm_declination(v.la / 1e5, v.lo / 1e5, 0, y) < 0 ? -0.5 : 0.5));
		int rad = ((from - d) % 360 + 360) % 360;
		p = put_s(r->l1, "Radial "); p = put_u(p, (uint32_t)rad, 3, '0'); p = put_s(p, " M  "); put_dist10(p, (m + 50) / 100 > 99999 ? 99999 : (m + 50) / 100);
		p = put_s(r->l2, "To it "); p = put_u(p, (uint32_t)geo_bearing_e5(la, lo, v.la, v.lo), 3, '0'); put_s(p, " T  (from the GPS)");
		int hk = vor_horizon_km(&v);
		r->far = (int)(m / 1000) > hk;
		p = put_s(r->l3, r->far ? "Beyond the radio horizon (" : "Over the radio horizon ("); p = put_dist10(p, (uint32_t)hk * 10); put_s(p, ")");
	}
}
int mod_vor_plan(int full)	// what to draw: 0 nothing, 1 the list, 2 the page whole, 3 the page's changing parts
{
	if (!full) {				// every 300 ms
		if (vor_page) {
			vor_t v; int32_t la = 0, lo = 0; int have = vor_sel >= 0;
			vor_pos(&la, &lo); if (have) vor_get(vor_sel, &v);
			uint32_t key = vor_key_now(&v, have, la, lo);
			if (key == vor_seq) return 0;
			vor_seq = key; return 3;
		}
		if (gps.fix && (gps.lat_e5 - vor_at_la > 2000 || vor_at_la - gps.lat_e5 > 2000 || gps.lon_e5 - vor_at_lo > 2000 || vor_at_lo - gps.lon_e5 > 2000)) { int sel = lst_i; vor_find(); vor_list_set(sel < vor_nn ? sel : 0); return 1; }	// moved: the list again
		return 0;
	}
	if (vor_page) { vor_t v; int32_t la = 0, lo = 0; int have = vor_sel >= 0; vor_pos(&la, &lo); if (have) vor_get(vor_sel, &v); vor_seq = vor_key_now(&v, have, la, lo); return 2; }
	vor_list_set(lst_i < vor_nn ? lst_i : 0);
	return 1;
}
static void vor_tune(int i)
{
	vor_t v; vor_get(i, &v);
	vor_sel = i; vor_page = 1;
	if (rv.hz != v.hz) { int was = vfo_clean(); radio_vfo(v.hz); vfo_clean_note(was); }
	an_clear();
}
void mod_vor_open(void)		// the list; straight to a VOR's page when the radio is already on one near you
{
	an_clear(); radio_decoders(DEC_SIG);
	vor_find(); vor_page = 0; vor_sel = -1;
	if (!vor_nn) { vor_page = 1; return; }
	for (int k = 0; k < vor_nn; k++) { vor_t v; vor_get(vor_near[k], &v); if (v.hz == rv.hz) { vor_sel = vor_near[k]; vor_page = 1; return; } }
}
int mod_vor_back(void)		// Back on a VOR's page: the list (1, set); on the list: leave (0)
{
	if (!vor_page || !vor_nn) return 0;
	int sel = 0;
	for (int k = 0; k < vor_nn; k++) if (vor_near[k] == vor_sel) sel = k;
	vor_page = 0; vor_list_set(sel);
	return 1;
}
int mod_vor_key(int k)		// 0 nothing to draw, 2 the page whole
{
	if (!vor_page) {
		if (k == K_OK && vor_nn) { vor_tune(vor_near[lst_i]); return 2; }
		list_key(k);
		return 0;
	}
	if (vor_sel < 0) return 0;
	if ((k == K_UP || k == K_DOWN) && vor_nn) {
		int at = 0; for (int i = 0; i < vor_nn; i++) if (vor_near[i] == vor_sel) at = i;
		at = (at + (k == K_DOWN ? 1 : vor_nn - 1)) % vor_nn; lst_i = at;
		vor_tune(vor_near[at]); return 2;
	}
	else if (k == K_OK) { vor_tune(vor_sel); return 2; }
	else if (k == K_HASH) { vor_t v; vor_get(vor_sel, &v); radio_decoders(0); nav_goto(2, v.id, v.la, v.lo); }
	return 0;
}
