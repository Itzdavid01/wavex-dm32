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
