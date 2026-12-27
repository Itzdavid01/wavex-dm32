// SPDX-License-Identifier: GPL-3.0-or-later
// ---- Next / Previous / Pick contact and Pick time slot / color code / RAN (the C twin of src/rust/pick.rs). WaveX Custom's contact
// keys, on 1.7's own contacts and receive lists. On a channel with a receive list its talk groups come first, in the list's
// order, then (and without one, and on the VFO) this mode's contacts, DMR your contacts as Contacts lists them, P25 / NXDN / dPMR
// the talk groups named for that mode, in number order. The one chosen is the channel's destination, as Contacts sets it (until
// another channel is chosen); past the last it is the channel's own again. The Pick time slot / color code / RAN lists are a
// temporary override for the channel in use. Two modules (mod.h): the Rust one is the default, "make PICK=c" builds this one (after
// a make clean). tests/pick_test.sh compares the two.
#include <stdint.h>
#include <string.h>
#include "mod.h"
#include "ui.h"

#define CH_RXG_N 12
enum { PK_TS, PK_CC, PK_RAN };
typedef struct { uint32_t num; uint8_t grp; char name[13]; } cy_t;
static uint32_t cy_vfo_own; static uint8_t cy_vfo_grp, cy_vfo_set;
static int cy_mode(void) { int d = mod_digital(); return d >= 1 && d <= 5 ? d : 0; }
static int cy_kind(int d) { return d == 3 ? 2 : d == 2 || d == 4 ? 3 : d == 5 ? 4 : 1; }	// chans.h's TGN_P25, NXDN, DPMR, DMR
static void cy_name(cy_t *e, const char *s) { memset(e->name, 0, sizeof e->name); if (s) strncpy(e->name, s, 12); }
static int cy_rx(uint32_t tg[CH_RXG_N])
{
	int l = mod_rxg(), n = 0;
	memset(tg, 0, sizeof(uint32_t) * CH_RXG_N);
	if (!l || !mod_rxg_tgs(l, tg)) return 0;
	for (int k = 0; k < CH_RXG_N; k++) if (tg[k] && tg[k] != 0xFFFFFFFFu) tg[n++] = tg[k];
	return n;
}
static int cy_mode_get(int i, cy_t *e)
{
	int d = cy_mode(), n = 0;
	if (d == 1) {
		uint32_t id; int priv; char nm[13]; int cn = mod_contacts_count();
		if (!i) return cn;
		if (i > cn || !mod_contact(i - 1, &id, &priv, nm)) return 0;
		e->num = id; e->grp = !priv; cy_name(e, nm); return 1;
	}
	int kind = cy_kind(d); uint32_t v;
	for (int k = 0; (v = mod_tg_at(kind, k)) != 0; k++) if (++n == i) { e->num = v; e->grp = 1; cy_name(e, mod_tg_name(kind, v)); return 1; }
	return i ? 0 : n;
}
static int cy_get(int i, cy_t *e)
{
	if (!cy_mode()) return 0;
	uint32_t tg[CH_RXG_N]; int nr = cy_rx(tg), n = nr, m = cy_mode_get(0, 0);
	if (i >= 1 && i <= nr) { e->num = tg[i - 1]; e->grp = 1; cy_name(e, mod_ct_name(tg[i - 1])); return 1; }
	cy_t c;
	for (int k = 1; k <= m; k++) {
		if (!cy_mode_get(k, &c)) continue;
		int dup = 0; for (int j = 0; j < nr && !dup; j++) dup = c.grp && c.num == tg[j];
		if (dup) continue;
		if (++n == i) { *e = c; return 1; }
	}
	return i ? 0 : n;
}
static int cy_on(void)
{
	if (mod_is_vfo() ? !cy_vfo_set : !mod_dst_active()) return 0;
	uint32_t now = mod_quick_tg(); int g = mod_dst_group(), n = cy_get(0, 0); cy_t e;
	for (int i = 1; i <= n; i++) if (cy_get(i, &e) && e.num == now && e.grp == g) return i;
	return 0;
}
const char *cy_pos(void)
{
	static char t[16]; int p = cy_on(); if (!p) return "";
	char *q = mod_put_s(t, "  "); q = mod_put_u(q, (uint32_t)p, 1, ' '); *q++ = '/'; q = mod_put_u(q, (uint32_t)cy_get(0, 0), 1, ' '); *q = 0; return t;
}
static void cy_use(const cy_t *e)
{
	if (mod_is_vfo()) {
		if (e && !cy_vfo_set) { cy_vfo_own = mod_quick_tg(); cy_vfo_grp = (uint8_t)mod_dst_group(); cy_vfo_set = 1; }
		if (e) mod_chan_call(e->num, e->grp);
		else if (cy_vfo_set) { mod_chan_call(cy_vfo_own, cy_vfo_grp); cy_vfo_set = 0; }
		return;
	}
	if (e) mod_dst_set(e->num, e->grp); else mod_dst_clear();
}
static void cy_say(int p, int n, const cy_t *e)
{
	char t[64], *q = t;
	if (p) { q = mod_put_u(q, (uint32_t)p, 1, ' '); *q++ = '/'; q = mod_put_u(q, (uint32_t)n, 1, ' '); *q++ = ' '; q = mod_put_s(q, e->name[0] ? e->name : "Contact"); }
	else q = mod_put_s(q, n == 0 && e ? "Typed" : mod_is_vfo() ? "The VFO's own" : "The channel's own");
	q = mod_put_s(q, "\n"); q = mod_put_s(q, mod_dst_group() ? "TG " : "ID "); mod_put_u(q, mod_quick_tg(), 1, ' ');
	ui_toast(t);
}
static int cy_ready(void)
{
	if (!cy_mode()) { ui_toast("Contacts: on DMR, P25,\nNXDN or dPMR"); return 0; }
	if (!cy_get(0, 0)) { ui_toast("No contacts of this mode"); return 0; }
	return 1;
}
void cy_step(int dir)
{
	if (!cy_ready()) return;
	int n = cy_get(0, 0), p = (cy_on() + (dir > 0 ? 1 : n)) % (n + 1);
	cy_t e;
	if (p && cy_get(p, &e)) cy_use(&e); else { cy_use(0); p = 0; }
	mod_home_if();
	cy_say(p, n, &e);
}
static void cy_pick_row(int i, char *a, char *b)
{
	cy_t e;
	if (i == 0) { mod_put_s(a, mod_is_vfo() ? "The VFO's own" : "The channel's own"); return; }
	if (!cy_get(i, &e)) return;
	mod_put_s(a, e.name[0] ? e.name : e.grp ? "Talk group" : "Private");
	mod_put_u(mod_put_s(b, e.grp ? "TG " : "ID "), e.num, 1, ' ');
}
static char cy_typ[9]; static uint8_t cy_typ_priv;
static const char *cy_pick_hint(void)
{
	static char t[48];
	if (!cy_typ[0]) return "OK: talk to it   0-9: a number";
	char *p = mod_put_s(t, cy_typ_priv ? "ID " : "TG "); p = mod_put_s(p, cy_typ); p = mod_put_s(p, "_  OK: use it");
	if (mod_digital() == 1) mod_put_s(p, cy_typ_priv ? "  *: group" : "  *: private");
	return t;
}
static void cy_pick_draw(int full) { (void)full; mod_list_draw("Pick contact", cy_pick_hint()); }
void cy_pick_open(void)
{
	if (!cy_ready()) return;
	mod_open_app(0); cy_typ[0] = 0; cy_typ_priv = 0;
	mod_list_set(1 + cy_get(0, 0), cy_on(), cy_pick_row);
	cy_pick_draw(1);
}
static void cy_pick_key(int k)
{
	int tn = (int)strlen(cy_typ);
	if (k >= K_0 && k <= K_9) { if (tn < 8 && (tn || k != K_0)) { cy_typ[tn] = (char)('0' + k - K_0); cy_typ[tn + 1] = 0; } mod_list_hint(cy_pick_hint()); return; }
	if (tn && k == K_BACK) { cy_typ[tn - 1] = 0; mod_list_hint(cy_pick_hint()); return; }
	if (tn && k == K_STAR && mod_digital() == 1) { cy_typ_priv = !cy_typ_priv; mod_list_hint(cy_pick_hint()); return; }
	if (tn && k == K_OK) {
		cy_t e; uint32_t v = 0, mx = mod_digital() == 1 ? 16777215u : 65535u; for (int i = 0; cy_typ[i]; i++) v = v * 10 + (uint32_t)(cy_typ[i] - '0');
		if (v > mx) { ui_toast(mx == 65535u ? "Talk group 1-65535" : "Too big"); return; }
		e.num = v; e.grp = !cy_typ_priv; cy_name(&e, 0); cy_use(&e); cy_typ[0] = 0;
		mod_home(); cy_say(0, 0, &e); return;
	}
	if (tn && (k == K_UP || k == K_DOWN)) { cy_typ[0] = 0; mod_list_hint(cy_pick_hint()); }
	if (k == K_BACK) { mod_home(); return; }
	if (k != K_OK) { mod_list_key(k); return; }
	int n = cy_get(0, 0), p = mod_list_sel(); cy_t e;
	if (p && cy_get(p, &e)) cy_use(&e); else { cy_use(0); p = 0; }
	mod_home();
	cy_say(p, n, &e);
}
const module_t pickct_module = { .draw = cy_pick_draw, .key = cy_pick_key };

