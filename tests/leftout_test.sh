#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# Builds with a feature left out (make EXTRA=-DWAVEX_NO_GAMES): its app is off the app screen with no hole, whatever still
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
# the simulator as "make sim" builds it, with the switch, to another file
make -s -n sim EXTRA="$EXTRA -DWAVEX_NO_GAMES" | sed "s|-o build/sim |-o $less |" | sh 2>/dev/null || { echo "FAIL the simulator doesn't build without the games"; exit 1; }
ALL=$(run $sim apps)
check "every app in a full build" "$ALL" "DIGITAL SCOPE SCAN CONTACTS ZONES CHANNELS RECENT APRS SAT WEATHER REPEATERS FM PAGER DUAL CLOCK SIGNALS HUNT GAMES TOOLS GPS CB IMAGES MESSAGES |"
NOG=$(echo "$ALL" | sed 's/GAMES //')
check "without the games: gone, the others in their order" "$(run $less apps)" "$NOG"
check "  the apps after it open from their new place (page 2, 9: TOOLS)" "$(run $less "ok 0 9 app")" "$(run $sim "open:18 app")"
check "  opened some other way: a message, and still where it was" "$(run $less "open:17 msg app open:222 msg app")" "Not in this firmware|home|Not in this firmware|home|"
check "  in a full build they open" "$(run $sim "open:17 app")" "22|"
T=$((1 << 18))			# bit 18: TOOLS
hide $sim build/sim_h $T; check "hide mask, full build: TOOLS" "$(run build/sim_h apps)" "$(echo "$ALL" | sed 's/TOOLS //')"
hide $less build/sim_h $T; check "  without the games: the same bit" "$(run build/sim_h apps)" "$(echo "$NOG" | sed 's/TOOLS //')"
hide $less build/sim_h 8388607; check "  every app hidden: all are shown, not the games" "$(run build/sim_h apps)" "$NOG"
rm -f build/sim_h
[ $fails = 0 ] && echo "features left out: all passed" || { echo "features left out: $fails failed"; exit 1; }
