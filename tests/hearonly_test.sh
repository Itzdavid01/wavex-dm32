#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# "Hear only" of a receive list (Contacts > RX lists > open a list, 8): on (the default, as upstream) a channel with that list plays
# only its groups; off the list is only for Next / Previous contact and the channel plays its own group. P25 channel P (TG 100,
# selective) with list 1 = 3100, 91. "hear:n" prints list n's flag, "gate" whether the call heard plays. Needs build/sim.
sim=${SIM:-build/sim}; fails=0; n=0
run() { SIM_FLASH=/nonexistent SIM_CODEC=1 SIM_POKE="v0=0,v1=4,x254=5" $sim "quiet rxg:1,Mine,3100/91 p25ch:P,446000000,100,0,1,1 $1" /tmp/hearonly_test.rgb565 | tr -d '\n'; }
check() { n=$((n+1)); if [ "$2" = "$3" ]; then echo "ok   $1"; else echo "FAIL $1"; echo "  got  $2"; echo "  want $3"; fails=$((fails+1)); fi; }
L="open:203 p2 p2 p2 p2 p2 ok"
check "a list is a Hear only list by default" "$(run "hear:1 hear:2")" "1|1|"
check "  the list's group plays, another and the channel's own: only the list" "$(run "t:300 p25call:91 gate p25call:555 gate p25call:100 gate")" "1|0|1|"
check "8 in the list: cycle only" "$(run "$L 8 hear:1")" "0|"
check "  the channel plays only its own group, not the list's" "$(run "$L 8 back back t:300 p25call:91 gate p25call:555 gate p25call:100 gate")" "0|0|1|"
check "  8 again: Hear only again, the list plays" "$(run "$L 8 8 hear:1 back back t:300 p25call:91 gate")" "1|1|"
check "  it is a list's own: list 2 stays Hear only" "$(run "$L 8 hear:2")" "1|"
check "8 works in an empty list too (list 2 has no groups)" "$(run "open:203 p2 p2 p2 p2 p2 down ok 8 hear:2")" "0|"
check "  and back" "$(run "open:203 p2 p2 p2 p2 p2 down ok 8 8 hear:2")" "1|"
[ $fails = 0 ] && echo "hearonly: all passed" || { echo "hearonly: $fails failed"; exit 1; }
