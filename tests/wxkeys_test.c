// Host test: the CPS's save sequence against src/settings.c, for the knob / P1 / P2 / quick menu rows. The CPS reads and writes
// them at x[4..15] (over the P25 systems) and checks after a save that the radio kept what it wrote ("The radio did not keep
// the settings"). A save is port.c's: 'O' (a copy of the settings), 'W' (bytes into the copy), 'C' (the copy becomes the
// settings, settings_dirty, settings_flush, then ui_reapply, whose part here is the sweep). Before the fix the radio moved the
// keys into wxs and zeroed x[4..15]: the CPS read zeros back, and saving one key reset the others in its group.
//   gcc -O1 -w -Isrc -DSAVED_T_SIZE=2120 -DSAVED_T_X=1861 -o build/wxkeys_test tests/wxkeys_test.c src/settings.c && build/wxkeys_test
#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include "settings.h"
#include "flash.h"
static uint8_t sec[2][4096]; static int have[2];
static int idx(uint32_t a) { return a == 0x71E000u ? 0 : a == 0x71F000u ? 1 : -1; }
int flash_read(uint32_t a, void *b, uint32_t n) { int i = idx(a); if (i < 0 || !have[i]) return 0; memcpy(b, sec[i], n); return 1; }
int flash_save(uint32_t a, const void *b, uint32_t n) { int i = idx(a); if (i < 0) return 0; memset(sec[i], 0xFF, 4096); memcpy(sec[i], b, n); have[i] = 1; return 1; }
uint32_t millis(void) { return 0; }
static int fails, oks;
#define CHECK(c, ...) do { if (c) oks++; else { fails++; printf("FAIL " __VA_ARGS__); printf("\n"); } } while (0)
static void be(uint8_t *p, uint32_t v) { p[0] = v >> 24; p[1] = v >> 16; p[2] = v >> 8; p[3] = v; }
static saved_t stage;
static void cps_open(void) { stage = saved; }				// 'O'
static void cps_write(int x, int v) { stage.x[x] = (uint8_t)v; }	// 'W' of one byte of saved.x
static void cps_commit(void) { stage.magic = saved.magic; saved = stage; settings_dirty(); settings_flush(); settings_wx_sweep_keys(); }	// 'C' + ui_reapply
static void cps_save(int x, int v) { cps_open(); cps_write(x, v); cps_commit(); }
static void restart(void) { memset(wxs, 0, WX_N); settings_load(); }
static void ui_key_row(int i, int v) { wxs[WXS_KEYS + i] = (uint8_t)v; settings_dirty(); }	// the radio's own Settings row
#define KEYS(a, b, c, d) (saved.x[4] == (a) && saved.x[5] == (b) && saved.x[6] == (c) && saved.x[7] == (d))
static void fresh(void) { memset(have, 0, sizeof have); settings_load(); memset(saved.x, 0, sizeof saved.x); memset(wxs + WXS_KEYS, 0xFF, 12); settings_dirty(); settings_flush(); }
int main(void)
{
	// ---- one key row saved: kept, read back, the others in its group left alone, and still there after a restart
	fresh(); for (int i = 0; i < 4; i++) ui_key_row(i, 10 + i);		// the radio's rows: 10 11 12 13
	cps_save(4, 1);
	CHECK(KEYS(1, 11, 12, 13), "the knob saved as 1: the CPS reads it back, the other three of its group are as they were (%d %d %d %d)", saved.x[4], saved.x[5], saved.x[6], saved.x[7]);
	CHECK(wxs[WXS_KEYS] == 1 && wxs[WXS_KEYS + 1] == 11 && wxs[WXS_KEYS + 3] == 13, "the radio's own rows hold the same (w12 %d w13 %d w15 %d)", wxs[WXS_KEYS], wxs[WXS_KEYS + 1], wxs[WXS_KEYS + 3]);
	restart(); CHECK(KEYS(1, 11, 12, 13) && wxs[WXS_KEYS] == 1, "after a restart: still 1 11 12 13 (%d %d %d %d)", saved.x[4], saved.x[5], saved.x[6], saved.x[7]);
	// ---- a second key row in the same group, then one in another group
	cps_save(5, 2); CHECK(KEYS(1, 2, 12, 13), "P1 saved as 2: the knob stays 1 (%d %d %d %d)", saved.x[4], saved.x[5], saved.x[6], saved.x[7]);
	cps_save(12, 7); CHECK(saved.x[12] == 7 && wxs[WXS_KEYS + 8] == 7 && KEYS(1, 2, 12, 13), "quick menu 5 (x12) saved as 7, group 0 untouched");
	// ---- back to the first choice (0): kept as 0, not mistaken for "not set"
	cps_save(4, 0); CHECK(KEYS(0, 2, 12, 13) && wxs[WXS_KEYS] == 0, "the knob back to its first choice, 0: kept (%d, w12 %d)", saved.x[4], wxs[WXS_KEYS]);
	restart(); CHECK(KEYS(0, 2, 12, 13) && wxs[WXS_KEYS] == 0, "... and after a restart");
	// ---- an ordinary setting saved without touching the keys
	cps_save(200, 5); CHECK(saved.x[200] == 5 && KEYS(0, 2, 12, 13) && saved.x[12] == 7, "an ordinary setting (x200): the keys are as they were");
	// ---- the radio changes a key row itself: the CPS reads it at x[4..15] straight away
	ui_key_row(2, 20); CHECK(saved.x[6] == 20, "a row changed on the radio shows at x[6] (%d)", saved.x[6]);
	// ---- a whole settings backup restored: every byte of saved.x, keys included
	{ cps_open(); for (int i = 0; i < 12; i++) stage.x[4 + i] = (uint8_t)(i + 1); cps_commit();
	  int ok = 1; for (int i = 0; i < 12; i++) ok &= saved.x[4 + i] == i + 1 && wxs[WXS_KEYS + i] == i + 1; CHECK(ok, "a whole backup: all twelve key rows kept");
	  restart(); ok = 1; for (int i = 0; i < 12; i++) ok &= saved.x[4 + i] == i + 1 && wxs[WXS_KEYS + i] == i + 1; CHECK(ok, "... and after a restart"); }
	// ---- a real P25 system at x[4..7] (and one at x[16..19]): kept; the keys of the other groups still work
	fresh(); be(saved.x + 4, 449275000); be(saved.x + 16, 462562500); settings_dirty(); settings_flush();
	for (int i = 4; i < 12; i++) ui_key_row(i, 30 + i);
	cps_save(200, 5);
	{ uint8_t a[4], b[4]; be(a, 449275000); be(b, 462562500);
	  CHECK(!memcmp(saved.x + 4, a, 4) && !memcmp(saved.x + 16, b, 4), "a CPS save with two P25 systems: both kept"); }
	CHECK(saved.x[8] == 34 && saved.x[11] == 37 && saved.x[12] == 38, "... the keys of the groups next to them are shown (%d %d %d)", saved.x[8], saved.x[11], saved.x[12]);
	cps_save(8, 3); CHECK(wxs[WXS_KEYS + 4] == 3 && saved.x[9] == 35, "a key row saved next to a system: kept, its group-mates too");
	restart(); { uint8_t a[4]; be(a, 449275000); CHECK(!memcmp(saved.x + 4, a, 4) && saved.x[8] == 3, "... after a restart the system is there and the key is 3"); }
	CHECK(settings_p25_sys(449275000) && !settings_p25_sys(0x01020304) && !settings_p25_sys(0), "a group of key choices is not a P25 system, a frequency is");
	// ---- a radio coming from daa3fb0 / release 3: the keys are in the extras block, x[4..15] zeros: shown at once
	fresh(); wxs[WXS_KEYS] = 4; wxs[WXS_KEYS + 1] = 5; wxs[WXS_KEYS + 11] = 9;
	settings_dirty(); memset(saved.x + 4, 0, 12); settings_flush();		// (what that build saved: the keys in the extras, zeros in x)
	{ restart();
	  CHECK(saved.x[4] == 4 && saved.x[5] == 5 && saved.x[15] == 9, "a record from daa3fb0 (keys in the extras, zeros in x): shown at x[4..15] (%d %d %d)", saved.x[4], saved.x[5], saved.x[15]);
	  cps_save(200, 1); CHECK(wxs[WXS_KEYS] == 4 && wxs[WXS_KEYS + 11] == 9, "... and a CPS save of something else leaves them"); }
	printf("%d ok, %d fail\n", oks, fails);
	return fails != 0;
}
