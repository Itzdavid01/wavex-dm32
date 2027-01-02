#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# Monitor on digital channels (Settings > Monitor): hold * opens the channel's filters: level 1 (calls for anyone) every
# group and "Hear: Every call", level 2 (also other codes) the NAC too; Stays on keeps it over a channel change, else a
# channel change clears it. FM is unchanged. Needs build/sim ("mon" prints Monitor on/off, "gate" whether the call plays).
sim=${SIM:-build/sim}; fails=0
run() { SIM_FLASH=/nonexistent SIM_POKE="$2" $sim "myid:3136001 $CH $1" /tmp/monitor_test.rgb565 | tr '\n' ' ' | sed 's/ $//'; }
check() { if [ "$2" = "$3" ]; then echo "ok   $1"; else echo "FAIL $1: got $2, want $3"; fails=$((fails+1)); fi; }
CH="p25ch:Site,446000000,100,054 p25ch:Other,446100000,200,0F1"
MON="hold:* t:200"
TYPED="open:200 t:100 # 1 2 3 ok open:-1 t:100"	# the P25 app: a NAC typed (123): only it is listened for
# a selective P25 channel: another group (200) on the right NAC doesn't play; another NAC (0F1) doesn't either
check "off: a call for another group on the channel's NAC plays (not selective)" "$(run "sel:0,0 p25call:200,123 gate")" "1|"
check "hold *: Monitor on" "$(run "sel:0,0 $MON mon")" "1|"
check "  held again: off" "$(run "sel:0,0 $MON $MON mon")" "0|"
check "no Monitor: another NAC is muted (a NAC typed)" "$(run "sel:0,0 $TYPED p25call:100,054 gate")" "0|"
check "level 1: another NAC still muted" "$(run "sel:0,0 $TYPED $MON p25call:100,054 gate")" "0|"
check "level 2 (Also other codes): another NAC plays" "$(run "sel:0,0 $TYPED $MON p25call:100,054 gate" "x254=5,x45=64")" "1|"
check "level 2 off Monitor: another NAC muted again" "$(run "sel:0,0 $TYPED $MON $MON p25call:100,054 gate" "x254=5,x45=64")" "0|"
check "Stays on off: a channel change clears Monitor" "$(run "sel:0,0 $MON sel:0,1 mon")" "0|"
check "Stays on on: it stays" "$(run "sel:0,0 $MON sel:0,1 mon" "x50=64")" "1|"
check "Stays on on: it stays on the VFO too" "$(run "sel:0,0 $MON vfo:146520000 mon" "x50=64")" "1|"
check "Stays on off: the VFO clears it" "$(run "sel:0,0 $MON vfo:146520000 mon")" "0|"
check "the settings are kept in x[45] bit 6, bit 7 and x[50] bit 6 and read back on start" "$(run "sel:0,0 $MON sel:0,1 mon" "x254=5,x45=192,x50=64")" "1|"
[ $fails = 0 ] && echo "monitor: all passed" || { echo "monitor: $fails failed"; exit 1; }
