// SPDX-License-Identifier: GPL-3.0-or-later
// Host test: the PC link's 'j' restart through the real src/port.c (built with -DWAVEX_RESTART): the answer, the refusal while the radio
// transmits, what is saved before it, and 'X' as it was.   sh tests/restart_seq_test.sh
#include <setjmp.h>
#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include "port.h"
#include "settings.h"
#include "ui.h"
static uint8_t pcq[256]; static int pcq_h, pcq_t;
static uint8_t out[4096]; static int on;
static volatile uint32_t cell[4], thr = 0x100, other;
static int wdt;			// touches of the watchdog ('X')
volatile uint32_t *host_reg(uintptr_t a)
{
	if (thr != 0x100) { if (on < (int)sizeof out) out[on++] = (uint8_t)thr; thr = 0x100; }
	if (a >= 0x14010000u && a < 0x14010100u) { wdt++; return &other; }
	if (a == 0x14030014u) { cell[0] = (pcq_t != pcq_h ? 1u : 0u) | 0x60u; return &cell[0]; }
	if (a == 0x1403007Cu) { cell[1] = 2u; return &cell[1]; }
	if (a == 0x14030000u) { if (pcq_t != pcq_h) { cell[2] = pcq[pcq_t++]; return &cell[2]; } return &thr; }
	return &other;
}
extern void (*isr)(void); extern uint32_t tk;
saved_t saved; uint8_t wxs[48];
static int fm, dmr; int rf_transmitting(void) { return fm; } int dmr_transmitting(void) { return dmr; }
static char ev[64]; static int nev;	// what happened, in order: t the track saved, s the settings saved, i interrupts off, R the chip restarted, X the watchdog restart
static void did(char c) { if (nev < 60) ev[nev++] = c; ev[nev] = 0; }
void track_flush(void) { did('t'); } void settings_flush(void) { did('s'); } uint32_t irq_off(void) { did('i'); return 0; }
static jmp_buf gone;
void restart_chip(void) { did('R'); longjmp(gone, 1); }
static int xdone; void host_reboot_done(void) { xdone = 1; }
static int fails, oks;
#define CHECK(c, m) do { if (c) { oks++; } else { fails++; printf("FAIL %s (%s)\n", m, ev); } } while (0)
static void send(uint8_t c) { uint8_t f[6] = { 0xAB, 0xCD, c, 0, 0, c }; on = 0; for (int i = 0; i < 6; i++) { pcq[pcq_h] = f[i]; pcq_h = (pcq_h + 1) % 256; } pcq_t %= 256; if (isr) isr(); }
// polls for about ms; 1: the chip was restarted
static int run(int ms) { nev = 0; ev[0] = 0; if (setjmp(gone)) return 1; for (int k = 0; k < ms / 5; k++) port_poll(); host_reg(0); return 0; }
static int answer(uint8_t c) { host_reg(0); for (int i = 0; i + 6 < on; i++) if (out[i] == 0xAB && out[i + 1] == 0xCD && out[i + 2] == (c | 0x80) && out[i + 3] == 1) return out[i + 5]; return -1; }
int main(void)
{
	saved.magic = 0x57580335u; port_init();
	send('j'); int r = run(3000);
	CHECK(answer('j') == 1, "'j' answers 1");
	CHECK(r, "then the chip is restarted");
	CHECK(nev >= 4 && !strcmp(ev + nev - 4, "tsiR"), "the track and the settings saved, interrupts off, then the restart");
	CHECK(!wdt, "it doesn't touch the watchdog itself (the routine does)");
	for (int k = 0; k < 3; k++) {
		rv.tx = k == 0; fm = k == 1; dmr = k == 2;
		send('j'); r = run(3000);
		CHECK(answer('j') == 0 && !r && !strchr(ev, 'R') && !strchr(ev, 's'), "refused while it transmits");
	}
	rv.tx = 0; fm = dmr = 0;
	send('j'); r = run(3000); CHECK(r && answer('j') == 1, "taken again after a refusal");
	// a key pressed between the answer and the restart: called off, and the link goes on
	send('j'); for (int k = 0; k < 40 && answer('j') < 0; k++) port_poll();
	CHECK(answer('j') == 1, "answered"); rv.tx = 1; r = run(3000);
	CHECK(!r && !strchr(ev, 'R') && !strchr(ev, 's'), "called off when it transmits by then");
	rv.tx = 0; r = run(3000); CHECK(!r, "and not done later by itself");
	send('S'); run(100); { int ok = 0; for (int i = 0; i + 2 < on; i++) ok |= out[i] == 0xAB && out[i + 1] == 0xCD && out[i + 2] == ('S' | 0x80); CHECK(ok, "the link still answers"); }
	// 'X' is the watchdog restart, as ever, after a 'j' called off too
	CHECK(!wdt && !xdone, "nothing touched the watchdog so far"); send('X'); r = run(3000);
	CHECK(answer('X') == 1 && xdone && wdt && !r && !strchr(ev, 'R'), "'X' is still the watchdog restart");
	printf("%d ok, %d fail\n", oks, fails);
	return fails != 0;
}