// ---- Pick time slot, Pick color code, Pick RAN (key actions 23-25, also in the quick menu)
static int pk_what; static char pk_typ[3];
static int pk_ok_here(void)
{
	int d = mod_digital();
	if (mod_is_vfo()) { ui_toast("Pick: on a channel, not the VFO"); return 0; }
	if (pk_what == PK_RAN ? !(d == 2 || d == 4) : d != 1) { ui_toast(pk_what == PK_RAN ? "Pick RAN: on an NXDN channel" : pk_what == PK_TS ? "Pick time slot: on a DMR channel" : "Pick color code: on a DMR channel"); return 0; }
	return 1;
}
static int pk_cur(void)
{
	if (pk_what == PK_RAN) { int r = mod_quick_ran_get(); return r < 0 ? 0 : r + 1; }
	if (!mod_quick_tscc_active()) return 0;
	return pk_what == PK_TS ? mod_ts() : mod_cc() + 1;
}
static void pk_row(int i, char *a, char *b)
{
	if (i == 0) { mod_put_s(a, "The channel's own"); return; }
	if (pk_what == PK_TS) { mod_put_u(mod_put_s(a, "Time slot "), (uint32_t)i, 1, ' '); return; }
	if (pk_what == PK_CC) { mod_put_u(mod_put_s(a, "Color code "), (uint32_t)(i - 1), 1, ' '); return; }
	if (i == 1) { mod_put_s(a, "RAN 0"); mod_put_s(b, "every RAN is heard"); return; }
	mod_put_u(mod_put_s(a, "RAN "), (uint32_t)(i - 1), 1, ' ');
}
static const char *pk_hint(void)
{
	static char t[48];
	if (pk_what == PK_TS) return "OK: use it   #: the channel's own";
	if (!pk_typ[0]) return "OK: use it   0-9: type one   #: own";
	char *p = mod_put_s(t, pk_what == PK_CC ? "Color code " : "RAN "); p = mod_put_s(p, pk_typ); mod_put_s(p, "_  OK: use it");
	return t;
}
static void pk_draw(int full) { (void)full; mod_list_draw(pk_what == PK_TS ? "Pick time slot" : pk_what == PK_CC ? "Pick color code" : "Pick RAN", pk_hint()); }
void pk_open(int what)
{
	pk_what = what;
	if (!pk_ok_here()) return;
	mod_open_app(1); pk_typ[0] = 0;
	mod_list_set(1 + (what == PK_TS ? 2 : what == PK_CC ? 16 : 64), pk_cur(), pk_row);
	pk_draw(1);
}
static void pk_apply(int row)
{
	char t[64], *p;
	if (!row) { mod_quick_clear(); p = mod_put_s(t, "The channel's own"); }
	else if (pk_what == PK_TS) { mod_quick_tscc(row, mod_cc()); p = mod_put_u(mod_put_s(t, "Time slot "), (uint32_t)row, 1, ' '); }
	else if (pk_what == PK_CC) { mod_quick_tscc(mod_ts(), row - 1); p = mod_put_u(mod_put_s(t, "Color code "), (uint32_t)(row - 1), 1, ' '); }
	else { mod_quick_ran(row - 1); p = mod_put_u(mod_put_s(t, "RAN "), (uint32_t)(row - 1), 1, ' '); }
	if (row) mod_put_s(p, "\n(until you change channel)");
	mod_home(); ui_toast(t);
}
static void pk_key(int k)
{
	int tn = (int)strlen(pk_typ);
	if (k >= K_0 && k <= K_9 && pk_what != PK_TS) { if (tn < 2) { pk_typ[tn] = (char)('0' + k - K_0); pk_typ[tn + 1] = 0; } mod_list_hint(pk_hint()); return; }
	if (tn && k == K_BACK) { pk_typ[tn - 1] = 0; mod_list_hint(pk_hint()); return; }
	if (k == K_HASH) { pk_apply(0); return; }
	if (tn && k == K_OK) {
		int v = (pk_typ[0] - '0') * (tn > 1 ? 10 : 1) + (tn > 1 ? pk_typ[1] - '0' : 0), mx = pk_what == PK_CC ? 15 : 63;
		if (v > mx) { ui_toast(pk_what == PK_CC ? "Color code 0-15" : "RAN 0-63"); return; }
		pk_apply(v + 1); return;
	}
	if (tn && (k == K_UP || k == K_DOWN)) { pk_typ[0] = 0; mod_list_hint(pk_hint()); }
	if (k == K_BACK) { mod_home(); return; }
	if (k == K_OK) { pk_apply(mod_list_sel()); return; }
	mod_list_key(k);
}
const module_t pickq_module = { .draw = pk_draw, .key = pk_key };
