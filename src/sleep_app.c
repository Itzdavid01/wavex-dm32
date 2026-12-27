// SPDX-License-Identifier: GPL-3.0-or-later
// ---- the sleep timer (the C twin of src/rust/sleep.rs): the radio turns itself off after the time set (Settings > Sleep timer);
// main.c asks ui_sleep_due(). A module (mod.h) in its own file: the Rust one is the default, "make SLEEP=c" builds this one
// (after a make clean). tests/sleep_test.sh compares the two.
#include <stdint.h>
#include "mod.h"
#include "ui.h"

static uint32_t sleep_left_ms;
void sleep_set(int v)			// the setting changed: off, 15, 30, 60 or 120 minutes
{
	static const uint32_t m[] = { 0, 15, 30, 60, 120 };
	sleep_left_ms = m[v % 5] * 60000u;
	if (v && !mod_restoring()) ui_toast("Sleep timer on");
}
static void sleep_tick(uint32_t ms)
{
	if (!sleep_left_ms) return;
	uint32_t was = sleep_left_ms;
	sleep_left_ms = sleep_left_ms > ms ? sleep_left_ms - ms : 1;
	if (was > 60000 && sleep_left_ms <= 60000) ui_toast("Sleep: off in 1 minute");
}
int ui_sleep_due(void) { return sleep_left_ms == 1; }
const module_t sleep_module = { .tick = sleep_tick };
