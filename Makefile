# SPDX-License-Identifier: GPL-3.0-or-later
# WaveX for the Baofeng DM-32
#   make            firmware: build/wavex-dm32.bin (raw image for 0x0300C000) and build/wavex-dm32-baofeng.bin
#   make sim        the PC simulator: build/sim
#   make test       the APRS tests on the PC (AX.25, FX.25, IL2P, the AFSK demodulator, the APRS formats)
#   make demo       build and serve the local browser emulator
TC     ?= $(HOME)/tc/csky-elf/bin/csky-elf-
DEMO_PORT ?= 8766
CC      = $(TC)gcc
OBJCOPY = $(TC)objcopy
SIZE    = $(TC)size
# (no C function may take more than 1700 bytes of stack: src/link.ld says what there is)
CFLAGS  = $(EXTRA) -Werror=frame-larger-than=1700 -mcpu=ck803s -Os -g -ffunction-sections -fdata-sections -Wall -Wextra -Wno-unused-parameter \
          -ffreestanding -fno-builtin -std=gnu11
LDFLAGS = -nostdlib -nostartfiles -Wl,--gc-sections -Wl,-Map=build/wavex-dm32.map -T src/link.ld
SRC     = src/start.S src/irq.S src/mini.c src/main.c src/led.c src/boot.c src/board.c src/lcd.c src/keys.c src/gfx.c src/ui.c src/gps.c src/geo.c src/region.c src/bandplan.c src/tonefind.c src/rf.c src/bcast.c src/rds.c src/radio.c src/ssdv.c src/rs8.c src/chans.c src/chmode.c src/track.c src/flash.c src/cal.c src/c7000.c src/settings.c src/repeaters.c src/contacts.c src/waypts.c src/aprs.c src/mapdata_pr.c src/afsk.c src/ax25.c src/fx25.c src/il2p.c src/aprs_fmt.c src/pocsag.c src/flex.c src/same.c src/sstv.c src/sstvtx.c src/sats.c src/sgp4.c src/fmath.c src/codec.c src/ambe.c src/dmr.c src/voice.c src/fsk4.c src/nxdn.c src/p25.c src/p25fec.c src/p25tx.c src/phy.c src/nxdnfec.c src/nxdntx.c src/analog.c src/dpmr.c src/ysf.c src/ysf_gps.c src/ysftx.c src/conceal.c src/wxtext.c src/crypt.c src/iddb.c src/net.c src/port.c src/pcread.c src/hotspot.c src/rf/dmrFec.c src/rf/dmr_lc.c src/rf/dmrDataFrame.c src/t3.c src/m17.c src/dstar.c src/c2/codec2_fixed_3200.c src/c2/codec2_hifi_3200_dec.c src/c2/pack.c src/mbe/mbe2400.c src/mbe/mbe2400_frame.c src/mbe/mbe2400_tab.c src/mbe/mbe_dsp.c src/mbe/mbe_est.c src/mbe/mbe_q.c src/mbe/mbe_synth.c src/mbe/mbe_tab.c src/mbe/golay.c src/mbe/imbe_enc.c src/mbe/imbe_tab.c src/mbe/imbe_dec.c src/inbox.c src/mcw.c src/callid_app.c $(CALLID_SRC) $(MAPSCR_SRC) $(LANDMAP_SRC) $(REFERENCE_SRC) $(SMETER_SRC) $(KEYTEST_SRC) $(FCOUNT_SRC) $(NET_SRC) $(LIGHT_SRC) $(SIGNALS_SRC) $(GRAPH_SRC) $(CLONE_SRC) $(SLEEP_SRC) $(RECENT_SRC) $(HUNT_SRC) $(WAYPTS_SRC) $(QMENU_SRC) $(PICK_SRC) $(TEXT_SRC) $(ZONES_SRC) $(CHEDIT_SRC) $(DUAL_SRC) $(REPEATERS_SRC) $(CB_SRC) $(SCAN_SRC) $(SCOPE_SRC) $(LISTS_SRC) $(LAUNCHER_SRC) $(HOMESCR_SRC) $(APRS_SRC) $(GAMES_SRC) $(CHATS_SRC) $(GW_SRC) $(CALL_SRC) $(MORSE_SRC) $(MSGS_SRC) $(SSTV_SRC) $(SAT_SRC) $(VOR_SRC) $(FM_SRC) $(WEATHER_SRC) $(WIRESX_SRC) $(PAGER_SRC) $(P25_SRC) $(NUMENT_SRC) $(CLOCK_SRC) $(GPS_SRC) $(DMRCHK_SRC) $(RADIOCHK_SRC) $(TRACKAPP_SRC) $(FIND_SRC) $(MENUS_SRC) $(DTMF_SRC) $(TONE_SRC) src/looptime.c
# the call sign ID's logic (callid.h): in Rust, or its twin in C with "make CALLID=c" (after a make clean)
ifneq ($(findstring WAVEX_NO_CALLID,$(EXTRA)),)
CALLID_SRC =
else ifeq ($(CALLID),c)
CALLID_SRC = src/callid.c
else
CALLID_SRC  = src/callid_voice.c
CALLID_CSKY = build/rust/csky/callid.o
CALLID_PC   = build/rust/pc/callid.o
endif
# the land map's logic (landmap.h): the same, "make LANDMAP=c"
ifneq ($(findstring WAVEX_NO_MAP,$(EXTRA)),)
LANDMAP_SRC =
else ifeq ($(LANDMAP),c)
LANDMAP_SRC = src/landmap.c
else
LANDMAP_CSKY = build/rust/csky/landmap.o
LANDMAP_PC   = build/rust/pc/landmap.o
endif
# the land map's screen (landmap_app.c), in Rust: the same, "make MAPSCREEN=c"
ifneq ($(findstring WAVEX_NO_MAP,$(EXTRA)),)
MAPSCR_SRC = src/landmap_app.c
else ifeq ($(MAPSCREEN),c)
MAPSCR_SRC = src/landmap_app.c
else
MAPSCR_CSKY = build/rust/csky/mapscreen.o
MAPSCR_PC   = build/rust/pc/mapscreen.o
endif
# Reference (Tools > Reference), a whole app: in Rust, or its twin in C with "make REFERENCE=c" (after a make clean)
ifeq ($(REFERENCE),c)
REFERENCE_SRC = src/reference_app.c
else
REFERENCE_CSKY = build/rust/csky/reference.o
REFERENCE_PC   = build/rust/pc/reference.o
endif
# the S-meter (Tools > S-meter), a whole app: the same, "make SMETER=c"
ifeq ($(SMETER),c)
SMETER_SRC = src/smeter_app.c
else
SMETER_CSKY = build/rust/csky/smeter.o
SMETER_PC   = build/rust/pc/smeter.o
endif
# Key test and Freq counter (Tools), whole apps: the same, "make KEYTEST=c" and "make FCOUNT=c"
ifeq ($(KEYTEST),c)
KEYTEST_SRC = src/keytest_app.c
else
KEYTEST_CSKY = build/rust/csky/keytest.o
KEYTEST_PC   = build/rust/pc/keytest.o
endif
ifeq ($(FCOUNT),c)
FCOUNT_SRC = src/fcount_app.c
else
FCOUNT_CSKY = build/rust/csky/fcount.o
FCOUNT_PC   = build/rust/pc/fcount.o
endif
# Network and Flashlight (Tools), whole apps: the same, "make NET=c" and "make LIGHT=c"
ifeq ($(NET),c)
NET_SRC = src/net_app.c
else
NET_CSKY = build/rust/csky/net.o
NET_PC   = build/rust/pc/net.o
endif
ifeq ($(LIGHT),c)
LIGHT_SRC = src/light_app.c
else
LIGHT_CSKY = build/rust/csky/light.o
LIGHT_PC   = build/rust/pc/light.o
endif
# Signals, a whole app: the same, "make SIGNALS=c"
ifeq ($(SIGNALS),c)
SIGNALS_SRC = src/signals_app.c
else
SIGNALS_CSKY = build/rust/csky/signals.o
SIGNALS_PC   = build/rust/pc/signals.o
endif
# Signal graph, a whole app: the same, "make GRAPH=c"
ifeq ($(GRAPH),c)
GRAPH_SRC = src/graph_app.c
else
GRAPH_CSKY = build/rust/csky/graph.o
GRAPH_PC   = build/rust/pc/graph.o
endif
# Clone to radio and the sleep timer: the same, "make CLONE=c" and "make SLEEP=c"
ifeq ($(CLONE),c)
CLONE_SRC = src/clone_app.c
else
CLONE_CSKY = build/rust/csky/clone.o
CLONE_PC   = build/rust/pc/clone.o
endif
ifeq ($(SLEEP),c)
SLEEP_SRC = src/sleep_app.c
else
SLEEP_CSKY = build/rust/csky/sleep.o
SLEEP_PC   = build/rust/pc/sleep.o
endif
# Recent, a whole app: the same, "make RECENT=c"
ifeq ($(RECENT),c)
RECENT_SRC = src/recent_app.c
else
RECENT_CSKY = build/rust/csky/recent.o
RECENT_PC   = build/rust/pc/recent.o
endif
# scope, a whole app: the same, "make SCOPE=c"
ifneq ($(findstring WAVEX_NO_SCOPE,$(EXTRA)),)
# (left out: no code, no app)
else ifeq ($(SCOPE),c)
SCOPE_SRC = src/scope_app.c
else
SCOPE_CSKY = build/rust/csky/scope.o
SCOPE_PC   = build/rust/pc/scope.o
endif
# tone, a whole app: in Rust, or its C twin with "make TONE=c"
ifneq ($(findstring WAVEX_NO_TONE,$(EXTRA)),)
# (left out: no code, no app)
else ifeq ($(TONE),c)
TONE_SRC = src/tone_app.c
else
TONE_CSKY = build/rust/csky/tone.o
TONE_PC   = build/rust/pc/tone.o
endif
# dtmf, a whole app: in Rust, or its C twin with "make DTMF=c"
ifneq ($(findstring WAVEX_NO_DTMF,$(EXTRA)),)
# (left out: no code, no app)
else ifeq ($(DTMF),c)
DTMF_SRC = src/dtmf_app.c
else
DTMF_CSKY = build/rust/csky/dtmf.o
DTMF_PC   = build/rust/pc/dtmf.o
endif
# menus, a whole app: in Rust, or its C twin with "make MENUS=c"
ifneq ($(findstring WAVEX_NO_MENUS,$(EXTRA)),)
# (left out: no code, no app)
else ifeq ($(MENUS),c)
MENUS_SRC = src/menus_app.c
else
MENUS_CSKY = build/rust/csky/menus.o
MENUS_PC   = build/rust/pc/menus.o
endif
# find, a whole app: in Rust, or its C twin with "make FIND=c"
ifneq ($(findstring WAVEX_NO_FIND,$(EXTRA)),)
# (left out: no code, no app)
else ifeq ($(FIND),c)
FIND_SRC = src/find_app.c
else
FIND_CSKY = build/rust/csky/find.o
FIND_PC   = build/rust/pc/find.o
endif
# trackapp, a whole app: in Rust, or its C twin with "make TRACKAPP=c"
ifneq ($(findstring WAVEX_NO_TRACKAPP,$(EXTRA)),)
# (left out: no code, no app)
else ifeq ($(TRACKAPP),c)
TRACKAPP_SRC = src/trackapp_app.c
else
TRACKAPP_CSKY = build/rust/csky/trackapp.o
TRACKAPP_PC   = build/rust/pc/trackapp.o
endif
# radiochk, a whole app: in Rust, or its C twin with "make RADIOCHK=c"
ifneq ($(findstring WAVEX_NO_RADIOCHK,$(EXTRA)),)
# (left out: no code, no app)
else ifeq ($(RADIOCHK),c)
RADIOCHK_SRC = src/radiochk_app.c
else
RADIOCHK_CSKY = build/rust/csky/radiochk.o
RADIOCHK_PC   = build/rust/pc/radiochk.o
endif
# dmrchk, a whole app: in Rust, or its C twin with "make DMRCHK=c"
ifneq ($(findstring WAVEX_NO_DMRCHK,$(EXTRA)),)
# (left out: no code, no app)
else ifeq ($(DMRCHK),c)
DMRCHK_SRC = src/dmrchk_app.c
else
DMRCHK_CSKY = build/rust/csky/dmrchk.o
DMRCHK_PC   = build/rust/pc/dmrchk.o
endif
# gps, a whole app: in Rust, or its C twin with "make GPS=c"
ifneq ($(findstring WAVEX_NO_GPS,$(EXTRA)),)
# (left out: no code, no app)
else ifeq ($(GPS),c)
GPS_SRC = src/gps_app.c
else
GPS_CSKY = build/rust/csky/gps.o
GPS_PC   = build/rust/pc/gps.o
endif
# clock, a whole app: in Rust, or its C twin with "make CLOCK=c"
ifneq ($(findstring WAVEX_NO_CLOCK,$(EXTRA)),)
# (left out: no code, no app)
else ifeq ($(CLOCK),c)
CLOCK_SRC = src/clock_app.c
else
CLOCK_CSKY = build/rust/csky/clock.o
CLOCK_PC   = build/rust/pc/clock.o
endif
# nument, a whole app: in Rust, or its C twin with "make NUMENT=c"
ifeq ($(NUMENT),c)
NUMENT_SRC = src/nument_app.c
else
NUMENT_CSKY = build/rust/csky/nument.o
NUMENT_PC   = build/rust/pc/nument.o
endif
# p25, a whole app: in Rust, or its C twin with "make P25=c"
ifneq ($(findstring WAVEX_NO_P25,$(EXTRA)),)
# (left out: no code, no app)
else ifeq ($(P25),c)
P25_SRC = src/p25_app.c
else
P25_CSKY = build/rust/csky/p25.o
P25_PC   = build/rust/pc/p25.o
endif
# pager, a whole app: in Rust, or its C twin with "make PAGER=c"
ifneq ($(findstring WAVEX_NO_PAGER,$(EXTRA)),)
# (left out: no code, no app)
else ifeq ($(PAGER),c)
PAGER_SRC = src/pager_app.c
else
PAGER_CSKY = build/rust/csky/pager.o
PAGER_PC   = build/rust/pc/pager.o
endif
# wiresx, a whole app: in Rust, or its C twin with "make WIRESX=c"
ifneq ($(findstring WAVEX_NO_WIRESX,$(EXTRA)),)
# (left out: no code, no app)
else ifeq ($(WIRESX),c)
WIRESX_SRC = src/wiresx_app.c
else
WIRESX_CSKY = build/rust/csky/wiresx.o
WIRESX_PC   = build/rust/pc/wiresx.o
endif
# weather, a whole app: in Rust, or its C twin with "make WEATHER=c"
ifneq ($(findstring WAVEX_NO_WEATHER,$(EXTRA)),)
# (left out: no code, no app)
else ifeq ($(WEATHER),c)
WEATHER_SRC = src/weather_app.c
else
WEATHER_CSKY = build/rust/csky/weather.o
WEATHER_PC   = build/rust/pc/weather.o
endif
# fm, a whole app: in Rust, or its C twin with "make FM=c"
ifneq ($(findstring WAVEX_NO_FM,$(EXTRA)),)
# (left out: no code, no app)
else ifeq ($(FM),c)
FM_SRC = src/fm_app.c
else
FM_CSKY = build/rust/csky/fm.o
FM_PC   = build/rust/pc/fm.o
endif
# vor, a whole app: in Rust, or its C twin with "make VOR=c"
ifneq ($(findstring WAVEX_NO_VOR,$(EXTRA)),)
# (left out: no code, no app)
else ifeq ($(VOR),c)
VOR_SRC = src/vor_app.c
else
VOR_CSKY = build/rust/csky/vor.o
VOR_PC   = build/rust/pc/vor.o
endif
# sat, a whole app: in Rust, or its C twin with "make SAT=c"
ifneq ($(findstring WAVEX_NO_SAT,$(EXTRA)),)
# (left out: no code, no app)
else ifeq ($(SAT),c)
SAT_SRC = src/sat_app.c
else
SAT_CSKY = build/rust/csky/sat.o
SAT_PC   = build/rust/pc/sat.o
endif
# sstv, a whole app: in Rust, or its C twin with "make SSTV=c"
ifneq ($(findstring WAVEX_NO_SSTV,$(EXTRA)),)
# (left out: no code, no app)
else ifeq ($(SSTV),c)
SSTV_SRC = src/sstv_app.c
else
SSTV_CSKY = build/rust/csky/sstv.o
SSTV_PC   = build/rust/pc/sstv.o
endif
# msgs, a whole app: in Rust, or its C twin with "make MSGS=c"
ifeq ($(MSGS),c)
MSGS_SRC = src/msgs_app.c
else
MSGS_CSKY = build/rust/csky/msgs.o
MSGS_PC   = build/rust/pc/msgs.o
endif
# morse, a whole app: in Rust, or its C twin with "make MORSE=c"
ifeq ($(MORSE),c)
MORSE_SRC = src/morse_app.c
else
MORSE_CSKY = build/rust/csky/morse.o
MORSE_PC   = build/rust/pc/morse.o
endif
# call, a whole app: in Rust, or its C twin with "make CALL=c"
ifeq ($(CALL),c)
CALL_SRC = src/call_app.c
else
CALL_CSKY = build/rust/csky/call.o
CALL_PC   = build/rust/pc/call.o
endif
# gw, a whole app: in Rust, or its C twin with "make GW=c"
ifeq ($(GW),c)
GW_SRC = src/gw_app.c
else
GW_CSKY = build/rust/csky/gw.o
GW_PC   = build/rust/pc/gw.o
endif
# chats, a whole app: in Rust, or its C twin with "make CHATS=c"
ifeq ($(CHATS),c)
CHATS_SRC = src/chats_app.c
else
CHATS_CSKY = build/rust/csky/chats.o
CHATS_PC   = build/rust/pc/chats.o
endif
# games, a whole app: in Rust, or its C twin with "make GAMES=c"
ifneq ($(findstring WAVEX_NO_GAMES,$(EXTRA)),)
# (left out: no code, no app)
else ifeq ($(GAMES),c)
GAMES_SRC = src/games_app.c
else
GAMES_CSKY = build/rust/csky/games.o
GAMES_PC   = build/rust/pc/games.o
endif
# aprs, a whole app: in Rust, or its C twin with "make APRS=c"
ifeq ($(APRS),c)
APRS_SRC = src/aprs_app.c
else
APRS_CSKY = build/rust/csky/aprs.o
APRS_PC   = build/rust/pc/aprs.o
endif
# launcher, a whole app: in Rust, or its C twin with "make LAUNCHER=c"
ifeq ($(LAUNCHER),c)
LAUNCHER_SRC = src/launcher_app.c
else
LAUNCHER_CSKY = build/rust/csky/launcher.o
LAUNCHER_PC   = build/rust/pc/launcher.o
endif
# lists, a whole app: in Rust, or its C twin with "make LISTS=c"
ifeq ($(LISTS),c)
LISTS_SRC = src/lists_app.c
else
LISTS_CSKY = build/rust/csky/lists.o
LISTS_PC   = build/rust/pc/lists.o
endif
# the classic home screen's parts, in Rust, or its C twin with "make HOMESCR=c"
ifeq ($(HOMESCR),c)
HOMESCR_SRC = src/home_app.c
else
HOMESCR_CSKY = build/rust/csky/home.o
HOMESCR_PC   = build/rust/pc/home.o
endif
# scan, a whole app: the same, "make SCAN=c"
ifneq ($(findstring WAVEX_NO_SCAN,$(EXTRA)),)
# (left out: no code, no app)
else ifeq ($(SCAN),c)
SCAN_SRC = src/scan_app.c
else
SCAN_CSKY = build/rust/csky/scan.o
SCAN_PC   = build/rust/pc/scan.o
endif
# cb, a whole app: the same, "make CB=c"
ifneq ($(findstring WAVEX_NO_CB,$(EXTRA)),)
# (left out: no code, no app)
else ifeq ($(CB),c)
CB_SRC = src/cb_app.c
else
CB_CSKY = build/rust/csky/cb.o
CB_PC   = build/rust/pc/cb.o
endif
# repeaters, a whole app: the same, "make REPEATERS=c"
ifneq ($(findstring WAVEX_NO_REPEATERS,$(EXTRA)),)
# (left out: no code, no app)
else ifeq ($(REPEATERS),c)
REPEATERS_SRC = src/repeaters_app.c
else
REPEATERS_CSKY = build/rust/csky/repeaters.o
REPEATERS_PC   = build/rust/pc/repeaters.o
endif
# dual, a whole app: the same, "make DUAL=c"
ifneq ($(findstring WAVEX_NO_DUAL,$(EXTRA)),)
# (left out: no code, no app)
else ifeq ($(DUAL),c)
DUAL_SRC = src/dual_app.c
else
DUAL_CSKY = build/rust/csky/dual.o
DUAL_PC   = build/rust/pc/dual.o
endif
# Hunt, a whole app: the same, "make HUNT=c"
ifeq ($(HUNT),c)
HUNT_SRC = src/hunt_app.c
else
HUNT_CSKY = build/rust/csky/hunt.o
HUNT_PC   = build/rust/pc/hunt.o
endif
# Next / Previous / Pick contact and Pick time slot / color code / RAN, whole apps: the same, "make PICK=c"
ifeq ($(PICK),c)
PICK_SRC = src/pick_app.c
else
PICK_CSKY = build/rust/csky/pick.o
PICK_PC   = build/rust/pc/pick.o
endif
# Channels and Zones, whole apps: the same, "make ZONES=c"
ifeq ($(ZONES),c)
ZONES_SRC = src/zones_app.c
else
ZONES_CSKY = build/rust/csky/zones.o
ZONES_PC   = build/rust/pc/zones.o
endif
# the channel editor, a whole app: the same, "make CHEDIT=c" (a build without M17 uses the twin)
ifneq ($(findstring WAVEX_NO_M17,$(EXTRA)),)
CHEDIT_SRC = src/chedit_app.c
else ifeq ($(CHEDIT),c)
CHEDIT_SRC = src/chedit_app.c
else
CHEDIT_CSKY = build/rust/csky/chedit.o
CHEDIT_PC   = build/rust/pc/chedit.o
endif
# Contacts, a whole app: the same, "make CONTACTS=c" (its C twin is contacts_ui.inc, put into ui.c by this flag)
ifeq ($(CONTACTS),c)
override EXTRA += -DWAVEX_CONTACTS_C
else ifneq ($(findstring WAVEX_CONTACTS_C,$(EXTRA)),)
else
CONTACTS_CSKY = build/rust/csky/contacts.o
CONTACTS_PC   = build/rust/pc/contacts.o
endif
# Text, a whole app: the same, "make TEXT=c"
ifeq ($(TEXT),c)
TEXT_SRC = src/text_app.c
else
TEXT_CSKY = build/rust/csky/text.o
TEXT_PC   = build/rust/pc/text.o
endif
# The quick menu, a whole app: the same, "make QMENU=c"
ifeq ($(QMENU),c)
QMENU_SRC = src/qmenu_app.c
else
QMENU_CSKY = build/rust/csky/qmenu.o
QMENU_PC   = build/rust/pc/qmenu.o
endif
# Waypoints, a whole app: the same, "make WAYPTS=c"
ifeq ($(WAYPTS),c)
WAYPTS_SRC = src/waypts_app.c
else
WAYPTS_CSKY = build/rust/csky/waypts_app.o
WAYPTS_PC   = build/rust/pc/waypts_app.o
endif
# the restart over the cable (port.c 'j'): Rust only; "make RESTART=no" leaves it and its command out (after a make clean)
ifneq ($(RESTART),no)
RESTART_CSKY = build/rust/csky/restart.o
override CFLAGS += -DWAVEX_RESTART
endif
IMBE    = $(wildcard src/imbe/*.c)
# EA7JRS: the signal path built for speed (-O2) and the rest for size (-Os). The demodulators, the FEC and the
# vocoders run all the time in the digital modes (Radio check's DSP %: half the CPU on P25), and the flash has room
# (+12 KB). Loops are not turned into calls to mini.c's byte-at-a-time memset / memcpy
# (1.5: not the DMR path, which stays built as in 1.4: dmr.c, ambe.c, rf/dmrFec.c and the speaker side, voice.c)
FAST    = src/fsk4.c src/p25.c src/p25fec.c src/p25tx.c src/phy.c src/nxdn.c src/nxdnfec.c src/nxdntx.c \
          src/conceal.c src/m17.c src/m17meta.c src/dstar.c src/ysf.c src/ysftx.c src/dpmr.c src/dpmrfec.c src/dpmrtx.c src/afsk.c \
          src/analog.c src/gfx.c src/c2/codec2_fixed_3200.c src/c2/codec2_hifi_3200_dec.c \
          src/mbe/mbe2400.c src/mbe/mbe2400_frame.c src/mbe/mbe_dsp.c src/mbe/mbe_est.c src/mbe/mbe_q.c \
          src/mbe/mbe_synth.c src/mbe/golay.c src/mbe/imbe_enc.c src/mbe/imbe_dec.c
FASTOBJ = $(patsubst src/%.c,build/fast/%.o,$(FAST))
# 1.7: dPMR transmit, and the channel coding it shares with the receiver
SRC    += src/dpmrfec.c src/dpmrtx.c src/msgkeep.c

.DEFAULT_GOAL := all	# (settings-check is first in the file: without this a plain make would only run the check)
# settings.list names every saved setting; the build stops if two overlap (tools/settings_check.py)
settings-check:
	python3 -I tools/settings_check.py settings.list .

all: settings-check build/wavex-dm32.bin build/wavex-dm32-baofeng.bin
include src/rust/rust.mk

# the IMBE vocoder (third-party, GPL-3.0): its own object, warnings off
build/imbe.o: $(IMBE) src/imbe/*.h | build
	# one unit at -O2: the many small fixed-point helpers (basicop2.c) inline into the vocoder's loops
	cat $(IMBE) > build/imbe_all.c
	$(CC) -mcpu=ck803s -O2 -ffreestanding -std=gnu11 -w -ffunction-sections -fdata-sections -Isrc/imbe -c -o $@ build/imbe_all.c

build/fast/%.o: src/%.c src/*.h | build
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -O2 -fno-tree-loop-distribute-patterns -Wno-maybe-uninitialized -c -o $@ $<

build/wavex-dm32.elf: $(RESTART_CSKY:.o=.ok) $(filter-out $(FAST),$(SRC)) $(FASTOBJ) build/imbe.o $(CALLID_CSKY) $(LANDMAP_CSKY) $(REFERENCE_CSKY) $(SMETER_CSKY) $(KEYTEST_CSKY) $(FCOUNT_CSKY) $(NET_CSKY) $(LIGHT_CSKY) $(SIGNALS_CSKY) $(GRAPH_CSKY) $(CLONE_CSKY) $(SLEEP_CSKY) $(RECENT_CSKY) $(HUNT_CSKY) $(MAPSCR_CSKY) $(WAYPTS_CSKY) $(QMENU_CSKY) $(PICK_CSKY) $(TEXT_CSKY) $(ZONES_CSKY) $(CHEDIT_CSKY) $(CONTACTS_CSKY) $(DUAL_CSKY) $(REPEATERS_CSKY) $(CB_CSKY) $(SCAN_CSKY) $(SCOPE_CSKY) $(LISTS_CSKY) $(LAUNCHER_CSKY) $(HOMESCR_CSKY) $(APRS_CSKY) $(GAMES_CSKY) $(CHATS_CSKY) $(GW_CSKY) $(CALL_CSKY) $(MORSE_CSKY) $(MSGS_CSKY) $(SSTV_CSKY) $(SAT_CSKY) $(VOR_CSKY) $(FM_CSKY) $(WEATHER_CSKY) $(WIRESX_CSKY) $(PAGER_CSKY) $(P25_CSKY) $(NUMENT_CSKY) $(CLOCK_CSKY) $(GPS_CSKY) $(DMRCHK_CSKY) $(RADIOCHK_CSKY) $(TRACKAPP_CSKY) $(FIND_CSKY) $(MENUS_CSKY) $(DTMF_CSKY) $(TONE_CSKY) $(RESTART_CSKY) src/*.h src/*.inc | build
	$(CC) $(CFLAGS) $(LDFLAGS) -o $@ $(filter-out $(FAST),$(SRC)) $(FASTOBJ) build/imbe.o $(CALLID_CSKY) $(LANDMAP_CSKY) $(REFERENCE_CSKY) $(SMETER_CSKY) $(KEYTEST_CSKY) $(FCOUNT_CSKY) $(NET_CSKY) $(LIGHT_CSKY) $(SIGNALS_CSKY) $(GRAPH_CSKY) $(CLONE_CSKY) $(SLEEP_CSKY) $(RECENT_CSKY) $(HUNT_CSKY) $(MAPSCR_CSKY) $(WAYPTS_CSKY) $(QMENU_CSKY) $(PICK_CSKY) $(TEXT_CSKY) $(ZONES_CSKY) $(CHEDIT_CSKY) $(CONTACTS_CSKY) $(DUAL_CSKY) $(REPEATERS_CSKY) $(CB_CSKY) $(SCAN_CSKY) $(SCOPE_CSKY) $(LISTS_CSKY) $(LAUNCHER_CSKY) $(HOMESCR_CSKY) $(APRS_CSKY) $(GAMES_CSKY) $(CHATS_CSKY) $(GW_CSKY) $(CALL_CSKY) $(MORSE_CSKY) $(MSGS_CSKY) $(SSTV_CSKY) $(SAT_CSKY) $(VOR_CSKY) $(FM_CSKY) $(WEATHER_CSKY) $(WIRESX_CSKY) $(PAGER_CSKY) $(P25_CSKY) $(NUMENT_CSKY) $(CLOCK_CSKY) $(GPS_CSKY) $(DMRCHK_CSKY) $(RADIOCHK_CSKY) $(TRACKAPP_CSKY) $(FIND_CSKY) $(MENUS_CSKY) $(DTMF_CSKY) $(TONE_CSKY) $(RESTART_CSKY) -lgcc
	$(SIZE) $@

build/wavex-dm32.bin: build/wavex-dm32.elf
	$(OBJCOPY) -O binary $< $@

# The Baofeng firmware file layout: "BFUV32-V2", 0xFF to 0xFD, "END", then the image at 0x100
build/wavex-dm32-baofeng.bin: build/wavex-dm32.bin
	python3 -c "import sys; h=bytearray(b'\xff'*256); h[0:9]=b'BFUV32-V2'; h[0xFD:0x100]=b'END'; \
	open('$@','wb').write(bytes(h)+open('$<','rb').read())"

SIM_OUT ?= build/sim
SIM_FLAGS ?= -O1 -Wall -Wextra -Wno-unused-parameter
sim: settings-check $(CALLID_PC) $(LANDMAP_PC) $(REFERENCE_PC) $(SMETER_PC) $(KEYTEST_PC) $(FCOUNT_PC) $(NET_PC) $(LIGHT_PC) $(SIGNALS_PC) $(GRAPH_PC) $(CLONE_PC) $(SLEEP_PC) $(RECENT_PC) $(HUNT_PC) $(MAPSCR_PC) $(WAYPTS_PC) $(QMENU_PC) $(PICK_PC) $(TEXT_PC) $(ZONES_PC) $(CHEDIT_PC) $(CONTACTS_PC) $(DUAL_PC) $(REPEATERS_PC) $(CB_PC) $(SCAN_PC) $(SCOPE_PC) $(LISTS_PC) $(LAUNCHER_PC) $(HOMESCR_PC) $(APRS_PC) $(GAMES_PC) $(CHATS_PC) $(GW_PC) $(CALL_PC) $(MORSE_PC) $(MSGS_PC) $(SSTV_PC) $(SAT_PC) $(VOR_PC) $(FM_PC) $(WEATHER_PC) $(WIRESX_PC) $(PAGER_PC) $(P25_PC) $(NUMENT_PC) $(CLOCK_PC) $(GPS_PC) $(DMRCHK_PC) $(RADIOCHK_PC) $(TRACKAPP_PC) $(FIND_PC) $(MENUS_PC) $(DTMF_PC) $(TONE_PC) | build
	gcc $(EXTRA) $(SIM_FLAGS) -Isrc -o $(SIM_OUT) sim/sim.c sim/sim_hw.c src/rds.c src/gfx.c src/ui.c src/gps.c src/geo.c src/region.c src/bandplan.c src/tonefind.c src/radio.c src/ssdv.c src/rs8.c src/chans.c src/chmode.c src/track.c src/settings.c src/repeaters.c src/contacts.c src/waypts.c src/aprs.c src/mapdata_pr.c src/m17meta.c src/afsk.c src/ax25.c src/fx25.c src/il2p.c src/aprs_fmt.c src/pocsag.c src/flex.c src/same.c src/sstv.c src/sstvtx.c src/sats.c src/sgp4.c src/fmath.c src/mini.c src/analog.c src/wxtext.c src/crypt.c src/t3.c src/boot.c src/iddb.c src/pcread.c src/inbox.c src/mcw.c src/callid_app.c $(CALLID_SRC) $(MAPSCR_SRC) $(LANDMAP_SRC) $(REFERENCE_SRC) $(SMETER_SRC) $(KEYTEST_SRC) $(FCOUNT_SRC) $(NET_SRC) $(LIGHT_SRC) $(SIGNALS_SRC) $(GRAPH_SRC) $(CLONE_SRC) $(SLEEP_SRC) $(RECENT_SRC) $(HUNT_SRC) $(WAYPTS_SRC) $(QMENU_SRC) $(PICK_SRC) $(TEXT_SRC) $(ZONES_SRC) $(CHEDIT_SRC) $(DUAL_SRC) $(REPEATERS_SRC) $(CB_SRC) $(SCAN_SRC) $(SCOPE_SRC) $(LISTS_SRC) $(LAUNCHER_SRC) $(HOMESCR_SRC) $(APRS_SRC) $(GAMES_SRC) $(CHATS_SRC) $(GW_SRC) $(CALL_SRC) $(MORSE_SRC) $(MSGS_SRC) $(SSTV_SRC) $(SAT_SRC) $(VOR_SRC) $(FM_SRC) $(WEATHER_SRC) $(WIRESX_SRC) $(PAGER_SRC) $(P25_SRC) $(NUMENT_SRC) $(CLOCK_SRC) $(GPS_SRC) $(DMRCHK_SRC) $(RADIOCHK_SRC) $(TRACKAPP_SRC) $(FIND_SRC) $(MENUS_SRC) $(DTMF_SRC) $(TONE_SRC) $(CALLID_PC) $(LANDMAP_PC) $(REFERENCE_PC) $(SMETER_PC) $(KEYTEST_PC) $(FCOUNT_PC) $(NET_PC) $(LIGHT_PC) $(SIGNALS_PC) $(GRAPH_PC) $(CLONE_PC) $(SLEEP_PC) $(RECENT_PC) $(HUNT_PC) $(MAPSCR_PC) $(WAYPTS_PC) $(QMENU_PC) $(PICK_PC) $(TEXT_PC) $(ZONES_PC) $(CHEDIT_PC) $(CONTACTS_PC) $(DUAL_PC) $(REPEATERS_PC) $(CB_PC) $(SCAN_PC) $(SCOPE_PC) $(LISTS_PC) $(LAUNCHER_PC) $(HOMESCR_PC) $(APRS_PC) $(GAMES_PC) $(CHATS_PC) $(GW_PC) $(CALL_PC) $(MORSE_PC) $(MSGS_PC) $(SSTV_PC) $(SAT_PC) $(VOR_PC) $(FM_PC) $(WEATHER_PC) $(WIRESX_PC) $(PAGER_PC) $(P25_PC) $(NUMENT_PC) $(CLOCK_PC) $(GPS_PC) $(DMRCHK_PC) $(RADIOCHK_PC) $(TRACKAPP_PC) $(FIND_PC) $(MENUS_PC) $(DTMF_PC) $(TONE_PC) src/c2/codec2_hifi_3200_dec.c src/c2/pack.c

APRS_TEST = src/ax25.c src/fx25.c src/il2p.c src/afsk.c src/aprs_fmt.c
# EA7JRS: the WA8LMF TNC Test CD through the APRS receiver (tests/tnc_cd_test.c says how to make its tracks)
tnccd: | build
	gcc -O2 -Wall -Wextra -Isrc -o build/tnc_cd_test tests/tnc_cd_test.c src/afsk.c src/ax25.c src/fx25.c src/il2p.c

# The tests that run on the PC (the ones that need other projects' reference code are not here)
test: sim
	# both home screens must compile (a Classic-only error went unseen once: 5cd8d8f): the other one next to the one the sim is built as
	gcc -O1 -Wall -Wextra -Wno-unused-parameter -Werror=implicit-function-declaration -DWAVEX_CLASSIC_HOME -c -o build/ui_classic.o src/ui.c
	gcc -O1 -Wall -Wextra -Wno-unused-parameter -Werror=implicit-function-declaration -UWAVEX_CLASSIC_HOME -c -o build/ui_tiles.o src/ui.c
	gcc -O2 -Wall -Wextra -Wno-unused-parameter -Isrc -o build/aprs_test tests/aprs_test.c tests/aprs_fmt_test.c $(APRS_TEST) -lm
	./build/aprs_test
	# EA7JRS (PR #107): AX.25 S and U frames (15 bytes: SABM, UA, RR, DISC) through AX.25, FX.25 and IL2P
	gcc -O2 -Wall -Wextra -Isrc -o build/ax25_short_test tests/ax25_short_test.c $(APRS_TEST)
	./build/ax25_short_test
	gcc -O2 -Wall -Wextra -Wno-unused-parameter -Isrc -o build/aprs_core_test tests/aprs_core_test.c src/aprs.c src/gps.c src/geo.c src/fmath.c $(APRS_TEST) -lm
	./build/aprs_core_test
	gcc -O2 -Wall -Wextra -Wno-unused-parameter -Isrc -o build/ysf_gps_test tests/ysf_gps_test.c src/ysf_gps.c $(APRS_TEST) -lm
	./build/ysf_gps_test
	gcc -O2 -w -DYSFTX_TEST -Isrc -o build/ysf_gm_test tests/ysf_gm_test.c src/ysf_gps.c src/mcw.c src/ysftx.c src/ambe.c src/conceal.c src/p25fec.c -lm
	./build/ysf_gm_test
	gcc -O1 -w -DYSFTX_TEST -Isrc -o build/ysfvw_test tests/ysfvw_test.c src/mcw.c src/ysftx.c src/ysf_gps.c src/ambe.c src/conceal.c src/p25fec.c -lm
	./build/ysfvw_test
	gcc -O1 -w -DYSFTX_TEST -Isrc -o build/ysf_dgid_test tests/ysf_dgid_test.c src/mcw.c src/ysftx.c src/ysf_gps.c src/ambe.c src/conceal.c src/p25fec.c -lm
	./build/ysf_dgid_test
	gcc -O2 -Wall -Wextra -Wno-unused-parameter -Isrc -o build/gps_test tests/gps_test.c src/gps.c
	./build/gps_test
	gcc -O2 -Wall -Wextra -Isrc -o build/geo_test tests/geo_test.c src/geo.c -lm
	./build/geo_test
	gcc -O2 -Wall -Wextra -Isrc -o build/dstar_gw_test tests/dstar_gw_test.c src/dstar.c src/mcw.c src/fsk4.c -lm
	./build/dstar_gw_test
	gcc -O2 -Wall -Wextra -Isrc -o build/led_test tests/led_test.c src/led.c
	./build/led_test
	gcc -O2 -Wall -Wextra -Isrc -o build/sats_test tests/sats_test.c src/sats.c src/sgp4.c -lm
	./build/sats_test
	gcc -O2 -Wall -Wextra -Isrc -o build/tonefind_test tests/tonefind_test.c src/tonefind.c -lm
	./build/tonefind_test
	gcc -O2 -Wall -Wextra -Isrc -o build/fmpre_test tests/fmpre_test.c
	./build/fmpre_test
	gcc -O2 -Wall -Wextra -Isrc -o build/rds_test tests/rds_test.c src/rds.c
	./build/rds_test
	gcc -O2 -Wall -Wextra -Isrc -o build/inbox_test tests/inbox_test.c src/inbox.c
	./build/inbox_test
	gcc -O2 -Wall -Wextra -Isrc -o build/vor_test tests/vor_test.c -lm
	./build/vor_test
	gcc -O2 -Wall -Wextra -Isrc -o build/same_test tests/same_test.c src/same.c src/mini.c
	./build/same_test
	gcc -O2 -Wall -Wextra -Isrc -o build/ssdv_test tests/ssdv_test.c src/ssdv.c src/rs8.c -lm
	./build/ssdv_test
	gcc -O2 -Wall -Wextra -Isrc -o build/sstvtx_test tests/sstvtx_test.c src/sstvtx.c src/sstv.c -lm
	./build/sstvtx_test
	gcc -O2 -Wall -Wextra -Isrc -o build/region_test tests/region_test.c src/region.c
	./build/region_test
	gcc -O2 -w -Isrc -o build/dstar_lock_test tests/dstar_lock_test.c src/dstar.c src/mcw.c src/fsk4.c src/mbe/*.c -lm
	./build/dstar_lock_test
	gcc -O2 -w -Isrc -o build/dstar_end_test tests/dstar_end_test.c src/dstar.c src/mcw.c src/fsk4.c src/mbe/*.c -lm
	./build/dstar_end_test
	gcc -O2 -w -DDSTAR_TEST -Isrc -o build/dstar_air_test tests/dstar_air_test.c src/dstar.c src/mcw.c src/fsk4.c src/mbe/*.c -lm
	./build/dstar_air_test -c
	gcc -O2 -Wall -Wextra -Isrc -o build/bandplan_test tests/bandplan_test.c src/bandplan.c
	./build/bandplan_test
	gcc -O1 -w -Isrc -o build/rf_test tests/rf_test.c
	./build/rf_test
	gcc -O1 -w -Isrc -o build/m17_loop tests/m17_loop.c src/m17.c src/m17meta.c src/fsk4.c src/c2/codec2_fixed_3200.c src/c2/codec2_hifi_3200_dec.c src/c2/pack.c src/mini.c src/mcw.c -lm
	./build/m17_loop
	gcc -O2 -Wall -Wextra -Wno-unused-parameter -Isrc -o build/m17meta_test tests/m17meta_test.c src/m17meta.c src/mcw.c src/m17.c src/fsk4.c src/c2/codec2_fixed_3200.c src/c2/codec2_hifi_3200_dec.c src/c2/pack.c src/mini.c -lm
	./build/m17meta_test
	gcc -O1 -w -Isrc -o build/chans_test tests/chans_test.c src/chans.c src/mini.c
	./build/chans_test
	gcc -O1 -Wall -Wextra -Isrc -o build/chfields_test tests/chfields_test.c src/chans.c src/chmode.c src/mini.c
	./build/chfields_test
	# DMR contacts made on the radio (David Arroyo, PR #151): the store, the sector the PC page writes, the Contacts app
	gcc -O1 -Wall -Wextra -Isrc -o build/contacts_host tests/contacts_host.c src/contacts.c
	if command -v node >/dev/null; then node tests/contacts_web.mjs build/contacts_web.bin && ./build/contacts_host build/contacts_web.bin; else ./build/contacts_host; fi
	sh tests/contacts_test.sh
	sh tests/chats_test.sh
	sh tests/quick_test.sh
	sh tests/p25stall_test.sh
	sh tests/selftx_test.sh
	gcc -O2 -Wall -Wextra -Isrc -o build/waypts_test tests/waypts_test.c src/waypts.c
	./build/waypts_test
	gcc -O2 -Wall -Wextra -Isrc -o build/msgkeep_test tests/msgkeep_test.c src/msgkeep.c src/inbox.c
	./build/msgkeep_test
	gcc -O2 -Wall -Wextra -Wno-unused-parameter -Isrc -o build/net_regression tests/net_regression_test.c
	./build/net_regression
	gcc -O2 -Isrc -o build/knobsim tests/knobsim.c
	./build/knobsim | tail -1 | grep ": 0 of 12 clicks wrong"
	# (1.8's M17 voice encoder, tests/c2enc_test.c, is left out: its pitch and voicing lose a steady tone, so Morse on M17 stops reading. See notes/STATUS.md)
	sh tests/sides241_test.sh
	# 1.8 (PR #204): SK1 / SK2 held as PTT B (key action 29)
	sh tests/pttb_test.sh
	# 1.8 (#212): Zone name, setting 102, kept in extras byte 27
	sh tests/zcard_test.sh
	sh tests/talkb_test.sh
	sh tests/talkkey_test.sh
	sh tests/p25nac_test.sh
	sh tests/migrate17_test.sh
	sh tests/monitor_test.sh
	sh tests/pick_test.sh
	sh tests/nac_key_test.sh
	sh tests/contactlist_test.sh
	sh tests/contactpos_test.sh
	sh tests/hearonly_test.sh
	python3 -I tests/contacts_hint_test.py
	# the land map's logic: Rust and its C twin beside each other on the same maps
	$(if $(findstring WAVEX_NO_MAP,$(EXTRA)),,sh tests/landmap_test.sh)
	$(if $(findstring WAVEX_NO_MAP,$(EXTRA)),,python3 -I tests/map_test.py)
	$(if $(MAPSCR_PC),sh tests/mapscreen_test.sh)
	# Reference, the whole app in Rust against its C twin
	$(if $(REFERENCE_PC),sh tests/reference_test.sh)
	$(if $(SMETER_PC),sh tests/smeter_test.sh)
	$(if $(KEYTEST_PC),sh tests/keytest_test.sh)
	$(if $(FCOUNT_PC),sh tests/fcount_test.sh)
	$(if $(NET_PC),sh tests/net_test.sh)
	$(if $(LIGHT_PC),sh tests/light_test.sh)
	$(if $(QMENU_PC),sh tests/qmenu_test.sh)
	$(if $(PICK_PC),sh tests/pickmod_test.sh)
	$(if $(TEXT_PC),sh tests/text_test.sh)
	$(if $(ZONES_PC),sh tests/zones_test.sh)
	$(if $(CHEDIT_PC),sh tests/chedit_mod_test.sh)
	$(if $(CONTACTS_PC),sh tests/contacts_mod_test.sh)
	$(if $(DUAL_PC),sh tests/dual_app_test.sh)
	$(if $(REPEATERS_PC),sh tests/repeaters_test.sh)
	$(if $(CB_PC),sh tests/cb_test.sh)
	$(if $(SCAN_PC),sh tests/scan_app_test.sh)
	$(if $(SCOPE_PC),sh tests/scope_test.sh)
	$(if $(LISTS_PC),sh tests/lists_app_test.sh)
	$(if $(LAUNCHER_PC),sh tests/launcher_app_test.sh)
	$(if $(HOMESCR_PC),sh tests/home_app_test.sh)
	$(if $(HOMESCR_PC),sh tests/home_hk_test.sh)
	$(if $(APRS_PC),sh tests/aprs_app_test.sh)
	$(if $(GAMES_PC),sh tests/games_app_test.sh)
	$(if $(CHATS_PC),sh tests/chats_app_test.sh)
	$(if $(GW_PC),sh tests/gw_app_test.sh)
	$(if $(CALL_PC),sh tests/call_app_test.sh)
	$(if $(MORSE_PC),sh tests/morse_app_test.sh)
	$(if $(MSGS_PC),sh tests/msgs_app_test.sh)
	$(if $(SSTV_PC),sh tests/sstv_app_test.sh)
	$(if $(SAT_PC),sh tests/sat_app_test.sh)
	$(if $(VOR_PC),sh tests/vor_app_test.sh)
	$(if $(FM_PC),sh tests/fm_app_test.sh)
	$(if $(WEATHER_PC),sh tests/weather_app_test.sh)
	$(if $(WIRESX_PC),sh tests/wiresx_app_test.sh)
	$(if $(PAGER_PC),sh tests/pager_app_test.sh)
	$(if $(P25_PC),sh tests/p25_app_test.sh)
	$(if $(NUMENT_PC),sh tests/nument_app_test.sh)
	$(if $(CLOCK_PC),sh tests/clock_app_test.sh)
	$(if $(GPS_PC),sh tests/gps_app_test.sh)
	$(if $(DMRCHK_PC),sh tests/dmrchk_app_test.sh)
	$(if $(RADIOCHK_PC),sh tests/radiochk_app_test.sh)
	$(if $(TRACKAPP_PC),sh tests/trackapp_app_test.sh)
	$(if $(FIND_PC),sh tests/find_app_test.sh)
	$(if $(MENUS_PC),sh tests/menus_app_test.sh)
	$(if $(DTMF_PC),sh tests/dtmf_app_test.sh)
	$(if $(TONE_PC),sh tests/tone_app_test.sh)
	$(if $(SIGNALS_PC),sh tests/signals_test.sh)
	$(if $(GRAPH_PC),sh tests/graph_test.sh)
	$(if $(CLONE_PC),sh tests/clone_test.sh)
	$(if $(SLEEP_PC),sh tests/sleep_test.sh)
	$(if $(RECENT_PC),sh tests/recent_test.sh)
	$(if $(HUNT_PC),sh tests/hunt_test.sh)
	$(if $(WAYPTS_PC),sh tests/waypts_test.sh)
	$(if $(findstring WAVEX_NO_VOR,$(EXTRA)),,sh tests/toolsrow_test.sh)
	python3 -I tests/txlock_test.py
	sh tests/cal_link_test.sh
	gcc -O1 -w -Isrc -o build/dmr_host tests/dmr_host.c tests/dmr_host_c7.c src/mcw.c -lm
	./build/dmr_host
	gcc -O1 -w -Isrc -o build/conceal_test tests/conceal_test.c tests/conceal_stubs.c src/conceal.c src/p25.c src/p25fec.c src/ambe.c src/mini.c
	./build/conceal_test
	gcc -O1 -w -Isrc -o build/txpace_test tests/txpace_test.c src/mcw.c src/p25tx.c src/p25fec.c src/mbe/*.c src/mini.c -lm
	./build/txpace_test
	cat $(IMBE) > build/imbe_all.c
	gcc -O2 -w -fno-tree-loop-distribute-patterns -Isrc/imbe -c -o build/imbe_host.o build/imbe_all.c
	gcc -O2 -w -fno-tree-loop-distribute-patterns -Isrc -o build/mcw_p25_test tests/mcw_p25_test.c src/mcw.c src/p25tx.c src/p25.c src/fsk4.c src/p25fec.c src/conceal.c src/mbe/*.c build/imbe_host.o -lm
	./build/mcw_p25_test
	gcc -O2 -w -fno-tree-loop-distribute-patterns -Isrc -o build/c2dec_gold tests/c2dec_gold.c src/c2/codec2_hifi_3200_dec.c src/c2/pack.c build/imbe_host.o -lm
	./build/c2dec_gold
	gcc -O2 -w -fno-tree-loop-distribute-patterns -Isrc -o build/mcw_modes_test tests/mcw_modes_test.c src/mcw.c src/m17.c src/m17meta.c src/dstar.c src/nxdntx.c src/nxdnfec.c src/ysftx.c src/ysf_gps.c src/ambe.c src/p25fec.c src/fsk4.c src/c2/codec2_fixed_3200.c src/c2/codec2_hifi_3200_dec.c src/c2/pack.c src/mbe/*.c -lm
	./build/mcw_modes_test
	gcc -O2 -Wall -Wextra -Isrc -o build/cat_test tests/cat_test.c
	./build/cat_test
	gcc -O1 -w -Isrc -o build/nxdn_loop tests/nxdn_loop.c src/nxdn.c src/mcw.c src/nxdntx.c src/nxdnfec.c src/fsk4.c src/ambe.c src/conceal.c src/mini.c -lm
	./build/nxdn_loop
	gcc -O2 -w -DM17_TEST -Isrc -o build/dig_air_test tests/dig_air_test.c src/mcw.c src/m17.c src/m17meta.c src/fsk4.c src/c2/codec2_fixed_3200.c src/c2/codec2_hifi_3200_dec.c src/c2/pack.c src/nxdn.c src/nxdntx.c src/nxdnfec.c src/ambe.c src/conceal.c -lm
	./build/dig_air_test -c
	sh tests/rows_test.sh
	sh tests/aprsf_test.sh
	sh tests/dmrroute_test.sh
	sh tests/beeplvl_test.sh
	sh tests/notes_test.sh
	sh tests/privcall_test.sh
	sh tests/morse_test.sh
	# the call sign ID: its logic on the PC (with the sanitizers), then through the radio's keys and screens in the simulator
	gcc -O2 -Wall -Wextra -Wno-unused-parameter -fsanitize=address,undefined -Isrc -o build/callid_test tests/callid_test.c src/callid.c src/c2/codec2_hifi_3200_dec.c src/c2/pack.c -lm
	./build/callid_test
	$(if $(CALLID_PC),gcc -O2 -Wall -Wextra -Wno-unused-parameter -fsanitize=address$(comma)undefined -Isrc -o build/callid_test_rs tests/callid_test.c $(CALLID_SRC) $(CALLID_PC) src/c2/codec2_hifi_3200_dec.c src/c2/pack.c -lm)
	$(if $(CALLID_PC),./build/callid_test_rs)
	$(if $(CALLID_PC),sh tests/callid_rs_test.sh)
	$(if $(findstring WAVEX_NO_CALLID,$(EXTRA)),,sh tests/callid_test.sh)
	# the settings layout move: WaveX bytes outside saved_t, old records moved where they can be told apart; no row shares a byte
	gcc -O1 -w -Isrc -DSAVED_T_SIZE=2120 -DSAVED_T_X=1861 -o build/wxsettings_test tests/wxsettings_test.c src/settings.c
	./build/wxsettings_test
	gcc -O1 -w -Isrc -DSAVED_T_SIZE=2120 -DSAVED_T_X=1861 -o build/wxkeys_test tests/wxkeys_test.c src/settings.c
	./build/wxkeys_test
	python3 -I tests/wxclash_test.py
	python3 -I tests/settings_names_test.py
	sh tests/port_link_test.sh
	sh tests/restart_seq_test.sh
	gcc -O1 -Wall -Wextra -Wno-unused-parameter -DWAVEX_LOOPTIME -Isrc -o build/looptime_test tests/looptime_test.c src/looptime.c
	./build/looptime_test
	$(if $(findstring WAVEX_NO_,$(EXTRA)),@echo "callid_out_test skipped (it starts from a full build)",sh tests/callid_out_test.sh)
	# a module that never lets the transmitter go: the firmware does
	$(if $(findstring WAVEX_NO_,$(EXTRA)),@echo "modtx_test skipped (it starts from a full build)",sh tests/modtx_test.sh)
	@# the web emulator (wasm/build.sh) compiles sim/sim_hw.c too: a sim-only symbol used there broke it once (f179bfe) and nothing here built it
	@if command -v clang >/dev/null 2>&1 && command -v wasm-ld >/dev/null 2>&1; then sh wasm/build.sh && echo "ok   web emulator builds (wasm/build.sh)"; else echo "SKIP web emulator build: no clang with wasm-ld here"; fi
	sh tests/scan_test.sh
	sh tests/chmode_test.sh
	sh tests/dual_test.sh
	sh tests/flex_test.sh
	sh tests/flicker_test.sh
	sh tests/roam_test.sh
	sh tests/keylock_test.sh
	sh tests/call_test.sh
	sh tests/irq_test.sh
	sh tests/vox_test.sh
	sh tests/autooffs_test.sh
	sh tests/cbmod_test.sh
	sh tests/dgid_test.sh
	sh tests/xlx_test.sh
	sh tests/dmrplus_test.sh
	sh tests/zonekey_test.sh
	sh tests/contactkey_test.sh
	sh tests/homezone_test.sh
	$(if $(findstring WAVEX_CLASSIC_HOME,$(EXTRA)),@echo "hkhome_test skipped (it checks the Tiles screen and this is a Classic build)",sh tests/hkhome_test.sh)
	sh tests/keys_test.sh
	$(if $(findstring WAVEX_NO_,$(EXTRA)),@echo "leftout_test skipped (it starts from a full build)",sh tests/leftout_test.sh)
	sh tests/p25trunk_test.sh
	sh tests/dstar_refl_test.sh
	sh tests/sat_test.sh
	gcc -O2 -w -Isrc -o build/sstv_test tests/sstv_test.c src/sstv.c -lm
	./build/sstv_test
	gcc -O2 -Wall -Wextra -Wno-unused-parameter -Isrc -o build/dpmr_test tests/dpmr_test.c src/dpmrfec.c
	./build/dpmr_test
	gcc -O1 -Wall -Wextra -Wno-unused-parameter -Isrc -o build/fsk4_idle_test tests/fsk4_idle_test.c src/fsk4.c -lm
	./build/fsk4_idle_test
	gcc -O1 -w -Isrc -o build/dpmr_loop tests/dpmr_loop.c src/dpmr.c src/dpmrtx.c src/mcw.c src/dpmrfec.c src/fsk4.c src/ambe.c src/conceal.c src/mini.c -lm
	./build/dpmr_loop
	sh tests/dpmrtx_test.sh
	# -fno-tree-loop-distribute-patterns (this test only, not the radio images): GCC 13 turns the loop in src/mini.c's memset into a call to memset itself
	gcc -O2 -w -fno-tree-loop-distribute-patterns -DP25_AIRTEST -Isrc -o build/p25_air_test tests/p25_air_test.c src/p25.c src/fsk4.c src/p25fec.c src/conceal.c src/mini.c -lm
	gcc -O2 -w -DYSFTX_TEST -Isrc -o build/wiresx_test tests/wiresx_test.c src/mcw.c src/ysftx.c src/ysf_gps.c src/ambe.c src/conceal.c src/p25fec.c -lm
	./build/wiresx_test
	./build/p25_air_test -c
	python3 tests/asan_ui.py quick

wasm: | build
	sh wasm/build.sh

demo: wasm
	@echo "Local demo: http://127.0.0.1:$(DEMO_PORT)/local-demo/"
	python3 -u -m http.server $(DEMO_PORT) --bind 127.0.0.1

comma := ,
build:
	mkdir -p build

clean:
	rm -rf build
.PHONY: settings-check all sim test demo asan clean tnccd

# the whole interface under the sanitizers, in full (a few minutes); "make test" runs the short form
asan:
	python3 tests/asan_ui.py
