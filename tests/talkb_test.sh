#!/bin/sh
# Talkaround on B (DUAL app, # key): TX B talks on side B's receive frequency instead of the repeater input, with dual watch on or
# off; side A keeps its own talkaround. Main side: VFO 146.94 MHz, +5 MHz (set:4,3); side B: VFO 145.5 MHz, same split (so 150.5 MHz out).
# "fmhz" is the frequency of the last FM key-up; open:213 is the DUAL app; the setting is saved in extras byte 28 (wxget:28).
set -u
sim=${SIM:-build/sim}
fails=0; count=0
run() { SIM_FLASH=/nonexistent "$sim" "quiet vfo:146940000 set:4,3 mycall sideb:145500000 $1" /tmp/talkb_test.$$.rgb | tr -d '\n'; rm -f /tmp/talkb_test.$$.rgb; }
check() { count=$((count+1)); if [ "$2" = "$3" ]; then printf 'ok   %s\n' "$1"; else printf 'FAIL %s\n  got  %s\n  want %s\n' "$1" "$2" "$3"; fails=$((fails+1)); fi; }
HOLD='SK1DN t:900 fmhz SK1UP t:100'
check "off (new radio): TX B goes to the repeater input, dual watch off" "$(run "set:55,29 wxget:28 $HOLD")" '0|150500000|'
check "off: dual watch on, the same" "$(run "set:55,29 open:213 tap:ok t:200 $HOLD")" '150500000|'
check "# in the DUAL app turns it on (byte 28 = 1)" "$(run "open:213 tap:# wxget:28")" '1|'
check "on: TX B talks on 145.500, dual watch off" "$(run "set:55,29 open:213 tap:# t:200 $HOLD")" '145500000|'
check "on: dual watch on, the same" "$(run "set:55,29 open:213 tap:ok t:200 tap:# t:200 $HOLD")" '145500000|'
check "on then off: back to the repeater input" "$(run "set:55,29 open:213 tap:# t:200 tap:# t:200 $HOLD")" '150500000|'
check "side A is unchanged: its own PTT still goes to its repeater input (151.940)" "$(run "open:213 tap:# t:200 tap:back t:200 PTT t:200 fmhz PTTUP")" '151940000|'
echo "talkb_test: $count checks, $fails failed"; [ $fails = 0 ]
