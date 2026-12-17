#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# The Next zone and Prev zone key actions (needs build/sim): the next or the previous zone that has channels, its name shown,
# round past the ends. "zonech" makes an FM channel in a zone of your own by its name. Setting 54 is the SK1 key's action,
# 57 P1 hold's.
sim=${SIM:-build/sim}; fails=0
run() { SIM_FLASH=/nonexistent $sim "quiet $1" /tmp/zonekey_test.rgb565 | tr -d '\n'; }
check() { if [ "$2" = "$3" ]; then echo "ok   $1"; else echo "FAIL $1: got $2, want $3"; fails=$((fails+1)); fi; }
Z="zonech:A,A1,146500000 zonech:B,B1,146600000 zonech:C,C1,146700000 sel:1,0"
check "Next zone: on from B, empty zones left out, round" "$(run "$Z set:54,8 sk1 msg sk1 msg sk1 msg sk1 msg")" "Zone C|Zone WaveX|Zone A|Zone B|"
check "Prev zone: back from B, the other way round" "$(run "$Z set:54,16 sk1 msg sk1 msg sk1 msg sk1 msg")" "Zone A|Zone WaveX|Zone C|Zone B|"
check "  on the zone's first channel" "$(run "$Z zonech:A,A2,146510000 sel:1,0 set:54,16 sk1 who")" "A1|"
check "  on a hold too (P1)" "$(run "$Z set:57,16 hold:p1 msg")" "Zone A|"
[ $fails = 0 ] && echo "zonekey: all passed" || { echo "zonekey: $fails failed"; exit 1; }
