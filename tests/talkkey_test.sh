#!/bin/sh
# Talkaround key (key action 30, the quick menu's slot choice 25): each press steps normal -> talkaround -> reverse -> normal, on
# every mode; with no split it says so and changes nothing; and DMR PTT in reverse talks directly (it used to try to wake a repeater:
# "Repeater didn't answer"). "txhz" is the frequency PTT transmits on, "rptst" the DMR repeater state while keyed (0 direct, 1 waking one).
# A DMR VFO on 438.500 with the +5 MHz offset (set:4,3): normal transmits on 443.500, talkaround and reverse on 438.500.
set -u
sim=${SIM:-build/sim}
fails=0; count=0
run() { SIM_FLASH=/nonexistent SIM_CODEC=1 "$sim" "quiet mycall $1" /tmp/talkkey_test.$$.rgb | tr -d '\n'; rm -f /tmp/talkkey_test.$$.rgb; }
check() { count=$((count+1)); if [ "$2" = "$3" ]; then printf 'ok   %s\n' "$1"; else printf 'FAIL %s\n  got  %s\n  want %s\n' "$1" "$2" "$3"; fails=$((fails+1)); fi; }
DMR="vfo:438500000 vfomode:1 set:4,3 t:300"
FM="vfo:145500000 vfomode:0 set:4,3 t:300"
check "FM: the key steps talkaround, reverse, normal" "$(run "$FM txhz kact:30 txhz kact:30 txhz kact:30 txhz")" '150500000|145500000|145500000|150500000|'
check "DMR: the same" "$(run "$DMR txhz kact:30 txhz kact:30 txhz kact:30 txhz")" '443500000|438500000|438500000|443500000|'
check "no split: nothing changes (FM simplex)" "$(run "vfo:146520000 vfomode:0 set:4,0 t:300 txhz kact:30 txhz")" '146520000|146520000|'
check "DMR PTT, normal: wakes the repeater" "$(run "$DMR PTT t:500 rptst PTTUP t:300")" '1|'
check "DMR PTT, talkaround: direct" "$(run "$DMR kact:30 PTT t:500 rptst PTTUP t:300")" '0|'
check "DMR PTT, reverse: direct (was: waking a repeater)" "$(run "$DMR kact:30 kact:30 PTT t:500 rptst PTTUP t:300")" '0|'
check "DMR PTT, back to normal: wakes the repeater again" "$(run "$DMR kact:30 kact:30 kact:30 PTT t:500 rptst PTTUP t:300")" '1|'
check "DMR reverse listens on the repeater's input (443.500), in DMR" "$(run "$DMR kact:30 kact:30 t:300 rfhz")" '443500000 1 0|'
check "quick menu slot choice 25 (setting 89 = key 1): the same step" "$(run "$FM set:89,25 kact:21 t:100 tap:1 t:300 txhz")" '145500000|'
check "SK1 key = 30 (setting 54): the same step" "$(run "$FM set:54,30 tap:sk1 t:300 txhz")" '145500000|'
echo "talkkey_test: $count checks, $fails failed"; [ $fails = 0 ]
