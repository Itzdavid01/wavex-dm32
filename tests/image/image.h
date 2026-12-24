// SPDX-License-Identifier: GPL-3.0-or-later
// Machine code of the radio image on the PC (csky2c.py): the registers, the radio's memory, and the checks at every call.
#pragma once
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define FLASH 0x0300C000u
#define FLASH_N 0xDC000u
#define RAM 0x00010000u
#define RAM_N 0x48000u
#define STACK 0x00043A00u		// link.ld: __stack_top
#define SPARE 0x00044000u		// above the stack (the codec's window on the radio): the test's own buffers

extern uint32_t R[16]; extern int C; extern uint8_t flash[FLASH_N], ram[RAM_N];
extern uint32_t sp_low; extern unsigned ncalls;
void image_load(const char *bin);	// the .bin in flash, .data and .bss as reset_c leaves them
void indirect(uint32_t a);		// calls the image's function at a
uint32_t sym(const char *name);		// a global's address
__attribute__((noreturn)) void wild(uint32_t a);	// a jump or an access that should not be
__attribute__((noreturn)) void trapped(uint32_t pc);	// a trap instruction: a Rust panic
uint32_t image_call(uint32_t f, int n, const uint32_t *a);	// n arguments as the ABI passes them: r0-r3, then the stack

extern void *(*device)(uint32_t a, int write);	// a test's own registers (restart_test.c): asked first at every access; 0: not one of them
static inline void *at(uint32_t a, uint32_t n, int write)
{
	if (a % n) wild(a);						// (the CPU faults on these too)
#ifdef DEVICE
	void *d = device ? device(a, write) : 0; if (d) return d;
#endif
	if (a >= RAM && a <= RAM + RAM_N - n) return ram + (a - RAM);
	if (!write && a >= FLASH && a <= FLASH + FLASH_N - n) return flash + (a - FLASH);
	wild(a);
}
#define W(a) (*(uint32_t *)at(a, 4, 1))
#define W_(a) (*(uint32_t *)at(a, 4, 0))	// (to read: flash too)
static inline uint32_t lsl(uint32_t x, uint32_t n) { n &= 63; return n > 31 ? 0 : x << n; }
static inline uint32_t lsr(uint32_t x, uint32_t n) { n &= 63; return n > 31 ? 0 : x >> n; }
static inline uint32_t asr(uint32_t x, uint32_t n) { n &= 63; return (uint32_t)((int32_t)x >> (n > 31 ? 31 : n)); }
static inline uint32_t rotl(uint32_t x, uint32_t n) { n &= 31; return n ? x << n | x >> (32 - n) : x; }
static inline uint32_t ff1(uint32_t x) { return x ? (uint32_t)__builtin_clz(x) : 32; }	// (zeros above the highest 1)
static inline uint32_t zext(uint32_t x, int hi, int lo) { return x << (31 - hi) >> (31 - hi + lo); }
static inline uint32_t sext(uint32_t x, int hi, int lo) { return (uint32_t)((int32_t)(x << (31 - hi)) >> (31 - hi + lo)); }
static inline uint32_t insbits(uint32_t z, uint32_t x, int hi, int lo) { uint32_t m = zext(~0u, hi - lo, 0) << lo; return (z & ~m) | (x << lo & m); }
static inline uint32_t udiv(uint32_t x, uint32_t y) { if (!y) wild(0); return x / y; }
static inline uint32_t sdiv(uint32_t x, uint32_t y) { if (!y) wild(0); return y == ~0u ? 0u - x : (uint32_t)((int32_t)x / (int32_t)y); }

typedef struct { uint32_t sp, lr, r[8]; } abi_t;
static inline abi_t abi_before(void) { abi_t b = { R[14], R[15], { 0 } }; memcpy(b.r, R + 4, 32); if (R[14] % 4) wild(R[14]); if (R[14] < sp_low) sp_low = R[14]; ncalls++; return b; }
static inline void abi_after(const abi_t *b)
{
	if (b->sp != R[14] || memcmp(b->r, R + 4, 32) || b->lr != R[15]) { printf("FAIL a call that returns to %x did not keep sp, r4-r11 or the return address\n", (unsigned)b->lr); exit(1); }
	R[1] = R[2] = R[3] = R[12] = R[13] = 0xDEADBEEFu; C ^= 1;	// what a call may change, changed. (r1 is kept below: the high half of a 64-bit result)
}
#define CALL(f) do { abi_t b_ = abi_before(); f(); { uint32_t r1_ = R[1]; abi_after(&b_); R[1] = r1_; } } while (0)
#define CALLR(t) do { abi_t b_ = abi_before(); indirect(t); { uint32_t r1_ = R[1]; abi_after(&b_); R[1] = r1_; } } while (0)
