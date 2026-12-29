#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# Builds with a feature left out (make EXTRA=-DWAVEX_NO_GAMES and the others): its app is off the app screen with no hole, whatever still
# opens it says so, and the website's hide mask (after "WXAPPS" in the image) keeps its bits. "apps" prints the app screen.
sim=${SIM:-build/sim}; less=build/sim_less; fails=0
check() { if [ "$2" = "$3" ]; then echo "ok   $1"; else echo "FAIL $1: got $2, want $3"; fails=$((fails+1)); fi; }
run() { SIM_FLASH=/nonexistent $1 "quiet $2" /tmp/leftout_test.rgb565 | tr -d '\n'; }
hide() { python3 -I - "$1" "$2" "$3" <<'P'
import sys, os
b = bytearray(open(sys.argv[1], 'rb').read()); i = b.find(b'WXAPPS\0\0'); assert i > 0 and b.find(b'WXAPPS\0\0', i + 1) < 0
b[i + 8:i + 12] = int(sys.argv[3]).to_bytes(4, 'little'); open(sys.argv[2], 'wb').write(b); os.chmod(sys.argv[2], 0o755)
P
}
# the simulator as "make sim" builds it, with switches, to another file: build <file> <feature>...
build() {
	out=$1; shift; sw=; for f; do sw="$sw -DWAVEX_NO_$f"; done
	make -s -n sim EXTRA="$EXTRA$sw" | sed "s|-o build/sim |-o $out |" | sh 2>/dev/null || { echo "FAIL the simulator doesn't build without: $*"; exit 1; }
}
build $less GAMES
ALL=$(run $sim apps)
check "every app in a full build" "$ALL" "DIGITAL SCOPE SCAN CONTACTS ZONES CHANNELS RECENT APRS SAT WEATHER REPEATERS FM PAGER DUAL CLOCK SIGNALS HUNT GAMES TOOLS GPS CB IMAGES MESSAGES CALL ID MAP |"
NOG=$(echo "$ALL" | sed 's/GAMES //')
check "without the games: gone, the others in their order" "$(run $less apps)" "$NOG"
check "  the apps after it open from their new place (page 2, 9: TOOLS)" "$(run $less "ok 0 9 app")" "$(run $sim "open:18 app")"
check "  opened some other way: a message, and still where it was" "$(run $less "open:17 msg app open:222 msg app")" "Not in this firmware|home|Not in this firmware|home|"
check "  in a full build they open" "$(run $sim "open:17 app")" "22|"
T=$((1 << 18))			# bit 18: TOOLS
hide $sim build/sim_h $T; check "hide mask, full build: TOOLS" "$(run build/sim_h apps)" "$(echo "$ALL" | sed 's/TOOLS //')"
hide $less build/sim_h $T; check "  without the games: the same bit" "$(run build/sim_h apps)" "$(echo "$NOG" | sed 's/TOOLS //')"
hide $less build/sim_h 33554431; check "  every app hidden: all are shown, not the games" "$(run build/sim_h apps)" "$NOG"

same() { check "$1" "$(run $less "$3")" "$(run $sim "$2")"; }	# the full build does with $2 what this one does with $3
D8="down down down down down down down down"
build $less VOR
check "without VOR: the app screen is the same" "$(run $less apps)" "$ALL"
check "  opened some other way: the message" "$(run $less "open:238 msg app")" "Not in this firmware|home|"
same "  Tools: Find channel moves up one row" "open:215 $D8 down down down down down ok app" "open:215 $D8 down down down down ok app"
same "  and the last row is still About" "open:215 up ok app" "open:215 up ok app"

build $less SAT
check "without satellites: SAT gone" "$(run $less apps)" "$(echo "$ALL" | sed 's/SAT //')"
check "  opened some other way: the message" "$(run $less "open:208 msg app")" "Not in this firmware|home|"
check "  the pass alarm set in another build: nothing happens" "$(run $less "gps set:$(grep -o 'enum { SET_MODE[^}]*' src/ui.c | tr -d ' \n' | sed 's/enum{//' | tr ',' '\n' | grep -n '^SET_SATALARM$' | cut -d: -f1 | awk '{print $1-1}'),1 t:3000 app")" "home|"

