#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# A build without the call sign ID app (-DWAVEX_NO_CALLID, as WAVEX_NO_GAMES / _VOR / _SAT / _SSTV / _M17), as Tiles and as Classic:
# it builds and links, the app does not open ("Not in this firmware"), key action 26 (what a key set to the app did) does nothing,
# the radio is not keyed by it, and a key set to 26 does nothing harmful. The build with it (the usual one) still has the app.
# Needs the sim's gcc line (make -n sim). "app" prints the app open (home: none), "msg" the last message, "txst" 1 while transmitting.
sim=${SIM:-build/sim}; fails=0; n=0
check() { n=$((n+1)); if [ "$2" = "$3" ]; then echo "ok   $1"; else echo "FAIL $1"; echo "  got  $2"; echo "  want $3"; fails=$((fails+1)); fi; }
build() { # $1 name, $2 EXTRA
	make -n sim EXTRA="$2" 2>/dev/null | grep -m1 '^gcc.*sim/sim.c' | sed "s#-o build/sim #-o build/$1 #" > /tmp/callid_out_$1.sh
	sh /tmp/callid_out_$1.sh 2>&1 | grep -E " error|undefined reference" | head -3
	[ -x build/$1 ] || { echo "FAIL $1 did not build"; fails=$((fails+1)); return 1; }
}
run() { SIM_FLASH=/nonexistent SIM_CODEC=1 SIM_POKE="v0=0,v1=4,x254=5,w24=1" build/$1 "quiet myid:2321234 mycall vfo:438000000 vfomode:3 t:300 $2" /tmp/callid_out.rgb565 | tr -d '\n'; }
for v in "tiles:-DWAVEX_NO_CALLID" "classic:-DWAVEX_NO_CALLID -DWAVEX_CLASSIC_HOME"; do
	name=sim_nocid_${v%%:*}; extra=${v#*:}
	rm -f build/$name; build $name "$extra" || continue
	check "$name: the app does not open" "$(run $name "open:255 msg app")" "Not in this firmware|home|"
	check "$name: key action 26 does nothing" "$(run $name "kact:26 t:300 txst app")" "0|home|"
	check "$name: a key set to it (P1 held) does nothing and keys nothing" "$(run $name "set:57,26 hold:p1 t:300 txst app")" "0|home|"
	rm -f build/$name
done
# the usual build still has it
case "$EXTRA" in *WAVEX_NO_CALLID*) ;; *) check "with the app: it opens" "$(run sim "open:255 app")" "55|";; esac
[ $fails = 0 ] && echo "callid_out: all passed" || { echo "callid_out: $fails failed"; exit 1; }
