// THROWAWAY MOCK (simulator only): a home screen in the style of HK6B's RadioFoundry-DM32 screen set: band row (zone, position,
// mode chip), a panel (channel badge, name, seven-segment frequency, talk line), a state pill with a signal meter, per-mode tiles
// (FM, DMR, NXDN, P25, AM) and, during a call, a call card in their place, and a hint line while a frequency is typed. Drawn whole each time (no
// in-place painting: a mock). Switched on with the sim's "hk:1". Not part of any build: included by ui.c only under WAVEX_HK_MOCK.
#define HK_PANEL RGB(16, 26, 38)
#define HK_LINE  RGB(44, 80, 110)
#define HK_AMBER RGB(240, 168, 0)
#define HK_GHOST RGB(48, 34, 4)
#define HK_GREEN RGB(40, 184, 72)
#define HK_RED   RGB(224, 32, 32)
#define HK_CYAN  RGB(37, 201, 255)

static void hk_fit(char *s, const font_t *f, int w) { for (int l = (int)strlen(s); l > 0 && gfx_text_w(f, s) > w; ) s[--l] = 0; }
static void hk_seg(int x, int y, int w, int h, int t, uint8_t on, color_t c)
{
	static const uint8_t dg[10] = { 0x3F, 0x06, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 0x07, 0x7F, 0x6F };
	(void)dg;
	const int hh = h / 2, sv = hh - t - t / 2;
	const int16_t s[7][4] = {
		{ (int16_t)(x + t + 1), (int16_t)y, (int16_t)(w - 2 * t - 2), (int16_t)t },
		{ (int16_t)(x + w - t), (int16_t)(y + t + 1), (int16_t)t, (int16_t)(sv - 2) },
		{ (int16_t)(x + w - t), (int16_t)(y + hh + t / 2 + 2), (int16_t)t, (int16_t)(sv - 2) },
		{ (int16_t)(x + t + 1), (int16_t)(y + h - t), (int16_t)(w - 2 * t - 2), (int16_t)t },
		{ (int16_t)x, (int16_t)(y + hh + t / 2 + 2), (int16_t)t, (int16_t)(sv - 2) },
		{ (int16_t)x, (int16_t)(y + t + 1), (int16_t)t, (int16_t)(sv - 2) },
		{ (int16_t)(x + t + 1), (int16_t)(y + hh - t / 2), (int16_t)(w - 2 * t - 2), (int16_t)t },
	};
	for (int i = 0; i < 7; i++) gfx_fill(s[i][0], s[i][1], s[i][2], s[i][3], (on >> i) & 1u ? c : HK_GHOST);
}
static void hk_freq7(int cx, int y, int dw, int dh, const char *d, color_t c)	// d: six characters, a digit, ' ' or '-'
{
	static const uint8_t dg[10] = { 0x3F, 0x06, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 0x07, 0x7F, 0x6F };
	const int t = dw / 5 > 3 ? dw / 5 : 3, gap = dw / 4, dot = t + 4;
	int x = cx - (6 * dw + 5 * gap + dot) / 2;
	for (int i = 0; i < 6; i++) {
		uint8_t on = d[i] == '-' ? 0x40u : d[i] == ' ' ? 0u : dg[(uint8_t)(d[i] - '0') % 10u];
		hk_seg(x, y, dw, dh, t, on, c);
		x += dw + gap;
		if (i == 2) { gfx_fill(x - gap / 2 - t / 2, y + dh - t, t, t, c); x += dot; }
	}
}
static int hk_chip(const font_t *f, int x, int y, int h, const char *s, color_t fg, color_t bg, int outline)
{
	int w = gfx_text_w(f, s) + 10;
	if (outline) { gfx_round(x, y, w, h, 5, bg, C_BG); gfx_round(x + 1, y + 1, w - 2, h - 2, 4, C_BG, bg); gfx_text(f, x + 5, y + (h - f->h) / 2, s, fg, C_BG); }
	else { gfx_round(x, y, w, h, 5, bg, C_BG); gfx_text(f, x + 5, y + (h - f->h) / 2, s, fg, bg); }
	return w;
}
static void hk_tile(int x, int y, int w, int h, const char *title, const char *value, color_t vc)
{
	char fit[32];
	gfx_round(x, y, w, h, 6, HK_LINE, C_BG); gfx_round(x + 1, y + 1, w - 2, h - 2, 5, HK_PANEL, HK_LINE);
	strncpy(fit, title, 31); fit[31] = 0; hk_fit(fit, &f_tiny, w - 8); gfx_text(&f_tiny, x + 6, y + 2, fit, C_DIM, HK_PANEL);
	const font_t *f = gfx_text_w(&f_small, value) <= w - 10 ? &f_small : &f_tiny;
	strncpy(fit, value, 31); fit[31] = 0; hk_fit(fit, f, w - 10); gfx_text(f, x + 6, y + h - f->h - 1, fit, vc, HK_PANEL);
}
static uint16_t hk_dbg_tone;	// the mock's own tone for pictures (hk:2 T103.5, hk:3 D023N): the sim's channels carry none
static void hk_tone_text(char *out)
{
	uint16_t tn = hk_dbg_tone ? hk_dbg_tone : rv.tx || !rv.tone ? radio_tx_tone() : rv.tone;
	char *p = out;
	if (!tn) { put_s(out, "No tone"); return; }
	if (tn & 0x8000) { *p++ = 'D'; *p++ = (char)('0' + ((tn >> 6) & 7)); *p++ = (char)('0' + ((tn >> 3) & 7)); *p++ = (char)('0' + (tn & 7)); *p++ = tn & 0x4000 ? 'I' : 'N'; *p = 0; }
	else { *p++ = 'T'; put_fix(p, tn, 1); }
}
static color_t hk_mode_col(void) { return rv.am || rv.mode == 0 ? HK_GREEN : rv.mode == 1 ? HK_CYAN : HK_AMBER; }