build $less SSTV
check "without SSTV and SSDV: IMAGES gone" "$(run $less apps)" "$(echo "$ALL" | sed 's/IMAGES //')"
check "  opened some other way: the message, for all three" "$(run $less "open:243 msg app t:4000 open:246 msg app t:4000 open:251 msg app")" "Not in this firmware|home|Not in this firmware|home|Not in this firmware|home|"

# M17: a channel saved in it stays as it is; nothing is sent, not even as FM
CH="mycall modech:Emm,146520000,7"; SK="sk1 mode sk1 mode sk1 mode sk1 mode sk1 mode sk1 mode sk1 mode sk1 mode sk1 mode sk1 mode sk1 mode sk1 mode"
check "with M17: the channel transmits" "$(run $sim "$CH mode PTT txst PTTUP")" "7/7|1|"
build $less M17
check "without M17: the channel shows M17, PTT says why and sends nothing" "$(run $less "$CH mode PTT msg txst PTTUP txst mode")" "7/7|M17 is not in this firmware|0|0|7/7|"
check "  a D-STAR channel still transmits" "$(run $less "mycall modech:Dee,146520000,8 PTT txst PTTUP")" "1|"
check "  SK1 goes round the modes without it" "$(run $less "modech:Eff,146520000,0 $SK" | sed 's|/0||g')" "$(run $sim "modech:Eff,146520000,0 $SK sk1 mode" | sed 's|/0||g; s/|7|/|/')"
check "  the VFO left in M17 by another build: shown, refused" "$(run $less "mycall vfo:146520000 set:0,7 mode PTT msg txst" | sed 's|/-1||')" "7|M17 is not in this firmware|0|"
P="vfo:146520000 open:998 ok"; N="p2 mode p2 mode p2 mode p2 mode p2 mode p2 mode p2 mode"
check "  Settings > Mode steps over it" "$(run $less "$P $N" | sed 's|/-1||g')" "$(run $sim "$P $N p2 mode" | sed 's|/-1||g; s/|7|/|/')"
check "  Reflectors on an M17 channel: no rows, OK does nothing" "$(run $less "$CH open:245 ok ok txst mode")" "0|7/7|"
E="open:205 # down down down"
check "  the channel editor: left alone it stays M17" "$(run $less "$CH $E back msg mode")" "Saved|7/7|"
check "  and a D-STAR channel steps back to YSF" "$(run $less "modech:Dee,146520000,8 $E p1 back msg t:500 mode" | sed 's|[0-9]*/|/|')" "Saved|/6|"

build $less MAP
check "without the map: MAP gone" "$(run $less apps)" "$(echo "$ALL" | sed 's/MAP //')"
check "  opened some other way: the message" "$(run $less "open:256 msg app")" "Not in this firmware|home|"
same "  the APRS app is there, its list and its own map of distances too" "open:207 0 app 0 back app" "open:207 0 app 0 back app"
check "  nothing of it is left in the program" "$(nm $less | grep -cE ' (lm_|landmap|map_area_pr)')" "0"

build $less GAMES VOR M17 SAT SSTV
check "without all five" "$(run $less apps)" "$(echo "$ALL" | sed 's/GAMES //; s/SAT //; s/IMAGES //')"
same "  the dock's TEXT opened by its number, then Back and P2 twice: as in a full build" "open:24 back app p2 p2 ok app" "open:24 back app p2 p2 ok app"
check "  M17 refused too" "$(run $less "$CH PTT msg txst")" "M17 is not in this firmware|0|"
check "  and FM transmits" "$(run $less "modech:Eff,146520000,0 PTT txst PTTUP")" "1|"
build $less GAMES VOR M17 SAT SSTV CALLID MAP
check "without all seven" "$(run $less apps)" "$(echo "$ALL" | sed 's/GAMES //; s/SAT //; s/IMAGES //; s/CALL ID //; s/MAP //')"
check "  FM transmits" "$(run $less "modech:Eff,146520000,0 PTT txst PTTUP")" "1|"
# the apps in Rust have a switch each (SCOPE SCAN CB REPEATERS DUAL): gone from the app screen, the others in their order, and still a message when opened some other way
for f in SCOPE SCAN CB REPEATERS DUAL; do
	build $less $f
	check "without $f: gone" "$(run $less apps)" "$(echo "$ALL" | sed "s/$f //")"
