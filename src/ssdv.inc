// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// ---- SSDV (Tools > SSDV images): pictures sent in FSK by the APRS LoRa+ tracker (and its app), as the UKHAS
// balloons' SSDV packets. The radio listens on 434.000 MHz (the tracker's SSDV frequency) or on the frequency it was
// on, at 4800 Bd (+/-1.2 kHz, D-STAR's modem) or 2400 Bd, decodes every packet straight to the screen (no JPEG in
// memory) and keeps the last image's packets in flash (FLASH_SSDV), so it is there again next time.
// Included by ui.c. Receiver and decoder: ssdv.c ----
static const uint32_t sv_hz[] = { 434000000, 0 };	// 0: the frequency the radio was on
#define NSV ((int)(sizeof sv_hz / sizeof sv_hz[0]))
static int sv_fi, sv_baud = 4800, sv_moved, sv_pv, sv_pz, sv_pi; static uint32_t sv_ph;
static ssdv_info_t sv_img; static int sv_on;		// the image shown
static uint8_t sv_got[14], sv_erased;		// packets in (by number, 112), flash sectors erased for this image
static uint16_t sv_npk, sv_fixed;
#define SV_X 0
#define SV_Y 48
#define SV_W SAFE_W		// 220 x 165: a 320 x 240 picture at 0.69
#define SV_H 165
static uint32_t sv_freq(void) { return sv_hz[sv_fi] ? sv_hz[sv_fi] : sv_ph ? sv_ph : sv_hz[0]; }
static int sv_scale(int *num, int *den, int *ox, int *oy)	// fit the image in SV_W x SV_H, keeping its shape
{
	if (!sv_on || !sv_img.width || !sv_img.height) return 0;
	if ((uint32_t)sv_img.width * SV_H >= (uint32_t)sv_img.height * SV_W) { *num = SV_W; *den = sv_img.width; }
	else { *num = SV_H; *den = sv_img.height; }
	*ox = SV_X + (SV_W - sv_img.width * *num / *den) / 2; *oy = SV_Y + (SV_H - sv_img.height * *num / *den) / 2;
	return 1;
}
static void sv_px(int x, int y, int w, int h, const color_t *px)	// an MCU to the screen, scaled
{
	int num, den, ox, oy;
	if (screen != S_APP || app_id != A_SSDV || !sv_scale(&num, &den, &ox, &oy)) return;
	int x0 = x * num / den, x1 = (x + w) * num / den, y0 = y * num / den, y1 = (y + h) * num / den;
	if (x1 <= x0 || y1 <= y0) return;
	static color_t row[32];
	disp_window(SAFE_X + ox + x0, SAFE_Y + oy + y0, x1 - x0, y1 - y0);
	for (int dy = y0; dy < y1; dy++) {
		int sy = dy * den / num - y; if (sy >= h) sy = h - 1;
		for (int dx = x0; dx < x1; dx++) { int sx = dx * den / num - x; if (sx >= w) sx = w - 1; row[dx - x0] = px[sy * w + sx]; }
		disp_push(row, (uint32_t)(x1 - x0));
	}
}
static int sv_same(const ssdv_info_t *a, const ssdv_info_t *b)
{
	return a->image_id == b->image_id && a->width == b->width && a->height == b->height && a->mode == b->mode && !strcmp(a->call, b->call);
}
static void sv_info_draw(void)	// the lines under the picture: the module draws them (draw(2))
{
	const module_t *m = mod_of(A_SSDV);
	if (m) m->draw(2);
}
void mod_ssdv_get(mod_ssdv_t *r)
{
	char *p;
	memset(r, 0, sizeof *r);
	r->on = sv_on; r->done = sv_on && ssdv_dec_done();
	if (sv_on) {
		p = put_s(r->l1, sv_img.call); p = put_s(p, "   #"); p = put_u(p, sv_img.image_id, 1, ' '); p = put_s(p, "   ");
		p = put_u(p, sv_img.width, 1, ' '); *p++ = 'x'; put_u(p, sv_img.height, 1, ' ');
		p = put_u(r->l2, sv_npk, 1, ' '); put_s(p, ssdv_dec_done() ? " packets, complete" : " packets");
	}
	p = put_freq(r->l3, rv.hz, 4); p = put_s(p, sv_hz[sv_fi] ? " MHz  " : " yours  "); p = put_u(p, (uint32_t)sv_baud, 1, ' ');
	p = put_s(p, " Bd  "); p = put_u(p, ssdvrx_good + ssdvrx_fixed, 1, ' '); p = put_s(p, " ok "); put_u(p, ssdvrx_bad, 1, ' ');
}
static void sv_new_image(const ssdv_info_t *i)
{
	sv_img = *i; sv_on = 1; sv_npk = 0; sv_fixed = 0;
	memset(sv_got, 0, sizeof sv_got); sv_erased = 0;
	ssdv_dec_reset();
	gfx_fill(SV_X, SV_Y, SV_W, SV_H, C_CARD);
}
int mod_ssdv_replay(void)		// the picture again from flash, into the area the screen has cleared; 1 when there is one
{
	sv_on = 0; sv_npk = 0; ssdv_dec_reset();
	uint8_t p[SSDV_PKT];
	for (int k = 0; k < 112; k++) {
		if (!flash_read(FLASH_SSDV + 256u * (uint32_t)k, p, SSDV_PKT) || p[1] != 0x66 || ssdv_check(p) < 0) continue;
		ssdv_info_t i; ssdv_header(p, &i);
		if (i.packet_id != k) continue;
		if (!sv_on) { sv_img = i; sv_on = 1; memset(sv_got, 0, sizeof sv_got); sv_erased = 0x7F; }	// these sectors hold this image
		if (!sv_same(&i, &sv_img)) continue;
		sv_got[k >> 3] |= (uint8_t)(1 << (k & 7)); sv_npk++;
		ssdv_dec_packet(p, sv_px);
	}
	return sv_on;
}
static void sv_take(const uint8_t *pk)	// a packet off the air: keep it, draw it
{
	ssdv_info_t i; ssdv_header(pk, &i);
	if (!sv_on || !sv_same(&i, &sv_img)) sv_new_image(&i);
	int k = i.packet_id;
	if (k < 112 && (sv_got[k >> 3] & (1 << (k & 7)))) return;	// a repeat
	if (k < 112) {
		int sec = k / 16;
		if (!(sv_erased & (1 << sec))) { flash_erase(FLASH_SSDV + 4096u * (uint32_t)sec); sv_erased |= (uint8_t)(1 << sec); }
		flash_program(FLASH_SSDV + 256u * (uint32_t)k, pk, SSDV_PKT);
		sv_got[k >> 3] |= (uint8_t)(1 << (k & 7));
	}
	sv_npk++;
	if (ssdv_dec_packet(pk, sv_px) < 0) { sv_new_image(&i); ssdv_dec_packet(pk, sv_px); }
}
static void ssdv_tick(void)
{
	uint8_t p[SSDV_PKT]; int any = 0;
	while (ssdvrx_take(p)) { sv_take(p); any = 1; }
	if (any && screen == S_APP && app_id == A_SSDV) sv_info_draw();
}
void mod_ssdv_start(void)		// the app is drawn: the radio on the frequency, listening
{
	if (!sv_moved) { sv_moved = 1; sv_pv = radio_is_vfo(); sv_pz = radio_zone(); sv_pi = radio_index(); sv_ph = rv.hz; }
	radio_vfo(sv_freq());
	radio_ssdv(sv_baud);
}
static void ssdv_leave(void)
{
	radio_ssdv(0);
	if (!sv_moved) return;
	sv_moved = 0;
	if (rf.hz != sv_freq()) return;		// tuned elsewhere meanwhile: leave it there
	if (sv_pv) radio_vfo(sv_ph); else radio_select(sv_pz, sv_pi);
}
int mod_ssdv_key(int k)		// 0 nothing to draw, 1 the lines under the picture, 2 the whole screen
{
	if (k == K_P1 || k == K_P2) { sv_fi = (sv_fi + (k == K_P2 ? 1 : NSV - 1)) % NSV; radio_vfo(sv_freq()); return 1; }
	if (k == K_STAR) { sv_baud = sv_baud == 4800 ? 2400 : 4800; radio_ssdv(0); radio_ssdv(sv_baud); return 1; }
	if (k == K_0) { for (int s = 0; s < 7; s++) flash_erase(FLASH_SSDV + 4096u * (uint32_t)s); sv_on = 0; return 2; }
	return 0;
}
