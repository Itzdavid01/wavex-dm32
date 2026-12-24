// SPDX-License-Identifier: GPL-3.0-or-later
// The radio image's memory and registers on the PC (image.h).
#include "image.h"

uint32_t R[16]; int C; uint8_t flash[FLASH_N], ram[RAM_N]; uint32_t sp_low = STACK; unsigned ncalls;
void *(*device)(uint32_t a, int write);
void wild(uint32_t a) { printf("FAIL the image's code went to %x\n", (unsigned)a); exit(1); }
void trapped(uint32_t pc) { printf("FAIL a trap at %x (a Rust panic)\n", (unsigned)pc); exit(1); }
void image_load(const char *bin)
{
	FILE *f = fopen(bin, "rb"); size_t n = f ? fread(flash, 1, sizeof flash, f) : 0;
	if (!n) { printf("FAIL no image %s\n", bin); exit(1); }
	fclose(f);
	memset(ram, 0xA5, sizeof ram);
	uint32_t d = sym("__data_start"), e = sym("__data_end"), b = sym("__bss_start");
	memcpy(ram + (d - RAM), flash + n - (e - d), e - d);		// (.data is the image's end)
	memset(ram + (b - RAM), 0, sym("__bss_end") - b);
}
uint32_t image_call(uint32_t f, int n, const uint32_t *a)
{
	for (int i = 4; i < 12; i++) R[i] = 0x11111111u * (uint32_t)i;
	R[14] = STACK - 256; R[15] = 0x0300C00Eu;			// (reset_c's caller)
	int extra = n > 4 ? n - 4 : 0; R[14] -= (uint32_t)((extra + 1) & ~1) * 4;
	for (int i = 0; i < n; i++) { if (i < 4) R[i] = a[i]; else W(R[14] + (uint32_t)(i - 4) * 4) = a[i]; }
	CALLR(f);
	return R[0];
}
__attribute__((constructor)) static void load(void) { const char *b = getenv("IMAGE"); image_load(b ? b : "build/wavex-dm32.bin"); }
__attribute__((destructor)) static void told(void) { printf("(on the image's own code: %u calls, sp / r4-r11 / return address kept in each; deepest stack %u bytes)\n", ncalls, (unsigned)(STACK - 256 - sp_low)); }
