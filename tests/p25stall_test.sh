#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# P25: an over keyed up again after the physical layer stalled (PTT still held) goes on with what it started with: its
# frequency, NAC and talk group, even if the channel was changed meanwhile. Needs build/sim.
sim=${SIM:-build/sim}; fails=0
run() { SIM_FLASH=/nonexistent $sim "myid:3136001 $CH $1" /tmp/p25stall_test.rgb565 | tr '\n' ' ' | sed 's/ $//'; }
check() { if [ "$2" = "$3" ]; then echo "ok   $1"; else echo "FAIL $1: got $2, want $3"; fails=$((fails+1)); fi; }
CH="p25ch:Site,446000000,100,054 p25ch:Other,446100000,200,0F1"
check "keyed up again: the same frequency" "$(run "sel:0,0 PTT t:100 phyhz sel:0,1 phystall t:100 txst phyhz PTTUP t:100 PTT t:100 phyhz")" "446000000|1|446000000|446100000|"
check "  and the same talk group and NAC" "$(run "sel:0,0 PTT t:100 sel:0,1 phystall t:100 p25tx PTTUP t:100 PTT t:100 p25tx")" "100 054|200 0F1|"
echo "$fails failed"; [ $fails = 0 ]
