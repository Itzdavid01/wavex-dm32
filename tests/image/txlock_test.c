// SPDX-License-Identifier: GPL-3.0-or-later
// The transmit lock in the BUILT radio image: every function that sets the transmitter up, run from the image's own machine code
// with the memory as it is right after a start but for the lock itself. Locked, each must say no before it calls anything else or touches the hardware
// (image.c stops at any access outside the memory). Then the same calls unlocked, to see that the test would notice.
#include <setjmp.h>
#include "image.h"
#include "../../src/rf.h"
static jmp_buf out; static const char *reached; static int fails, n;
static void stop(const char *w) { reached = w; longjmp(out, 1); }
#define STUB(f) void stub_##f(void) { stop(#f); }
#include "txlock_gen.h"		// (txlock_image_test.sh: the stubs, and the addresses, also of static names)
static void check(int ok, const char *what, uint32_t hz) { n++; if (!ok && fails++ < 20) printf("FAIL %s at %u Hz%s%s\n", what, hz, reached ? ": it went on to " : "", reached ? reached : ""); }
static void ready(int lock)
{
	image_load(getenv("IMAGE"));
	*(uint8_t *)at(adr("tx_lock"), 1, 1) = lock > 0;
	*(uint8_t *)at(adr("section"), 1, 1) = 'B';
	*(uint8_t *)at(adr("rf") + (uint32_t)__builtin_offsetof(__typeof__(rf), section), 1, 1) = 'B';
	W(adr("active")) = 1;
}
static uint32_t run(const char *f, int k, const uint32_t *a) { reached = 0; if (setjmp(out)) return 99; return image_call(adr(f), k, a); }
int main(void)
{
	static const char *f[] = { "rf_tx_on", "phy_tx_begin", "dmr_tx", "dmr_raw_begin", "send_reply", "send_udp_pre" };
	image_load(getenv("IMAGE"));
	// a test build (-DWAVEX_TX_LOCK_AT_START) is locked from the first instruction; the others start open, and the saved setting is put in place at start-up
	int want = getenv("LOCKED") && *getenv("LOCKED") == '1';
	check(*(uint8_t *)at(adr("tx_lock"), 1, 0) == want, want ? "the lock is on right after a start" : "the lock is off right after a start", 0);
	// every frequency the PLL takes, in 12.5 kHz steps, FM and digital, for each of the installer's three transmit ranges
	int may = 0;
	for (int mode = 0; mode < 3; mode++) for (int lock = 1; lock >= 0; lock--) {
		*(uint8_t *)at(adr("tx_lock"), 1, 1) = (uint8_t)lock;
		flash[adr("txpol") - FLASH + 8] = (uint8_t)mode;
		for (uint32_t hz = 18000000; hz < 1000000000u; hz += lock ? 12500 : 1000000) for (uint32_t d = 0; d < 2; d++) {
			uint32_t v = run("tx_policy_ok", 2, (uint32_t[]){ hz, d });
			if (lock) check(v == 0, "locked, tx_policy_ok says no", hz); else may += v == 1;
		}
	}
	check(may > 50, "unlocked, some frequencies are allowed (the test sees the difference)", 0);
	static const uint32_t hzs[] = { 144390000, 146520000, 446000000, 462562500, 438000000 };
	for (int i = 0; i < 6; i++) for (int lock = 1; lock >= -1; lock -= 2) for (int h = 0; h < 5; h++) {
		ready(lock); memset(ram + (SPARE - RAM), 0, 512);
		uint32_t hz = hzs[h], a[10] = { hz, 1, 1, 0, 0, SPARE, 4, 4, 4, 4 };
		if (i == 0) { a[1] = 0; }						// (hz, wide, power, tone, value)
		if (i == 1) { a[2] = 1800; a[3] = 0x5F; a[4] = a[5] = 0; }		// (hz, power, deviation, idle, source, mic)
		if (i == 2) { a[0] = 1; a[1] = hz; a[2] = 1; a[3] = 1; a[4] = 1; a[5] = 2; }	// (on, hz, power, to, group, from)
		if (i == 4) { a[2] = SPARE; a[3] = 3; a[4] = 2; }			// (hz, power, data, type, copies)
		if (i == 5) { a[2] = 1; a[3] = 1; a[4] = 2; a[5] = 4007; a[6] = SPARE; a[7] = 4; a[8] = 4; }
		uint32_t v = run(f[i], 9, a); char t[80];
		if (lock > 0) { snprintf(t, sizeof t, "locked, %s says no and does nothing", f[i]); check(v == 0 && !reached, t, hz); }
		else if (hz != 462562500) { snprintf(t, sizeof t, "unlocked, %s goes on to transmit", f[i]); check(reached != 0, t, hz); }
	}
	printf("%s   the transmit lock (%s), from the image's own code: %d checks, %d failed\n", fails ? "FAIL" : "ok", want ? "on at every start" : "starts as the setting says", n, fails);
	return fails != 0;
}
