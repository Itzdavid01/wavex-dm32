// SPDX-License-Identifier: GPL-3.0-or-later
// ---- Key test (the C twin of src/rust/keytest.rs): every key is a test key and lights up: green while down, blue once it worked.
// Back three times leaves. A module (mod.h) in its own file: the Rust one is the default, "make KEYTEST=c" builds this one (after a
// make clean). tests/keytest_test.sh compares the two screen by screen.
#include <stdint.h>
#include "mod.h"
#include "ui.h"

static const char *const key_names[K_COUNT] = { "", "0", "1", "2", "3", "4", "5", "6", "7", "8", "9", "*", "#",
	"OK", "Back", "Up", "Down", "P1", "P2", "SK1", "SK2", "PTT" };
static uint32_t keys_seen;
static int key_now, back_count;
static void keytest_draw(int full)
{
	mod_title("Key test");
	for (int k = 1; k < K_COUNT; k++) {
		int i = k - 1, x = 8 + (i % 4) * 52, y = 54 + (i / 4) * 36;
		color_t c = k == key_now ? C_GREEN : (keys_seen >> k) & 1 ? C_BLUE : C_CARD;
		gfx_round(x, y, 48, 31, 10, c, C_BG);
		gfx_text_c(mod_small, x + 24, y + 7, key_names[k], C_TEXT, c);
	}
	gfx_text_c(mod_tiny, SAFE_W / 2, 284, "Blue: worked   Back 3 times: exit", C_DIM, C_BG);
}
static void keytest_raw(int k)			// the key in hand changed (also with the screen dark)
{
	extern const module_t keytest_module;
	if (!mod_app_open(&keytest_module)) return;
	if (k != key_now) { key_now = k; if (k) keys_seen |= 1u << k; keytest_draw(1); }
}
static void keytest_key(int k) { (void)k; back_count = 0; }	// any key but Back (Back is keytest_back)
static int keytest_back(void) { if (++back_count >= 3) { back_count = 0; mod_open_tools(); } return 1; }
const module_t keytest_module = { .draw = keytest_draw, .key = keytest_key, .back = keytest_back, .key_raw = keytest_raw };
