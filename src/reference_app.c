// SPDX-License-Identifier: GPL-3.0-or-later
// ---- Reference (the C twin of src/rust/reference.rs): pages of radio facts to look up in the field. Up/Down scroll, P1/P2 page.
// A module (mod.h) in its own file: the Rust one is the default, "make REFERENCE=c" builds this one (after a make clean). Both
// draw the same screens: tests/reference_test.sh compares them pixel for pixel. Moved out of extras.inc (phase 2 of the Rust plan).
#include <stdint.h>
#include "mod.h"
#include "ui.h"

static const char *const ref_title[] = { "Phonetic alphabet", "Q codes", "2 m band (US)", "70 cm band (US)", "GMRS / FRS", "Signal reports", "Weather radio", "Common tones" };
static const char *const ref_text[] = {
	"A Alfa      N November\nB Bravo     O Oscar\nC Charlie   P Papa\nD Delta     Q Quebec\nE Echo      R Romeo\nF Foxtrot   S Sierra\nG Golf      T Tango\nH Hotel     U Uniform\nI India     V Victor\nJ Juliett   W Whiskey\nK Kilo      X X-ray\nL Lima      Y Yankee\nM Mike      Z Zulu",
	"QRM  interference\nQRN  static, noise\nQRO  more power\nQRP  low power\nQRT  stopping\nQRZ  who is calling?\nQSB  signal fading\nQSL  received, confirm\nQSO  a contact\nQSY  change frequency\nQTH  location",
	"144.00-144.10  CW, weak\n144.10-144.30  SSB\n144.39  APRS\n145.10-145.50  rpt, -600k\n145.80  ISS, satellites\n146.52  national simplex\n146.61-147.00  rpt, -600k\n147.00-147.39  rpt, +600k\nSimplex: 146.40-146.58",
	"420-432  ATV, links\n432.10  SSB, weak signal\n435-438  satellites\n440-445  repeaters\n  input +5 MHz above\n  (ARS sets it)\n446.00  national simplex\n441.00  DMR simplex",
	"1-7  462.5625-.7125\n  5 W, shared with FRS\n8-14  467.5625-.7125\n  0.5 W, narrow\n15-22  462.550-.725\n  50 W, repeater outputs\nRepeater input +5 MHz\nGMRS needs a license\n(FCC, no test, 10 years)",
	"R  readability 1-5\n  1 unreadable, 5 perfect\nS  strength 1-9\n  S9 = -73 dBm (HF),\n  -93 dBm (VHF/UHF)\nT  tone 1-9 (CW)\n59  a perfect phone report\n599  a perfect CW report",
	"NOAA weather radio\n1  162.550   5  162.450\n2  162.400   6  162.500\n3  162.475   7  162.525\n4  162.425\nThe Weather app shows\nwhich one is strongest",
	"CTCSS often used here:\n100.0  103.5  110.9\n114.8  123.0  127.3\n131.8  136.5  141.3\n146.2  151.4  156.7\nTools > Tone scan finds\nthe one a station uses",
};
#define NREF ((int)(sizeof ref_title / sizeof ref_title[0]))
static int ref_page, ref_top;
static void ref_draw_full(int full)
{
	mod_title(ref_title[ref_page]);
	gfx_round(CARD_X, 50, CARD_W, 220, 14, C_CARD, C_BG);
	const char *s = ref_text[ref_page];
	int line = 0, y = 58;
	while (*s) {
		char l[40]; int n = 0;
		while (*s && *s != '\n' && n < 39) l[n++] = *s++;
		l[n] = 0; if (*s == '\n') s++;
		if (line++ < ref_top) continue;
		if (y > 250) break;
		char *gap = 0; for (int i = 1; l[i] && l[i + 1] && l[i + 2]; i++) if (l[i] == ' ' && l[i + 1] == ' ' && l[i + 2] == ' ') { gap = &l[i]; break; }		// two columns: the second one lined up at the middle
		if (gap && gap != l) { char *r = gap; while (*r == ' ') r++; *gap = 0; gfx_text(mod_small, 14, y, l, C_TEXT, C_CARD); gfx_text(mod_small, 112, y, r, C_TEXT, C_CARD); }
		else gfx_text(mod_small, 14, y, l, C_TEXT, C_CARD);
		y += 20;
	}
	char t[80], *p = mod_put_u(t, (uint32_t)ref_page + 1, 1, ' '); *p++ = '/'; p = mod_put_u(p, NREF, 1, ' '); mod_put_s(p, "   P1 P2: page   Up Dn: scroll");	// 1.7: what Up / Down do
	gfx_text_c(mod_tiny, SAFE_W / 2, 284, t, C_DIM, C_BG);
}
static void ref_draw(void) { ref_draw_full(1); }
static void ref_key(int k)
{
	if (k == K_P2 || k == K_P1) { ref_page = (ref_page + (k == K_P2 ? 1 : NREF - 1)) % NREF; ref_top = 0; }
	else if (k == K_DOWN) { int n = 1; for (const char *s = ref_text[ref_page]; *s; s++) n += *s == '\n'; if (ref_top + 10 < n) ref_top++; }
	else if (k == K_UP) { if (ref_top) ref_top--; }
	else return;
	ref_draw();
}
const module_t reference_module = { .draw = ref_draw_full, .key = ref_key };	// (open: none: the page and the scroll stay as they were, as before)
