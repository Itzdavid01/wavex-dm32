// SPDX-License-Identifier: GPL-3.0-or-later
// ---- The quick menu (the C twin of src/rust/qmenu.rs): nine functions on a 3 x 3 grid, the keys 1-9 run them. Opened by the key
// action "Quick menu" (Settings > Keys); what each of the nine does is Settings > Quick menu, from the same choices as the keys.
// A module (mod.h): the Rust one is the default, "make QMENU=c" builds this one (after a make clean). tests/qmenu_test.sh compares them.
#include <stdint.h>
#include "mod.h"
#include "ui.h"

#define KEYACT_QMENU 21
#define QMSLOT_N 26
#define ACT_TALK 30
static const uint8_t qm_default[9] = { 4, 3, 2, 11, 9, 8, 20, 10, 1 };	// Scan, Monitor, Flashlight, Dual watch, TX power, Next zone, Pick contact, Key lock, FM radio
static const char *const qm_short[] = { "", "FM radio", "Light", "Monitor", "Scan", "Call", "S-meter", "VFO/Chan", "Zone +", "Power", "Lock", "Dual", "Text",
	"GPS", "Weather", "Find", "Quick", "Zone -", "Contact +", "Contact -", "Contact", "", "", "Slot", "Color", "RAN", "", "", "Set NAC", "", "Talk" };
static int qm_sel;

static int qm_action(int i)
{
	int v = mod_qm_slot(i);
	v = v ? v : qm_default[i];
	if (v == QMSLOT_N - 1) return ACT_TALK;		// slot 25: Talkaround (key action 30)
	if (v >= KEYACT_QMENU && v < QMSLOT_N - 2) return v + 2;
	if (v == QMSLOT_N - 2) return 28;		// slot 24: Set NAC (key action 28)
	return v >= 1 && v < KEYACT_QMENU ? v : qm_default[i];
}
static void qm_draw(int full)
{
	enum { TW = 68, TH = 62, GAP = 4, X0 = 4, Y0 = 54 };
	(void)full;
	mod_title("Quick menu");
	for (int i = 0; i < 9; i++) {
		int x = X0 + (i % 3) * (TW + GAP), y = Y0 + (i / 3) * (TH + GAP), sel = i == qm_sel;
		color_t bg = sel ? C_BLUE : C_CARD;
		char d[2] = { (char)('1' + i), 0 };
		gfx_round(x, y, TW, TH, 12, bg, C_BG);
		gfx_text_c(mod_big, x + TW / 2, y + 6, d, sel ? C_WHITE : C_DIM, bg);
		gfx_text_c(mod_tiny, x + TW / 2, y + TH - 22, qm_short[qm_action(i)], sel ? C_WHITE : C_TEXT, bg);
	}
	gfx_text_c(mod_tiny, SAFE_W / 2, Y0 + 3 * (TH + GAP) + 6, "1-9 or OK: do it    Back: close", C_DIM, C_BG);
}
static void qm_open(void) { qm_sel = 0; }
static void qm_key(int k)
{
	if (k == K_BACK) { mod_home(); return; }
	if (k >= K_1 && k <= K_9) { mod_do_action(qm_action(k - K_1)); return; }
	if (k == K_OK) { mod_do_action(qm_action(qm_sel)); return; }
	int d = k == K_UP ? (mod_knob() ? -1 : -3) : k == K_DOWN ? (mod_knob() ? 1 : 3) : k == K_P1 ? -1 : k == K_P2 ? 1 : 0;
	if (d) { qm_sel = (qm_sel + d + 9) % 9; qm_draw(1); }
}
const module_t qmenu_module = { .open = qm_open, .draw = qm_draw, .key = qm_key };
