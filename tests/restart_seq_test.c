// SPDX-License-Identifier: GPL-3.0-or-later
// Host test: the register writes of the PC link's 'X' restart (src/port.c reboot(), built with -DPORT_HOST_TEST so it returns instead of
// spinning). Expected, as RadioFoundry's hrc_restart: unlock, EN off, the 1 ms load, the reset load, a feed, EN on, then the 32 s load with
// NO feed after the enable, then lock. Nothing else in the watchdog; no other register is written. A model of the register
// writes only: whether the chip then runs the boot ROM's serial window is for the radio to show.
// Build/run: sh tests/restart_seq_test.sh
#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include "port.h"
#include "settings.h"
#define WDT_BASE 0x14010000u
static uint8_t pcq[256]; static int pcq_h, pcq_t;
static uint8_t out[4096]; static int on;
static volatile uint32_t cell[16], thr = 0x100, other, wcell;
static struct { uint32_t off, val; } log_[64]; static int nlog; static uintptr_t pend; static int other_writes;
static void flush_pending(void) { if (pend) { if (nlog < 64) { log_[nlog].off = (uint32_t)(pend - WDT_BASE); log_[nlog].val = wcell; nlog++; } pend = 0; } }
volatile uint32_t *host_reg(uintptr_t a)
{
	flush_pending();
	if (thr != 0x100) { if (on < (int)sizeof out) out[on++] = (uint8_t)thr; thr = 0x100; }
	if (a >= WDT_BASE && a < WDT_BASE + 0x100) { pend = a; return &wcell; }
	if (a < 0x14030000u || a >= 0x14031000u) { other_writes++; return &other; }
	uint32_t o = (uint32_t)(a - 0x14030000u);
	if (o == 0x14) { cell[0] = (pcq_t != pcq_h ? 1u : 0u) | 0x60u; return &cell[0]; }
	if (o == 0x7C) { cell[1] = 2u; return &cell[1]; }
	if (o == 0x00) { if (pcq_t != pcq_h) { cell[2] = pcq[pcq_t++]; return &cell[2]; } thr = 0x100; return &thr; }
	return &other;
}
static int done;
void host_reboot_done(void) { flush_pending(); done = 1; }
extern void (*isr)(void); extern uint32_t tk;
saved_t saved; uint8_t wxs[48];
static int fails, oks;
#define CHECK(c, m) do { if (c) { oks++; } else { fails++; printf("FAIL %s\n", m); } } while (0)
int main(void)
{
	saved.magic = 0x57580335u; port_init();
	uint8_t f[6] = { 0xAB, 0xCD, 'X', 0, 0, 'X' }; for (int i = 0; i < 6; i++) pcq[pcq_h++] = f[i];
	if (isr) isr();
	for (int k = 0; k < 400 && !done; k++) { tk += 84000 * 5; port_poll(); }
	CHECK(on >= 7 && out[2] == ('X' | 0x80) && out[5] == 1, "'X' answers 1 first");
	CHECK(done, "the restart ran (after the answer)");
	// the sequence in the watchdog block (offsets from 0x14010000)
	const uint32_t hi1 = (uint32_t)(((1ull << 35) - 24000u) >> 32) & 7u, lo1 = (uint32_t)((1ull << 35) - 24000u);
	const uint32_t hi32 = (uint32_t)(((1ull << 35) - 24000ull * 32000u) >> 32) & 7u, lo32 = (uint32_t)((1ull << 35) - 24000ull * 32000u);
	struct { uint32_t off, val; } want[] = { {0x00, 0x5ADA7200u}, {0x10, 0}, {0x04, hi1}, {0x08, lo1}, {0x0C, 0x03F80000u}, {0x14, 0x55AADD22u},
	                                       {0x10, 1}, {0x04, hi32}, {0x08, lo32}, {0x00, 0} };
	int n = (int)(sizeof want / sizeof want[0]), ok = nlog >= n;
	int base = nlog - n; if (base < 0) base = 0;
	for (int i = 0; ok && i < n; i++) if (log_[base + i].off != want[i].off || log_[base + i].val != want[i].val) { ok = 0; printf("  step %d: got +0x%02X=%08X want +0x%02X=%08X\n", i, log_[base+i].off, log_[base+i].val, want[i].off, want[i].val); }
	CHECK(ok, "watchdog writes: unlock, off, 1 ms load, reset load, feed, on, 32 s load (no feed), lock");
	int feed_after_on = 0, seen_on = 0; for (int i = base; i < nlog; i++) { if (log_[i].off == 0x10 && log_[i].val == 1) seen_on = 1; else if (seen_on && log_[i].off == 0x14) feed_after_on = 1; }
	CHECK(!feed_after_on, "no feed after the watchdog is enabled");
	CHECK((((uint64_t)hi32 << 32 | lo32)) + 24000ull * 32000u == (1ull << 35) && (((uint64_t)hi1 << 32 | lo1)) + 24000u == (1ull << 35), "the loads are 1 ms and 32 s of counts at 24 MHz");
	printf("%d ok, %d fail\n", oks, fails);
	return fails != 0;
}
