// THROWAWAY MOCK (simulator only): a home screen in the style of HK6B's RadioFoundry-DM32 screen set: band row (zone, position,
// mode chip), a panel (channel badge, name, seven-segment frequency, talk line), a state pill with a signal meter, per-mode tiles
// (FM, DMR, NXDN, P25, AM) and, during a call, a call card in their place, and a hint line while a frequency is typed. Drawn by parts (see hk_draw).
// Switched on with the sim's "hk:1". Not part of any build: included by ui.c only under WAVEX_HK_MOCK.
#define HK_PANEL RGB(16, 26, 38)
#define HK_LINE  RGB(44, 80, 110)
#define HK_AMBER RGB(240, 168, 0)
#define HK_GHOST RGB(48, 34, 4)
#define HK_GREEN RGB(40, 184, 72)
#define HK_RED   RGB(224, 32, 32)
#define HK_CYAN  RGB(37, 201, 255)

static void hk_fit(char *s, const font_t *f, int w) { for (int l = (int)strlen(s); l > 0 && gfx_text_w(f, s) > w; ) s[--l] = 0; }
// (the drawing of the pieces is home_app.c / src/rust/home.rs, parts 10 to 13; what they show and when is decided here)
static void hk_freq7(int cx, int y, int dw, int dh, const char *d, color_t c)	// d: six characters, a digit, ' ' or '-'
{
	mod_home_t m; home_fill(&m, 10);
	strncpy(m.s1, d, 7); m.v[0] = cx; m.v[1] = y; m.v[2] = dw; m.v[3] = dh; m.c[0] = c; m.c[1] = HK_GHOST;
	homescr_draw(&m);
}
static int hk_chip(const font_t *f, int x, int y, int h, const char *s, color_t fg, color_t bg, int outline)	// (f is always the tiny font)
{
	(void)f;
	mod_home_t m; home_fill(&m, 11);
	strncpy(m.s1, s, 15); m.v[0] = x; m.v[1] = y; m.v[2] = h; m.v[3] = outline; m.v[8] = f_tiny.h; m.c[0] = fg; m.c[1] = bg; m.c[2] = C_BG;
	return homescr_draw(&m);
}
static void hk_tile(int x, int y, int w, int h, const char *title, const char *value, color_t vc)
{
	mod_home_t m; home_fill(&m, 12);
	strncpy(m.s1, title, 31); strncpy(m.s2, value, 31); m.v[0] = x; m.v[1] = y; m.v[2] = w; m.v[3] = h; m.v[8] = f_tiny.h; m.v[9] = f_small.h;
	m.c[0] = vc; m.c[1] = HK_LINE; m.c[2] = HK_PANEL; m.c[3] = C_DIM; m.c[4] = C_BG;
	homescr_draw(&m);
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
static const char *hk_mode_label(void) { return rv.am ? "AM" : mode_brief(mode_name(rv.mode)); }	// the mode chip (rv.mode counts FM, DMR, P25, NXDN: mode_name, not the VFO Mode row's list, which has NXDN before P25)
const char *ui_hk_mode_label(void) { return hk_mode_label(); }	// tests
static color_t hk_mode_col(void) { return rv.am || rv.mode == 0 ? HK_GREEN : rv.mode == 1 ? HK_CYAN : HK_AMBER; }

// a call card in the tiles' place (DMR, P25, NXDN)
static void hk_call_card(int y, int h)
{
	char *p;
	static const char hx[] = "0123456789ABCDEF";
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
	mod_home_t m; home_fill(&m, 13);
	strncpy(m.s1, head, 15); strncpy(m.s2, foot, 39); strncpy(m.line[0], tg, 47); strncpy(m.line[1], who, 39); strncpy(m.line[2], sub, 39);
	m.v[0] = y; m.v[1] = h; m.v[2] = rv.mode == 1;	// (DMR's caller in the medium type, the others in the big one)
	m.c[0] = HK_GREEN; m.c[1] = HK_PANEL; m.c[2] = HK_CYAN; m.c[3] = C_TEXT; m.c[4] = C_DIM; m.c[5] = C_BG;
	homescr_draw(&m);
}

// Redrawn by parts (2026-12-18): each part is painted again only when what it shows has changed, and the signal meter on
// its own (home_meter: it changes many times a second while scanning or receiving). Drawn whole, every level change and
// every scan step cleared and repainted the whole screen: it flickered (as upstream #74 was about), and on the radio the
// keys were read too rarely to stop a scan with #. hk_force: the next drawing is whole (home_draw has just cleared it).
static int hk_force = 1;
static uint32_t hk_key[3];	// the band row's name, the panel's name, the lower part (tiles or call card, and what is under them)
static uint32_t hk_h(uint32_t h, const void *v, uint32_t n) { const uint8_t *b = (const uint8_t *)v; while (n--) { h ^= *b++; h *= 16777619u; } return h; }
static uint32_t hk_hs(uint32_t h, const char *s) { return hk_h(h, s, (uint32_t)strlen(s) + 1u); }
#define HK_HV(h, v) do { __typeof__(v) hk_v_ = (v); (h) = hk_h((h), &hk_v_, (uint32_t)sizeof hk_v_); } while (0)
static int hk_part(int i, uint32_t key, int all) { if (!all && hk_key[i] == key) return 0; hk_key[i] = key; return 1; }
// the state pill and the signal meter: segments and the S figure painted in place (nothing cleared first)
static void hk_meter(int all)
{
	static uint32_t pill_key; static int lab_w, sig_tx = -1;
	char t[16], *p; const int y = 157;
	const char *st; color_t bg, fg = RGB(0, 0, 0);
	if (rv.tx) { st = "TALKING"; bg = HK_RED; fg = C_WHITE; } else if (rv.rx) { st = "RECEIVING"; bg = HK_GREEN; } else if (rv.scan) { st = "SCANNING"; bg = HK_CYAN; } else if (rv.dual == 1) { st = "DUAL"; bg = HK_CYAN; }
	else if (radio_monitoring()) { st = "MONITOR"; bg = HK_AMBER; } else { st = "LISTENING"; bg = HK_LINE; fg = C_WHITE; }
	uint32_t k = hk_hs(2166136261u, st);
	if (all || k != pill_key) { pill_key = k; gfx_round(2, y, 100, 25, 12, bg, C_BG); gfx_text_c(&f_small, 52, y + 3, st, fg, bg); }
	const int seg = 12, mx = 108, sw = (SAFE_W - 2 - mx) / seg;
	int lit = rv.tx ? 0 : rv.level * seg / 15; if (lit > seg) lit = seg;
	if (rv.tx) pk_lv = 0; else if (rv.level >= pk_lv) { pk_lv = (int8_t)rv.level; pk_ms = 0; }	// 1.8 (PR #218): the peak held for 2 s
	int pks = pk_lv * seg / 15 - 1;
	for (int i = 0; i < seg; i++) gfx_fill(mx + i * sw, y + 1, sw - 2, 9, i >= lit && i != pks ? HK_PANEL : i < 7 ? HK_GREEN : i < 10 ? HK_AMBER : HK_RED);
	if (rv.tx) { p = put_u(t, radio_tx_seconds(), 1, ' '); put_s(p, " s"); } else { p = put_s(t, "S"); put_u(p, (uint32_t)(rv.level > 9 ? 9 : rv.level), 1, '0'); }
	int w = gfx_text_w(&f_tiny, t);
	if (!all && w < lab_w) gfx_fill(SAFE_W - 3 - lab_w, y + 10, lab_w - w, f_tiny.h, C_BG);	// only what the shorter figure leaves
	lab_w = w;
	gfx_text_r(&f_tiny, SAFE_W - 3, y + 10, t, rv.tx ? HK_RED : C_WHITE, C_BG);
	if (all || sig_tx != (int)rv.tx) {
		if (!all) gfx_fill(mx, y + 10, gfx_text_w(&f_tiny, "SIGNAL"), f_tiny.h, C_BG);
		sig_tx = rv.tx; gfx_text(&f_tiny, mx, y + 10, rv.tx ? "TX" : "SIGNAL", C_DIM, C_BG);
	}
}
static void hk_draw(void)
{
	char t[80], a[40], *p;
	const int low = toast_ms ? 270 : SAFE_H;	// a message (a toast) has the bottom of the screen for its time: nothing is drawn there then, and the whole screen again after it
	const int all = hk_force; hk_force = 0;
	uint32_t k;
	// band row: the zone's name on the left, the position and mode chips on the right. The chips are painted again only
	// when they change; the name over its own background, then only what it leaves cleared (no blink)
	{ static uint32_t chip_key; static int chip_x = SAFE_W, name_font;
	  const int y = 26;
	  char pos[24];
	  if (!radio_is_vfo()) { p = put_u(pos, (uint32_t)radio_index() + 1, 1, ' '); p = put_s(p, "/"); put_u(p, (uint32_t)zone_len(radio_zone()), 1, ' '); }
	  else { p = put_s(pos, v_step[settings[SET_STEP].v]); (void)p; }
	  const char *mw = hk_mode_label();
	  const char *zn = radio_is_vfo() ? "VFO" : zone_name(radio_zone());
	  const int x = SAFE_W - 3 - (gfx_text_w(&f_tiny, pos) + 10) - 3 - (gfx_text_w(&f_tiny, mw) + 10);	// where the chips start
	  k = hk_hs(hk_hs(2166136261u, pos), mw); HK_HV(k, hk_mode_col());
	  if (all || k != chip_key) {
		if (!all && x > chip_x) gfx_fill(chip_x, y, x - chip_x, 17, C_BG);	// narrower chips: what the old ones covered
		chip_key = k; chip_x = x;
		int cx = SAFE_W - 3 - (gfx_text_w(&f_tiny, pos) + 10); hk_chip(&f_tiny, cx, y, 17, pos, HK_CYAN, HK_CYAN, 1);
		if (!all) gfx_fill(cx - 3, y, 3, 17, C_BG);	// the gap between the chips (an old chip's edge may be there)
		hk_chip(&f_tiny, x, y, 17, mw, RGB(0, 0, 0), hk_mode_col(), 0);
	  }
	  const font_t *zf = gfx_text_w(&f_small, zn) <= x - 8 ? &f_small : &f_tiny;
	  strncpy(t, zn, 40); t[40] = 0; hk_fit(t, zf, x - 8);
	  k = hk_hs(2166136261u, t); HK_HV(k, radio_is_vfo()); HK_HV(k, x); HK_HV(k, zf == &f_small);
	  if (hk_part(0, k, all)) {
		if (!all && name_font != (zf == &f_small)) gfx_fill(0, y, x - 1, 17, C_BG);	// another size: its lines fall elsewhere
		name_font = zf == &f_small;
		int ty = y + (17 - zf->h) / 2, w = gfx_text_w(zf, t);
		gfx_text(zf, 3, ty, t, radio_is_vfo() ? HK_AMBER : HK_CYAN, C_BG);
		if (!all && 3 + w < x - 1) gfx_fill(3 + w, ty, x - 1 - (3 + w), zf->h, C_BG);
	  } }
	// the panel: its frame once (a whole drawing), then each line in place
	{ const int y = 48;
	  static uint32_t top_key, line_key; static int digits_kind = -1;
	  char badge[8] = "", side[2] = "", name[48], d[8], line[80]; color_t line_c = HK_CYAN;
	  if (!radio_is_vfo()) put_u(badge, rv.ch, 3, '0');
	  if (rv.dual) { side[0] = (side_b_now() ^ (rv.dual == 2)) ? 'B' : 'A'; side[1] = 0; }
	  strncpy(name, rv.tx ? (pttb_hold ? (side_b_now() ? "TX A" : "TX B") : rv.vox ? "VOX TX" : "TX") : rv.ch ? rv.name : "VFO", 40); name[40] = 0;
	  if (entry[0]) { int n = (int)strlen(entry); for (int i = 0; i < 6; i++) d[i] = i < n ? entry[i] : '-'; }
	  else { uint32_t khz = (rv.tx ? (rv.tx_hz ? rv.tx_hz : rv.hz) : rv.hz) / 1000u; for (int i = 5; i >= 0; i--) { d[i] = (char)('0' + khz % 10u); khz /= 10u; } if (d[0] == '0') d[0] = ' '; }
	  d[6] = 0;
	  line[0] = 0;	// the line under the digits: the talk target for digital modes, the TX side for a split FM channel
	  if (rv.mode == 1 || rv.mode == 2 || rv.mode == 3 || rv.mode == 4) {
		if (rv.mode == 1) { int grp = rv.rx ? rv.group : radio_dst_group(); p = put_s(line, grp ? "TG " : "Private "); p = put_u(p, rv.tg, 1, ' '); const char *nm = tg_name(rv.tg); if (nm) { p = put_s(p, "  "); p = put_s(p, nm); } put_s(p, cy_pos()); }
		else if (rv.mode == 2) { p = put_s(line, "TG "); p = put_tg(p, TGN_P25, radio_p25_tg_now()); put_s(p, cy_pos()); }
		else put_s(line, "NXDN talk group");
		hk_fit(line, &f_small, 196);
	  } else if (rv.tx_hz && rv.tx_hz != rv.hz && !rv.tx) { p = put_s(line, "TX "); put_freq(p, rv.tx_hz, 4); line_c = C_DIM; }
	  if (all) { gfx_round(2, y, 216, 104, 10, HK_LINE, C_BG); gfx_round(3, y + 1, 214, 102, 9, HK_PANEL, HK_LINE); }
	  // the top line: the channel's badge, the side's letter (dual watch) and the name
	  int bx = 10, sw = 0;
	  if (badge[0]) bx += gfx_text_w(&f_tiny, badge) + 10 + 6;
	  if (side[0]) sw = gfx_text_w(&f_tiny, side) + 10 + 6;
	  hk_fit(name, &f_med, 214 - bx - sw);
	  k = hk_hs(hk_hs(2166136261u, badge), side); HK_HV(k, rv.dual); HK_HV(k, bx); HK_HV(k, sw);
	  int top = all || k != top_key;
	  if (top) {
		if (!all) gfx_fill(8, y + 4, 214 - 8, f_med.h > 17 ? f_med.h : 17, HK_PANEL);	// chips come or go: the line again
		top_key = k;
		if (badge[0]) hk_chip(&f_tiny, 10, y + 7, 17, badge, RGB(0, 0, 0), HK_AMBER, 0);
		if (side[0]) hk_chip(&f_tiny, 218 - 8 - gfx_text_w(&f_tiny, side) - 10, y + 7, 17, side, RGB(0, 0, 0), rv.dual == 2 ? C_ORANGE : HK_CYAN, 0);
	  }
	  k = hk_hs(2166136261u, name); HK_HV(k, rv.tx); HK_HV(k, bx);
	  if (hk_part(1, k, top)) {
		int w = gfx_text_w(&f_med, name), end = 214 - sw;
		gfx_text(&f_med, bx, y + 4, name, rv.tx ? HK_RED : C_TEXT, HK_PANEL);
		if (!top && bx + w < end) gfx_fill(bx + w, y + 4, end - (bx + w), f_med.h, HK_PANEL);
	  }
	  // the digits: the seven segments paint each segment, lit or ghost, over itself; the typed channel number in its own font
	  int kind = chn_entry[0] ? 1 : 0;
	  if (!all && kind != digits_kind) gfx_fill(4, y + 34, 214 - 4, 40, HK_PANEL);	// (to 214: the frame's round corners are past it)
	  if (kind) {
		int w = gfx_text_w(&f_freq, chn_entry);
		gfx_text(&f_small, 12, y + 34 + 19, "CH", C_DIM, HK_PANEL);
		gfx_text(&f_freq, 44, y + 34, chn_entry, HK_CYAN, HK_PANEL);
		if (44 + w < 214) gfx_fill(44 + w, y + 34, 214 - (44 + w), f_freq.h, HK_PANEL);	// a digit taken back
	  } else {
		hk_freq7(SAFE_W / 2 - 12, y + 34, 24, 40, d, rv.tx ? HK_RED : HK_AMBER);
		gfx_text(&f_tiny, 214 - gfx_text_w(&f_tiny, "MHz"), y + 34 + 40 - 15, "MHz", C_DIM, HK_PANEL);	// over the last digit's edge, as before
	  }
	  digits_kind = kind;
	  // the line under the digits
	  k = hk_hs(2166136261u, line); HK_HV(k, line_c);
	  if (all || k != line_key) {
		int w = line[0] ? gfx_text_w(&f_small, line) : 0;
		line_key = k;
		if (line[0]) gfx_text(&f_small, 10, y + 80, line, line_c, HK_PANEL);
		if (!all && 10 + w < 214) gfx_fill(10 + w, y + 80, 214 - (10 + w), f_small.h, HK_PANEL);
	  } }
	hk_meter(all);
	// the tiles, or the call card, and under them the other side (dual watch) or the hint line
	{ int y = 187;
	  const int tw = (SAFE_W - 4 - 3) / 2, th = f_tiny.h + f_small.h + 3, x1 = 2, x2 = 2 + tw + 3;
	  const int n1 = (SAFE_W - 4 - 6) * 3 / 10, n3 = SAFE_W - 4 - 6 - 2 * n1, nx2 = 2 + n1 + 3, nx3 = nx2 + n1 + 3;
	  const char *pwr = v_pow[settings[SET_POWER].v];
	  const int card = rv.rx && (rv.mode == 1 || rv.mode == 2 || rv.mode == 3 || rv.mode == 4);
	  k = 2166136261u; HK_HV(k, card); HK_HV(k, (card || rv.dual) && toast_ms); HK_HV(k, rv.am); HK_HV(k, rv.mode); k = hk_hs(k, pwr);	// a message changes only the call card's height and covers the other side's tile
	  if (card) {
		HK_HV(k, rv.group); HK_HV(k, rv.tg); HK_HV(k, rv.src); HK_HV(k, rv.ts); HK_HV(k, rv.cc); HK_HV(k, dmr_call.emergency); k = hk_hs(k, dmr_call.alias);
		HK_HV(k, p25.group); HK_HV(k, p25.tg); HK_HV(k, p25.dst); HK_HV(k, p25.lc_ok); HK_HV(k, p25.src); HK_HV(k, p25.nac);
		HK_HV(k, nxdn.group); HK_HV(k, nxdn.dst); HK_HV(k, nxdn.src); HK_HV(k, nxdn.ran);
	  } else if (rv.am) HK_HV(k, radio_sq_now());	// only what this mode's tiles show (FM channels carry a colour code too)
	  else if (rv.mode == 1) { HK_HV(k, rv.ts); HK_HV(k, rv.cc); HK_HV(k, radio_quick_tscc_active()); }
	  else if (rv.mode == 3 || rv.mode == 4) { HK_HV(k, nxdn.ran); HK_HV(k, radio_quick_ran_get()); }
	  else if (rv.mode == 2) HK_HV(k, radio_p25_nac_now());
	  else { hk_tone_text(a); k = hk_hs(k, a); HK_HV(k, rv.wide); HK_HV(k, radio_sq_now()); }
	  HK_HV(k, rv.dual); HK_HV(k, entry[0] != 0); HK_HV(k, chn_entry[0] != 0);
	  if (rv.dual) { HK_HV(k, side_b_now()); k = hk_hs(k, rv.b_name); HK_HV(k, rv.b_hz); }
	  if (hk_part(2, k, all)) {
		if (!all) gfx_fill(0, y, SAFE_W, low - y, C_BG);
		if (card) hk_call_card(y, toast_ms ? 80 : 98);
		else if (rv.am) { hk_tile(x1, y, tw, th, "RECEIVER", "AM", C_TEXT); p = put_u(a, (uint32_t)radio_sq_now(), 1, '0'); hk_tile(x2, y, tw, th, "SQUELCH", a, C_TEXT); }
		else if (rv.mode == 1) {
			p = put_s(a, "TS"); p = put_u(p, rv.ts, 1, '0'); if (radio_quick_tscc_active()) { *p++ = '*'; *p = 0; } hk_tile(x1, y, n1, th, "SLOT", a, C_TEXT);
			p = put_s(a, "CC"); p = put_u(p, rv.cc, 1, '0'); if (radio_quick_tscc_active()) { *p++ = '*'; *p = 0; } hk_tile(nx2, y, n1, th, "COLOR", a, C_TEXT);
			hk_tile(nx3, y, n3, th, "POWER", pwr, C_TEXT);
		} else if (rv.mode == 3 || rv.mode == 4) {
			p = put_u(a, nxdn.ran, 1, ' '); if (radio_quick_ran_get() >= 0) { *p++ = '*'; *p = 0; } hk_tile(x1, y, n1, th, "RAN", a, C_TEXT);
			hk_tile(nx2, y, n1, th, "RATE", rv.mode == 4 ? "9600" : "4800", C_TEXT);
			hk_tile(nx3, y, n3, th, "POWER", pwr, C_TEXT);
		} else if (rv.mode == 2) {
			static const char hx[] = "0123456789ABCDEF"; uint16_t nac = radio_p25_nac_now(); p = a; for (int i = 8; i >= 0; i -= 4) *p++ = hx[(nac >> i) & 15]; *p = 0;
			hk_tile(x1, y, tw, th, "NAC", a, C_TEXT); hk_tile(x2, y, tw, th, "POWER", pwr, C_TEXT);
		} else {
			hk_tone_text(a); hk_tile(x1, y, tw, th, "TONE", a, C_TEXT);
			hk_tile(x2, y, tw, th, "WIDTH", rv.wide ? "25 kHz" : "12.5 kHz", C_TEXT);
			y += th + 3;
			hk_tile(x1, y, tw, th, "POWER", pwr, C_TEXT); put_u(a, (uint32_t)radio_sq_now(), 1, '0'); hk_tile(x2, y, tw, th, "SQUELCH", a, C_TEXT);
		}
		if (toast_ms) return;
		if (rv.dual) {	// dual watch: the other side as a tile where the hint line is (the side on the screen carries its letter, top right of the panel)
			int oth_b = (side_b_now() ^ (rv.dual == 2)) == 0;	// the other side is B
			p = put_s(t, rv.b_name[0] ? rv.b_name : "-"); p = put_s(p, "  "); p = put_freq(p, rv.b_hz, 4);
			hk_fit(t, &f_small, SAFE_W - 4 - 12);
			hk_tile(2, 270, SAFE_W - 4, th, oth_b ? "SIDE B" : "SIDE A", t, rv.dual == 2 ? C_ORANGE : HK_CYAN);
		} else
		if (entry[0] || chn_entry[0]) gfx_text_c(&f_tiny, SAFE_W / 2, 292, entry[0] ? "OK: tune   *: channel   BACK: erase" : "OK: go   *: MHz   BACK: erase", C_DIM, C_BG);	// only while a frequency is typed: no standing hint line, since what P1 and P2 do is the radio's own setting
	  } }
}
