// SPDX-License-Identifier: GPL-3.0-or-later
// ---- test build: the quick menu. Nine functions on a 3 x 3 grid, the keys 1-9 run them. Opened by the key action "Quick
// menu" (Settings > Keys: SK1, SK2, P1, P2, short or held); what each of the nine does is Settings > Quick menu, from the
// same choices as the keys. Included by ui.c after wx11.inc (key_action) and cycle.inc ----

static const uint8_t qm_default[9] = { 4, 3, 2, 11, 9, 8, 20, 10, 1 };	// Default: Scan, Monitor, Flashlight, Dual watch, TX power, Next zone, Pick contact, Key lock, FM radio
static const char *const qm_short[] = { "", "FM radio", "Light", "Monitor", "Scan", "Call", "S-meter", "VFO/Chan", "Zone +", "Power", "Lock", "Dual", "Text",
	"GPS", "Weather", "Find", "Quick", "Zone -", "Contact +", "Contact -", "Contact", "", "", "Slot", "Color", "RAN", "Call ID", "TX lock", "Set NAC", "", "Talk" };	// (1.7: 16 Quick settings)	// (the key action's number: key_action)
static int qm_sel;

static int qm_action(int i)		// the key action of slot i (0-8)
{
	int v = settings[SET_QM1 + i].v;
	v = v ? v : qm_default[i];
	if (v == QMSLOT_N - 1) return ACT_TALK;				// slot 25: Talkaround (key action 30)
	if (v >= KEYACT_QMENU && v < QMSLOT_N - 2) return v + 2;		// the slot choices after Pick contact are the key actions 23-25
	if (v == QMSLOT_N - 2) return 28;				// slot 24: Set NAC (key action 28)
	return v >= 1 && v < KEYACT_QMENU ? v : qm_default[i];
}
static void qm_draw(void)
{
	enum { TW = 68, TH = 62, GAP = 4, X0 = 4, Y0 = 54 };
	app_title("Quick menu");
	for (int i = 0; i < 9; i++) {
		int x = X0 + (i % 3) * (TW + GAP), y = Y0 + (i / 3) * (TH + GAP), sel = i == qm_sel;
		color_t bg = sel ? C_BLUE : C_CARD;
		char d[2] = { (char)('1' + i), 0 };
		gfx_round(x, y, TW, TH, 12, bg, C_BG);
		gfx_text_c(&f_big, x + TW / 2, y + 6, d, sel ? C_WHITE : C_DIM, bg);
		gfx_text_c(&f_tiny, x + TW / 2, y + TH - 22, qm_short[qm_action(i)], sel ? C_WHITE : C_TEXT, bg);
	}
	gfx_text_c(&f_tiny, SAFE_W / 2, Y0 + 3 * (TH + GAP) + 6, "1-9 or OK: do it    Back: close", C_DIM, C_BG);
}
static void qm_run(int i)
{
	int a = qm_action(i);
	screen = S_HOME; home_draw();		// the job starts from the home screen, as if its own key had been pressed
	key_action(a);
}
static void qm_open(void) { qm_sel = 0; open_app(A_QMENU); }
static void qm_key(int k)
{
	if (k == K_BACK) { screen = S_HOME; home_draw(); return; }
	if (k >= K_1 && k <= K_9) { qm_run(k - K_1); return; }
	if (k == K_OK) { qm_run(qm_sel); return; }
	// Up / Down a row, P1 / P2 a tile; the knob (which sends Up / Down) a tile
	int d = k == K_UP ? (knob_turn ? -1 : -3) : k == K_DOWN ? (knob_turn ? 1 : 3) : k == K_P1 ? -1 : k == K_P2 ? 1 : 0;
	if (d) { qm_sel = (qm_sel + d + 9) % 9; qm_draw(); }
}
