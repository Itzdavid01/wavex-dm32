// host check: reads an image made by tests/codeplug_test.mjs (the editor page's codec) through chans.c and prints
// "zone/channel: name rx tx digital nac tg" lines, so the two implementations are compared on the same bytes.
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "../src/chans.h"
#include "../src/flash.h"
static unsigned char fl[0x30000];
uint8_t port_sect[4096];
int flash_read(uint32_t a, void *b, uint32_t n) { if (a < FLASH_CH || a + n > FLASH_CH_END) { memset(b, 0xFF, n); return 1; } memcpy(b, fl + a - FLASH_CH, n); return 1; }
int flash_save(uint32_t a, const void *b, uint32_t n) { memcpy(fl + a - FLASH_CH, b, n); return 1; }
int drop_rule(const chan_t *c) { (void)c; return 0; }
int app_n;
const chan_t *app_get(int i) { (void)i; return 0; }
int main(int argc, char **argv)
{
	FILE *f = fopen(argv[1], "rb"); if (!f || fread(fl, 1, sizeof fl, f) != sizeof fl) { fprintf(stdout, "cannot read %s\n", argv[1]); return 1; }
	fclose(f);
	chans_load();
	fprintf(stdout, "zones %d\n", chans_zones());
	for (int z = 0; z < chans_zones(); z++) {
		fprintf(stdout, "zone %s %d\n", chans_zone_name(z), chans_zone_len(z));
		for (int i = 0; i < chans_zone_len(z); i++) {
			const chan_t *c = chans_get(z, i);
			fprintf(stdout, "  %s %u %u d%d nac %03X tg %u cc %d ts %d\n", c->name, c->rx, c->tx, c->digital, c->nac, c->tg, c->cc, c->ts);
		}
	}
	return 0;
}
