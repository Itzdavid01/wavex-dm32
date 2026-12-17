// SPDX-License-Identifier: GPL-3.0-or-later
// WaveX DM-32: your contacts (contacts.h). The list is the talk group names' two sectors: a header of 16 bytes, then
// records of 16 sorted by key (kind << 24 | number): records 0-254 in the first sector, 255-510 in the second. A change
// rewrites the second sector first and the first (with the count) last, so a power cut between them leaves a sorted list
// that reads (one record can be missing or shown twice), never a damaged one.
#include <string.h>
#include "contacts.h"
#include "flash.h"

#define A (FLASH_CH + CH_TGN_AT)	// header and records 0-254
#define B (A + 4096u)			// records 255-510
#define RS 16u
extern uint8_t port_sect[4096];		// one sector, for the writes (chans.c and the cable link use it the same way)
#define sec port_sect
void chans_tg_forget(void);

static uint32_t rd32(const uint8_t *p) { return p[0] | p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24; }
static void wr32(uint8_t *p, uint32_t v) { p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8); p[2] = (uint8_t)(v >> 16); p[3] = (uint8_t)(v >> 24); }
static uint32_t at(int r) { return r < 255 ? A + 16u + RS * (uint32_t)r : B + RS * (uint32_t)(r - 255); }
static int known(uint32_t key) { uint32_t k = key >> 24; return k >= 1 && k <= 4 && (key & 0xFFFFFF); }

static int raw_n(void)			// records in the list (any kind)
{
	uint8_t h[8];
	if (!flash_read(A, h, 8) || memcmp(h, "WXTN", 4) || (h[6] | h[7] << 8) != RS) return 0;
	int n = h[4] | h[5] << 8;
	return n <= CT_MAX ? n : 0;
}
static uint32_t raw_key(int r) { uint8_t k[4]; return flash_read(at(r), k, 4) ? rd32(k) : 0xFFFFFFFFu; }
static void raw_name(int r, char *s)
{
	uint8_t b[12]; int n = 0;
	if (flash_read(at(r) + 4, b, 12)) for (; n < 12 && b[n] && b[n] != 0xFF; n++) s[n] = (char)(b[n] >= 32 && b[n] < 127 ? b[n] : '?');
	s[n] = 0;
}

// ---- A-Z order: the records' numbers sorted by name (then key), made again after any change ----
static uint16_t ord[CT_MAX], tmp[CT_MAX];
static int ord_n = -1;
static uint32_t ord_rev;			// chans_rev when it was made (the PC writing the channel area moves it on)
void contacts_reset(void) { ord_n = -1; }
static int up(char c) { return c >= 'a' && c <= 'z' ? c - 32 : c; }
static int before(int r1, int r2)		// record r1 goes before r2
{
	char a[13], b[13];
	raw_name(r1, a); raw_name(r2, b);
	for (int i = 0; ; i++) {
		if (up(a[i]) != up(b[i])) return up(a[i]) < up(b[i]);
		if (!a[i]) break;
	}
	return raw_key(r1) < raw_key(r2);
}
static void order(void)
{
	if (ord_n >= 0 && ord_rev == chans_rev) return;
	int n = raw_n(); ord_n = 0; ord_rev = chans_rev;
	for (int r = 0; r < n; r++) if (known(raw_key(r))) ord[ord_n++] = (uint16_t)r;
	for (int w = 1; w < ord_n; w *= 2) {		// merge sort, bottom up
		for (int lo = 0; lo < ord_n; lo += 2 * w) {
			int mid = lo + w < ord_n ? lo + w : ord_n, hi = lo + 2 * w < ord_n ? lo + 2 * w : ord_n, i = lo, j = mid, k = lo;
			while (i < mid && j < hi) tmp[k++] = before(ord[j], ord[i]) ? ord[j++] : ord[i++];
			while (i < mid) tmp[k++] = ord[i++];
			while (j < hi) tmp[k++] = ord[j++];
		}
		memcpy(ord, tmp, sizeof ord[0] * (unsigned)ord_n);
	}
}
int contacts_n(void) { order(); return ord_n; }
int contacts_at(int i, contact_t *c)
{
	order();
	if (i < 0 || i >= ord_n) return 0;
	uint32_t k = raw_key(ord[i]);
	c->kind = (uint8_t)(k >> 24); c->num = k & 0xFFFFFF; raw_name(ord[i], c->name);
	return 1;
}
static int raw_find(uint32_t key, int *ins)	// the record holding key, -1 if none (*ins: where it would go)
{
	int lo = 0, hi = raw_n() - 1;
	while (lo <= hi) {
		int mid = (lo + hi) / 2; uint32_t k = raw_key(mid);
		if (k == key) return mid;
		if (k < key) lo = mid + 1; else hi = mid - 1;
	}
	if (ins) *ins = lo;
	return -1;
}
int contacts_find(int kind, uint32_t num)
{
	int r = raw_find((uint32_t)kind << 24 | num, 0);
	if (r < 0) return -1;
	order();
	for (int i = 0; i < ord_n; i++) if (ord[i] == r) return i;
	return -1;
}
const char *contacts_kind(int kind) { return kind == CT_DMR ? "DMR" : kind == CT_P25 ? "P25" : kind == CT_NXDN ? "NXDN" : kind == CT_PRIV ? "Priv" : "?"; }
uint32_t contacts_max(int kind) { return kind == CT_P25 ? 65535u : kind == CT_NXDN ? 65519u : 16777215u; }

