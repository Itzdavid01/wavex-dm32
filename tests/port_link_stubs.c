// SPDX-License-Identifier: GPL-3.0-or-later
// Host test stubs for tests/port_link_test.c: what src/port.c calls besides the UART. No headers (the signatures only have to
// agree at link time); the data the status command reads are zeroed blocks bigger than the real structs
#include <stdint.h>
#include <string.h>
uint32_t tk; void (*isr)(void);
uint32_t board_ticks(void) { return tk += 84000 * 5; }
void irq_set(int s, void (*f)(void)) { isr = f; } void irq_enable(int s, int on) {} uint32_t irq_off(void) { return 0; } void irq_restore(uint32_t p) {}
char gps[8192] __attribute__((aligned(16))), rv[8192] __attribute__((aligned(16))), rf[8192] __attribute__((aligned(16))), wxt[8192] __attribute__((aligned(16))), dmr_msgs[65536] __attribute__((aligned(16)));
int nsats, dmr_nmsg; uint32_t dmr_msg_seq;
int keys[32], nkeys; void ui_key(int k) { keys[nkeys++ & 31] = k; }
static int lock; void rf_tx_lock(int on) { lock = on != 0; } int rf_tx_locked(void) { return lock; }
void ui_txlock_set(int on, int keep) { (void)keep; rf_tx_lock(on); }	// (ui.c: the setting and the mark; here only the lock)
void ui_screen_report(uint8_t *o) { memset(o, 0, 64); o[0] = 1; o[1] = 2; o[4] = 5; strcpy((char *)o + 16, "Settings"); strcpy((char *)o + 48, "Squelch"); }
void settings_dirty(void) {} void settings_flush(void) {} int settings_state(uint32_t *c) { *c = 1; return 1; }
__attribute__((weak)) int flash_save() { return 1; } __attribute__((weak)) int flash_read() { return 1; } uint32_t flash_id(void) { return 0xC84018; }
void ui_reapply() {} void ui_pc_note() {} void ui_refresh() {} int ui_cat_mode() { return 0; }
void backlight() {} void disp_window() {} void disp_push() {}
void hotspot_enable() {} void hotspot_poll() {} void net_byte() {} void net_poll() {} void net_reset() {}
int radio_aprs_raw(const uint8_t *f, int n) { return n; } int radio_kiss_here() { return 0; } int radio_kiss_raw() { return 0; }
int radio_monitoring() { return 0; } int radio_ptt() { return 0; } void radio_cat_tune() {} void radio_vfo() {}
int chans_cache_clears; void chans_cache_clear(void) { chans_cache_clears++; }
int chans_reloads; void radio_channels_reload() { chans_reloads++; } void radio_repeaters_reload() {} int radio_repeaters_web() { return 0; } void radio_set_rtone() {} int radio_text_send() { return 0; } void radio_set_tone() {}
uint32_t rf_rx_max() { return 0; } int sats_from_web() { return 0; } void sats_init() {}
void track_clear() {} void track_flush() {} void waypts_load() {} int zone_count() { return 0; } int chans_zones() { return 0; } void contacts_reload() {}
int iddb_count() { return 0; } int iddb_find() { return 0; } void iddb_reset() {}
int pcread_area() { return 0; } const char *pcread_area_name() { return ""; } uint32_t pcread_area_used() { return 0; }
int pcread_chans() { return 0; } int pcread_crcs() { return 0; } int pcread_zones() { return 0; }
__attribute__((weak)) uint32_t cal_page(void) { return 0; } __attribute__((weak)) uint32_t cal_radio_id(void) { return 0; } __attribute__((weak)) uint8_t wxs[48];
