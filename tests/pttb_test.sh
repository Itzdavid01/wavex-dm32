#!/bin/sh
# 1.8 (thiccnugget, PR #204), adapted: SK1 hold / SK2 hold set to PTT B (key action 29 here) talk on side B from 0.7 s until the
# key is let go; a short press does not. Settings 55 and 56 are SK1 hold and SK2 hold. "fmtx" prints the FM key-ups since it last ran.
set -u
sim=${SIM:-build/sim}
fails=0; count=0
run() { SIM_FLASH=/nonexistent "$sim" "quiet zone:0 mycall sideb:145500000 fmtx $1" /tmp/pttb_test.$$.rgb | tr -d '\n'; rm -f /tmp/pttb_test.$$.rgb; }
check() { count=$((count+1)); if [ "$2" = "$3" ]; then printf 'ok   %s\n' "$1"; else printf 'FAIL %s\n  got  %s\n  want %s\n' "$1" "$2" "$3"; fails=$((fails+1)); fi; }
check "SK1 held 0.9 s: side B keys up, and stops when it is let go" "$(run 'set:55,29 SK1DN t:900 fmtx SK1UP t:100 fmtx')" '0|1|0|'
check "SK2 held 0.9 s: the same" "$(run 'set:56,29 SK2DN t:900 fmtx SK2UP t:100 fmtx')" '0|1|0|'
check "SK1 pressed 0.3 s: no transmission" "$(run 'set:55,29 SK1DN t:300 SK1UP t:100 fmtx')" '0|0|'
check "SK1 held with no hold job: no transmission" "$(run 'SK1DN t:900 SK1UP t:100 fmtx')" '0|0|'
# OUR DIFFERENCE FROM UPSTREAM (PR #204): PTT B talks on the side in the background, whichever of A and B that is (upstream: "side B", so after
# a swap with * it did the same as the plain PTT). Main side: VFO 146.520 MHz, side B: VFO 145.500, both with the +5 MHz offset (set:4,3), so
# the repeater input is 5 MHz up. "fmhz" is the frequency of the last FM key-up. Each check holds SK1 (PTT B) 0.9 s and prints it.
run2() { SIM_FLASH=/nonexistent "$sim" "quiet mycall vfo:146520000 vfomode:0 set:4,3 t:300 sideb:145500000 set:55,29 $1" /tmp/pttb_test.$$.rgb | tr -d '\n'; rm -f /tmp/pttb_test.$$.rgb; }
H='SK1DN t:900 fmhz fmtx SK1UP t:100 fmtx'
DW='open:213 tap:ok t:200 open:-1 t:200'		# dual watch on
TA='open:213 tap:# t:200 open:-1 t:200'		# Talkaround on B on
SW='tap:* t:300'					# swap the sides
check "before a swap: PTT B talks on side B (repeater input 150.500), keys up once, stops on release" "$(run2 "$H")" '150500000|1|0|'
check "after one swap: B is the main side, PTT B talks on the side in the background, A (151.520)" "$(run2 "$SW $H")" '151520000|1|0|'
check "after two swaps: B in the background again (150.500)" "$(run2 "$SW $SW $H")" '150500000|1|0|'
check "dual watch on, after a swap: A (151.520)" "$(run2 "$DW $SW $H")" '151520000|1|0|'
check "Talkaround on B on, before a swap: talks on B's receive frequency (145.500)" "$(run2 "$TA $H")" '145500000|1|0|'
check "Talkaround on B on, after a swap: follows the background side, A (146.520)" "$(run2 "$TA $SW $H")" '146520000|1|0|'
check "Talkaround on B on, after two swaps: B again (145.500)" "$(run2 "$TA $SW $SW $H")" '145500000|1|0|'
check "the plain PTT after a swap is the main side's own (B: 150.500), not PTT B" "$(run2 "$SW PTT t:300 fmhz PTTUP t:100")" '150500000|'
check "no other side set (a radio that never set one): says so, no transmission" "$(SIM_FLASH=/nonexistent "$sim" "quiet mycall vfo:146520000 vfomode:0 set:55,29 SK1DN t:900 msg fmtx SK1UP t:100" /tmp/pttb_test.$$.rgb | tr -d '\n'; rm -f /tmp/pttb_test.$$.rgb)" 'The other side is not set|0|'
echo "pttb_test: $count checks, $fails failed"; [ $fails = 0 ]
