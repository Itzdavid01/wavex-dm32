// SPDX-License-Identifier: GPL-3.0-or-later
// Weather app changes: Copyright (C) 2026 Manuel - EA7JRS
// WaveX DM-32: the Weather app, with four pages (P1 / P2):
//  - NOAA: the seven NOAA Weather Radio channels (WaveX zone, 5-11) with an S-meter each, the strongest first pick;
//    the one you listen to read every half second, the others one every 4 s while nothing is heard;
//  - Alerts: the SAME headers decoded (same.c), newest first: what, issued when, for how long, where, by whom;
//  - APRS: the weather stations heard on APRS, nearest first (anywhere in the world, not only where NOAA is);
//  - Area: up to four SAME county codes; with any set, only alerts for them sound (the others are kept, dimmed).
// A SAME header for you starts the weather alert screen (wx11.inc) with what it says. Included by ui.c.
#define WX_FIRST 4
#define WX_HIST 8
#define WX_CODES 4			// 1.5: saved.x[178..187], four codes of 20 bits (ui.c xbits)
enum { WXP_NOAA, WXP_ALERTS, WXP_APRS, WXP_AREA, WXP_N };
static int16_t wx_dbm[7];
static uint8_t wx_page, wx_i, wx_peek, wx_detail, wx_edit_n;
static char wx_edit[7];
static same_msg_t wx_hist[WX_HIST]; static uint8_t wx_hist_n, wx_hist_mine[WX_HIST];
static uint32_t wx_cur_age = 0xFFFFFFFFu;	// ms since the newest alert for you
static uint32_t wx_code(int k) { uint32_t v = xbits(178, 20 * k, 20); return v > 999999 ? 0 : v; }
static void wx_set_code(int k, uint32_t v) { xbits_set(178, 20 * k, 20, v > 999999 ? 0 : v); settings_dirty(); }
static int wx_ncodes(void) { int n = 0; for (int k = 0; k < WX_CODES; k++) n += wx_code(k) != 0; return n; }
static void wxalert_draw(void);	// (wx11.inc)
static int sc_seg_of(int d)	// the home S-meter's segment of a level (S9 = -93 dBm, 6 dB an S point, 10 dB over S9); -1 under S1
{
	if (d >= -93) { int s = 8 + (d + 93) / 10; return s > 14 ? 14 : s; }
	int s = 8 - (-93 - d + 5) / 6;
	return s < 0 ? -1 : s;
}
static color_t wx_level_col(int lv) { return lv >= 3 ? C_RED : lv == 2 ? C_ORANGE : lv == 1 ? RGB(0xF2, 0xDE, 0x3E) : C_DIM; }
static const same_msg_t *wx_alert_msg(void) { return wx_cur_age < 15u * 60000u && wx_hist_n ? &wx_hist[0] : 0; }	// (wx11.inc)
static char *put_code(char *p, uint32_t v) { return put_u(p, v, 6, '0'); }
static char *wx_put_when(char *p, const same_msg_t *m)	// "14:05 UTC for 0:30"
{
	p = put_u(p, m->hh, 2, '0'); *p++ = ':'; p = put_u(p, m->mm, 2, '0'); p = put_s(p, " UTC, for ");
	p = put_u(p, m->dur_min / 60, 1, ' '); *p++ = ':'; return put_u(p, m->dur_min % 60, 2, '0');
}
static char *wx_put_where(char *p, const same_msg_t *m, int mine)	// "036047 +2" / "your area"
{
	if (mine && wx_ncodes()) return put_s(p, "your area");
	p = put_code(p, m->loc[0]);
	if (m->nloc_sent > 1) { p = put_s(p, " +"); p = put_u(p, m->nloc_sent - 1, 1, ' '); }
	return p;
}
static int wx_lines(const char *s, const font_t *f, int y, color_t c, color_t bg)	// centred, on two lines at the space that fits best; the next y
{
	char a[48]; int n = (int)strlen(s), best = -1, bw = 9999;
	if (n > 47) n = 47;
	memcpy(a, s, (size_t)n); a[n] = 0;
	int lh = f == &f_big ? 32 : f == &f_small ? 20 : 24;
	if (gfx_text_w(f, a) <= 196) { gfx_text_c(f, SAFE_W / 2, y, a, c, bg); return y + lh + 2; }
	for (int i = 1; i < n; i++) {		// the break that makes the wider line narrowest
		if (a[i] != ' ') continue;
		a[i] = 0; int w1 = gfx_text_w(f, a), w2 = gfx_text_w(f, a + i + 1); a[i] = ' ';
		int w = w1 > w2 ? w1 : w2;
		if (w < bw) { bw = w; best = i; }
	}
	if (best < 0 || bw > 196) return f == &f_small ? (gfx_text_c(f, SAFE_W / 2, y, a, c, bg), y + 24) : wx_lines(s, &f_small, y, c, bg);	// too wide: the smaller font
	a[best] = 0;
	gfx_text_c(f, SAFE_W / 2, y, a, c, bg); gfx_text_c(f, SAFE_W / 2, y + lh, a + best + 1, c, bg);
	return y + 2 * lh + 2;
}
// an alert in full, on a card or on the alert screen: what, from whom, when, where, the sender
static void wx_alert_body(const same_msg_t *m, int mine, int y, color_t fg, color_t bg)
{
	char t[48], *p;
	const char *nm = same_event_name(m->ev);
	if (!nm) { p = put_s(t, "SAME "); put_s(p, m->ev); nm = t; }
	y = wx_lines(nm, &f_med, y, fg, bg);
	const char *o = same_org_name(m->org);
	gfx_text_c(&f_small, SAFE_W / 2, y, o[0] ? o : m->org, fg, bg); y += 22;
	*wx_put_when(t, m) = 0; gfx_text_c(&f_small, SAFE_W / 2, y, t, fg, bg); y += 22;
	p = put_s(t, mine && wx_ncodes() ? "For your area" : m->nloc_sent == 1 ? "Area " : "Areas ");
	if (!(mine && wx_ncodes())) for (int i = 0; i < m->nloc && i < 3; i++) { if (i) *p++ = ' '; p = put_code(p, m->loc[i]); }
	if (m->nloc_sent > 3 && !(mine && wx_ncodes())) { p = put_s(p, " +"); p = put_u(p, m->nloc_sent - 3, 1, ' '); }
	*p = 0; gfx_text_c(&f_tiny, SAFE_W / 2, y, t, fg, bg); y += 16;
	p = put_s(t, "By "); put_s(p, m->sender); gfx_text_c(&f_tiny, SAFE_W / 2, y, t, fg, bg);
}
// ---- the Weather app's screen is weather_app.c / rust/weather.rs; this is what it reads and the keys' work (mod_we_*) ----
static int wx_listening(int i) { return rv.hz == zone_chan(0, WX_FIRST + i)->rx; }
static int wx_aprs_list(int16_t *out)	// the APRS weather stations, nearest first; how many
{
	int n = 0;
	int32_t la = gps.fix ? gps.lat_e5 : saved.last_lat, lo = gps.fix ? gps.lon_e5 : saved.last_lon;
	int pos = gps.fix || saved.last_lat != 0x7FFFFFFF;
	uint32_t d[NSTATIONS];
	for (int i = 0; i < nstations; i++) {
		const station_t *s = &stations[i];
		if (!(s->flags & ST_WX) || (s->flags & ST_KILLED)) continue;
		uint32_t m = pos && s->lat_e5 != 0x7FFFFFFF ? geo_metres_e5(la, lo, s->lat_e5, s->lon_e5) : 0xFFFFFFFFu;
		int j = n++;
		while (j > 0 && d[j - 1] > m) { d[j] = d[j - 1]; out[j] = out[j - 1]; j--; }
		d[j] = m; out[j] = (int16_t)i;
	}
	return n;
}
static void wx_redraw(int full) { const module_t *m = mod_of(A_WEATHER); if (m) m->draw(full); }
void mod_we_get(mod_we_t *r)
{
	char t[64], *p;
	memset(r, 0, sizeof *r);
	r->page = wx_page; r->sel = wx_i; r->detail = wx_detail; r->edit_n = wx_edit_n; memcpy(r->edit, wx_edit, 7);
	r->listening = -1;
	for (int i = 0; i < 7; i++) { r->dbm[i] = wx_dbm[i]; r->seg[i] = (int8_t)sc_seg_of(wx_dbm[i]); r->hz[i] = zone_chan(0, WX_FIRST + i)->rx; if (wx_listening(i)) r->listening = i; }
	for (int k = 0; k < WX_CODES; k++) r->codes[k] = wx_code(k);
	r->ncodes = wx_ncodes();
	if (wx_page == WXP_ALERTS) {
		r->n = wx_hist_n;
		if (wx_detail) {
			const same_msg_t *m = &wx_hist[wx_i]; int mine = wx_hist_mine[wx_i];
			const char *nm = same_event_name(m->ev);
			if (!nm) { p = put_s(t, "SAME "); put_s(p, m->ev); nm = t; }
			strcpy(r->d_name, nm);
			const char *o = same_org_name(m->org); strcpy(r->d_org, o[0] ? o : m->org);
			*wx_put_when(r->d_when, m) = 0;
			p = put_s(r->d_area, mine && wx_ncodes() ? "For your area" : m->nloc_sent == 1 ? "Area " : "Areas ");
			if (!(mine && wx_ncodes())) for (int i = 0; i < m->nloc && i < 3; i++) { if (i) *p++ = ' '; p = put_code(p, m->loc[i]); }
			if (m->nloc_sent > 3 && !(mine && wx_ncodes())) { p = put_s(p, " +"); p = put_u(p, m->nloc_sent - 3, 1, ' '); }
			*p = 0;
			p = put_s(r->d_by, "By "); put_s(p, m->sender);
			r->d_col = mine ? wx_level_col(same_event_level(m->ev)) : C_DIM;
		} else for (int i = 0; i < wx_hist_n && i < 5; i++) {
			const same_msg_t *m = &wx_hist[i];
			const char *nm = same_event_name(m->ev);
			if (!nm) { p = put_s(t, "SAME "); put_s(p, m->ev); nm = t; }
			strcpy(r->row[i].a, nm);
			p = wx_put_when(r->row[i].b, m); p = put_s(p, "  ");
			p = wx_hist_mine[i] ? wx_put_where(p, m, 1) : put_s(p, "not your area");
			*p = 0;
			r->row[i].col = wx_hist_mine[i] ? wx_level_col(same_event_level(m->ev)) : C_DIM;
		}
	} else if (wx_page == WXP_APRS) {
		int16_t ix[NSTATIONS]; int n = wx_aprs_list(ix);
		int32_t la = gps.fix ? gps.lat_e5 : saved.last_lat, lo = gps.fix ? gps.lon_e5 : saved.last_lon;
		r->n = n;
		p = put_s(r->listen, "Listening on "); put_freq(p, radio_aprs_hz(), 3);
		if (wx_i >= n) wx_i = (uint8_t)(n ? n - 1 : 0);
		r->sel = wx_i;
		r->top = wx_i >= 5 ? wx_i - 4 : 0;
		for (int q = 0; q < 5 && r->top + q < n; q++) {
			const station_t *s = &stations[ix[r->top + q]];
			strcpy(r->row[q].a, s->call);
			if (s->lat_e5 != 0x7FFFFFFF && (gps.fix || saved.last_lat != 0x7FFFFFFF)) {
				uint32_t m = geo_metres_e5(la, lo, s->lat_e5, s->lon_e5);
				p = put_dist10(t, (m + 50) / 100 > 99999 ? 99999 : (m + 50) / 100); *p++ = ' '; *put_u(p, (uint32_t)geo_bearing_e5(la, lo, s->lat_e5, s->lon_e5), 3, '0') = 0;
				strcpy(r->row[q].c, t);
			}
			p = r->row[q].b;
			if (s->wx_temp != APRS_NOTEMP) {
				if (ui_units() == 2) {		// whole degrees, as APRS sends them (65 F went through 18.3 C and came back 64.9)
					int n2 = s->wx_temp * 18 + 3200, f = n2 >= 0 ? (n2 + 50) / 100 : -((-n2 + 50) / 100);
					if (f < 0) { *p++ = '-'; f = -f; }
					p = put_u(p, (uint32_t)f, 1, ' '); p = put_s(p, " F  ");
				} else { p = put_fix(p, s->wx_temp, 1); p = put_s(p, " C  "); }
			}
			if (s->wx_hum >= 0) { p = put_u(p, (uint32_t)s->wx_hum, 1, ' '); p = put_s(p, "%  "); }
			if (s->wx_wind != 255) {
				static const char *const c8[8] = { "N", "NE", "E", "SE", "S", "SW", "W", "NW" };
				if (!s->wx_wind) p = put_s(p, "calm  ");
				else { if (s->wx_dir >= 0) { p = put_s(p, c8[((s->wx_dir + 22) % 360) / 45]); *p++ = ' '; } p = put_speed(p, (uint32_t)s->wx_wind * 10); p = put_s(p, "  "); }
			}
			if (s->wx_press > 0) { p = put_u(p, (uint32_t)(s->wx_press + 5) / 10, 1, ' '); p = put_s(p, " hPa"); }
			*p = 0;
		}
	}
}
void mod_we_open(void)
{
	toast("Finding your station...");
	int best = 0;
	for (int i = 0; i < 7; i++) {
		wx_dbm[i] = (int16_t)radio_measure(zone_chan(0, WX_FIRST + i)->rx);
		if (wx_dbm[i] > wx_dbm[best]) best = i;
	}
	toast_ms = 0;
	wx_detail = 0; wx_edit_n = 0; wx_i = (uint8_t)best; wx_page = WXP_NOAA;
	if (wx_dbm[best] >= -118) radio_select(0, WX_FIRST + best);	// a NOAA station is heard: on it, as before
	else {					// none here (outside North America): back where it was, the APRS weather if any
		radio_select(radio_zone(), radio_index());
		int16_t ix[NSTATIONS];
		if (wx_aprs_list(ix)) { wx_page = WXP_APRS; wx_i = 0; }
	}
}
static void aprs_show_card(int i);	// (aprs_ui.inc)
int mod_we_key(int k)		// 0 nothing to draw, 1 the whole screen, 2 the page again, 3 the app is left (nothing to draw)
{
	if (k == K_P1 || k == K_P2) { wx_page = (uint8_t)((wx_page + (k == K_P2 ? 1 : WXP_N - 1)) % WXP_N); wx_i = 0; wx_detail = 0; wx_edit_n = 0; return 1; }
	if (wx_page == WXP_NOAA) {
		if (k == K_OK) { radio_select(0, WX_FIRST + wx_i); screen = S_HOME; home_draw(); return 3; }
		if (k == K_UP || k == K_DOWN) { wx_i = (uint8_t)((wx_i + (k == K_DOWN ? 1 : 6)) % 7); radio_select(0, WX_FIRST + wx_i); return 2; }
	} else if (wx_page == WXP_ALERTS) {
		if (wx_detail) return 0;
		if (k == K_OK && wx_hist_n) { wx_detail = 1; return 2; }
		else if ((k == K_UP || k == K_DOWN) && wx_hist_n) { int n = wx_hist_n < 5 ? wx_hist_n : 5; wx_i = (uint8_t)((wx_i + (k == K_DOWN ? 1 : n - 1)) % n); return 2; }
	} else if (wx_page == WXP_APRS) {
		int16_t ix[NSTATIONS]; int n = wx_aprs_list(ix);
		if (k == K_OK && n) { aprs_show_card(ix[wx_i]); return 3; }
		if ((k == K_UP || k == K_DOWN) && n) { wx_i = (uint8_t)((wx_i + (k == K_DOWN ? 1 : n - 1)) % n); return 2; }
	} else {
		if (k == K_UP || k == K_DOWN) { wx_i = (uint8_t)((wx_i + (k == K_DOWN ? 1 : WX_CODES - 1)) % WX_CODES); wx_edit_n = 0; }
		else if (k >= K_0 && k <= K_9 && wx_edit_n < 6) {
			wx_edit[wx_edit_n++] = (char)('0' + (k - K_0));
			if (wx_edit_n == 6) { uint32_t v = 0; for (int i = 0; i < 6; i++) v = v * 10 + (uint32_t)(wx_edit[i] - '0'); wx_set_code(wx_i, v); wx_edit_n = 0; toast("Code kept"); }
		}
		else if (k == K_STAR) { if (wx_edit_n) wx_edit_n--; }
		else if (k == K_HASH) { wx_set_code(wx_i, 0); wx_edit_n = 0; }
		else return 0;
		return 2;
	}
	return 0;
}
int mod_we_back(void)		// Back: out of an alert's page (1: the whole screen), or out of a code being typed (2: the page); 0: the app is left
{
	if (wx_page == WXP_ALERTS && wx_detail) { wx_detail = 0; return 1; }
	if (wx_page == WXP_AREA && wx_edit_n) { wx_edit_n = 0; return 2; }
	return 0;
}
// every tick: a SAME header that came in; the levels; the pages that change by themselves
static void wx_same_tick(uint32_t ms)
{
	same_msg_t m;
	if (wx_cur_age < 0xFFFFFFFFu - ms) wx_cur_age += ms;
	if (same_poll(&m)) {
		uint32_t mine[WX_CODES]; for (int k = 0; k < WX_CODES; k++) mine[k] = wx_code(k);
		int yours = same_matches(&m, mine, WX_CODES);
		for (int i = WX_HIST - 1; i > 0; i--) { wx_hist[i] = wx_hist[i - 1]; wx_hist_mine[i] = wx_hist_mine[i - 1]; }
		wx_hist[0] = m; wx_hist_mine[0] = (uint8_t)yours; if (wx_hist_n < WX_HIST) wx_hist_n++;
		if (!yours) radio_wx_quiet(120000);	// not for you: the 1050 Hz tone after it doesn't sound either
		else if (same_event_level(m.ev) > 0) { wx_cur_age = 0; if (radio_wx_alert()) wxalert_draw(); else radio_wx_alert_start(rf.hz); }
		if (screen == S_APP && app_id == A_WEATHER && wx_page == WXP_ALERTS && !wx_detail) wx_redraw(0);
	}
	if (!(screen == S_APP && app_id == A_WEATHER)) return;
	static uint32_t t, tp; static uint16_t sig;
	if ((t += ms) < 500) return;
	t = 0;
	if (wx_page == WXP_NOAA) {
		for (int i = 0; i < 7; i++) if (wx_listening(i)) wx_dbm[i] = (int16_t)rf_level();
		if ((tp += 500) >= 4000) { tp = 0; wx_peek = (uint8_t)((wx_peek + 1) % 7); if (!wx_listening(wx_peek)) { int d = radio_peek(zone_chan(0, WX_FIRST + wx_peek)->rx); if (d > -200) wx_dbm[wx_peek] = (int16_t)d; } }
		wx_redraw(0);
	} else if (wx_page == WXP_APRS && !wx_detail) {
		uint16_t s = 0; for (int i = 0; i < nstations; i++) s = (uint16_t)(s * 31 + stations[i].count + (stations[i].flags & ST_WX));
		if (s != sig) { sig = s; wx_redraw(0); }
	}
}
