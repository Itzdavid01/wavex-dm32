// SPDX-License-Identifier: GPL-3.0-or-later
// For the Morse tests: the code, the sound heard, and the sound read back as Morse
#include <string.h>
#include <math.h>
static int16_t heard[8000 * 120]; static int nheard;
static void hear(const int16_t *p) { if (nheard + 160 <= (int)(sizeof heard / 2)) { memcpy(heard + nheard, p, 320); nheard += 160; } }
static const char *const tab[36] = { ".-", "-...", "-.-.", "-..", ".", "..-.", "--.", "....", "..", ".---", "-.-", ".-..", "--", "-.", "---",
	".--.", "--.-", ".-.", "...", "-", "..-", "...-", ".--", "-..-", "-.--", "--..",
	"-----", ".----", "..---", "...--", "....-", ".....", "-....", "--...", "---..", "----." };
static const char *code(char c) { return c >= 'A' && c <= 'Z' ? tab[c - 'A'] : c >= '0' && c <= '9' ? tab[26 + c - '0'] : 0; }

static double worst_on;			// the largest error in a tone's length, in dots
static void read_back(int wpm, char *out)
{
	static double e[sizeof heard / 2 / 40 + 1]; int n = 0; double top = 0; int dot = mcw_dot_ms(wpm);
	for (int i = 0; i + 80 <= nheard; i += 40, n++) {	// the level of 700 Hz, every 5 ms
		double a = 0, b = 0; for (int k = 0; k < 80; k++) { double w = 0.5 - 0.5 * cos(2 * M_PI * k / 80); a += w * heard[i + k] * cos(2 * M_PI * 700 * k / 8000); b += w * heard[i + k] * sin(2 * M_PI * 700 * k / 8000); }
		e[n] = sqrt(a * a + b * b); if (e[n] > top) top = e[n];
	}
	char el[12]; int ne = 0, on = 0, run = 0; char *o = out; worst_on = 0;
	for (int i = 0; i <= n; i++) {
		int now = i < n && e[i] > top * 0.35;
		if (now == on && i < n) { run += 5; continue; }
		if (on) { int dash = run > 2 * dot; double err = fabs(run - (dash ? 3 : 1) * (double)dot) / dot; if (err > worst_on) worst_on = err; if (ne < 11) el[ne++] = dash ? '-' : '.'; }
		if ((!on && run > 2 * dot) || i == n) {
			el[ne] = 0;
			if (ne) { char c = '?'; for (int k = 0; k < 36; k++) if (!strcmp(tab[k], el)) c = (char)(k < 26 ? 'A' + k : '0' + k - 26); *o++ = c; }
			ne = 0; if (run > 5 * dot && o != out && i < n) *o++ = ' ';
		}
		on = now; run = 5;
	}
	while (o != out && o[-1] == ' ') o--;
	*o = 0;
}
