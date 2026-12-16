#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# P25 trunking's filters (needs build/sim): "Your talk group only" and "All, yours first" (1 in the P25 app, or Settings >
# Trunking > My group) mean the talk group PTT sends now, not the one from when they were chosen. "grant:" is the control
# channel giving a talk group a voice channel, "trunk" prints the call followed (Hz, talk group), "cc" on the control channel.
sim=${SIM:-build/sim}; fails=0
run() { SIM_FLASH=/nonexistent $sim "myid:3136001 $CH $1" "${2:-/tmp/p25trunk_test.rgb565}" | tr '\n' ' ' | sed 's/ $//'; }
check() { if [ "$2" = "$3" ]; then echo "ok   $1"; else echo "FAIL $1: got $2, want $3"; fails=$((fails+1)); fi; }
CH="p25ch:Site,446000000,100,054 p25ch:Other,446100000,200,0F1 p25ch:Plain,446200000,0,0"
APP="open:200 t:100"		# the P25 app: 0 trunking on or off, 1 the filter, 5 hold, * the radio's talk group
G100="grant:447000000,100 trunk"; G200="grant:447100000,200 trunk"; G300="grant:447200000,300 trunk"
F100="447000000 100|"; F200="447100000 200|"; F300="447200000 300|"
END="t:2000"			# nothing heard there: back to the control channel

# ---- your talk group only ----
check "only yours: the channel's" "$(run "sel:0,0 $APP 0 1 msg $G200 $G100")" "Your talk group only|cc|$F100"
check "  another channel: its own, not the first one's" "$(run "sel:0,0 $APP 0 1 sel:0,1 t:100 $G100 $G200")" "cc|$F200"
check "  a channel without one: the radio's, and a new one typed there" "$(run "sel:0,0 $APP 0 1 sel:0,2 t:100 $G100 * 3 0 0 ok $G100 $G300")" "cc|cc|$F300"

T3="* 3 0 0 ok"			# a temporary one, on a channel with its own
check "  a temporary one, then the channel's again (OK with nothing typed)" "$(run "sel:0,0 $APP 0 1 $T3 $G100 $G300 $END * ok $G300 $G100")" "cc|${F300}cc|$F100"
check "  and after another channel" "$(run "sel:0,0 $APP 0 1 $T3 sel:0,1 sel:0,0 t:100 $G300 $G100")" "cc|$F100"

# ---- all, yours first: it takes the receiver from another call, and only it does ----
check "yours first: the channel's" "$(run "sel:0,0 $APP 0 1 1 msg $G300 $G200 $G100")" "All, yours first|$F300$F300$F100"
check "  another channel: its own" "$(run "sel:0,0 $APP 0 1 1 sel:0,1 t:100 $G300 $G100 $G200")" "$F300$F300$F200"
check "  a new radio talk group" "$(run "sel:0,2 $APP 0 1 1 * 2 0 0 ok $G300 $G100 $G200")" "$F300$F300$F200"
check "  a temporary one, then the channel's again" "$(run "sel:0,0 $APP 0 1 1 $T3 $G200 $G100 $G300 $END * ok $G200 $G300 $G100")" "$F200$F200$F300$F200$F200$F100"

# ---- Settings > Trunking > My group (row 24, value 2) ----
MY="set:24,2 msg"; SAID="Trunking: following calls from this control channel"
check "Settings, My group: the channel's" "$(run "sel:0,0 t:100 $MY $G200 $G100")" "$SAID|cc|$F100"
check "  another channel: its own" "$(run "sel:0,0 t:100 $MY sel:0,1 t:100 $G100 $G200")" "$SAID|cc|$F200"
check "  a new radio talk group" "$(run "sel:0,2 t:100 $MY $APP * 3 0 0 ok $G100 $G300")" "$SAID|cc|$F300"
check "Settings, All calls: every one" "$(run "sel:0,0 t:100 set:24,2 set:24,1 $G200")" "$F200"
# NXDN: the group of CONTACTS (1 here) as before, whatever P25 sends. Its channel plan: 440 MHz and 12.5 kHz steps
PLAN="xs:114,0 xs:115,222 xs:116,57 xs:117,26 xs:118,212 xs:119,48"
check "NXDN, My group: as before" "$(run "sel:0,0 vfo:446300000 vfomode:2 t:100 $PLAN $MY grant:8,100 trunk grant:8,1 trunk")" "$SAID|cc|440100000 1|"
check "  All calls" "$(run "vfo:446300000 vfomode:2 t:100 $PLAN set:24,1 grant:8,100 trunk")" "440100000 100|"

