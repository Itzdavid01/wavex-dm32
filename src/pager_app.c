// SPDX-License-Identifier: GPL-3.0-or-later
// ---- Pager (Apps > Pager, receive only), the C twin of src/rust/pager.rs: POCSAG and FLEX pages on a pager frequency ----
// 1.2: DAPNET's 439.9875 (amateur paging) and the frequency you were on; FLEX (1600 bps) is decoded on all of them: 169.650 is the Dutch P2000.
// The list of pages, the tuning, the capcode filter and the receiver are ui's (mod_pg_*); this is the screen: the list with its two lines (the
// channel and the filter), and one page read in full. A module (mod.h): the Rust one is the default, "make PAGER=c" builds this one;
// tests/pager_app_test.sh compares the two.
#include <stdint.h>
#include <string.h>
#include "mod.h"
#include "ui.h"

static void line_c(const font_t *f, int py, int ph, int ty, const char *t, color_t fg) { gfx_text_box(f, 0, py, SAFE_W, ph, (SAFE_W - gfx_text_w(f, t)) / 2, ty - py, t, fg, C_BG); }
static void pg_lines(const mod_pg_t *r)
{
	line_c(mod_tiny, 272, 16, 274, r->line1, C_CYAN);
	line_c(mod_tiny, 288, 22, 290, r->line2, r->line2_orange ? C_ORANGE : C_DIM);
}
static void pg_draw(int full)
{
	(void)full;
	char t[80], *p; mod_pg_t r;
	mod_pg_get(&r);
	if (r.view >= 0) {
		mod_title("Page");
		gfx_round(CARD_X, 52, CARD_W, 224, 14, C_CARD, C_BG);
		p = mod_put_s(t, "RIC "); p = mod_put_u(p, (uint32_t)r.ric, 1, ' '); p = mod_put_s(p, r.numeric ? "  numeric  " : "  text  "); p = mod_put_u(p, (uint32_t)r.baud * 100 + (r.baud == 5 ? 12 : 0), 1, ' '); mod_put_s(p, " bd");
		gfx_text(mod_small, 14, 60, t, C_DIM, C_CARD);
		int n = (int)strlen(r.text), pitch = n <= 40 ? 30 : n <= 100 ? 21 : 17;
		const font_t *f = n <= 40 ? mod_med : n <= 100 ? mod_small : mod_tiny;
		const char *s = r.text;
		for (int y = 90; *s && y + pitch <= 274; y += pitch) {
			int k = 0, sp = 0;
			for (; s[k] && k < 46; k++) {
				t[k] = s[k]; t[k + 1] = 0;
				if (gfx_text_w(f, t) > CARD_W - 20) break;
				if (s[k] == ' ') sp = k;
			}
			if (s[k] && s[k] != ' ' && sp) k = sp;
			if (!k) k = 1;
			t[k] = 0; gfx_text(f, 14, y, t, C_TEXT, C_CARD);
			s += k; while (*s == ' ') s++;
		}
		gfx_text_c(mod_tiny, SAFE_W / 2, 288, "Back: the list", C_DIM, C_BG);
		return;
	}
	mod_list_draw("Pager  (receive only)", "");
	if (!r.npages) mod_pg_empty();
	pg_lines(&r);
}
static void pg_open(void) { mod_pg_open(); }
static void pg_key(int k)
{
	int r = mod_pg_key(k);
	if (r == 2) pg_draw(1);
	else if (r == 1) { mod_pg_t g; mod_pg_get(&g); pg_lines(&g); }
}
static int pg_back(void)
{
	if (!mod_pg_back()) return 0;
	pg_draw(1);
	return 1;
}
const module_t pager_module = { .open = pg_open, .draw = pg_draw, .key = pg_key, .back = pg_back };
