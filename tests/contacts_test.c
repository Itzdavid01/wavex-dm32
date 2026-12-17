// host test: contacts.c against a model: random adds, deletes and changes across the two sectors (511 at most), the
// A-Z order, upstream's reader (chans_tg_name) on the same bytes, a record of an unknown kind kept, and a power cut
// between the two sector writes of a change leaving a sorted list that reads
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <strings.h>
#include "../src/contacts.h"
#include "../src/flash.h"
static unsigned char fl[0x30000];
uint8_t port_sect[4096];
static int saves, cut_after = -1;		// cut_after: the save that fails (a power cut), -1 none
int flash_read(uint32_t a, void *b, uint32_t n) { if (a < FLASH_CH || a + n > FLASH_CH_END) { memset(b, 0xFF, n); return 1; } memcpy(b, fl + a - FLASH_CH, n); return 1; }
int flash_save(uint32_t a, const void *b, uint32_t n) {
	if (a < FLASH_CH || a + n > FLASH_CH_END || (a & 4095)) { printf("bad save %x\n", a); exit(1); }
	if (cut_after >= 0 && saves++ >= cut_after) return 0;
	memcpy(fl + a - FLASH_CH, b, n); return 1;
}
static void fail(const char *w) { printf("FAIL %s\n", w); exit(1); }
#define NM 600
static struct { uint8_t kind; uint32_t num; char name[13]; } m[NM]; static int mn;
static int mfind(int k, uint32_t n) { for (int i = 0; i < mn; i++) if (m[i].kind == k && m[i].num == n) return i; return -1; }
static uint32_t key(int k, uint32_t n) { return (uint32_t)k << 24 | n; }
static int cmpm(const void *a, const void *b) {
	const typeof(m[0]) *x = a, *y = b; int c = strcasecmp(x->name, y->name);
	return c ? c : key(x->kind, x->num) < key(y->kind, y->num) ? -1 : 1;
}
static void raw_sorted(const char *w) {		// the bytes as upstream reads them
	unsigned char *h = fl + CH_TGN_AT; int n = h[4] | h[5] << 8; uint32_t last = 0;
	if (memcmp(h, "WXTN", 4) || h[6] != 16) fail(w);
	for (int r = 0; r < n; r++) { unsigned char *p = r < 255 ? h + 16 + 16 * r : h + 4096 + 16 * (r - 255); uint32_t k = p[0] | p[1] << 8 | p[2] << 16 | (uint32_t)p[3] << 24; if (r && k < last) { printf("%s: record %d out of order\n", w, r); exit(1); } last = k; }
}
static void check(const char *w) {
	raw_sorted(w);
	if (contacts_n() != mn) { printf("%s: %d contacts, want %d\n", w, contacts_n(), mn); exit(1); }
	qsort(m, (size_t)mn, sizeof m[0], cmpm);
	for (int i = 0; i < mn; i++) {
		contact_t c; if (!contacts_at(i, &c) || c.kind != m[i].kind || c.num != m[i].num || strcmp(c.name, m[i].name)) { printf("%s: place %d is %d %u %s, want %d %u %s\n", w, i, c.kind, c.num, c.name, m[i].kind, m[i].num, m[i].name); exit(1); }
		if (contacts_find(c.kind, c.num) != i) fail("find");
		const char *u = chans_tg_name(c.kind, c.num);
		if (c.kind <= 3 && (!u || strcmp(u, c.name))) { printf("%s: upstream's reader: %s for %s\n", w, u ? u : "none", c.name); exit(1); }
	}
}
static void rname(char *s) { int n = 1 + rand() % 12; for (int i = 0; i < n; i++) s[i] = "ABCdefGH 12xyz"[rand() % 14]; s[n] = 0; if (s[0] == ' ') s[0] = 'Q'; }
int main(void) {
	memset(fl, 0xFF, sizeof fl); chans_load();
	contact_t c = { CT_DMR, 3100, "USA" };
	if (contacts_n() != 0) fail("empty");
	if (contacts_add(&c) != 1) fail("first add");
	strcpy(m[0].name, "USA"); m[0].kind = 1; m[0].num = 3100; mn = 1; check("first");
	if (contacts_add(&c) != -2) fail("twice");
	contact_t bad = { CT_P25, 70000, "Big" }; if (contacts_add(&bad) != 0) fail("P25 over 65535");
	contact_t noname = { CT_DMR, 9, "" }; if (contacts_add(&noname) != 0) fail("no name");
	if (contacts_del(CT_DMR, 1) != -3) fail("delete one not there");
	srand(7);
	for (int step = 0; step < 6000; step++) {
		int op = rand() % 10, k = 1 + rand() % 4; uint32_t n = 1 + (uint32_t)rand() % (k == 2 ? 65535 : 40000);
		if (step > 3000 && op < 7) op = 9;	// fill it up later, then churn at the top
		if (op < 6 && mn) {			// delete or change one there
			int i = rand() % mn;
			if (op < 3) { if (contacts_del(m[i].kind, m[i].num) != 1) fail("del"); m[i] = m[--mn]; }
			else {
				contact_t t = { m[i].kind, m[i].num, "" }; rname(t.name);
				if (op == 5) { t.kind = (uint8_t)k; t.num = n; }
				int want = op == 5 && mfind(k, n) >= 0 && !(k == m[i].kind && n == m[i].num) ? -2 : 1;
				if (contacts_set(m[i].kind, m[i].num, &t) != want) { printf("set: want %d\n", want); exit(1); }
				if (want == 1) { m[i].kind = t.kind; m[i].num = t.num; strcpy(m[i].name, t.name); }
			}
		} else {
			contact_t t = { (uint8_t)k, n, "" }; rname(t.name);
			int want = mfind(k, n) >= 0 ? -2 : mn >= CT_MAX ? -1 : 1, got = contacts_add(&t);
			if (got != want) { printf("add at step %d (%d held): %d, want %d\n", step, mn, got, want); exit(1); }
			if (got == 1) { m[mn].kind = t.kind; m[mn].num = t.num; strcpy(m[mn].name, t.name); mn++; }
		}
		if (step % 50 == 0 || mn > 250) check("random");
	}
	if (mn != CT_MAX) { printf("only %d held at the end\n", mn); exit(1); }
	printf("ok   %d contacts at most, every change checked against the model\n", mn);
	// a record of a kind this firmware doesn't know is kept by every change, and isn't a contact
	while (mn > 300) { if (contacts_del(m[0].kind, m[0].num) != 1) fail("trim"); m[0] = m[--mn]; }
	{ unsigned char *h = fl + CH_TGN_AT; int n = h[4] | h[5] << 8; unsigned char *p = h + 4096 + 16 * (n - 255);
	  p[0] = 5; p[1] = p[2] = 0; p[3] = 9; memset(p + 4, 0, 12); memcpy(p + 4, "Later", 5); h[4] = (unsigned char)(n + 1); h[5] = (unsigned char)((n + 1) >> 8); chans_load(); contacts_reset(); }
	for (int i = 0; i < 40; i++) { contact_t t = { 1, 50000u + (unsigned)i, "Z" }; if (contacts_add(&t) != 1) fail("add by unknown"); m[mn].kind = 1; m[mn].num = t.num; strcpy(m[mn].name, "Z"); mn++; }
	for (int i = 0; i < 40; i++) { if (contacts_del(m[i].kind, m[i].num) != 1) fail("del by unknown"); m[i] = m[--mn]; }
	check("unknown kind");
	{ int found = 0; unsigned char *h = fl + CH_TGN_AT; int n = h[4] | h[5] << 8; for (int r = 0; r < n; r++) { unsigned char *p = r < 255 ? h + 16 + 16 * r : h + 4096 + 16 * (r - 255); if (p[3] == 9 && !memcmp(p + 4, "Later", 5)) found++; } if (found != 1) fail("the unknown record wasn't kept"); }
	printf("ok   a record of an unknown kind is kept and not shown\n");
	// power cuts: the second sector written, the first not
	for (int trial = 0; trial < 200; trial++) {
		static unsigned char keep[sizeof fl]; memcpy(keep, fl, sizeof fl);
		int i = rand() % mn; contact_t t = { (uint8_t)(1 + rand() % 3), 1 + (uint32_t)rand() % 60000, "Cut" };
		saves = 0; cut_after = 1;
		int r = trial % 2 ? contacts_add(&t) : contacts_del(m[i].kind, m[i].num);
		cut_after = -1;
		if (r == 1 && saves > 1) fail("a cut change said done");
		chans_load(); contacts_reset(); raw_sorted("after a power cut");
		int n = contacts_n(), miss = 0;
		for (int j = 0; j < mn; j++) if (contacts_find(m[j].kind, m[j].num) < 0) miss++;
		if (miss > 2 || n < mn - 2 || n > mn + 1) { printf("power cut %d: %d contacts read, %d missing of %d\n", trial, n, miss, mn); exit(1); }
		memcpy(fl, keep, sizeof fl); chans_load(); contacts_reset();
	}
	printf("ok   a power cut mid-change leaves a sorted list that reads\n");
	return 0;
}