# ---- 5 holds the number of the call playing, whatever PTT sends ----
HOLD="$APP 0 $G300 5 msg"
check "hold: that one, on another channel too" "$(run "sel:0,0 $HOLD $END sel:0,1 t:100 $G200 $G100 $G300")" "${F300}Holding this talk group|cc|cc|$F300"
check "  a new radio talk group doesn't change it" "$(run "sel:0,2 $HOLD $END * 2 0 0 ok $G200 $G300")" "${F300}Holding this talk group|cc|$F300"
check "  5 again: every one" "$(run "sel:0,0 $HOLD $END 5 msg $G200")" "${F300}Holding this talk group|Every talk group|$F200"
check "5 ends only yours" "$(run "sel:0,0 $APP 0 1 5 msg $G200")" "Every talk group|$F200"
check "1 ends a hold" "$(run "sel:0,0 $HOLD $END 1 $G300 $G100")" "${F300}Holding this talk group|cc|$F100"

# ---- a channel talk group P25 can't carry (65636 is 100 in 16 bits, 65536 is 0): no call is that one ----
BIG="p25ch:Big,446400000,65636,0"; ZERO="p25ch:Big,446400000,65536,0"
check "above 65535, only yours: none" "$(run "$BIG $APP 0 1 $G100 $G200") / $(run "$ZERO $APP 0 1 $G100 $G200")" "cc|cc| / cc|cc|"
check "  yours first: none goes before another" "$(run "$BIG $APP 0 1 1 $G300 $G100")" "$F300$F300"

# ---- receive only ----
for a in "only yours|1" "yours first|1 1" "no filter|"; do
	check "PTT on a trunked system is refused: ${a%%|*}" "$(run "sel:0,0 $APP 0 ${a#*|} PTT t:100 txst msg p25tx")" "0|Talking on a trunked system needs registration|0 000|"
done
check "  during your group's call too" "$(run "sel:0,0 $APP 0 1 $G100 PTT t:100 txst p25tx")" "${F100}0|0 000|"

# ---- the app says "TG only" with a filter, and nothing with none ----
pic() { run "$1" /tmp/p25trunk_test.rgb565 > /dev/null; cksum < /tmp/p25trunk_test.rgb565; }
same() { if [ "$(pic "$2")" = "$(pic "$3")" ]; then echo "ok   $1"; else echo "FAIL $1: the pictures differ"; fails=$((fails+1)); fi; }
differ() { if [ "$(pic "$2")" != "$(pic "$3")" ]; then echo "ok   $1"; else echo "FAIL $1: the same picture"; fails=$((fails+1)); fi; }
W="t:4000 grant:1,1"		# (the message gone; a grant off the bands: only the screen drawn again)
differ "the app: only yours, not as with none" "sel:0,0 $APP 0 1 $W" "sel:0,0 $APP 0 $W"
same "  yours first, as with none" "sel:0,0 $APP 0 1 1 $W" "sel:0,0 $APP 0 $W"
same "  chosen in Settings, as with 1" "sel:0,0 t:100 set:24,2 $APP $W" "sel:0,0 $APP 0 1 $W"
same "  after a change of channel" "sel:0,0 $APP 0 1 sel:0,1 $W" "sel:0,1 $APP 0 1 $W"
same "  a channel above 65535" "$ZERO $APP 0 1 $W" "$ZERO $APP 0 $G300 5 $END $W"
[ $fails = 0 ] && echo "P25 trunking filters: all passed" || { echo "P25 trunking filters: $fails failed"; exit 1; }
