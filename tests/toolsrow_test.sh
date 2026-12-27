#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# The PC link's screen report ('g', ui_screen_report) names the selected row of the Tools list: its number (row), the first one shown (top),
# how many there are (rows) and its name, so a cable test can walk to a tool and see where it is before it presses OK (it opened Waypoints
# and Freq counter by mistake when it could not see). Needs build/sim. Fields of "scr": screen,app,group,row,top,rows,flags,...|title|name|
sim=${SIM:-build/sim}; fails=0
check() { if [ "$2" = "$3" ]; then echo "ok   $1"; else echo "FAIL $1: got $2, want $3"; fails=$((fails+1)); fi; }
run() { SIM_FLASH=/nonexistent SIM_CODEC=1 $sim "quiet $1" /tmp/toolsrow_test.rgb | tr -d '\n'; }
field() { echo "$1" | cut -d'|' -f"$2"; }
row() { echo "$1" | cut -d, -f4; }
rows() { echo "$1" | cut -d, -f6; }
N=$(sed -n 's/^static const char \*const tool_name\[NTOOL\] = //p' src/extras.inc | head -1 >/dev/null; awk '/^enum \{ T_GRAPH/,/NTOOL \};/' src/extras.inc | tr ',' '\n' | grep -c "T_[A-Z]*" )
s0=$(run "open:18 scr")
check "Tools opened: the first row is selected, row 0" "$(row "$s0")" 0
check "  its name is the first tool" "$(field "$s0" 3)" "Signal graph"
check "  the number of rows is the list's ($N)" "$(rows "$s0")" "$N"
s1=$(run "open:18 down scr")
check "Down: row 1, Tone scan" "$(row "$s1"):$(field "$s1" 3)" "1:Tone scan"
sw=$(run "open:18 up scr")
check "Up from the first: the last row (About WaveX)" "$(row "$sw"):$(field "$sw" 3)" "$((N-1)):About WaveX"
d=; i=0; while [ $i -lt $N ]; do d="$d down"; i=$((i+1)); done
check "Down all the way round: the first row again" "$(row "$(run "open:18$d scr")")" 0
# walk to a named tool, see it, and OK opens it
for pair in "S-meter:S-meter" "Reference:Phonetic alphabet"; do
	name=${pair%%:*}; title=${pair#*:}; i=0; got=
	while [ $i -lt $N ]; do
		d=; k=0; while [ $k -lt $i ]; do d="$d down"; k=$((k+1)); done
		s=$(run "open:18$d scr"); [ "$(field "$s" 3)" = "$name" ] && { got=$i; break; }
		i=$((i+1))
	done
	[ -n "$got" ] && check "walking down finds $name at row $got" "$(row "$s")" "$got" || check "$name is in the list" none found
	d=; k=0; while [ $k -lt ${got:-0} ]; do d="$d down"; k=$((k+1)); done
	check "  OK on it opens $title" "$(field "$(run "open:18$d ok scr")" 2)" "$title"
done
exit $fails
