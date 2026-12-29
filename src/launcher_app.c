// SPDX-License-Identifier: GPL-3.0-or-later
// WaveX DM-32: the shell's screens, the C twin of src/rust/launcher.rs: the app grid (pages of 3 x 3 tiles, their dots, the dock of four), the power-on PIN screen
// and About. Which apps there are, the selected one, the unread badge and every string are the firmware's (ui.c, through mod_shell_get); this draws them,
// each tile whole a row at a time so turning the page doesn't blink. "make LAUNCHER=c" builds this one; tests/launcher_app_test.sh compares the two.
#include <stdint.h>
#include <string.h>
#include "mod.h"
#include "ui.h"
#include "icons.h"

static mod_shell_t snap;

static void tile(int i)
{
	mod_shell_t *r = &snap;
	mod_shell_get(r, 3, i);
	int sel = i == r->sel;
	if (i >= r->nv) {
		gfx_tile(r->cx - 19, r->y - 1, 38, 38, 10, sel ? 3 : 1, sel ? C_RING : C_GROUP, r->color, C_GROUP, r->ic, 9, 9, r->ism, C_WHITE);
		return;
	}
	int cx = r->cx, y = r->y, nb = r->nb;
	color_t c = r->color, under = C_BG, ring = sel ? C_RING : under, row[60];
	int t = sel ? 3 : 1;
	char b[4] = { (char)(nb > 9 ? '9' : '0' + nb), (char)(nb > 9 ? '+' : 0), 0, 0 };
	gfx_item_t bi = { mod_tiny, (int16_t)(cx + 23 - gfx_text_w(mod_tiny, b) / 2), (int16_t)(y - 2), C_WHITE, b };
	int stride = (r->isz + 1) >> 1;
	for (int j = -4; j < 54; j++) {
		for (int q = 0; q < 60; q++) row[q] = under;
		if (j >= 0) {
			int e = j < 14 ? j : 53 - j < 14 ? 53 - j : 14;
			gfx_round_row_over(row, 54, 14, e, ring);
			if (j >= t && j < 54 - t) { int ei = j - t < 14 - t ? j - t : 53 - t - j < 14 - t ? 53 - t - j : 14 - t; gfx_round_row_over(row + t, 54 - 2 * t, 14 - t, ei, c); }
			if (j >= 12 && j < 12 + r->isz)
				for (int q = 0; q < r->isz; q++) {
					uint8_t v = r->ic[(j - 12) * stride + (q >> 1)], al = (q & 1) ? (v & 15) : (v >> 4);
					if (al) row[12 + q] = gfx_blend(C_WHITE, c, al);
				}
		}
		if (nb && j < 14) {
			int e = j + 4 < 9 ? j + 4 : 13 - j < 9 ? 13 - j : 9;
			gfx_round_row_over(row + 41, 18, 9, e, C_RED);
			gfx_text_row(row, cx - 27, y - 1 + j, 60, &bi, 1);
		}
		gfx_row(cx - 27, y - 1 + j, row, 60);
	}
	gfx_text_box(mod_tiny, cx - 36, y + 54, 73, r->th, 36 - gfx_text_w(mod_tiny, r->name) / 2, 0, r->name, sel ? C_TEXT : C_DIM, under);
}
static void dock(void)
{
	gfx_round(7, 261, 206, 46, 14, C_GROUP, C_BG);
	int nv = snap.nv;
	for (int k = 0; k < 4; k++) tile(nv + k);
}
static void page(int pg)
{
	mod_shell_get(&snap, 2, pg);
	int nv = snap.nv, np = snap.npages, th = snap.th;
	for (int k = 0; k < 9; k++) {
		int i = pg * 9 + k;
		if (i < nv) tile(i);
		else gfx_fill(37 + (k % 3) * 73 - 36, 27 + (k / 3) * 73 - 5, 73, 59 + th, C_BG);
	}
	for (int p = 0; p < np; p++) gfx_round(SAFE_W / 2 - np * 6 + p * 12 + 3, 250, 6, 6, 3, p == pg ? C_TEXT : C_SEP, C_BG);
}
static void pin_part(void)
{
	mod_shell_t *r = &snap;
	mod_shell_get(r, 6, 0);
	gfx_text_box(mod_med, 0, 122, SAFE_W, 28, (SAFE_W - gfx_text_w(mod_med, r->q)) / 2, 2, r->q, C_TEXT, C_BG);
	for (int i = 0; i < 4; i++) gfx_round(56 + i * 30, 170, 18, 18, 9, i < r->pin_n ? C_TEXT : C_SEP, C_BG);
	gfx_text_box(mod_tiny, 0, 268, SAFE_W, 18, (SAFE_W - gfx_text_w(mod_tiny, r->hint)) / 2, 2, r->hint, C_DIM, C_BG);
	gfx_fill(0, 286, SAFE_W, SAFE_H - 286, C_BG);
}
static void about(void)
{
	mod_shell_t *r = &snap;
	mod_shell_get(r, 7, 0);
	gfx_fill(0, 0, SAFE_W, SAFE_H, C_BG);
	mod_status_bar();
	gfx_round(70, 34, 80, 80, 22, C_BLUE, C_BG);
	mod_icon_big(r->ic, 95, 59, C_WHITE, C_BLUE);
	gfx_text_c(mod_big, SAFE_W / 2, 126, "WaveX", C_TEXT, C_BG);
	gfx_text_c(mod_small, SAFE_W / 2, 156, "for the Baofeng DM-32", C_DIM, C_BG);
	gfx_text_c(mod_med, SAFE_W / 2, 186, r->s[4], C_TEXT, C_BG);
	gfx_text_c(mod_small, SAFE_W / 2, 212, "wavexradio.com", C_CYAN, C_BG);
	gfx_text_c(mod_small, SAFE_W / 2, 230, r->s[0], C_DIM, C_BG);
	gfx_text_c(mod_tiny, SAFE_W / 2, 248, r->s[1], C_DIM, C_BG);
	gfx_text_c(mod_tiny, SAFE_W / 2, 261, r->s[2], C_DIM, C_BG);
	gfx_text_c(mod_tiny, SAFE_W / 2, 274, r->s[3], C_DIM, C_BG);
	gfx_text_c(mod_tiny, SAFE_W / 2, 292, "Back: Settings", C_DIM, C_BG);
}
void shell_draw(int part, int arg)
{
	switch (part) {
	case 1: {
		mod_shell_get(&snap, 1, 0);
		int pg = snap.page;
		gfx_fill(0, 0, SAFE_W, SAFE_H, C_BG);
		mod_status_bar();
		page(pg);
		dock();
		break;
	}
	case 2: page(arg); break;
	case 3: tile(arg); break;
	case 4: dock(); break;
	case 5:
		mod_shell_get(&snap, 5, 0);
		gfx_fill(0, 0, SAFE_W, SAFE_H, C_BG);
		mod_status_bar();
		gfx_round(80, 50, 60, 60, 16, C_BLUE, C_BG);
		mod_icon_big(snap.ic, 95, 65, C_WHITE, C_BLUE);
		pin_part();
		break;
	case 6: pin_part(); break;
	case 7: about(); break;
	}
}
