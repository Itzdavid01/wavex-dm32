// SPDX-License-Identifier: GPL-3.0-or-later
// Host test: the read-only calibration command 'a' through the real src/port.c. The "flash" is a model: reads come from a
// 16 KB image with a fake calibration page at 0x2000; writes and erases are not stubbed at all (flash_save is the only write
// path port.c links, it counts and fails the test). Checks: 'a' asks (page, radio ID, 0x16D), 'a' reads parts of the page, the
// same read twice is identical, refusals (no page, too long, past the page, wrong size), and no write happened.
// Build: see tests/cal_link_test.sh
#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include "port.h"
#include "settings.h"
#define UART_LSR 0x14u
#define UART_THR 0x00u
#define UART_USR 0x7Cu
static uint8_t pcq[8192]; static int pcq_h, pcq_t;
static uint8_t out[8192]; static int on;
static volatile uint32_t cell[16], thr = 0x100, other;
volatile uint32_t *host_reg(uintptr_t a)
{
	if (thr != 0x100) { if (on < (int)sizeof out) out[on++] = (uint8_t)thr; thr = 0x100; }
	if (a < 0x14030000u || a >= 0x14031000u) return &other;
	uint32_t o = (uint32_t)(a - 0x14030000u);
	if (o == UART_LSR) { cell[0] = (pcq_t != pcq_h ? 1u : 0u) | 0x60u; return &cell[0]; }
	if (o == UART_USR) { cell[1] = 2u; return &cell[1]; }
	if (o == UART_THR) { if (pcq_t != pcq_h) { cell[2] = pcq[pcq_t++]; return &cell[2]; } thr = 0x100; return &thr; }
	return &other;
}
extern void (*isr)(void);
saved_t saved; uint8_t wxs[WX_N];
// the model flash and the calibration stubs
static uint8_t fl[0x4000], fl0[0x4000]; static int nwrites, page = 0x2000;
int flash_read(uint32_t a, void *b, uint32_t n) { if (a + n > sizeof fl) return 0; memcpy(b, fl + a, n); return 1; }
uint32_t cal_page(void) { return (uint32_t)page; }
uint32_t cal_radio_id(void) { return 0xC0FFEE42u; }
static int fails, oks;
#define CHECK(c, m) do { if (c) { oks++; } else { fails++; printf("FAIL %s\n", m); } } while (0)
static void send_raw(const uint8_t *p, int n) { for (int i = 0; i < n; i++) pcq[pcq_h++ & 8191] = p[i]; pcq_h &= 0xFFFFF; }
static void pump(void) { if (isr) isr(); for (int k = 0; k < 20; k++) port_poll(); }
static int ask(char cmd, const uint8_t *p, int n)
{
	uint8_t f[1100]; f[0] = 0xAB; f[1] = 0xCD; f[2] = (uint8_t)cmd; f[3] = (uint8_t)n; f[4] = (uint8_t)(n >> 8); memcpy(f + 5, p, n);
	uint8_t s = 0; for (int i = 2; i < 5 + n; i++) s += f[i]; f[5 + n] = s;
	on = 0; send_raw(f, n + 6); pump(); return on;
}
static int reply_ok(char cmd, const uint8_t **pl, int *pn)
{
	if (on < 6 || out[0] != 0xAB || out[1] != 0xCD || out[2] != ((uint8_t)cmd | 0x80)) return 0;
	int n = out[3] | out[4] << 8; if (on != n + 6) return 0;
	uint8_t s = 0; for (int i = 2; i < 5 + n; i++) s += out[i]; if (s != out[5 + n]) return 0;
	*pl = out + 5; *pn = n; return 1;
}
static void rd(uint16_t off, uint16_t len) { uint8_t q[4] = { (uint8_t)off, (uint8_t)(off >> 8), (uint8_t)len, (uint8_t)(len >> 8) }; ask('a', q, 4); }
int main(void)
{
	for (int i = 0; i < (int)sizeof fl; i++) fl[i] = (uint8_t)(i * 7 + 3);
	memcpy(fl0, fl, sizeof fl);
	saved.magic = 0x57580335u; port_init();
	const uint8_t *pl; int pn;
	ask('N', 0, 0); CHECK(reply_ok('N', &pl, &pn) && pn == 16 && (pl[13] & 96) == 96, "'N' byte 13 says it knows 'a' and 'x' (bits 5 and 6)");
	ask('a', 0, 0); CHECK(reply_ok('a', &pl, &pn) && pn == 16, "'a' asks: 16 bytes");
	uint32_t v[4]; memcpy(v, pl, 16); CHECK(v[0] == 0x2000 && v[1] == 0xC0FFEE42u && v[2] == 0x16D, "page, radio ID, working image size");
	// read the whole 4 KB page in 512-byte parts, twice
	static uint8_t c1[4096], c2[4096]; int good = 1;
	for (int pass = 0; pass < 2; pass++) for (int o = 0; o < 4096; o += 512) {
		rd((uint16_t)o, 512); if (!reply_ok('a', &pl, &pn) || pn != 512) { good = 0; continue; } memcpy((pass ? c2 : c1) + o, pl, 512); }
	CHECK(good, "eight 512-byte parts, twice, all well-formed");
	CHECK(!memcmp(c1, fl + 0x2000, 4096), "the page read equals the flash page");
	CHECK(!memcmp(c1, c2, 4096), "two reads are identical");
	rd(0xFFF, 1); CHECK(reply_ok('a', &pl, &pn) && pn == 1 && pl[0] == fl[0x2FFF], "the last byte (the marker position)");
	rd(0, 513); CHECK(reply_ok('a', &pl, &pn) && pn == 1 && pl[0] == 0, "513 bytes refused");
	rd(0xFFF, 2); CHECK(reply_ok('a', &pl, &pn) && pn == 1 && pl[0] == 0, "past the end of the page refused");
	rd(0, 0); CHECK(reply_ok('a', &pl, &pn) && pn == 1 && pl[0] == 0, "zero length refused");
	{ uint8_t q[3] = { 0, 0, 1 }; ask('a', q, 3); CHECK(reply_ok('a', &pl, &pn) && pn == 1 && pl[0] == 0, "a wrong payload size refused"); }
	for (int i = 0; i < WX_N; i++) wxs[i] = (uint8_t)(0x40 + i);
	ask('x', 0, 0); CHECK(reply_ok('x', &pl, &pn) && pn == WX_N && !memcmp(pl, wxs, WX_N), "'x' returns the 48 WaveX settings bytes (Call sign ID, Morse pitch, Hear only, keys)");
	ask('x', 0, 0); { uint8_t a1[WX_N]; memcpy(a1, pl, WX_N); ask('x', 0, 0); CHECK(reply_ok('x', &pl, &pn) && !memcmp(a1, pl, WX_N), "'x' twice: identical"); }
	page = 0; ask('a', 0, 0); memcpy(v, out + 5, 16); CHECK(v[0] == 0, "no calibration page: page 0");
	rd(0, 16); CHECK(reply_ok('a', &pl, &pn) && pn == 1 && pl[0] == 0, "no calibration page: reads refused");
	page = 0x2000;
	CHECK(!memcmp(fl, fl0, sizeof fl) && nwrites == 0, "nothing in the flash model changed");
	printf("%d ok, %d fail\n", oks, fails);
	return fails != 0;
}
int flash_save() { nwrites++; return 1; }
