// SPDX-License-Identifier: GPL-3.0-or-later
// ---- Next contact / Previous contact / Pick contact (Settings > Keys). WaveX Custom's contact keys, on 1.7's own
// contacts and receive lists. On a channel with a receive list its talk groups come first, in the list's order (David,
// 2026-12-19), then (and without one, and on the VFO) this mode's contacts, DMR your contacts as Contacts lists them (group and private), P25 / NXDN / dPMR
// the talk groups named for that mode, in number order. The one chosen is the channel's destination, as Contacts sets
// it (until another channel is chosen); past the last it is the channel's own again. Included by ui.c after
// contacts.inc ----
typedef struct { uint32_t num; uint8_t grp; char name[13]; } cy_t;
static uint32_t cy_vfo_own; static uint8_t cy_vfo_grp, cy_vfo_set;	// the VFO's own destination, kept while one is picked
static int cy_mode(void) { int d = radio_digital(); return d >= 1 && d <= 5 ? d : 0; }	// DMR, NXDN, P25, NXDN96, dPMR
static int cy_kind(int d) { return d == 3 ? TGN_P25 : d == 2 || d == 4 ? TGN_NXDN : d == 5 ? TGN_DPMR : TGN_DMR; }
static int cy_rxg(void) { const chan_t *c = radio_dch(); return c && chm_has_rxg(c->digital) ? c->rxg : 0; }	// the channel's receive list (0 none)
static void cy_name(cy_t *e, const char *s) { memset(e->name, 0, sizeof e->name); if (s) strncpy(e->name, s, 12); }
static int cy_rx(uint32_t tg[CH_RXG_N])	// the channel's receive list, packed: how many talk groups (0: none, or no list)
{
	int l = cy_rxg(), n = 0; char nm[9];
	memset(tg, 0, sizeof(uint32_t) * CH_RXG_N);
	if (!l || !chans_rxg(l, nm, tg)) return 0;
	for (int k = 0; k < CH_RXG_N; k++) if (tg[k] && tg[k] != 0xFFFFFFFFu) tg[n++] = tg[k];
	return n;
}
static int cy_mode_get(int i, cy_t *e)	// this mode's contacts (from 1): 1 if there is one; i 0: how many
{
	int d = cy_mode(), n = 0;
	if (d == 1) {
		contact_t c; int cn = contacts_count();
		if (!i) return cn;
		if (i > cn || !contacts_get(i - 1, &c)) return 0;
		e->num = c.id; e->grp = !c.priv; cy_name(e, c.name); return 1;
	}
	int kind = cy_kind(d); uint32_t v;
	for (int k = 0; (v = chans_tg_at(kind, k)) != 0; k++) if (++n == i) { e->num = v; e->grp = 1; cy_name(e, chans_tg_name(kind, v)); return 1; }
	return i ? 0 : n;
}
static int cy_get(int i, cy_t *e)	// the i-th of the cycle (from 1): 1 if there is one; i 0: how many there are. The
{					// channel's receive list first, then this mode's contacts (a group already in the list once only)
	if (!cy_mode()) return 0;
	uint32_t tg[CH_RXG_N]; int nr = cy_rx(tg), n = nr, m = cy_mode_get(0, 0);
	if (i >= 1 && i <= nr) { e->num = tg[i - 1]; e->grp = 1; cy_name(e, ct_name_of(tg[i - 1])); return 1; }
	cy_t c;
	for (int k = 1; k <= m; k++) {
		if (!cy_mode_get(k, &c)) continue;
		int dup = 0; for (int j = 0; j < nr && !dup; j++) dup = c.grp && c.num == tg[j];
		if (dup) continue;
		if (++n == i) { *e = c; return 1; }
	}
	return i ? 0 : n;
}
static int cy_on(void)			// the one of the cycle in use now: its place (0: the channel's own)
{
	if (radio_is_vfo() ? !cy_vfo_set : !radio_dst_active()) return 0;
	uint32_t now = radio_quick_tg(); int g = radio_dst_group(), n = cy_get(0, 0); cy_t e;
	for (int i = 1; i <= n; i++) if (cy_get(i, &e) && e.num == now && e.grp == g) return i;
	return 0;
}
static const char *cy_pos(void)	// "  2/5" on the home screen while a contact of the cycle is the channel's destination (Next / Previous / Pick contact)
{
	static char t[16]; int p = cy_on(); if (!p) return "";
	char *q = put_s(t, "  "); q = put_u(q, (uint32_t)p, 1, ' '); *q++ = '/'; q = put_u(q, (uint32_t)cy_get(0, 0), 1, ' '); *q = 0; return t;
}
static void cy_use(const cy_t *e)	// e in place of the channel's own; 0: back to it
{
	if (radio_is_vfo()) {
		if (e && !cy_vfo_set) { cy_vfo_own = radio_quick_tg(); cy_vfo_grp = (uint8_t)radio_dst_group(); cy_vfo_set = 1; }
		if (e) radio_chan_call(e->num, e->grp);
		else if (cy_vfo_set) { radio_chan_call(cy_vfo_own, cy_vfo_grp); cy_vfo_set = 0; }
		return;
	}
	if (e) radio_dst_set(e->num, e->grp); else radio_dst_clear();
}
static void cy_say(int p, int n, const cy_t *e)	// "2/5 LOCAL\nTG 9", or the channel's own
{
	char t[64], *q = t;
	if (p) { q = put_u(q, (uint32_t)p, 1, ' '); *q++ = '/'; q = put_u(q, (uint32_t)n, 1, ' '); *q++ = ' '; q = put_s(q, e->name[0] ? e->name : "Contact"); }
	else q = put_s(q, n == 0 && e ? "Typed" : radio_is_vfo() ? "The VFO's own" : "The channel's own");	// (n 0: a number typed in Pick contact)
	q = put_s(q, "\n"); q = put_s(q, radio_dst_group() ? "TG " : "ID "); put_u(q, radio_quick_tg(), 1, ' ');
	toast(t);
}
static int cy_ready(void)		// on a mode with talk groups, with some to go through; else says why
{
	if (!cy_mode()) { toast("Contacts: on DMR, P25,\nNXDN or dPMR"); return 0; }
	if (!cy_get(0, 0)) { toast("No contacts of this mode"); return 0; }
	return 1;
}
static void cy_step(int dir)		// Next contact (1) / Previous contact (-1)
{
	if (!cy_ready()) return;
	int n = cy_get(0, 0), p = (cy_on() + (dir > 0 ? 1 : n)) % (n + 1);
	cy_t e;
	if (p && cy_get(p, &e)) cy_use(&e); else { cy_use(0); p = 0; }
	if (screen == S_HOME) home_draw();
	cy_say(p, n, &e);
}
static void cy_pick_row(int i, char *a, char *b)	// 0: the channel's own, then the cycle
{
	cy_t e;
	if (i == 0) { put_s(a, radio_is_vfo() ? "The VFO's own" : "The channel's own"); return; }
	if (!cy_get(i, &e)) return;
	put_s(a, e.name[0] ? e.name : e.grp ? "Talk group" : "Private");
	put_u(put_s(b, e.grp ? "TG " : "ID "), e.num, 1, ' ');
}
// test build: Pick contact also takes a number typed on the digit keys, used until another channel like one from the list:
// 0-9 type, Back deletes a digit, * makes a DMR group a private call (and back), OK uses it, Up / Down go back to the list
static char cy_typ[9]; static uint8_t cy_typ_priv;
static const char *cy_pick_hint(void)
{
	static char t[48];
	if (!cy_typ[0]) return "OK: talk to it   0-9: a number";
	char *p = put_s(t, cy_typ_priv ? "ID " : "TG "); p = put_s(p, cy_typ); p = put_s(p, "_  OK: use it");
	if (radio_digital() == 1) put_s(p, cy_typ_priv ? "  *: group" : "  *: private");
	return t;
}
static void cy_pick_draw(void) { list_draw("Pick contact", cy_pick_hint()); }
static void cy_pick_open(void)
{
	if (!cy_ready()) return;
	open_app(A_PICKCT); cy_typ[0] = 0; cy_typ_priv = 0;
	list_set(1 + cy_get(0, 0), cy_on(), cy_pick_row);
	cy_pick_draw();
}
static void cy_pick_key(int k)
{
	int tn = (int)strlen(cy_typ);
	if (k >= K_0 && k <= K_9) { if (tn < 8 && (tn || k != K_0)) { cy_typ[tn] = (char)('0' + k - K_0); cy_typ[tn + 1] = 0; } list_hint(cy_pick_hint()); return; }
	if (tn && k == K_BACK) { cy_typ[tn - 1] = 0; list_hint(cy_pick_hint()); return; }
	if (tn && k == K_STAR && radio_digital() == 1) { cy_typ_priv = !cy_typ_priv; list_hint(cy_pick_hint()); return; }
	if (tn && k == K_OK) {
		cy_t e; uint32_t v = 0, mx = radio_digital() == 1 ? 16777215u : 65535u; for (int i = 0; cy_typ[i]; i++) v = v * 10 + (uint32_t)(cy_typ[i] - '0');
		if (v > mx) { toast(mx == 65535u ? "Talk group 1-65535" : "Too big"); return; }
		e.num = v; e.grp = !cy_typ_priv; cy_name(&e, 0); cy_use(&e); cy_typ[0] = 0;
		screen = S_HOME; home_draw(); cy_say(0, 0, &e); return;
	}
	if (tn && (k == K_UP || k == K_DOWN)) { cy_typ[0] = 0; list_hint(cy_pick_hint()); }
	if (k == K_BACK) { screen = S_HOME; home_draw(); return; }
	if (k != K_OK) { list_key(k); return; }
	int n = cy_get(0, 0), p = lst_i; cy_t e;
	if (p && cy_get(p, &e)) cy_use(&e); else { cy_use(0); p = 0; }
	screen = S_HOME; home_draw();
	cy_say(p, n, &e);
}