done
build $less SCOPE SCAN CB REPEATERS DUAL
check "without the five apps in Rust" "$(run $less apps)" "$(echo "$ALL" | sed 's/SCOPE //; s/SCAN //; s/CB //; s/REPEATERS //; s/DUAL //')"
check "  opened some other way: the message (Scope, Scan, Repeaters, Dual, CB)" "$(run $less "open:201 msg app open:202 msg app open:210 msg app open:213 msg app open:229 msg app")" "Not in this firmware|home|Not in this firmware|home|Not in this firmware|home|Not in this firmware|home|Not in this firmware|home|"
check "  the radio still takes keys at home (Up, Down, #)" "$(run $less "up down # app")" "home|"
build $less TONE
check "without TONE (a Tools row, not on the app screen): the app screen is the same" "$(run $less apps)" "$ALL"
check "  opened some other way: the message" "$(run $less "open:224 msg app")" "Not in this firmware|home|"
build $less DTMF
check "without DTMF (a Tools row): the app screen is the same" "$(run $less apps)" "$ALL"
check "  opened some other way: the message" "$(run $less "open:233 msg app")" "Not in this firmware|home|"
build $less FIND
check "without FIND (a Tools row): the app screen is the same" "$(run $less apps)" "$ALL"
check "  opened some other way: the message" "$(run $less "open:237 msg app")" "Not in this firmware|home|"
build $less TRACKAPP
check "without TRACKAPP (a Tools row): the app screen is the same" "$(run $less apps)" "$ALL"
check "  opened some other way: the message" "$(run $less "open:240 msg app")" "Not in this firmware|home|"
build $less RADIOCHK
check "without RADIOCHK (a Tools row): the app screen is the same" "$(run $less apps)" "$ALL"
check "  opened some other way: the message" "$(run $less "open:219 msg app")" "Not in this firmware|home|"
build $less DMRCHK
check "without DMRCHK (a Tools row): the app screen is the same" "$(run $less apps)" "$ALL"
check "  opened some other way: the message" "$(run $less "open:244 msg app")" "Not in this firmware|home|"
build $less GPS
check "without GPS (an Apps tile): GPS gone" "$(run $less apps)" "$(echo "$ALL" | sed 's/GPS //')"
check "  opened some other way: the message" "$(run $less "open:217 msg app")" "Not in this firmware|home|"
build $less CLOCK
check "without CLOCK (an Apps tile): CLOCK gone" "$(run $less apps)" "$(echo "$ALL" | sed 's/CLOCK //')"
check "  opened some other way: the message" "$(run $less "open:214 msg app")" "Not in this firmware|home|"
build $less P25
check "without P25 (a Digital row): the app screen is the same" "$(run $less apps)" "$ALL"
check "  opened some other way: the message" "$(run $less "open:200 msg app")" "Not in this firmware|home|"
build $less PAGER
check "without PAGER (an Apps tile): PAGER gone" "$(run $less apps)" "$(echo "$ALL" | sed 's/PAGER //')"
check "  opened some other way: the message" "$(run $less "open:212 msg app")" "Not in this firmware|home|"
build $less WIRESX
check "without WIRESX (a Digital row): the app screen is the same" "$(run $less apps)" "$ALL"
check "  opened some other way: the message" "$(run $less "open:234 msg app")" "Not in this firmware|home|"
build $less WEATHER
check "without WEATHER (an Apps tile): WEATHER gone" "$(run $less apps)" "$(echo "$ALL" | sed 's/WEATHER //')"
check "  opened some other way: the message" "$(run $less "open:209 msg app")" "Not in this firmware|home|"
build $less FM
check "without FM (an Apps tile): FM gone" "$(run $less apps)" "$(echo "$ALL" | sed 's/FM //')"
check "  opened some other way: the message" "$(run $less "open:211 msg app")" "Not in this firmware|home|"
rm -f build/sim_h
[ $fails = 0 ] && echo "features left out: all passed" || { echo "features left out: $fails failed"; exit 1; }
