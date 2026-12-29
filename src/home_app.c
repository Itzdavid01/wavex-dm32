// SPDX-License-Identifier: GPL-3.0-or-later
// WaveX DM-32: the classic home screen's parts, the C twin of src/rust/home.rs: the name line, the frequency, the row of pills, the S-meter, the line under
// it and the zone card. ui.c decides what they say (the strings, the colours, which state is shown: homescr_get in ui.c); this lays them out and paints them,
// each one in place and never cleared first (issue #74). "make HOME=c" builds this one; tests/home_app_test.sh compares the two.
#include <stdint.h>
#include <string.h>
#include "mod.h"
#include "ui.h"
#include "icons.h"

#define NAME_Y 36
#define FREQ_Y 58
#define CHIP_Y 114
#define METER_Y 150
#define INFO_Y 170
#define B_Y 202
#define G_Y 274
#define CARD_X 4
#define CARD_W 212

static void name(const mod_home_t *m)
{
	char t[80]; strcpy(t, m->s1);
	const font_t *f = mod_med; int dy = 0;
	if (gfx_text_w(f, t) > 178) { f = mod_small; dy = 3; mod_fit_dots(f, t, 178); }
	const char *tn = m->s2, *sh = m->s3;
	int tw = tn[0] ? gfx_text_w(mod_small, tn) : 0, sw = sh[0] ? gfx_text_w(mod_med, sh) + 6 : 0;
	gfx_item_t it[3] = { { f, 14, (int16_t)(NAME_Y + dy), m->c[0], t }, { mod_small, (int16_t)(186 - tw), NAME_Y + 4, m->c[3], tn }, { mod_med, (int16_t)(186 - tw - sw), NAME_Y, m->c[1], sh } };
	int room = f == mod_med && 14 + gfx_text_w(f, t) + 8 <= 186 - tw - sw;
	gfx_text_panel(14, NAME_Y, 180, 22, m->c[4], it, room ? (sh[0] ? 3 : tn[0] ? 2 : 1) : 1);
	gfx_round(194, NAME_Y + 5, 12, 12, 6, m->c[2], m->c[4]);
}
static void freq(const mod_home_t *m)
{
	if (m->big) {
		int x = 44 + gfx_text_w(mod_freq, m->s1);
		gfx_item_t it[3] = { { mod_small, 12, FREQ_Y + 18, m->c[2], "CH" }, { mod_freq, 44, FREQ_Y, m->c[1], m->s1 }, { mod_tiny, (int16_t)(x + 8), FREQ_Y + 21, m->c[2], "OK: go  *: MHz" } };
		gfx_text_panel(10, FREQ_Y, 206, 46, m->c[3], it, 3);
		return;
	}
	const char *sub = m->s2;
	int x = 12 + gfx_text_w(mod_freq, m->s1);
	gfx_item_t it[2] = { { mod_freq, 12, FREQ_Y, m->c[0], m->s1 }, sub[0] ? (gfx_item_t){ mod_small, (int16_t)(x + 2), FREQ_Y + 18, m->c[0], sub } : (gfx_item_t){ mod_small, (int16_t)(x + 5), FREQ_Y + 18, m->c[2], "MHz" } };
	gfx_text_panel(10, FREQ_Y, 206, 46, m->c[3], it, x + 5 + gfx_text_w(mod_small, sub[0] ? sub : "MHz") <= 214 ? 2 : 1);
}
static const char *mode_brief(const char *s) { return !strcmp(s, "NXDN96") ? "NX96" : !strcmp(s, "D-STAR") ? "DSTAR" : s; }
static int pill_w(const font_t *f, const char *s, int pad) { int w = gfx_text_w(f, s) + 2 * pad; return w < 28 ? 28 : w; }
static int pill_at(const mod_home_t *m, int x, const char *s, color_t c, color_t ink, const font_t *f, int pad)
{
	int w = pill_w(f, s, pad);
	gfx_item_t it = { f, (int16_t)(x + (w - gfx_text_w(f, s)) / 2), (int16_t)(CHIP_Y + (f == mod_pill ? 4 : 5)), ink, s };
	gfx_text_round(x, CHIP_Y, w, 28, 14, c, m->c[5], &it, 1);
	return x + w;
}
static void pills(const mod_home_t *m)
{
	static const struct { uint8_t small, mode_small, pad, gap, brief; } lay[] = {
		{ 0, 0, 8, 5, 0 }, { 0, 0, 6, 4, 0 }, { 0, 1, 6, 4, 0 }, { 1, 1, 5, 4, 0 }, { 1, 1, 4, 3, 0 }, { 1, 1, 4, 3, 1 } };
	enum { NLAY = sizeof lay / sizeof lay[0], RIGHT = 210 };
	int k = 0;
	const char *t[4];
	for (; k < NLAY; k++) {
		t[0] = m->lab[0]; t[1] = m->lab[1]; t[2] = lay[k].brief ? m->sq2 : m->lab[2]; t[3] = lay[k].brief ? mode_brief(m->lab[3]) : m->lab[3];
		int x = 12;
		for (int i = 0; i < 4; i++) x += pill_w(lay[k].small || (i == 3 && lay[k].mode_small) ? mod_small : mod_pill, t[i], lay[k].pad) + (i < 3 ? lay[k].gap : 0);
		if (x <= RIGHT) break;
	}
	if (k == NLAY) k = NLAY - 1;
	int x = 12;
	gfx_fill(10, CHIP_Y, 2, 28, m->c[5]);
	for (int i = 0; i < 4; i++) { x = pill_at(m, x, t[i], m->col[i], m->ink[i], lay[k].small || (i == 3 && lay[k].mode_small) ? mod_small : mod_pill, lay[k].pad); gfx_fill(x, CHIP_Y, lay[k].gap, 28, m->c[5]); x += lay[k].gap; }
	const font_t *fd = lay[k].small ? mod_small : mod_pill;
	if (m->dual && x + pill_w(fd, "DW", lay[k].pad) <= RIGHT) x = pill_at(m, x, "DW", m->c[4], m->ink[4], fd, lay[k].pad);
	if (x < 214) gfx_fill(x, CHIP_Y, 214 - x, 28, m->c[5]);
}
static const color_t s_col[15] = {
	RGB(0x4F, 0xC3, 0xE0), RGB(0x52, 0xD4, 0xC0), RGB(0x5B, 0xDF, 0xA0), RGB(0x72, 0xE6, 0x88), RGB(0x96, 0xEA, 0x74),
	RGB(0xD4, 0xE6, 0x50), RGB(0xF2, 0xDE, 0x3E), RGB(0xFF, 0xCF, 0x33), RGB(0xFF, 0x9A, 0x2E),
	RGB(0xFF, 0x5A, 0x3C), RGB(0xFF, 0x46, 0x36), RGB(0xFF, 0x3A, 0x33), RGB(0xFF, 0x30, 0x30), RGB(0xFF, 0x2A, 0x2A), RGB(0xFF, 0x24, 0x24),
};
static int s_seg_x(int i) { return 13 + i * 12 + (i >= 9 ? 10 : 0); }
static void meter(const mod_home_t *m)
{
	int lv = m->lv;
	if (m->full) gfx_fill(10, METER_Y - 2, 204, 21, m->c[2]);
	for (int i = 0; i < 15; i++) {
		color_t c = m->tx ? (m->mic ? s_col[i] : m->c[0]) : m->blocked ? m->c[1] : s_col[i];
		if (i >= lv && i != m->pk - 1) c = gfx_blend(c, m->c[2], 2);
		int h = i < 9 ? 9 : 12;
		gfx_round(s_seg_x(i), METER_Y + 10 - h, 10, h, 2, c, m->c[2]);
	}
	if (!m->full) return;
	gfx_fill(s_seg_x(9) - 6, METER_Y - 2, 2, 12, m->c[3]);
	static const char *const lab[8] = { "1", "3", "5", "7", "9", "+20", "+40", "+60" };
	static const uint8_t at[8] = { 0, 2, 4, 6, 8, 10, 12, 14 };
	for (int i = 0; i < 8; i++) mod_tiny_num(s_seg_x(at[i]) + (i < 5 ? 3 : -1), METER_Y + 13, lab[i], i == 4 ? s_col[8] : m->c[1]);
}
static void info(const mod_home_t *m)
{
	gfx_item_t it[2] = { { mod_small, 14, INFO_Y, m->c[0], m->s1 }, { mod_small, (int16_t)(206 - gfx_text_w(mod_small, m->s2)), INFO_Y, m->c[1], m->s2 } };
	gfx_text_panel(10, INFO_Y, 204, 18, m->c[2], it, 2);
}
static void zone(const mod_home_t *m)
{
	char zn[24]; strcpy(zn, m->s1);
	const char *pos = m->s2;
	if (m->full) gfx_round(CARD_X, G_Y, CARD_W, 32, 12, m->c[3], m->c[4]);
	gfx_icon(14, G_Y + 6, m->icon, ICON_SMALL, m->c[0], m->c[3]);
	int room = 206 - gfx_text_w(mod_small, pos) - 40 - 8;
	for (int l = (int)strlen(zn); l > 0 && gfx_text_w(mod_small, zn) > room; ) zn[--l] = 0;
	gfx_item_t it[2] = { { mod_small, 40, G_Y + 7, m->c[1], zn }, { mod_small, (int16_t)(206 - gfx_text_w(mod_small, pos)), G_Y + 7, m->c[2], pos } };
	gfx_text_panel(36, G_Y + 7, 171, 19, m->c[3], it, 2);
}
static void side(const mod_home_t *m)
{
	static const int ys[3] = { 6, 24, 46 };
	gfx_item_t it[3]; char bf[3][64];
	if (m->full) gfx_round(CARD_X, B_Y, CARD_W, 66, 14, m->c[3], m->c[4]);
	for (int i = 0; i < m->nl; i++) mod_fit_item(&it[i], bf[i], m->lf[i] ? mod_med : mod_small, 14, B_Y + ys[i], m->line[i], m->lc[i], 206);
	gfx_text_panel(13, B_Y + 5, 194, 60, m->c[3], it, m->nl);
}
#define BAT_W 30
#define BAT_H 15
static const uint8_t bat_digit[10][7] = {	// 5 x 7 digits for the percentage inside the battery, a row each, bit 4 the left pixel
	{ 14, 17, 17, 17, 17, 17, 14 }, { 4, 12, 4, 4, 4, 4, 14 }, { 14, 17, 1, 2, 4, 8, 31 }, { 30, 1, 1, 14, 1, 1, 30 }, { 2, 6, 10, 18, 31, 2, 2 },
	{ 31, 16, 30, 1, 1, 17, 14 }, { 6, 8, 16, 30, 17, 17, 14 }, { 31, 1, 2, 4, 8, 8, 8 }, { 14, 17, 17, 14, 17, 17, 14 }, { 14, 17, 17, 15, 1, 2, 12 },
};
static void status(const mod_home_t *m)
{
	const color_t TXT = m->c[0], RED = m->c[1], ORANGE = m->c[2], GREEN = m->c[3], PURPLE = m->c[4], DIM = m->c[5], BG = m->c[6], SEP = m->c[7];
	gfx_item_t it[4] = { { mod_med, 10, 0, TXT, m->s1 } };
	int n = 1, x = 74;
	if (m->v[0]) { it[n++] = (gfx_item_t){ mod_tiny, x, 4, RED, "NO TX" }; x += gfx_text_w(mod_tiny, "NO TX") + 5; }
	if (m->v[1]) { it[n++] = (gfx_item_t){ mod_tiny, x, 4, m->v[1] == 2 ? RED : GREEN, "VOX" }; x += gfx_text_w(mod_tiny, "VOX") + 5; }
	int unread = m->v[3], missed = m->v[4];
	if ((unread || missed) && x == 74) { int cx = 10 + gfx_text_w(mod_med, m->s1) + 6; if (cx < x) x = cx; }
	if (m->v[2]) { const char *l = x > 74 || unread || missed ? "LOCK" : "LOCKED"; it[n++] = (gfx_item_t){ mod_tiny, x, 4, ORANGE, l }; x += gfx_text_w(mod_tiny, l) + 4; }
	gfx_text_panel(0, 0, 134, 22, BG, it, n);
	for (int k = 0; k < 2; k++) {
		int c = k ? unread : missed; char d[4];
		if (!c) continue;
		*mod_put_u(d, (uint32_t)c, 1, ' ') = 0;
		int w = ICON_SMALL + gfx_text_w(mod_tiny, d);
		if (x + w > 134) break;
		color_t col = k ? PURPLE : ORANGE;
		gfx_icon(x, 1, m->ic[k], ICON_SMALL, col, BG);
		gfx_text(mod_tiny, x + ICON_SMALL, 5, d, col, BG);
		x += w + 4;
	}
	int gps_on = m->v[5], bx = 184 - 134, by = 4, bw = BAT_W - 6, w;
	int pct = m->v[8] > 100 ? 100 : m->v[8];
	char pd[4], *pq = mod_put_u(pd, (uint32_t)pct, 1, ' '); *pq = 0;
	int pn = (int)(pq - pd), px0 = bx + (BAT_W - (pn * 6 - 1)) / 2;
	w = pct * bw / 100;
	if (w < 3) w = 3;
	color_t pin = m->v[6] ? GREEN : DIM, lev = m->v[8] > 20 ? TXT : RED, fillc = gfx_blend(lev, BG, 7);
	for (int y = 0; y < 22; y++) {
		color_t row[SAFE_W - 134], tmp[BAT_W + 2];
		for (int k = 0; k < SAFE_W - 134; k++) row[k] = BG;
		if (gps_on && y >= 3 && y < 3 + ICON_SMALL) {
			const uint8_t *q = m->ic[2] + (y - 3) * ((ICON_SMALL + 1) / 2);
			for (int k = 0; k < ICON_SMALL; k++) { uint8_t v = q[k / 2]; row[k] = gfx_blend(pin, BG, (k & 1) ? (v & 15) : (v >> 4)); }
		}
		for (int i = 0; i < 4; i++) {
			int top = 15 - i * 3, hh = 4 + i * 3;
			if (y < top || y >= top + hh) continue;
			int e = y - top < hh - 1 - (y - top) ? y - top : hh - 1 - (y - top);
			gfx_round_row(tmp, 4, 1, e < 1 ? e : 1, m->v[7] > i * 3 ? TXT : SEP, BG);
			for (int k = 0; k < 4; k++) row[22 + i * 6 + k] = tmp[k];
		}
		if (y >= by && y < by + BAT_H) {
			int e = y - by < by + BAT_H - 1 - y ? y - by : by + BAT_H - 1 - y;
			gfx_round_row(tmp, BAT_W, 4, e, DIM, BG);
			for (int k = 0; k < BAT_W; k++) row[bx + k] = tmp[k];
			if (y >= by + 1 && y < by + BAT_H - 1) {
				int ei = y - by - 1 < by + BAT_H - 2 - y ? y - by - 1 : by + BAT_H - 2 - y;
				gfx_round_row(tmp, BAT_W - 2, 3, ei, BG, DIM);
				for (int k = 0; k < BAT_W - 2; k++) row[bx + 1 + k] = tmp[k];
			}
			if (m->v[9] && y >= by + 3 && y < by + BAT_H - 3) {
				int el = y - by - 3 < by + BAT_H - 4 - y ? y - by - 3 : by + BAT_H - 4 - y;
				gfx_round_row(tmp, w, 2, el, fillc, BG);
				for (int k = 0; k < w; k++) row[bx + 3 + k] = tmp[k];
				int ty = y - (by + 4);
				if (ty >= 0 && ty < 7)
					for (int d = 0; d < pn; d++) {
						uint8_t bits = bat_digit[pd[d] - '0'][ty];
						for (int c = 0; c < 5; c++) if (bits >> (4 - c) & 1) { int xx = px0 + d * 6 + c; row[xx] = TXT; }
					}
			}
			if (y >= by + 5 && y < by + 10) row[bx + BAT_W] = row[bx + BAT_W + 1] = DIM;
		}
		gfx_row(134, y, row, SAFE_W - 134);
	}
}
static int toast(const mod_home_t *m)
{
	char l1[80], l2[80];
	strcpy(l1, m->s1); l2[0] = 0;
	const color_t c = m->c[0], fg = m->c[1];
	int home = m->v[0], room = home ? 196 : SAFE_W - 24;
	const font_t *f = gfx_text_w(mod_med, l1) <= room ? mod_med : mod_small;
	char *nl = 0;
	for (char *q = l1; *q; q++) if (*q == '\n') { nl = q; break; }
	if (nl) { strcpy(l2, nl + 1); *nl = 0; f = mod_tiny; }
	else if (gfx_text_w(f, l1) > room) {
		int n = (int)strlen(l1), best = -1, bd = 999;
		for (int i = 1; i < n - 1; i++) if (l1[i] == ' ') { int d = i > n / 2 ? i - n / 2 : n / 2 - i; if (d < bd) { bd = d; best = i; } }
		f = mod_tiny;
		if (best > 0 && gfx_text_w(f, l1) > room) { strcpy(l2, l1 + best + 1); l1[best] = 0; }
	}
	int ms = l2[0] ? 2500 : 1500;
	if (home) {
		gfx_round(4, 274, 212, 32, 12, c, m->c[2]);
		if (l2[0]) { gfx_text_c(f, SAFE_W / 2, 275, l1, fg, c); gfx_text_c(f, SAFE_W / 2, 290, l2, fg, c); }
		else gfx_text_c(f, SAFE_W / 2, f == mod_med ? 278 : f == mod_small ? 280 : 283, l1, fg, c);
		return ms;
	}
	int w1 = gfx_text_w(f, l1), w2 = l2[0] ? gfx_text_w(f, l2) : 0, w = (w1 > w2 ? w1 : w2) + (f == mod_med ? 28 : 24);
	if (w > SAFE_W) w = SAFE_W;
	if (l2[0]) {
		gfx_round(SAFE_W / 2 - w / 2, 275, w, 33, 14, c, m->c[2]);
		gfx_text_c(f, SAFE_W / 2, 276, l1, fg, c); gfx_text_c(f, SAFE_W / 2, 291, l2, fg, c);
		return ms;
	}
	gfx_round(SAFE_W / 2 - w / 2, 277, w, 30, 15, c, m->c[2]);
	gfx_text_c(f, SAFE_W / 2, f == mod_med ? 280 : f == mod_small ? 283 : 285, l1, fg, c);
	return ms;
}
static void hk_fit(char *s, const font_t *f, int w) { for (int l = (int)strlen(s); l > 0 && gfx_text_w(f, s) > w; ) s[--l] = 0; }
static void hk_seg(int x, int y, int w, int h, int t, uint8_t on, color_t c, color_t ghost)
{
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
	for (int i = 0; i < 7; i++) gfx_fill(s[i][0], s[i][1], s[i][2], s[i][3], (on >> i) & 1u ? c : ghost);
}
static void hk_freq7(const mod_home_t *m)
{
	static const uint8_t dg[10] = { 0x3F, 0x06, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 0x07, 0x7F, 0x6F };
	int cx = m->v[0], y = m->v[1], dw = m->v[2], dh = m->v[3];
	const char *d = m->s1;
	const int t = dw / 5 > 3 ? dw / 5 : 3, gap = dw / 4, dot = t + 4;
	int x = cx - (6 * dw + 5 * gap + dot) / 2;
	for (int i = 0; i < 6; i++) {
		uint8_t on = d[i] == '-' ? 0x40u : d[i] == ' ' ? 0u : dg[(uint8_t)(d[i] - '0') % 10u];
		hk_seg(x, y, dw, dh, t, on, m->c[0], m->c[1]);
		x += dw + gap;
		if (i == 2) { gfx_fill(x - gap / 2 - t / 2, y + dh - t, t, t, m->c[0]); x += dot; }
	}
}
static int hk_chip(const mod_home_t *m)
{
	int x = m->v[0], y = m->v[1], h = m->v[2], th = m->v[8];
	const char *s = m->s1;
	int w = gfx_text_w(mod_tiny, s) + 10;
	if (m->v[3]) { gfx_round(x, y, w, h, 5, m->c[1], m->c[2]); gfx_round(x + 1, y + 1, w - 2, h - 2, 4, m->c[2], m->c[1]); gfx_text(mod_tiny, x + 5, y + (h - th) / 2, s, m->c[0], m->c[2]); }
	else { gfx_round(x, y, w, h, 5, m->c[1], m->c[2]); gfx_text(mod_tiny, x + 5, y + (h - th) / 2, s, m->c[0], m->c[1]); }
	return w;
}
static void hk_tile(const mod_home_t *m)
{
	char fit[32];
	int x = m->v[0], y = m->v[1], w = m->v[2], h = m->v[3];
	gfx_round(x, y, w, h, 6, m->c[1], m->c[4]); gfx_round(x + 1, y + 1, w - 2, h - 2, 5, m->c[2], m->c[1]);
	strncpy(fit, m->s1, 31); fit[31] = 0; hk_fit(fit, mod_tiny, w - 8); gfx_text(mod_tiny, x + 6, y + 2, fit, m->c[3], m->c[2]);
	const font_t *f = gfx_text_w(mod_small, m->s2) <= w - 10 ? mod_small : mod_tiny;
	int fh = f == mod_small ? m->v[9] : m->v[8];
	strncpy(fit, m->s2, 31); fit[31] = 0; hk_fit(fit, f, w - 10); gfx_text(f, x + 6, y + h - fh - 1, fit, m->c[0], m->c[2]);
}
static void hk_call(const mod_home_t *m)
{
	char t[80];
	int y = m->v[0], h = m->v[1];
	const color_t green = m->c[0], panel = m->c[1];
	gfx_round(2, y, 216, h, 10, green, m->c[5]); gfx_round(4, y + 2, 212, h - 4, 8, panel, green);
	gfx_text(mod_tiny, 12, y + 6, m->s1, green, panel);
	gfx_text_r(mod_tiny, 208, y + 6, m->s2, m->c[4], panel);
	strncpy(t, m->line[0], 79); t[79] = 0; hk_fit(t, mod_small, 196); gfx_text(mod_small, 12, y + 24, t, m->c[2], panel);
	const font_t *wf = m->v[2] ? mod_med : mod_big;
	strncpy(t, m->line[1], 79); t[79] = 0; if (gfx_text_w(wf, t) > 196) wf = mod_med; hk_fit(t, wf, 196); gfx_text(wf, 12, y + 46, t, m->c[3], panel);
	if (m->line[2][0]) { strncpy(t, m->line[2], 79); t[79] = 0; hk_fit(t, mod_small, 196); gfx_text(mod_small, 12, y + h - 25, t, m->c[4], panel); }
}
int homescr_draw(const mod_home_t *m)
{
	switch (m->part) {
	case 1: name(m); break;
	case 2: freq(m); break;
	case 3: pills(m); break;
	case 4: meter(m); break;
	case 5: info(m); break;
	case 6: zone(m); break;
	case 7: side(m); break;
	case 8: status(m); break;
	case 9: return toast(m);
	case 10: hk_freq7(m); break;
	case 11: return hk_chip(m);
	case 12: hk_tile(m); break;
	case 13: hk_call(m); break;
	}
	return 0;
}
