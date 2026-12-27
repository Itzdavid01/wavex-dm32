// SPDX-License-Identifier: GPL-3.0-or-later
// ---- more services for the modules (mod.h): the firmware's list, Recent's data and the places it goes to. Included by ui.c at its end, after the list and the Call app.
void mod_list_set(int n, int sel, mod_row_fn f) { list_set(n, sel, f); }
void mod_list_small(int on) { lst_small = on; }
void mod_list_draw(const char *title, const char *hint) { list_draw(title, hint); }
void mod_list_empty(int icon, color_t col, const char *l1, const char *l2) { empty_card(icon, col, l1, l2); }
int mod_list_key(int k) { return list_key(k); }
void mod_list_hint(const char *h) { list_hint(h); }
int mod_list_sel(void) { return lst_i; }
int mod_list_n(void) { return lst_n; }
int mod_recent_n(void) { return recent_n; }
void mod_recent(int i, mod_recent_t *r) { const recent_t *s = &recent[i]; memcpy(r->name, s->name, sizeof r->name); r->hz = s->hz; r->src = s->src; r->hour = s->hour; r->minute = s->minute; r->secs = s->secs; }
int mod_hours24(void) { return settings[SET_HOURS].v; }
void mod_goto_hz(uint32_t hz)		// the channel of the zone in use on that frequency, else the VFO there; then the home screen (bug 29)
{
	int z = radio_zone(), n = radio_is_vfo() ? 0 : zone_len(z), i = 0;
	for (; i < n; i++) if (zone_chan(z, i)->rx == hz) break;
	if (i < n) { if (i != radio_index()) radio_select(z, i); screen = S_HOME; home_draw(); return; }
	int was = vfo_clean(); radio_vfo(hz); screen = S_HOME; home_draw(); vfo_clean_note(was);
}
void mod_call_id(uint32_t id) { open_app(A_CALL); cl_num = id; cl_dial(id); }
