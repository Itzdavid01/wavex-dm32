// SPDX-License-Identifier: GPL-3.0-or-later
// Host-only regression checks for the cable's PPP, rigctld and HTTP parsers.
// Include the implementation to exercise the actual bounded buffers and parsers.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "net.c"
radio_view_t rv;
rf_status_t rf;
gps_t gps;
page_t pages[NPAGERMSG];
station_t stations[NSTATIONS];
int npages, nstations;
uint32_t pocsag_syncs, flex_syncs;
static int tx_calls, last_tx, tune_calls, keys, frames, fails, checks;
static const char *mode = "Robot 36";
static uint32_t hz;
void net_out(const uint8_t *p, int n) { (void)p; (void)n; frames++; }
int port_line_busy(void) { return 0; }
void ui_refresh(void) {}
void ui_key(int k) { (void)k; keys++; }
int radio_ptt(int d) { tx_calls++; last_tx = d; rv.tx = (uint8_t)d; return 1; }
uint32_t rf_rx_max(void) { return 1300000000u; }
void radio_vfo(uint32_t v) { hz = v; tune_calls++; }
int cat_set_hz(int w, uint32_t v) { (void)w; if (v < 16000000 || v > rf_rx_max()) return 0; radio_vfo(v); return 1; }
uint32_t cat_get(int w) { (void)w; return hz; }
int cat_vfo(int b) { (void)b; return 0; }
int cat_split(int b) { (void)b; return 0; }
int cat_md(int set) { return set < 0 ? 4 : 1; }
uint16_t cat_tone(int rx, int set, uint16_t t) { (void)rx; (void)set; return t; }
int iddb_find(uint32_t id, char c[8], char n[16]) { (void)id; (void)c; (void)n; return 0; }
const char *sstv_mode(void) { return mode; }
int sstv_busy(void) { return 0; }
int sstv_pct(void) { return 0; }
uint32_t sstv_count(void) { return 0; }
static void ck(const char *w, int ok) { checks++; if (!ok) { printf("FAIL %s\n", w); fails++; } }
static void rig(tcb_t *c, const char *s) { char l[256]; strcpy(l, s); c->dyn_n = 0; rig_line(c, l); }
static int reply_is(const tcb_t *c, const char *s) { return c->dyn_n == (int)strlen(s) && !memcmp(c->dyn, s, strlen(s)); }
// Use the input parser's normal path (flag framing and FCS).
static void frame_byte(uint8_t b) { if (b == 0x7d || b == 0x7e || b < 0x20) { net_byte(0x7d); net_byte(b ^ 0x20); } else net_byte(b); }
static void send_frame(const uint8_t *p, int len)
{
	uint16_t crc = 0xffff;
	net_byte(0x7e);
	for (int i = 0; i < len; i++) { crc = fcs16(crc, p[i]); frame_byte(p[i]); }
	crc = (uint16_t)~crc; frame_byte((uint8_t)crc); frame_byte((uint8_t)(crc >> 8)); net_byte(0x7e);
}
static void test_commands(void)
{
	tcb_t c = {0};
	rig(&c, "T"); ck("missing PTT value rejected", tx_calls == 0 && reply_is(&c, "RPRT -1\n"));
	rig(&c, "T nonsense"); ck("non-numeric PTT rejected", tx_calls == 0 && reply_is(&c, "RPRT -1\n"));
	rig(&c, "Tjunk 1"); ck("invalid command cannot key", tx_calls == 0);
	rig(&c, "T 1x"); ck("invalid PTT suffix rejected", tx_calls == 0);
	rig(&c, "\\set_ptt 1"); ck("normal PTT on", tx_calls == 1 && last_tx && reply_is(&c, "RPRT 0\n"));
	rig(&c, "T 0 "); ck("normal PTT off", tx_calls == 2 && !last_tx);
	rig(&c, "F 1200000000.000000"); ck("valid upper RX range", hz == 1200000000 && tune_calls == 1);
	rig(&c, "F 4440467296"); ck("overflowing frequency refused", tune_calls == 1);
	rig(&c, "F 145500000oops"); ck("trailing invalid frequency refused", tune_calls == 1);
	// The first chunk of a line is larger than the TCP line buffer.
	int calls = tx_calls; memset(c.in, 'X', sizeof c.in); c.in_n = sizeof c.in; rigctl(&c);
	memcpy(c.in, "T 1\nT 0\n", 8); c.in_n = 8; rigctl(&c);
	ck("overlong line suffix discarded, next line accepted", tx_calls == calls + 1 && !last_tx);
	calls = tx_calls; memcpy(c.in, "T 1\0ignored\n", 12); c.in_n = 12; rigctl(&c);
	ck("embedded NUL in PTT rejected", tx_calls == calls);
}
static void test_ppp(void)
{
	// A large configuration request can fit in the decoder but its escaped reply may not fit.
	uint8_t big[1004] = {0xff, 3, 0xc0, 0x21, 1, 3, 0x03, 0xe8};
	for (int i = 8; i < (int)sizeof big; i += 6) { big[i] = 2; big[i + 1] = 6; }
	net_reset(); frames = 0; send_frame(big, sizeof big);
	ck("oversized encoded reply not emitted or marked acknowledged", !frames && !cp[LCP].acked_them);
	uint8_t small[] = {0xff, 3, 0xc0, 0x21, 1, 4, 0, 4};
	send_frame(small, sizeof small); ck("normal configure still works", frames == 2 && cp[LCP].acked_them);
	uint8_t ack[] = {0xff, 3, 0xc0, 0x21, 2, cp[LCP].id, 0, 4};
	send_frame(ack, sizeof ack); ck("LCP opens normally", lcp_open);
	// Valid checksum, but address/control bytes without a protocol field.
	uint8_t short_frame[] = {0xff, 3}; frames = 0;
	send_frame(short_frame, sizeof short_frame); ck("truncated PPP protocol discarded", frames == 0);
}
static void test_http(void)
{
	npages = 1; nstations = 1; pages[0].ric = 1234567; strcpy(pages[0].text, "pager");
	int idx = list_from("/pages.json?i=4294967295 ");
	ck("list index never negative", idx >= 0);
	if (idx >= 0) { char b[512]; pages_json(b, idx); ck("bad list index returns empty list", strstr(b, "\"p\":[]") != 0); }
	tcb_t c = {0};
	const char *r = "GET /tune?mhz=4440.467296 HTTP/1.0\r\n\r\n";
	memcpy(c.in, r, strlen(r)); c.in_n = (int)strlen(r); int old = tune_calls;
	http(&c); ck("overflowed HTTP tune rejected", tune_calls == old);
	memset(&c, 0, sizeof c); r = "GET /tune?mhz=145.52 HTTP/1.0\r\n\r\n";
	memcpy(c.in, r, strlen(r)); c.in_n = (int)strlen(r); http(&c);
	ck("valid HTTP tune accepted", tune_calls == old + 1 && hz == 145520000);
	// The mode can be shorter than the fixed twelve-byte SSTV field.
	ip_open = 1; static uint16_t row[SSTV_W]; frames = 0;
	net_sstv_row(row, 0, 1); net_poll(20); ck("SSTV row with short mode sent", frames == 1);
}
int main(int argc, char **argv)
{
	if (argc == 1 || !strcmp(argv[1], "commands")) test_commands();
	if (argc == 1 || !strcmp(argv[1], "http")) test_http();
	if (argc == 1 || !strcmp(argv[1], "ppp")) test_ppp();
	printf("net_regression_test: %d of %d checks passed\n", checks - fails, checks);
	return fails != 0;
}
