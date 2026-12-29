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
echo "pttb_test: $count checks, $fails failed"; [ $fails = 0 ]
