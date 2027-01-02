// SPDX-License-Identifier: GPL-3.0-or-later
// Host test: the PC link's real framing, src/port.c itself (not a copy), for the commands the test driver uses: 'l' (transmit
// lock), 'g' (screen report), 'S' (status byte 60) and 'P' (a key), plus a bad checksum, a cut frame, and a command this
// firmware does not know (what an older radio answers to 'l' and 'g'). The UART is a pair of queues: bytes the PC sends are fed
// through the interrupt routine port_init registered, what the radio writes is collected. Everything else port.c calls is a stub.
// Build (port.c is compiled from a copy beside a copy of hw.h whose REG() goes to host_reg(); port.c itself is unchanged):
//   mkdir -p build/hostport && sed 's|^#define REG(a).*|volatile uint32_t *host_reg(uintptr_t a);\n#define REG(a) (*host_reg((uintptr_t)(a)))|' src/hw.h > build/hostport/hw.h \
//     && cp src/port.c build/hostport/ && gcc -O0 -w -Isrc -o build/port_link_test tests/port_link_test.c tests/port_link_stubs.c build/hostport/port.c && build/port_link_test
#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include "port.h"
#include "settings.h"
#define UART_LSR 0x14u
#define UART_THR 0x00u
#define UART_USR 0x7Cu
static uint8_t pcq[8192]; static int pcq_h, pcq_t;		// PC to radio
static uint8_t out[8192]; static int on;			// radio to PC
static volatile uint32_t cell[16], thr = 0x100, other;
volatile uint32_t *host_reg(uintptr_t a)
{
	if (thr != 0x100) { if (on < (int)sizeof out) out[on++] = (uint8_t)thr; thr = 0x100; }	// a byte was written to THR since the last call
	if (a < 0x14030000u || a >= 0x14031000u) return &other;
	uint32_t o = (uint32_t)(a - 0x14030000u);
	if (o == UART_LSR) { cell[0] = (pcq_t != pcq_h ? 1u : 0u) | 0x60u; return &cell[0]; }
	if (o == UART_USR) { cell[1] = 2u; return &cell[1]; }
	if (o == UART_THR) { if (pcq_t != pcq_h) { cell[2] = pcq[pcq_t++]; return &cell[2]; } thr = 0x100; return &thr; }	// (a read gets the next byte, a write lands in thr)
	return &other;
}
// (the stubs for everything else port.c calls are in tests/port_link_stubs.c; here: what the test looks at)
extern int rf_tx_locked(void); extern void rf_tx_lock(int);
extern int keys[32], nkeys; extern void (*isr)(void); extern uint32_t tk;
saved_t saved;
// ---- the PC side
static int fails, oks;
#define CHECK(c, m) do { if (c) { oks++; } else { fails++; printf("FAIL %s\n", m); } } while (0)
static void send_raw(const uint8_t *p, int n) { for (int i = 0; i < n; i++) pcq[pcq_h++ & 8191] = p[i]; pcq_h &= 0xFFFFF; }
static void pump(void) { if (isr) isr(); for (int k = 0; k < 20; k++) port_poll(); }
static int ask(char cmd, const uint8_t *p, int n, int sum_off)
{
	uint8_t f[1100]; f[0] = 0xAB; f[1] = 0xCD; f[2] = (uint8_t)cmd; f[3] = (uint8_t)n; f[4] = (uint8_t)(n >> 8); memcpy(f + 5, p, n);
	uint8_t s = 0; for (int i = 2; i < 5 + n; i++) s += f[i]; f[5 + n] = (uint8_t)(s + sum_off);
	on = 0; send_raw(f, n + 6); pump(); return on;
}
static int ask_big(char cmd, const uint8_t *p, int n)	// (a frame of 1 KB takes more than one pass to read)
{
	uint8_t f[1100]; f[0] = 0xAB; f[1] = 0xCD; f[2] = (uint8_t)cmd; f[3] = (uint8_t)n; f[4] = (uint8_t)(n >> 8); memcpy(f + 5, p, n);
	uint8_t s = 0; for (int i = 2; i < 5 + n; i++) s += f[i]; f[5 + n] = s;
	pcq_h = pcq_t = 0; on = 0; send_raw(f, n + 6); for (int k = 0; k < 400; k++) pump(); return on;	// (the test queue does not wrap on the read side: empty, so start again)
}
// the reply as the PC would parse it: AB CD cmd|0x80 len16 payload sum; 0 if not whole or the sum is wrong
static int reply_ok(char cmd, const uint8_t **pl, int *pn)
{
	if (on < 6 || out[0] != 0xAB || out[1] != 0xCD || out[2] != ((uint8_t)cmd | 0x80)) return 0;
	int n = out[3] | out[4] << 8; if (on != n + 6) return 0;
	uint8_t s = 0; for (int i = 2; i < 5 + n; i++) s += out[i]; if (s != out[5 + n]) return 0;
	*pl = out + 5; *pn = n; return 1;
}
int main(int argc, char **argv)
{
	pcq_h = pcq_t = 0; saved.x[101] = 0; saved.magic = 0x57580335u;
	port_init(); CHECK(isr != 0, "port_init registered the UART interrupt routine");
	const uint8_t *pl; int pn, one = 1, zero = 0;
	if (argc > 1) {		// "old": the port.c of a build before 'l' and 'g' (the release 3 firmware): the driver must be able to tell
		ask('l', 0, 0, 0); CHECK(reply_ok('l', &pl, &pn) && pn == 1 && pl[0] == 0 && !rf_tx_locked(), "old firmware: 'l' is refused with one 0 byte, no lock");
		uint8_t on_[1] = { 1 }; ask('l', on_, 1, 0); CHECK(reply_ok('l', &pl, &pn) && pn == 1 && pl[0] == 0 && !rf_tx_locked(), "old firmware: 'l' 1 is refused too, the lock is not set");
		ask('g', 0, 0, 0); CHECK(reply_ok('g', &pl, &pn) && pn == 1 && pl[0] == 0, "old firmware: 'g' is refused with one 0 byte");
		ask('S', 0, 0, 0); CHECK(reply_ok('S', &pl, &pn) && pn == 64 && pl[60] == 0, "old firmware: status byte 60 is 0");
		printf("%d ok, %d fail\n", oks, fails); return fails != 0;
	}
	ask('l', 0, 0, 0); CHECK(reply_ok('l', &pl, &pn) && pn == 1 && pl[0] == 0, "'l' with no payload asks: lock is off");
	uint8_t on1[1] = { 1 }; ask('l', on1, 1, 0);
	CHECK(reply_ok('l', &pl, &pn) && pn == 1 && pl[0] == 1 && rf_tx_locked() == 1, "'l' 1: the lock is on and the reply says so");
	ask('l', 0, 0, 0); CHECK(reply_ok('l', &pl, &pn) && pl[0] == 1, "'l' asks again: still on");
	ask('S', 0, 0, 0); CHECK(reply_ok('S', &pl, &pn) && pn == 64 && pl[60] == 1, "'S' status byte 60 is 1 with the lock on");
	ask('N', 0, 0, 0); CHECK(reply_ok('N', &pl, &pn) && pn == 16 && (pl[13] & 128) && (pl[13] & 31) == 31, "'N' byte 13 bit 7: this firmware has the transmit lock setting and key 27 (the older bits stay)");
	CHECK(pl[14] & 1, "'N' byte 14 bit 0: this firmware has key action 28, Set NAC");
	CHECK(pl[14] & 2, "'N' byte 14 bit 1: the quick menu's slot choice 24 is Set NAC");
	CHECK(pl[14] & 8, "'N' byte 14 bit 3: key action 30, Talkaround, exists and the quick menu's slot choice 25 is Talkaround");
	CHECK(!(pl[14] & ~11), "'N' byte 14: no other bit set yet");
	ask('g', 0, 0, 0);
	CHECK(reply_ok('g', &pl, &pn) && pn == 64 && pl[0] == 1 && pl[1] == 2 && pl[4] == 5 && !strcmp((const char *)pl + 16, "Settings") && !strcmp((const char *)pl + 48, "Squelch"), "'g' returns the 64-byte screen report");
	uint8_t key[1] = { 13 }; nkeys = 0; ask('P', key, 1, 0); CHECK(reply_ok('P', &pl, &pn) && nkeys == 1 && keys[0] == 13, "'P' 13 presses OK");
	uint8_t off0[1] = { 0 }; ask('l', off0, 1, 0); CHECK(reply_ok('l', &pl, &pn) && pl[0] == 0 && rf_tx_locked() == 0, "'l' 0 turns it off");
	ask('S', 0, 0, 0); CHECK(reply_ok('S', &pl, &pn) && pl[60] == 0, "'S' byte 60 is 0 with the lock off");
	// a channel sector written over the cable (upstream 1.8, talk groups 0 until a restart): the decoded channels are forgotten; the header (sector 0) reloads
	{
		extern int chans_cache_clears, chans_reloads; static uint8_t h[3 + 1024];
		int c0 = chans_cache_clears, r0 = chans_reloads;
		for (int part = 0; part < 4; part++) { h[0] = 5; h[1] = 0; h[2] = (uint8_t)part; ask_big('H', h, 3 + 1024); }
		CHECK(reply_ok('H', &pl, &pn) && pl[0] == 1 && chans_cache_clears == c0 + 1 && chans_reloads == r0, "'H' sector 5 written: the channel cache is cleared once, no reload");
		for (int part = 0; part < 4; part++) { h[0] = 0; h[1] = 0; h[2] = (uint8_t)part; ask_big('H', h, 3 + 1024); }
		CHECK(reply_ok('H', &pl, &pn) && pl[0] == 1 && chans_reloads == r0 + 1, "'H' sector 0 (the header) written: the channels reload");
	}
	// a bad checksum: no answer, nothing done, and the next good frame still works
	uint32_t bad0 = port_errors(); ask('l', on1, 1, 1);
	CHECK(on == 0 && rf_tx_locked() == 0 && port_errors() == bad0 + 1, "'l' 1 with a wrong checksum: no answer, lock not set, counted as an error");
	ask('l', on1, 1, 0); CHECK(reply_ok('l', &pl, &pn) && pl[0] == 1, "the next good frame works");
	ask('g', 0, 0, 255); CHECK(on == 0, "'g' with a wrong checksum: no answer");
	// a frame cut short (the PC stops after 4 bytes): nothing, then it times out and a whole frame works
	{ uint8_t cut[4] = { 0xAB, 0xCD, 'g', 0 }; on = 0; send_raw(cut, 4); pump(); CHECK(on == 0, "a cut frame gets no answer");
	  for (int i = 0; i < 400; i++) { tk += 84000 * 5; port_poll(); }	// 500 ms of nothing
	  ask('l', off0, 1, 0); CHECK(reply_ok('l', &pl, &pn) && pl[0] == 0, "after the cut frame times out, the next frame is read from its start"); }
	// a command this firmware does not know (what an older radio answers to 'l' and 'g'): one byte 0, in a normal frame
	ask('Q', 0, 0, 0); CHECK(reply_ok('Q', &pl, &pn) && pn == 1 && pl[0] == 0, "an unknown command is refused with a 0 byte: the driver can tell an older radio");
	(void)one; (void)zero;
	printf("%d ok, %d fail\n", oks, fails);
	return fails != 0;
}
