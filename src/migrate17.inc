// SPDX-License-Identifier: GPL-3.0-or-later
// ---- WaveX Custom: our 1.6 builds' data onto 1.7, once (David, 2026-12-19: in the firmware, the way upstream moves
// its own: the settings rows in 1.3, the waypoints in 1.7). Only on a radio that hasn't run 1.7 yet: 1.7 puts its
// built-in talk groups in Contacts on its first start (FLASH_CONTACTS "WXCT", byte 8 = 1), so a radio coming from
// upstream 1.7, or one already moved, is left as it is. Done once: wxs[WXS_MIG] = 1 (it was saved.x[19], the last byte of the fourth P25 scan system: settings.c moves it).
//  - P25 channels: our NAC (bytes 35-36) becomes 1.7's TX NAC, RX NAC Any (chans_migrate_p25_nac)
//  - our private contacts (talk group names of kind 4, which 1.7 shows as dPMR IDs) go into 1.7's Contacts as
//    private calls, and out of the names
//  - the key choices: 1.7 put Quick settings at 16, so ours from Prev zone on (16 and up) move one place
// Upstream 1.6 has none of these (its keys stop at 15, its names at kind 3, bytes 35-39 unused): nothing changes there.
// Included by ui.c before ui_init ----
#define MIG17_DONE wxs[WXS_MIG]
static const uint8_t mig17_keys[] = { SET_SK1K, SET_SK1L, SET_SK2L, SET_P1L, SET_P2L,	// rows that take a key action
	SET_SK2, SET_P1K, SET_P2K, SET_QM1, SET_QM2, SET_QM3, SET_QM4, SET_QM5, SET_QM6, SET_QM7, SET_QM8, SET_QM9 };	// test build: SK2, P1 / P2 short and the quick menu's slots too (their numbers are the key action's from 16 on)
static int mig17_ran;		// tests: what the last start moved (bit 0 channels, 1 contacts, 2 keys)
int ui_mig17_ran(void) { return mig17_ran; }
static int mig17_first(void)	// before contacts_seed: 1 if this radio hasn't run 1.7 (nor been moved)
{
	uint8_t h[9];
	if (MIG17_DONE == 1) return 0;
	return !(flash_read(FLASH_CONTACTS, h, sizeof h) && !memcmp(h, "WXCT", 4) && h[8] == 1);
}
static void migrate17(int first, int fresh)	// after contacts_seed; fresh: nothing was saved before this start
{
	mig17_ran = 0;
	if (MIG17_DONE == 1) return;
	if (first) {
		if (chans_migrate_p25_nac() > 0) mig17_ran |= 1;	// (before radio_init, which reads the channels)
		uint32_t id; int guard = 0;
		while ((id = chans_tg_at(TGN_DPMR, 0)) != 0 && guard++ < CH_TGN_MAX) {	// (kind 4: our private contacts)
			contact_t c; memset(&c, 0, sizeof c);
			c.id = id; c.priv = 1;
			const char *nm = chans_tg_name(TGN_DPMR, id); if (nm) strncpy(c.name, nm, CT_NAME);
			if (contacts_find(id, 0) < 0 && contacts_put(-1, &c) < 0) break;	// (Contacts full: the rest stay as they are)
			if (!chans_tg_del(TGN_DPMR, id)) break;
			mig17_ran |= 2;
		}
		if (!fresh)
			for (unsigned k = 0; k < sizeof mig17_keys; k++) {
				int i = mig17_keys[k], v = *slot(i);	// (what was saved: a row never saved keeps 1.7's default, SK2 hold's 16 too)
				if (v >= 16 && v + 1 < settings[i].n) { settings[i].v = (uint8_t)(v + 1); *slot(i) = settings[i].v; mig17_ran |= 4; }
			}
	}
	if (saved.v[0] == 0xFF) for (int i = 0; i < NSET; i++) if (settings[i].n) *slot(i) = settings[i].v;	// (first save: the rows too)
	MIG17_DONE = 1;
	settings_dirty();
}