// a call card in the tiles' place (DMR, P25, NXDN)
static void hk_call_card(int y, int h)
{
	char t[80], *p;
	static const char hx[] = "0123456789ABCDEF";
	gfx_round(2, y, 216, h, 10, HK_GREEN, C_BG); gfx_round(4, y + 2, 212, h - 4, 8, HK_PANEL, HK_GREEN);
	const char *head = "CALL"; char sub[40]; sub[0] = 0; char who[40]; who[0] = 0; char foot[40]; foot[0] = 0; char tg[48]; tg[0] = 0;
	if (rv.mode == 1) {
		head = "DMR CALL";
		p = put_s(tg, rv.group ? "TG " : "Private "); p = put_u(p, rv.tg, 1, ' '); const char *nm = rv.group ? tg_name(rv.tg) : 0; if (nm) { p = put_s(p, "  "); put_s(p, nm); }
		if (dmr_call.emergency) put_s(who, "EMERGENCY"); else { p = who; put_caller(p, rv.src, 1); }
		if (dmr_call.alias[0]) strncpy(sub, dmr_call.alias, 39);
		p = put_s(foot, "TS"); p = put_u(p, rv.ts, 1, '0'); p = put_s(p, "  CC"); put_u(p, rv.cc, 1, '0');
	} else if (rv.mode == 2) {
		head = "P25 CALL";
		if (p25.group) { p = put_s(tg, "TG "); put_tg(p, TGN_P25, p25.tg); } else { p = put_s(tg, "Private "); put_u(p, p25.dst, 1, ' '); }
		if (p25.lc_ok && p25.src) { p = put_s(who, "ID "); put_u(p, p25.src, 1, ' '); } else put_s(who, "Voice");
		p = put_s(foot, "NAC "); for (int i = 8; i >= 0; i -= 4) *p++ = hx[(p25.nac >> i) & 15]; *p = 0;
	} else {
		head = rv.mode == 4 ? "NXDN96 CALL" : "NXDN CALL";
		p = put_s(tg, nxdn.group ? "TG " : "Private "); put_u(p, nxdn.dst, 1, ' ');
		p = put_s(who, "ID "); put_u(p, nxdn.src, 1, ' ');
		p = put_s(foot, "RAN "); put_u(p, nxdn.ran, 1, ' ');
	}
	gfx_text(&f_tiny, 12, y + 6, head, HK_GREEN, HK_PANEL);
	gfx_text_r(&f_tiny, 208, y + 6, foot, C_DIM, HK_PANEL);
	strncpy(t, tg, 79); t[79] = 0; hk_fit(t, &f_small, 196); gfx_text(&f_small, 12, y + 24, t, HK_CYAN, HK_PANEL);
	const font_t *wf = rv.mode == 1 ? &f_med : &f_big;
	strncpy(t, who, 79); t[79] = 0; if (gfx_text_w(wf, t) > 196) wf = &f_med; hk_fit(t, wf, 196); gfx_text(wf, 12, y + 46, t, C_TEXT, HK_PANEL);
	if (sub[0]) { strncpy(t, sub, 79); t[79] = 0; hk_fit(t, &f_small, 196); gfx_text(&f_small, 12, y + h - 25, t, C_DIM, HK_PANEL); }
}

