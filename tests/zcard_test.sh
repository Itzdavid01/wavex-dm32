#!/bin/sh
# 1.8 (#212, PR #246): Settings > Display & sound > Zone name (setting 102). Kept in the extras block, byte 27 (0 shown, 1 Off),
# not in x[45] bit 6, which is Monitor "How wide" here. "wxget:27" prints that byte; "xget"-free: x[45] must stay as it was.
set -u
sim=${SIM:-build/sim}
fails=0; count=0
run() { SIM_FLASH=/nonexistent SIM_DUMP="x45" "$sim" "quiet $1" /tmp/zcard_test.$$.rgb | tr '\n' ' ' | sed 's/ $//'; rm -f /tmp/zcard_test.$$.rgb; }
check() { count=$((count+1)); if [ "$2" = "$3" ]; then printf 'ok   %s\n' "$1"; else printf 'FAIL %s\n  got  %s\n  want %s\n' "$1" "$2" "$3"; fails=$((fails+1)); fi; }
check "a new radio shows the zone (0), x[45] untouched" "$(run 't:100 wxget:27')" "0|x45=0"
check "Off: byte 27 is 1, x[45] still untouched" "$(run 't:100 set:102,1 t:100 wxget:27')" "1|x45=0"
check "On again: 0" "$(run 't:100 set:102,1 set:102,0 wxget:27')" "0|x45=0"
echo "zcard_test: $count checks, $fails failed"; [ $fails = 0 ]