// ---- changes ----
static int lists_follow(uint32_t was, uint32_t now);
static void header(int n) { memcpy(sec, "WXTN", 4); sec[4] = (uint8_t)n; sec[5] = (uint8_t)(n >> 8); sec[6] = RS; sec[7] = 0; memset(sec + 8, 0, 8); }
static int done(int ok) { ord_n = -1; chans_tg_forget(); return ok ? 1 : 0; }
static void record(uint8_t *r, const contact_t *c)
{
	memset(r, 0, RS); wr32(r, (uint32_t)c->kind << 24 | (c->num & 0xFFFFFF));
	for (int i = 0; i < 12 && c->name[i]; i++) r[4 + i] = (uint8_t)c->name[i];
}
static int ok_contact(const contact_t *c) { return c->kind >= 1 && c->kind <= 4 && c->num && c->num <= contacts_max(c->kind) && c->name[0]; }
int contacts_add(const contact_t *c)
{
	int n = raw_n(), p = 0;
	if (!ok_contact(c)) return 0;
	if (raw_find((uint32_t)c->kind << 24 | c->num, &p) >= 0) return -2;
	if (n >= CT_MAX) return -1;
	uint8_t r[RS]; record(r, c);
	if (n >= 255) {				// the second sector changes: first, alone
		if (!flash_read(B, sec, 4096)) return 0;
		if (p >= 255) { int q = p - 255; memmove(sec + RS * (q + 1), sec + RS * q, RS * (unsigned)(n - p)); memcpy(sec + RS * q, r, RS); }
		else { memmove(sec + RS, sec, RS * (unsigned)(n - 255)); if (!flash_read(at(254), sec, RS)) return 0; }
		if (!flash_save(B, sec, 4096)) return done(0);
	}
	if (!flash_read(A, sec, 4096)) return done(0);
	if (p < 255) {
		int last = n < 255 ? n : 254;		// the records from p up to here move up one (254 went to the second sector)
		memmove(sec + 16 + RS * (p + 1), sec + 16 + RS * p, RS * (unsigned)(last - p));
		memcpy(sec + 16 + RS * p, r, RS);
	}
	header(n + 1);
	return done(flash_save(A, sec, 4096));
}
static int contacts_del_only(int kind, uint32_t num)
{
	int n = raw_n(), p = raw_find((uint32_t)kind << 24 | num, 0);
	if (p < 0) return -3;
	uint8_t first[RS] = { 0 };
	if (n > 255) {
		if (!flash_read(B, sec, 4096)) return 0;
		memcpy(first, sec, RS);
		int q = p >= 255 ? p - 255 : 0;		// from q on, one down (below 255: the first goes to the first sector)
		memmove(sec + RS * q, sec + RS * (q + 1), RS * (unsigned)(n - 256 - q));
		memset(sec + RS * (n - 256), 0xFF, RS);
		if (!flash_save(B, sec, 4096)) return done(0);
	}
	if (!flash_read(A, sec, 4096)) return done(0);
	if (p < 255) {
		int last = n < 255 ? n - 1 : 254;
		memmove(sec + 16 + RS * p, sec + 16 + RS * (p + 1), RS * (unsigned)(last - p));
		if (n > 255) memcpy(sec + 16 + RS * 254, first, RS); else memset(sec + 16 + RS * (n - 1), 0xFF, RS);
	}
	header(n - 1);
	return done(flash_save(A, sec, 4096));
}
int contacts_del(int kind, uint32_t num)
{
	int k = contacts_del_only(kind, num);
	return k == 1 ? lists_follow((uint32_t)kind << 24 | num, 0) : k;	// out of every list too
}
int contacts_set(int kind, uint32_t num, const contact_t *c)
{
	int p = raw_find((uint32_t)kind << 24 | num, 0);
	if (p < 0) return -3;
	if (!ok_contact(c)) return 0;
	if (c->kind == kind && c->num == num) {	// the name only: its record, in place
		uint32_t a = at(p), base = a & ~4095u;
		if (!flash_read(base, sec, 4096)) return 0;
		record(sec + (a - base), c);
		return done(flash_save(base, sec, 4096));
	}
	if (raw_find((uint32_t)c->kind << 24 | c->num, 0) >= 0) return -2;
	int k = contacts_del_only(kind, num);
	if (k != 1) return k;
	k = contacts_add(c);
	return k == 1 ? lists_follow((uint32_t)kind << 24 | num, (uint32_t)c->kind << 24 | c->num) : k;	// its lists keep it
}