static void hk_draw(void)
{
	char t[80], a[40], *p;
	const int low = toast_ms ? 270 : SAFE_H;	// a message (a toast) has the bottom of the screen for its time: nothing is drawn there then, and the whole screen again after it
	gfx_fill(0, 22, SAFE_W, low - 22, C_BG);
	// band row
	int y = 26, x = SAFE_W - 3;
	if (!radio_is_vfo()) { p = put_u(t, (uint32_t)radio_index() + 1, 1, ' '); p = put_s(p, "/"); put_u(p, (uint32_t)zone_len(radio_zone()), 1, ' '); x -= gfx_text_w(&f_tiny, t) + 10; hk_chip(&f_tiny, x, y, 17, t, HK_CYAN, HK_CYAN, 1); x -= 3; }
	else { p = put_s(t, v_step[settings[SET_STEP].v]); (void)p; x -= gfx_text_w(&f_tiny, t) + 10; hk_chip(&f_tiny, x, y, 17, t, HK_CYAN, HK_CYAN, 1); x -= 3; }
	const char *mw = rv.am ? "AM" : mode_brief(v_mode[rv.mode]);
	x -= gfx_text_w(&f_tiny, mw) + 10; hk_chip(&f_tiny, x, y, 17, mw, RGB(0, 0, 0), hk_mode_col(), 0);
	{ const char *zn = radio_is_vfo() ? "VFO" : zone_name(radio_zone()); const font_t *zf = gfx_text_w(&f_small, zn) <= x - 8 ? &f_small : &f_tiny;
	  strncpy(t, zn, 40); t[40] = 0; hk_fit(t, zf, x - 8); gfx_text(zf, 3, y + (17 - zf->h) / 2, t, radio_is_vfo() ? HK_AMBER : HK_CYAN, C_BG); }
	// the panel
	y = 48;
	gfx_round(2, y, 216, 104, 10, HK_LINE, C_BG); gfx_round(3, y + 1, 214, 102, 9, HK_PANEL, HK_LINE);
	{ int bx = 10;
	  if (!radio_is_vfo()) { put_u(t, rv.ch, 3, '0'); bx += hk_chip(&f_tiny, bx, y + 7, 17, t, RGB(0, 0, 0), HK_AMBER, 0) + 6; }
	  int sw = 0;
	  if (rv.dual) { const char *sl = (side_b_now() ^ (rv.dual == 2)) ? "B" : "A"; sw = hk_chip(&f_tiny, 218 - 8 - gfx_text_w(&f_tiny, sl) - 10, y + 7, 17, sl, RGB(0, 0, 0), rv.dual == 2 ? C_ORANGE : HK_CYAN, 0) + 6; }
	  strncpy(t, rv.tx ? (rv.vox ? "VOX TX" : "TX") : rv.ch ? rv.name : "VFO", 40); t[40] = 0; hk_fit(t, &f_med, 214 - bx - sw);
	  gfx_text(&f_med, bx, y + 4, t, rv.tx ? HK_RED : C_TEXT, HK_PANEL); }
	char d[8];
	if (chn_entry[0]) {	// typing a channel number: "CH" small, the digits big, as on the classic home screen
		gfx_text(&f_small, 12, y + 34 + 19, "CH", C_DIM, HK_PANEL);
		gfx_text(&f_freq, 44, y + 34, chn_entry, HK_CYAN, HK_PANEL);
	} else {
	if (entry[0]) { int n = (int)strlen(entry); for (int i = 0; i < 6; i++) d[i] = i < n ? entry[i] : '-'; }
	else { uint32_t khz = (rv.tx ? (rv.tx_hz ? rv.tx_hz : rv.hz) : rv.hz) / 1000u; for (int i = 5; i >= 0; i--) { d[i] = (char)('0' + khz % 10u); khz /= 10u; } if (d[0] == '0') d[0] = ' '; }
	d[6] = 0;
	hk_freq7(SAFE_W / 2 - 12, y + 34, 24, 40, d, rv.tx ? HK_RED : HK_AMBER);
	gfx_text(&f_tiny, 214 - gfx_text_w(&f_tiny, "MHz"), y + 34 + 40 - 15, "MHz", C_DIM, HK_PANEL);
	}
	// the line under the digits: the talk target for digital modes, the TX side for a split FM channel
	if (rv.mode == 1 || rv.mode == 2 || rv.mode == 3 || rv.mode == 4) {
		if (rv.mode == 1) { int grp = rv.rx ? rv.group : radio_dmr_group(); p = put_s(t, grp ? "TG " : "Private "); p = put_u(p, rv.tg, 1, ' '); const char *nm = grp ? tg_name(rv.tg) : chans_tg_name(CT_PRIV, rv.tg); if (nm) { p = put_s(p, "  "); put_s(p, nm); } }
		else if (rv.mode == 2) { p = put_s(t, "TG "); put_tg(p, TGN_P25, radio_p25_tx_tg()); }
		else put_s(t, "NXDN talk group");
		hk_fit(t, &f_small, 196); gfx_text(&f_small, 10, y + 80, t, HK_CYAN, HK_PANEL);
	} else if (rv.tx_hz && rv.tx_hz != rv.hz && !rv.tx) { p = put_s(t, "TX "); put_freq(p, rv.tx_hz, 4); gfx_text(&f_small, 10, y + 80, t, C_DIM, HK_PANEL); }
	// the state pill and the signal meter
	y = 157;
	{ const char *st; color_t bg, fg = RGB(0, 0, 0);
	  if (rv.tx) { st = "TALKING"; bg = HK_RED; fg = C_WHITE; } else if (rv.rx) { st = "RECEIVING"; bg = HK_GREEN; } else if (rv.scan) { st = "SCANNING"; bg = HK_CYAN; } else if (rv.dual == 1) { st = "DUAL"; bg = HK_CYAN; }
	  else if (radio_monitoring()) { st = "MONITOR"; bg = HK_AMBER; } else { st = "LISTENING"; bg = HK_LINE; fg = C_WHITE; }
	  gfx_round(2, y, 100, 25, 12, bg, C_BG); gfx_text_c(&f_small, 52, y + 3, st, fg, bg); }
	{ const int seg = 12, mx = 108, sw = (SAFE_W - 2 - mx) / seg;
	  int lit = rv.tx ? 0 : rv.level * seg / 15; if (lit > seg) lit = seg;
	  for (int i = 0; i < seg; i++) gfx_fill(mx + i * sw, y + 1, sw - 2, 9, i >= lit ? HK_PANEL : i < 7 ? HK_GREEN : i < 10 ? HK_AMBER : HK_RED);
	  if (rv.tx) { p = put_u(t, radio_tx_seconds(), 1, ' '); put_s(p, " s"); } else { p = put_s(t, "S"); put_u(p, (uint32_t)(rv.level > 9 ? 9 : rv.level), 1, '0'); }
	  gfx_text_r(&f_tiny, SAFE_W - 3, y + 10, t, rv.tx ? HK_RED : C_WHITE, C_BG);
	  gfx_text(&f_tiny, mx, y + 10, rv.tx ? "TX" : "SIGNAL", C_DIM, C_BG); }
	// the tiles, or the call card
	y = 187;
	const int tw = (SAFE_W - 4 - 3) / 2, th = f_tiny.h + f_small.h + 3, x1 = 2, x2 = 2 + tw + 3;
	const int n1 = (SAFE_W - 4 - 6) * 3 / 10, n3 = SAFE_W - 4 - 6 - 2 * n1, nx2 = 2 + n1 + 3, nx3 = nx2 + n1 + 3;
	const char *pwr = v_pow[settings[SET_POWER].v];
	if (rv.rx && (rv.mode == 1 || rv.mode == 2 || rv.mode == 3 || rv.mode == 4)) hk_call_card(y, toast_ms ? 80 : 98);
	else if (rv.am) { hk_tile(x1, y, tw, th, "RECEIVER", "AM", C_TEXT); p = put_u(a, (uint32_t)radio_sq_now(), 1, '0'); hk_tile(x2, y, tw, th, "SQUELCH", a, C_TEXT); }
	else if (rv.mode == 1) {
		p = put_s(a, "TS"); put_u(p, rv.ts, 1, '0'); hk_tile(x1, y, n1, th, "SLOT", a, C_TEXT);
		p = put_s(a, "CC"); put_u(p, rv.cc, 1, '0'); hk_tile(nx2, y, n1, th, "COLOR", a, C_TEXT);
		hk_tile(nx3, y, n3, th, "POWER", pwr, C_TEXT);
	} else if (rv.mode == 3 || rv.mode == 4) {
		put_u(a, nxdn.ran, 1, ' '); hk_tile(x1, y, n1, th, "RAN", a, C_TEXT);
		hk_tile(nx2, y, n1, th, "RATE", rv.mode == 4 ? "9600" : "4800", C_TEXT);
		hk_tile(nx3, y, n3, th, "POWER", pwr, C_TEXT);
	} else if (rv.mode == 2) {
		static const char hx[] = "0123456789ABCDEF"; uint16_t nac = radio_p25_tx_nac(); p = a; for (int i = 8; i >= 0; i -= 4) *p++ = hx[(nac >> i) & 15]; *p = 0;
		hk_tile(x1, y, tw, th, "NAC", a, C_TEXT); hk_tile(x2, y, tw, th, "POWER", pwr, C_TEXT);
	} else {
		hk_tone_text(a); hk_tile(x1, y, tw, th, "TONE", a, C_TEXT);
		hk_tile(x2, y, tw, th, "WIDTH", rv.wide ? "25 kHz" : "12.5 kHz", C_TEXT);
		y += th + 3;
		hk_tile(x1, y, tw, th, "POWER", pwr, C_TEXT); put_u(a, (uint32_t)radio_sq_now(), 1, '0'); hk_tile(x2, y, tw, th, "SQUELCH", a, C_TEXT);
	}
	// the hint line (the classic home has none: this is where WaveX's keys would be named)
	if (toast_ms) return;
	if (rv.dual) {	// dual watch: the other side as a tile where the hint line is (the side on the screen carries its letter, top right of the panel)
		int oth_b = (side_b_now() ^ (rv.dual == 2)) == 0;	// the other side is B
		p = put_s(t, rv.b_name[0] ? rv.b_name : "-"); p = put_s(p, "  "); p = put_freq(p, rv.b_hz, 4);
		hk_fit(t, &f_small, SAFE_W - 4 - 12);
		hk_tile(2, 270, SAFE_W - 4, th, oth_b ? "SIDE B" : "SIDE A", t, rv.dual == 2 ? C_ORANGE : HK_CYAN);
	} else
	if (entry[0] || chn_entry[0]) gfx_text_c(&f_tiny, SAFE_W / 2, 292, entry[0] ? "OK: tune   *: channel   BACK: erase" : "OK: go   *: MHz   BACK: erase", C_DIM, C_BG);	// only while a frequency is typed: no standing hint line, since what P1 and P2 do is the radio's own setting
}
