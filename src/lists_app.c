// SPDX-License-Identifier: GPL-3.0-or-later
// WaveX DM-32: the list toolkit's drawing, the C twin of src/rust/lists.rs: the rows of a list (one line or the tall two-line kind of the Inbox and the Pager), a
// Settings row, the scroll bar and the hint under a list. ui.c decides what goes where (which size, what is cut, which row is chosen, the keys); this paints it, each
// row whole a line at a time (no clearing first: no blink). "make LISTS=c" builds this one; tests/lists_app_test.sh compares the two.
#include <stdint.h>
#include <string.h>
#include "mod.h"
#include "ui.h"
#include "icons.h"

static void menu_line(color_t *row, int line, int height, int first, int last, int selected)
{
	int bottom = height - 1 - line;
	int edge = first && line < 14 ? line : last ? bottom : 14;
	gfx_round_row(row, 208, 14, edge, C_CARD, C_BG);
	if (selected && line >= 2 && bottom >= 2)
		gfx_round_row_over(row + 2, 204, 12, (line < bottom ? line : bottom) - 2, C_SELBG);
}
static void chevron_row(color_t *row, int line, color_t fg, color_t bg)
{
	static const uint32_t a[11] = { 0x150000, 0x5f6000, 0x0bf400, 0x01ce20, 0x002ec1, 0x0007f6, 0x002ec1, 0x01ce20, 0x0bf400, 0x5f6000, 0x150000 };
	for (int k = 0; k < 6; k++) row[k] = gfx_blend(fg, bg, (a[line] >> (20 - 4 * k)) & 15);
}
static void list_row(const mod_lists_t *m)
{
	color_t row[208];
	gfx_item_t items[2] = { { m->med ? mod_med : mod_small, (int16_t)m->tx, m->med ? 10 : 12, m->nc, m->a }, { mod_small, (int16_t)(204 - m->wb), 12, m->right, m->b } };
	for (int line = 0; line < m->h; line++) {
		menu_line(row, line, m->h, m->r == 0, m->last, m->sel);
		gfx_text_row(row, 6, line, 208, items, m->more ? 1 : 2);
		int arrow = line - (m->h - 11) / 2;
		if (m->more && arrow >= 0 && arrow < 11) chevron_row(row + 192, arrow, m->right, m->bg);
		if (line == m->h - 1 && !m->sel && !m->last && m->nosep)
			for (int px = 16; px < 206; px++) row[px - 6] = C_SEP;
		if (m->icon_w && line >= m->icon_top && line < m->icon_top + m->icon_w) {
			gfx_row(6, m->y + line, row, 8);
			gfx_row(14 + m->icon_w, m->y + line, row + 8 + m->icon_w, 200 - m->icon_w);
		} else gfx_row(6, m->y + line, row, 208);
	}
}
static void tall_row(const mod_lists_t *m)
{
	color_t row[208];
	gfx_item_t it[4] = { { mod_small, 16, 6, m->hc, m->a }, { mod_tiny, (int16_t)(204 - m->wt), 9, m->rc, m->b }, { mod_small, 16, 29, m->tc, m->l1 }, { mod_small, 16, 50, m->tc, m->l2 } };
	for (int line = 0; line < m->h; line++) {
		menu_line(row, line, m->h, m->r == 0, m->last, m->sel);
		gfx_text_row(row, 6, line, 208, it, 4);
		if (line == m->h - 1 && !m->sel && !m->last && m->nosep)
			for (int px = 16; px < 206; px++) row[px - 6] = C_SEP;
		gfx_row(6, m->y + line, row, 208);
	}
}
static void scroll_bar(const mod_lists_t *m)
{
	int y = m->y, h = m->h;
	int th = m->n > m->shown ? h * m->shown / m->n : h, ty = m->n > m->shown ? (h - th) * m->top / (m->n - m->shown) : 0;
	if (th < 14) th = 14;
	if (ty > h - th) ty = h - th;
	if (m->n <= m->shown) { gfx_fill(SAFE_W - 4, y, 3, h, C_BG); return; }
	if (ty > 0) gfx_fill(SAFE_W - 4, y, 3, ty, C_BG);
	gfx_round(SAFE_W - 4, y + ty, 3, th, 1, C_DIM, C_BG);
	if (ty + th < h) gfx_fill(SAFE_W - 4, y + ty + th, 3, h - ty - th, C_BG);
}
static void hint(const mod_lists_t *m)
{
	gfx_text_box(mod_tiny, 0, m->y, SAFE_W, m->th, SAFE_W / 2 - gfx_text_w(mod_tiny, m->l1) / 2, 0, m->l1, C_DIM, C_BG);
	if (m->l2 || m->had2) {
		const char *s = m->l2 ? m->l2 : "";
		gfx_text_box(mod_tiny, 0, m->y + 15, SAFE_W, m->th, SAFE_W / 2 - gfx_text_w(mod_tiny, s) / 2, 0, s, C_DIM, C_BG);
	}
}
static void set_row(const mod_lists_t *m)
{
	color_t row[208];
	gfx_item_t items[2] = { { m->med ? mod_med : mod_small, (int16_t)m->ax, (int16_t)m->ay, m->nc, m->a }, { mod_small, (int16_t)m->bx, (int16_t)m->by, m->right, m->b } };
	for (int line = 0; line < m->h; line++) {
		menu_line(row, line, m->h, m->r == 0, m->last, m->sel);
		if (line >= 8 && line < 38) {
			int l = line - 8;
			gfx_round_row(row + 10, 30, 8, l < 15 ? l : 29 - l, m->icol, m->bg);
			if (l >= 5 && l < 25) {
				const uint8_t *mask = m->icon + (l - 5) * 10;
				for (int k = 0; k < 20; k++) { uint8_t bits = mask[k / 2]; row[10 + 5 + k] = gfx_blend(C_WHITE, m->icol, (k & 1) ? bits & 15 : bits >> 4); }
			}
		}
		gfx_text_row(row, 6, line, 208, items, 2);
		int arrow = line - (m->h - 11) / 2;
		if (arrow >= 0 && arrow < 11) chevron_row(row + 190, arrow, m->rc, m->bg);
		if (line == m->h - 1 && !m->sel && !m->last && m->nosep)
			for (int px = 56; px < 206; px++) row[px - 6] = C_SEP;
		gfx_row(6, m->y + line, row, 208);
	}
}
void lists_draw(const mod_lists_t *m)
{
	switch (m->part) {
	case 1: list_row(m); break;
	case 2: tall_row(m); break;
	case 3: scroll_bar(m); break;
	case 4: hint(m); break;
	case 5: set_row(m); break;
	}
}
