// SPDX-License-Identifier: GPL-3.0-or-later
// WaveX DM-32: the call sign ID. Which call sign is said (ham or GMRS, by the TRANSMIT frequency), when it is due (a clock for
// each of the two), and the player that says it at the end of an over: robotic voice (36 Codec 2 clips, strung together) in a
// digital voice mode, Morse on an FM ham channel. No hardware in here, so the PC tests run it as it is.
//
// The one rule of the player: nothing but a player that is running, inside its time cap, with nothing pressed, may keep the
// radio keyed. cid_tick() answers CID_UNKEY in every other case, and the caller keys down on it, at once.
#pragma once
#include <stdint.h>

#define CID_CAP_MS      8000u	// the ID never keeps the radio keyed longer than this, from the moment PTT was let go
#define CID_LEAD_MS     120u	// silence before the first word at the end of an over (the voice coders start on a whole frame)
#define CID_LEAD_LIVE_MS 900u	// ... and when the ID is a transmission of its own (a receiver or repeater opens during it)
#define CID_GAP_MS      80u	// between two words
#define CID_TAIL_MS     500u	// silence after the last: what the coder still holds goes out (DMR holds up to 480 ms)
#define CID_HAM_MS      600000u	// FCC: at least every 10 minutes (47 CFR 97.119)
#define CID_GMRS_MS     900000u	// every 15 minutes
#define CID_MARGIN_MS   60000u	// the ID comes at an over's end, so it is due this early: the first release after 9 / 14 minutes
#define CID_LOW_PCT     10	// no ID on a battery this low (and one that falls below it stops it)
#define CID_CW_WPM      20	// 47 CFR 97.119: an automatic Morse ID goes out at 20 words a minute or slower, as sent
#define CID_CW_DOT_MS   ((1200u + CID_CW_WPM - 1u) / CID_CW_WPM)	// rounded UP: a dot is never shorter, so the speed is never above CID_CW_WPM (22 gave 54 ms = 22.2 wpm)
#define CID_CW_TAIL_MS  150u	// Morse: the carrier stays this long after the last dot (no coder holds anything)
#define CID_CW_HZ       700	// the Morse tone's pitch unless the app's setting says otherwise
#define CID_TONE_MIN    400	// the setting's range: 400..1000 Hz in steps of 50 (the middle of the FM voice band: below it the radio's own high-pass and a small speaker eat it, above it it turns shrill)
#define CID_TONE_MAX    1000
#define CID_TONE_STEP   50
#define CID_CALL_MAX    8

enum { CID_OFF, CID_CLOCK, CID_EVERY };		// when: never by itself, when the clock is due, at the end of every over
enum { CID_NONE, CID_VOICE, CID_CW };		// how: not possible here, the 36 clips, Morse
enum { CID_KEEP, CID_UNKEY };

// ---- which call sign ----
int cid_gmrs_hz(uint32_t hz);			// a GMRS frequency (462.550-462.725 and 467.550-467.725 MHz): the same ones radio.c keeps from encrypting
// The call sign to say for a transmission on tx_hz, or "" if there is none. On GMRS: the GMRS call sign, never a ham one.
// Elsewhere: the typed ham call sign, else the radio's (Settings). A temporary one is used on the kind of frequency it was set on.
const char *cid_pick(uint32_t tx_hz, const char *radio, const char *ham, const char *gmrs, const char *temp, int temp_gmrs);
// How an ID is made on this transmission; why (a short line) when it isn't. mode: radio_digital() (0 FM ... 8 D-STAR)
int cid_method(int mode, uint32_t tx_hz, int ham_band, const char **why);

// ---- keeping the call sign: letters and digits in base 40 (0 end, 1-26 A-Z, 27-36 0-9): 6 in 4 bytes, 7 in 5 ----
void cid_pack(const char *call, int n, uint8_t *out, int bytes);
void cid_unpack(const uint8_t *in, int bytes, char *out, int n);
int cid_text_ok(const char *call);		// letters and digits only, 1..CID_CALL_MAX

// ---- when ----
void cid_clock_reset(void);
void cid_over_start(uint32_t now, int gmrs);	// PTT down: the clock of that call sign starts with the first over after an ID
int cid_is_due(uint32_t now, int gmrs, int when);	// PTT let go: say it now?
uint32_t cid_clock_left(uint32_t now, int gmrs);	// ms to the ID being due; 0 now or nothing to ID

// ---- the player ----
typedef struct { uint8_t tx, key, ptt; uint8_t mode; uint32_t hz; int8_t battery; } cid_in_t;	// battery in %, -1 not known
// Starts one (PTT is already up, the radio still keyed). 0: not started, cid_why() says why. dec: working RAM for the Codec 2
// decoder (CID_DEC_BYTES, 8-aligned; the voice method only). level: the loudest sample out (MCW_LEVEL / MCW_P25).
#define CID_DEC_BYTES 11648
int cid_start(uint32_t now, const char *call, int method, uint32_t tx_hz, int mode, int battery, void *dec, int level, uint32_t lead_ms);
// The Morse pitch setting, kept in one byte (callid_app.c: wxs[WXS_PITCH]): the low nibble is the number of steps from 700 Hz as a
// signed 4-bit number (0 = 700, so a radio that never set it, or an older one, reads 700), -6..+6 = 400..1000; the high nibble is not
// this setting's (the Morse / Voice choice of the FM voice work is to use it): cid_tone_byte keeps it.
int cid_tone_hz(uint8_t b);			// its pitch in Hz; a step out of the range reads as 700
uint8_t cid_tone_byte(uint8_t old, int hz);	// the byte for hz (rounded to a step, held to the range), the old byte's high nibble kept
void cid_set_tone(int hz);			// the pitch for the next cid_start (Morse): out of 400..1000 gives 700
void cid_set_preview(void);			// right after cid_start: only played here (speaker); cid_tick then stops it when tx is up, never keeps anything keyed, and a finished one changes no clock
int cid_tick(uint32_t now, const cid_in_t *in);	// every main-loop turn while cid_active(): CID_KEEP only while it is running well
void cid_abort(const char *why);		// at once: any key, PTT, a channel change. The caller keys down.
int cid_active(void);
int cid_done_ok(void);				// the last one was said whole
const char *cid_why(void);			// the last refusal or stop, "" after a good one
int cid_tone(uint32_t now);			// Morse: the tone to send now (Hz), 0 silence
void cid_fill(int16_t *x, int n);		// voice: the next n samples (8 kHz, any number at a time) for the coder; silence once it's over
uint32_t cid_planned_ms(void);			// what the one started will take, lead and tail included
int cid_speak(const char *call, uint8_t *clips, int max);	// the clip numbers of a call sign (0-25 A-Z, 26-35 0-9): count, -1 if a character can't be said
uint32_t cid_voice_ms(const char *call, uint32_t lead_ms);	// its length said, lead and tail included; 0 if it can't be
uint32_t cid_cw_ms(const char *call, uint32_t lead_ms);
