// SPDX-License-Identifier: GPL-3.0-or-later
// callid.h for tests/callid_test.c, answered by the machine code of the built radio image (csky2c.py): the same test, on the
// instructions the radio runs, C or Rust. Pointers are copied into the radio's memory and back.
#include "image.h"
#include "../../src/callid.h"

static uint32_t go(const char *name, int n, const uint32_t *a) { return image_call(sym(name), n, a); }
#define GO(name, ...) go(name, (int)(sizeof((uint32_t[]){ __VA_ARGS__ }) / 4), (uint32_t[]){ __VA_ARGS__ })
#define BUF(i) (SPARE + 0x400u * (i))
#define DEC (SPARE + 0x4000u)
static uint32_t str(int i, const char *s) { if (!s) return 0; strcpy((char *)ram + (BUF(i) - RAM), s); return BUF(i); }
static const char *host(uint32_t a) { return (const char *)at(a, 1, 0); }


int cid_gmrs_hz(uint32_t hz) { return (int)GO("cid_gmrs_hz", hz); }
const char *cid_pick(uint32_t hz, const char *r, const char *h, const char *g, const char *t, int tg) { return host(GO("cid_pick", hz, str(0, r), str(1, h), str(2, g), str(3, t), (uint32_t)tg)); }
int cid_method(int m, uint32_t hz, int ham, const char **why) { int v = (int)GO("cid_method", (uint32_t)m, hz, (uint32_t)ham, why ? BUF(0) : 0); if (why) *why = host(W_(BUF(0))); return v; }
int cid_text_ok(const char *s) { return (int)GO("cid_text_ok", str(0, s)); }
void cid_pack(const char *s, int n, uint8_t *out, int bytes) { GO("cid_pack", str(0, s), (uint32_t)n, BUF(1), (uint32_t)bytes); memcpy(out, host(BUF(1)), (size_t)bytes); }
void cid_unpack(const uint8_t *in, int bytes, char *out, int n) { memcpy(ram + (BUF(0) - RAM), in, (size_t)bytes); GO("cid_unpack", BUF(0), (uint32_t)bytes, BUF(1), (uint32_t)n); strcpy(out, host(BUF(1))); }
int cid_tone_hz(uint8_t b) { return (int)GO("cid_tone_hz", b); }
uint8_t cid_tone_byte(uint8_t old, int hz) { return (uint8_t)GO("cid_tone_byte", old, (uint32_t)hz); }
void cid_set_tone(int hz) { GO("cid_set_tone", (uint32_t)hz); }
void cid_clock_reset(void) { GO("cid_clock_reset", 0); }
void cid_over_start(uint32_t now, int g) { GO("cid_over_start", now, (uint32_t)g); }
uint32_t cid_clock_left(uint32_t now, int g) { return GO("cid_clock_left", now, (uint32_t)g); }
int cid_is_due(uint32_t now, int g, int when) { return (int)GO("cid_is_due", now, (uint32_t)g, (uint32_t)when); }
uint32_t cid_voice_ms(const char *s, uint32_t lead) { return GO("cid_voice_ms", str(0, s), lead); }
uint32_t cid_cw_ms(const char *s, uint32_t lead) { return GO("cid_cw_ms", str(0, s), lead); }
const char *cid_why(void) { return host(GO("cid_why", 0)); }
// cid_active is not in the image (the firmware never asks): what it would say, from the answers of the calls that are
static int on;
int cid_active(void) { return on; }
int cid_done_ok(void) { return (int)GO("cid_done_ok", 0); }
void cid_abort(const char *w) { static int i; on = 0; GO("cid_abort", str(4 + (i++ & 3), w)); }	// (cid_why gives this pointer back: each text its own place)
int cid_start(uint32_t now, const char *s, int method, uint32_t hz, int mode, int batt, void *dec, int level, uint32_t lead)
{ return on = (int)GO("cid_start", now, str(0, s), (uint32_t)method, hz, (uint32_t)mode, (uint32_t)batt, dec ? DEC : 0, (uint32_t)level, lead); }
void cid_set_preview(void) { GO("cid_set_preview", 0); }
int cid_tick(uint32_t now, const cid_in_t *in) { if (in) memcpy(ram + (BUF(0) - RAM), in, sizeof *in); int v = (int)GO("cid_tick", now, in ? BUF(0) : 0); if (v == CID_UNKEY) on = 0; return v; }
int cid_tone(uint32_t now) { return (int)GO("cid_tone", now); }
void cid_fill(int16_t *x, int n) { for (; n > 0; n -= 480, x += 480) { int k = n < 480 ? n : 480; GO("cid_fill", BUF(1), (uint32_t)k); memcpy(x, host(BUF(1)), (size_t)k * 2); } }
