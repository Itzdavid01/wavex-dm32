// SPDX-License-Identifier: GPL-3.0-or-later
// WaveX DM-32: your contacts: the talk group names list in the channel area (chans.h, CH_TGN_AT) with DMR private
// contacts as kind 4, read in A-Z order and changed on the radio. Kinds 1-3 are what WaveX 1.6 reads; it never
// asks for kind 4, which sorts after them. A record of a kind not known here is kept as it is.
#pragma once
#include <stdint.h>
#include "chans.h"

#define CT_MAX CH_TGN_MAX
enum { CT_DMR = TGN_DMR, CT_P25 = TGN_P25, CT_NXDN = TGN_NXDN, CT_PRIV = 4 };
typedef struct { uint8_t kind; uint32_t num; char name[13]; } contact_t;

int contacts_n(void);				// your contacts (records of a known kind)
int contacts_at(int i, contact_t *c);		// the i-th in A-Z order (name, then kind and number); 0 if none
int contacts_find(int kind, uint32_t num);	// its place in A-Z order, -1 if it isn't one
const char *contacts_kind(int kind);		// "DMR", "P25", "NXDN", "Priv"
uint32_t contacts_max(int kind);		// the highest number a kind takes
void contacts_reset(void);			// the PC wrote the channel area: read again

// Changes (1 done; 0 the flash write failed; -1 the list is full; -2 that number of that kind is already one; -3 not one)
int contacts_add(const contact_t *c);
int contacts_del(int kind, uint32_t num);
int contacts_set(int kind, uint32_t num, const contact_t *c);	// a new name, or a new number or kind too

// Contact lists (sectors 43-45 of the channel area): sector 43 "WXCL", slots (u16, 32), version (u16, 1), 8 spare, then
// 32 entries of 16 bytes: name 12 (first byte 0 or FF: the slot is free), members u8 (0-64), flags u8 (bit 0: a channel
// with it plays only its groups), 2 spare. Sectors 44-45: list l's members at 44 * 4096 + 256 * (l - 1), 64 keys u32
// (kind << 24 | number) in your order. A key that isn't a contact any more is passed over. A channel names its list in
// its record's byte 37 (1-32; 0 or FF none).
#define CL_MAX 32
#define CL_MEMBERS 64
#define CL_HEAR 1
typedef struct { char name[13]; uint8_t n, flags; } clist_t;
int clist_get(int l, clist_t *c);		// list l (1-32): 1 if it exists
uint32_t clist_key(int l, int i);		// its i-th member's key (0 if none)
int clist_new(const char *name);		// a new empty list: its number, -1 if 32 exist, 0 if the write failed
int clist_rename(int l, const char *name);
int clist_set_flags(int l, int flags);
int clist_delete(int l);
int clist_add(int l, uint32_t key);		// at the end: 1; -1 full (64); -2 already in it; 0 the write failed
int clist_remove(int l, uint32_t key);		// 1; -3 not in it
int clist_has(int l, uint32_t key);		// its place in the list, -1 if not in it
static inline uint32_t contact_key(int kind, uint32_t num) { return (uint32_t)kind << 24 | (num & 0xFFFFFF); }
