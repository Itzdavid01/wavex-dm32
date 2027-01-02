#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# The tile home screen (src/hkhome.inc; needs build/sim; SIM_HK=1 turns it on in the sim, the other tests check the classic one).
# Looks at whether regions changed, the pictures are checked by eye (tickets/ui-layouts/02-hk-mock*.png). Dump: 240 x 320 RGB565,
# safe area offset +10, +5.
sim=${SIM:-build/sim}; fails=0; out=/tmp/hkhome_test
run() { SIM_HK=1 SIM_FLASH=/nonexistent $sim "quiet $1" $out.$2 >/dev/null 2>&1 || { echo "FAIL sim failed: $1"; fails=$((fails+1)); }; }
crop() { python3 -I -c "
import sys
d=open(sys.argv[1],'rb').read(); x0,x1,y0,y1=map(int,sys.argv[2:6])
sys.stdout.buffer.write(b''.join(d[(y*240+x0)*2:(y*240+x1)*2] for y in range(y0,y1)))" "$@"; }
differ() { if [ "$(crop $out.$2 $3 | md5sum)" != "$(crop $out.$4 $3 | md5sum)" ]; then echo "ok   $1"; else echo "FAIL $1"; fails=$((fails+1)); fi; }
same()   { if [ "$(crop $out.$2 $3 | md5sum)" = "$(crop $out.$4 $3 | md5sum)" ]; then echo "ok   $1"; else echo "FAIL $1"; fails=$((fails+1)); fi; }
TILES="12 232 190 280"; PILL="12 120 160 190"; PANEL="12 232 55 160"; BOT="12 232 270 315"
run "t:100 vfo:145500000 t:300" fm
SIM_FLASH=/nonexistent $sim "quiet t:100 vfo:145500000 t:300" $out.classic >/dev/null 2>&1
differ "the tile screen is not the classic one" fm "$PANEL" classic
run "t:100 modech:D1,438000000,1 t:300" dmr
run "t:100 modech:P1,438000000,2 t:300" p25
run "t:100 modech:N1,438000000,3 t:300" nx
differ "tiles: FM and DMR differ" fm "$TILES" dmr
differ "tiles: DMR and P25 differ" dmr "$TILES" p25
differ "tiles: P25 and NXDN differ" p25 "$TILES" nx
# a DMR call heard: the tiles' place shows its call card (talk group, caller) at once and follows a change of caller or group,
# the same pictures as a whole redraw (the card was missing until something redrew the whole screen)
run_c() { SIM_HK=1 SIM_CODEC=1 SIM_FLASH=/nonexistent $sim "quiet $1" $out.$2 >/dev/null 2>&1 || { echo "FAIL sim failed: $1"; fails=$((fails+1)); }; }
D="t:100 modech:D1,438000000,1 t:300"
run_c "$D" c0
run_c "$D dmrcall:123456,91,1 t:600" c1
run_c "$D dmrcall:123456,91,1 t:600 redraw t:200" c1w
run_c "$D dmrcall:123456,91,1 t:600 dmrcall:777777,3100,1 t:600" c2
run_c "$D dmrcall:123456,91,1 t:600 dmrcall:777777,3100,1 t:600 redraw t:200" c2w
run_c "$D dmrcall:123456,91,1 t:600 callend t:600" c3
run_c "$D dmrcall:123456,91,0 t:600" c4
differ "DMR call: the call card shows when it starts" c0 "$TILES" c1
same   "  and is what a whole redraw draws" c1 "$TILES" c1w
differ "  caller and talk group change: the card follows" c1 "$TILES" c2
same   "  and is what a whole redraw draws (2)" c2 "$TILES" c2w
same   "  the call ends: the tiles are back" c0 "$TILES" c3
differ "  a private call shows another card" c1 "$TILES" c4
same   "  the panel's talk group line too" c1 "$PANEL" c1w
run "t:100 vfo:145500000 rx:9" rx
differ "receiving: the state pill changes" fm "$PILL" rx
run "t:100 vfo:145500000 open:213 ok open:-1 t:1000" dual
differ "dual watch: the other side's tile at the bottom" fm "$BOT" dual
same   "dual watch: the frequency panel keeps its place" fm "12 232 100 150" dual
run "t:100 vfo:145500000 zonech:Alpha,A1,146500000 t:300" z
run "t:100 vfo:145500000 zonech:Beta,B1,146500000 t:300" z2
differ "the zone name is on the band row" z "12 120 26 44" z2
# a message ("No channel 9") takes the bottom of the screen for 1.5 s and must not be wiped by the redraw; then the hint line is back
Z2="zonech:Alpha,A1,146500000 zonech:Alpha,A2,146510000"
run "$Z2 t:1500" tb
run "$Z2 t:1500 9 t:100" t1
run "$Z2 t:1500 9 t:1000" t2
run "$Z2 t:1500 9 t:2000" t3
MSG="30 200 276 306"
differ "a message shows on the tile screen" tb "$MSG" t1
same   "  and stays (1 s)" t1 "$MSG" t2
same   "  then the screen is as it was" tb "$MSG" t3
# no standing hint line ("OK menu  0-9 frequency  P1 P2 zone"): what P1 and P2 do is the radio's own setting
HINT="12 232 294 310"
blank() { if [ "$(crop $out.$2 $3 | python3 -I -c 'import sys; d=sys.stdin.buffer.read(); print(len(set(d[i:i+2] for i in range(0,len(d),2))))')" = 1 ]; then echo "ok   $1"; else echo "FAIL $1"; fails=$((fails+1)); fi; }
blank  "no standing hint line at the bottom" fm "$HINT"
# typing on the tile screen shows what is typed (it used to stay on the old frequency, with no hint), and BACK to nothing puts it back
run "t:100 vfo:145500000 t:300 1 4 6 t:100" typing
run "t:100 vfo:145500000 t:300 1 4 6 back back back t:100" erased
differ "typing a frequency shows the digits" typing "$PANEL" fm
differ "  and how to finish it" typing "$HINT" fm
same   "  BACK to nothing: the frequency again" erased "$PANEL" fm
same   "  and no hint line" erased "$HINT" fm
Z12=$(i=1; while [ $i -le 12 ]; do printf 'zonech:Twelve,C%d,%d ' $i $((146500000 + i * 10000)); i=$((i+1)); done)
run "t:100 $Z12 sel:3,0 t:300" ch
run "t:100 $Z12 sel:3,0 t:300 1 t:100" chtyping
differ "typing a channel number shows it" chtyping "$PANEL" ch
differ "  and how to finish it" chtyping "$HINT" ch
# drawn by parts (2026-12-18): a change paints only what changed, in place, so the screen doesn't blink (upstream #74's
# counter, SIM_FLICKER: pixels a redraw set to a colour they had neither before nor after). Before, every signal-level
# change and every scan step cleared and repainted the whole screen: about 42,000 pixels each.
flick() { got=$(SIM_HK=1 SIM_FLASH=/nonexistent SIM_FLICKER=1 $sim "quiet $3" $out.f 2>/dev/null | tail -1 | sed -n 's/^flicker: \([0-9]*\) pixels.*/\1/p')
	if [ -n "$got" ] && [ "$got" -le "$2" ]; then echo "ok   $1 ($got pixels)"; else echo "FAIL $1: ${got:-no count} pixels, at most $2"; fails=$((fails+1)); fi; }
Z4="zonech:Four,A,146520000 zonech:Four,B,146540000 zonech:Four,C,146560000 zonech:Four,D,146580000"
flick "no blink: the home screen standing" 100 "t:4000"
flick "no blink: transmitting and back" 200 "PTT t:2000 PTTUP t:1500"
flick "no blink: the signal meter moving" 1000 "$Z4 rx:5 t:500 rx:9 t:500 rx:2 t:500"
flick "little blink: scanning, 3 s (was 1.26 M)" 45000 "$Z4 # t:3000"
flick "little blink: Up and Down" 6000 "$Z4 watchkeys up down up down"
# and what is left on the screen is what a whole drawing of the same moment shows (hk:1 draws it whole). Below the status
# bar (not the tile screen's), and with no message showing (a whole drawing wipes it)
whole() { run "$2" p; run "$2 hk:1" w
	if [ "$(crop $out.p 0 240 31 320 | md5sum)" = "$(crop $out.w 0 240 31 320 | md5sum)" ]; then echo "ok   $1"; else echo "FAIL $1: not what a whole drawing shows"; fails=$((fails+1)); fi; }
whole "by parts = whole: scanning" "$Z4 # t:2500"
whole "by parts = whole: Up and Down" "$Z4 up t:200 down t:200 up t:200"
whole "by parts = whole: a frequency typed and taken back" "$Z4 1 4 6 t:300 back back t:300 t:2600"
whole "by parts = whole: a channel number typed, then a frequency" "$Z4 3 t:300 back t:300 2 t:300 back 1 4 t:300"
whole "by parts = whole: a long name, then a short one" "zonech:Zone-with-a-long-name,A-very-long-channel-name,146520000 zonech:Z,B,446000000 t:300 sel:1,0 t:300"
whole "by parts = whole: VFO and back" "$Z4 t:300 vfo:145500000 t:300 sel:0,1 t:300"
whole "by parts = whole: a signal" "$Z4 rx:9 t:300"
whole "by parts = whole: DMR, then FM" "modech:D1,438000000,1 t:300 zonech:Z,F,146520000 t:300"
whole "by parts = whole: dual watch on" "t:100 vfo:145500000 open:213 ok open:-1 t:1000"
whole "by parts = whole: squelch up and down (P2, P1)" "t:100 vfo:145500000 t:300 p2 t:300 p2 p1 t:300"
whole "by parts = whole: Monitor (hold *)" "t:100 vfo:145500000 t:300 hold:* t:300"
run "t:100 vfo:145500000 t:300 set:54,9 sk1 t:300" pw; run "t:100 vfo:145500000 t:300 set:54,9 sk1 t:300 hk:1" pww
same "TX power on a key: the POWER tile at once, as a whole drawing shows it (above its message)" pw "12 232 190 275" pww
differ "  the POWER tile changed" fm "12 232 190 275" pw
whole "TX power on a key, after its message: by parts = whole" "t:100 vfo:145500000 t:300 set:54,9 sk1 t:2500"
run "t:100 vfo:145500000 t:300 p2 t:300" sq
differ "squelch up: the SQUELCH tile changes" fm "$TILES" sq
run "t:100 vfo:145500000 t:300 hold:* t:300" mon
differ "Monitor: the state pill changes" fm "$PILL" mon
chip() { r=$(SIM_HK=1 SIM_FLASH=/nonexistent $sim "quiet $2 t:300 hkmode" $out.chip | tr -d '\n'); if [ "$r" = "$3" ]; then echo "ok   $1"; else echo "FAIL $1: got $r, want $3"; fails=$((fails+1)); fi; }
chip "mode chip: FM" "vfo:145500000" "FM|"
chip "mode chip: DMR" "modech:D1,438000000,1" "DMR|"
chip "mode chip: P25 says P25 (it said NXDN)" "modech:P1,438000000,3" "P25|"
chip "mode chip: NXDN says NXDN (it said P25)" "modech:N1,438000000,2" "NXDN|"
[ $fails = 0 ] && echo "hkhome_test: all ok" || { echo "hkhome_test: $fails failed"; exit 1; }
