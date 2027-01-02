// SPDX-License-Identifier: GPL-3.0-or-later
// ---- test build: Pick time slot, Pick color code, Pick RAN (key actions 23-25, also in the quick menu). A list to choose
// from, digits to type a number (color code 0-15, RAN 0-63); OK uses it. A temporary override for the channel in use
// (radio_quick_tscc / radio_quick_ran): gone when another channel is chosen or the radio is off, and the home screen
// marks it with a *; # puts back what the channel says. Included by ui.c after cycle.inc ----
static int pk_what; static char pk_typ[3];
static int pk_ok_here(void)	// the mode and channel it works on; else says why
{
	int d = radio_digital();
	if (radio_is_vfo()) { toast("Pick: on a channel, not the VFO"); return 0; }
	if (pk_what == PK_RAN ? !(d == 2 || d == 4) : d != 1) { toast(pk_what == PK_RAN ? "Pick RAN: on an NXDN channel" : pk_what == PK_TS ? "Pick time slot: on a DMR channel" : "Pick color code: on a DMR channel"); return 0; }
	return 1;
}
static int pk_cur(void)		// the row in use: 0 the channel's own, else the one picked
{
	if (pk_what == PK_RAN) { int r = radio_quick_ran_get(); return r < 0 ? 0 : r + 1; }
	if (!radio_quick_tscc_active()) return 0;
	return pk_what == PK_TS ? rv.ts : rv.cc + 1;
}
static void pk_row(int i, char *a, char *b)
{
	if (i == 0) { put_s(a, "The channel's own"); return; }
	if (pk_what == PK_TS) { put_u(put_s(a, "Time slot "), (uint32_t)i, 1, ' '); return; }
	if (pk_what == PK_CC) { put_u(put_s(a, "Color code "), (uint32_t)(i - 1), 1, ' '); return; }
	if (i == 1) { put_s(a, "RAN 0"); put_s(b, "every RAN is heard"); return; }
	put_u(put_s(a, "RAN "), (uint32_t)(i - 1), 1, ' ');
}
static const char *pk_hint(void)
{
	static char t[48];
	if (pk_what == PK_TS) return "OK: use it   #: the channel's own";
	if (!pk_typ[0]) return "OK: use it   0-9: type one   #: own";
	char *p = put_s(t, pk_what == PK_CC ? "Color code " : "RAN "); p = put_s(p, pk_typ); put_s(p, "_  OK: use it");
	return t;
}
static void pk_draw(void) { list_draw(pk_what == PK_TS ? "Pick time slot" : pk_what == PK_CC ? "Pick color code" : "Pick RAN", pk_hint()); }
static void pk_open(int what)
{
	pk_what = what;
	if (!pk_ok_here()) return;
	open_app(A_PICKQ); pk_typ[0] = 0;
	list_set(1 + (what == PK_TS ? 2 : what == PK_CC ? 16 : 64), pk_cur(), pk_row);
	pk_draw();
}
static void pk_apply(int row)	// row 0: the channel's own again
{
	char t[64], *p;
	if (!row) { radio_quick_clear(); p = put_s(t, "The channel's own"); }
	else if (pk_what == PK_TS) { radio_quick_tscc(row, rv.cc); p = put_u(put_s(t, "Time slot "), (uint32_t)row, 1, ' '); }
	else if (pk_what == PK_CC) { radio_quick_tscc(rv.ts, row - 1); p = put_u(put_s(t, "Color code "), (uint32_t)(row - 1), 1, ' '); }
	else { radio_quick_ran(row - 1); p = put_u(put_s(t, "RAN "), (uint32_t)(row - 1), 1, ' '); }
	if (row) put_s(p, "\n(until you change channel)");
	screen = S_HOME; home_draw(); toast(t);
}
static void pk_key(int k)
{
	int tn = (int)strlen(pk_typ);
	if (k >= K_0 && k <= K_9 && pk_what != PK_TS) { if (tn < 2) { pk_typ[tn] = (char)('0' + k - K_0); pk_typ[tn + 1] = 0; } list_hint(pk_hint()); return; }
	if (tn && k == K_BACK) { pk_typ[tn - 1] = 0; list_hint(pk_hint()); return; }
	if (k == K_HASH) { pk_apply(0); return; }
	if (tn && k == K_OK) {
		int v = (pk_typ[0] - '0') * (tn > 1 ? 10 : 1) + (tn > 1 ? pk_typ[1] - '0' : 0), mx = pk_what == PK_CC ? 15 : 63;
		if (v > mx) { toast(pk_what == PK_CC ? "Color code 0-15" : "RAN 0-63"); return; }
		pk_apply(v + 1); return;
	}
	if (tn && (k == K_UP || k == K_DOWN)) { pk_typ[0] = 0; list_hint(pk_hint()); }
	if (k == K_BACK) { screen = S_HOME; home_draw(); return; }
	if (k == K_OK) { pk_apply(lst_i); return; }
	list_key(k);
}
