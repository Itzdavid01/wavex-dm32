// SPDX-License-Identifier: GPL-3.0-or-later
// ---- DTMF dialer (Apps > Tools > DTMF), the C twin of src/rust/dtmf.rs: type a sequence, OK sends it on the air (FM), 100 ms a digit. The sending
// itself (the transmitter, the lead-in and the tones) is ui's: mod_dtmf_send. A module (mod.h) in its own file: the Rust one is the default,
// "make DTMF=c" builds this one; tests/dtmf_app_test.sh compares the two.
#include <stdint.h>
#include "mod.h"
#include "ui.h"

static char df_txt[24]; static int df_n;
static void dtmf_draw(int full)
{
	if (full) { mod_title("DTMF dialer"); gfx_text_c(mod_tiny, SAFE_W / 2, 262, "0-9 * #: digits   P1 P2: A B", C_DIM, C_BG); gfx_text_c(mod_tiny, SAFE_W / 2, 278, "OK: send on air   Back: delete", C_DIM, C_BG); }
	gfx_round(CARD_X, 60, CARD_W, 70, 14, C_CARD, C_BG);
	if (df_n) mod_text_fit(mod_big, 14, 82, df_txt, C_TEXT, C_CARD, SAFE_W - 10);
	else gfx_text_c(mod_med, SAFE_W / 2, 84, "Type digits", C_SEP, C_CARD);
	gfx_round(CARD_X, 140, CARD_W, 110, 14, C_CARD, C_BG);
	gfx_text_c(mod_tiny, SAFE_W / 2, 150, "Repeater control, autopatch,", C_DIM, C_CARD);
	gfx_text_c(mod_tiny, SAFE_W / 2, 166, "EchoLink and AllStar nodes", C_DIM, C_CARD);
	gfx_text_c(mod_tiny, SAFE_W / 2, 194, "While talking on FM, the", C_DIM, C_CARD);
	gfx_text_c(mod_tiny, SAFE_W / 2, 210, "keypad sends DTMF too", C_DIM, C_CARD);
}
static int dtmf_back(void) { if (!df_n) return 0; df_txt[--df_n] = 0; dtmf_draw(0); return 1; }
static void dtmf_key(int k)
{
	char c = 0;
	if (k >= K_0 && k <= K_9) c = (char)('0' + k - K_0);
	else if (k == K_STAR) c = '*'; else if (k == K_HASH) c = '#'; else if (k == K_P1) c = 'A'; else if (k == K_P2) c = 'B';
	if (c) { if (df_n < 22) { df_txt[df_n++] = c; df_txt[df_n] = 0; } dtmf_draw(0); return; }
	if (k != K_OK || !df_n) return;
	if (mod_dtmf_send(df_txt, df_n)) dtmf_draw(1);
}
const module_t dtmf_module = { .draw = dtmf_draw, .key = dtmf_key, .back = dtmf_back };