// ---- contact lists ----
#define LA (FLASH_CH + 43u * 4096u)	// the header and the 32 entries
#define LM (FLASH_CH + 44u * 4096u)	// the members, 256 bytes a list
static uint32_t lm(int l) { return LM + 256u * (uint32_t)(l - 1); }
static int lists_ok(void) { uint8_t h[4]; return flash_read(LA, h, 4) && !memcmp(h, "WXCL", 4); }
int clist_get(int l, clist_t *c)
{
	uint8_t e[16];
	if (l < 1 || l > CL_MAX || !lists_ok() || !flash_read(LA + 16u * (uint32_t)l, e, 16) || !e[0] || e[0] == 0xFF) return 0;
	int n = 0;
	for (; n < 12 && e[n] && e[n] != 0xFF; n++) c->name[n] = (char)(e[n] >= 32 && e[n] < 127 ? e[n] : '?');
	c->name[n] = 0;
	c->n = e[12] <= CL_MEMBERS ? e[12] : 0; c->flags = e[13] == 0xFF ? 0 : e[13];
	return 1;
}
uint32_t clist_key(int l, int i)
{
	clist_t c; uint8_t k[4];
	if (!clist_get(l, &c) || i < 0 || i >= c.n || !flash_read(lm(l) + 4u * (uint32_t)i, k, 4)) return 0;
	return rd32(k);
}
int clist_has(int l, uint32_t key) { clist_t c; if (!clist_get(l, &c)) return -1; for (int i = 0; i < c.n; i++) if (clist_key(l, i) == key) return i; return -1; }
static int entry_put(int l, const clist_t *c)	// list l's entry (c 0: the slot freed), the header made if there is none
{
	if (!flash_read(LA, sec, 4096)) return 0;
	if (memcmp(sec, "WXCL", 4)) { memset(sec, 0xFF, 4096); memcpy(sec, "WXCL", 4); sec[4] = CL_MAX; sec[5] = 0; sec[6] = 1; sec[7] = 0; memset(sec + 8, 0, 8); }
	uint8_t *e = sec + 16 * l;
	if (!c) memset(e, 0xFF, 16);
	else { memset(e, 0, 16); for (int i = 0; i < 12 && c->name[i]; i++) e[i] = (uint8_t)c->name[i]; e[12] = c->n; e[13] = c->flags; }
	return flash_save(LA, sec, 4096);
}
int clist_new(const char *name)
{
	clist_t c;
	if (!name || !name[0]) return 0;
	for (int l = 1; l <= CL_MAX; l++) if (!clist_get(l, &c)) {
		memset(&c, 0, sizeof c); strncpy(c.name, name, 12);
		return entry_put(l, &c) ? l : 0;
	}
	return -1;
}
int clist_rename(int l, const char *name) { clist_t c; if (!name || !name[0] || !clist_get(l, &c)) return 0; memset(c.name, 0, sizeof c.name); strncpy(c.name, name, 12); return entry_put(l, &c); }
int clist_set_flags(int l, int flags) { clist_t c; if (!clist_get(l, &c)) return 0; c.flags = (uint8_t)flags; return entry_put(l, &c); }
int clist_delete(int l) { clist_t c; if (!clist_get(l, &c)) return 0; return entry_put(l, 0); }
int clist_add(int l, uint32_t key)	// the member first, then the count: a cut in between leaves the list as it was
{
	clist_t c;
	if (!clist_get(l, &c)) return 0;
	if (clist_has(l, key) >= 0) return -2;
	if (c.n >= CL_MEMBERS) return -1;
	uint32_t a = lm(l) + 4u * c.n, base = a & ~4095u;
	if (!flash_read(base, sec, 4096)) return 0;
	wr32(sec + (a - base), key);
	if (!flash_save(base, sec, 4096)) return 0;
	c.n++;
	return entry_put(l, &c);
}
int clist_remove(int l, uint32_t key)	// the members first: a cut before the count leaves an empty key at the end, passed over
{
	clist_t c; int i = clist_has(l, key);
	if (i < 0) return -3;
	if (!clist_get(l, &c)) return 0;
	uint32_t a = lm(l), base = a & ~4095u; uint8_t *m = sec + (a - base);
	if (!flash_read(base, sec, 4096)) return 0;
	memmove(m + 4 * i, m + 4 * (i + 1), 4u * (unsigned)(c.n - 1 - i)); memset(m + 4 * (c.n - 1), 0xFF, 4);
	if (!flash_save(base, sec, 4096)) return 0;
	c.n--;
	return entry_put(l, &c);
}
static int lists_follow(uint32_t was, uint32_t now)	// a contact gone (now 0) or renumbered: every list it is in, in two writes
{
	if (!lists_ok()) return 1;
	uint8_t n[CL_MAX + 1] = { 0 }, n2[CL_MAX + 1]; int any = 0;
	for (int l = 1; l <= CL_MAX; l++) { clist_t c; n[l] = clist_get(l, &c) ? c.n : 0; n2[l] = n[l]; }
	for (int s = 0; s < 2; s++) {			// the two member sectors, 16 lists each
		int ch = 0;
		if (!flash_read(LM + 4096u * (uint32_t)s, sec, 4096)) return 0;
		for (int l = 1 + 16 * s; l <= 16 + 16 * s; l++) {
			uint8_t *m = sec + 256 * ((l - 1) % 16);
			for (int i = 0; i < n2[l]; i++) if (rd32(m + 4 * i) == was) {
				ch = 1;
				if (now) wr32(m + 4 * i, now);
				else { memmove(m + 4 * i, m + 4 * (i + 1), 4u * (unsigned)(n2[l] - 1 - i)); memset(m + 4 * (n2[l] - 1), 0xFF, 4); n2[l]--; i--; }
			}
		}
		if (ch && !flash_save(LM + 4096u * (uint32_t)s, sec, 4096)) return 0;
		any |= ch;
	}
	if (!any || !memcmp(n, n2, sizeof n)) return 1;
	if (!flash_read(LA, sec, 4096)) return 0;
	for (int l = 1; l <= CL_MAX; l++) sec[16 * l + 12] = n2[l];
	return flash_save(LA, sec, 4096) ? 1 : 0;
}
