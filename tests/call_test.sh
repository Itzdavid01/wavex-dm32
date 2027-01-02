#!/bin/sh
# 1.5 (video: in a call, P2 started hands-free talk and then no key worked, the radio kept transmitting until it was
# switched off): the Call app keeps P2, P1, Back and OK while it transmits. "sig:R" rings from another radio, OK
# answers, "txst" prints 1 while transmitting. Needs build/sim.
sim=${SIM:-build/sim}; fails=0; n=0
P="v0=0,v1=4,x254=3"
run() { SIM_FLASH=/nonexistent SIM_POKE="$P" $sim "open:227 t:300 sig:R t:500 ok t:300 $1" /tmp/call_test.rgb565 2>/dev/null | tr -d '\n'; }
check() { n=$((n+1)); if [ "$2" = "$3" ]; then echo "ok   $1"; else echo "FAIL $1: got $2, want $3"; fails=$((fails+1)); fi; }
check "P2 talks hands-free, P2 again listens" "$(run "txst p2 t:300 txst p2 t:300 txst")" "0|1|0|"
check "Back while talking ends the call and the transmission" "$(run "p2 t:300 txst back t:300 txst")" "1|0|"
check "OK while talking ends it too" "$(run "p2 t:300 txst ok t:300 txst")" "1|0|"
check "P1 (mute) while talking keeps talking; P2 stops" "$(run "p2 t:300 txst p1 t:300 txst p2 t:300 txst")" "1|1|0|"
check "hands-free talk stops by itself after 3 minutes" "$(run "p2 t:300 txst t:179000 txst t:2000 txst")" "1|1|0|"
# 1.8 test6 (the owner's test5 sheet, 2.2): dual watch on, side A FM, side B DMR; "callst" prints the Call app's state (0 none,
# 1 calling, 2 rings, 3 talking, 4 ended)
B=438000000
D="t:100 vfo:145500000 tap:* t:100 vfo:$B set:0,1 tap:* t:100 open:213 ok open:-1 t:200 st:0,$B,-60 t:1000"
dual() { SIM_FLASH=/nonexistent SIM_CODEC=1 $sim "$D $1" /tmp/call_test.rgb565 2>/dev/null | tr -d '\n'; }
on() { echo "$1" | awk -F'|' '{ print $(NF-1) "|" }'; }
check "a call on side B rings" "$(dual "sig:R t:300 callst")" "2|"
check "  and stays on side B while it rings (no return to A)" "$(dual "sig:R t:300 st:0,$B,-128 t:7000 rfhz")" "$B 1 0|"
check "  answered: on side B, not on the call channel" "$(dual "sig:R t:300 st:0,$B,-128 ok t:9000 callst rfhz")" "3|$B 1 0|"
check "  the other radio hangs up: the call ends" "$(dual "sig:R t:300 ok t:500 sig:E t:300 callst")" "4|"
check "  then side A again after 5 s" "$(dual "sig:R t:300 st:0,$B,-128 ok t:500 sig:E t:9000 callst rfhz")" "0|145500000 0 0|"
check "  its end was lost, they call again: it rings" "$(dual "sig:R t:300 ok t:5000 callst sig:R t:300 callst")" "3|2|"
check "  nobody talks for 3 minutes: the call ends" "$(dual "sig:R t:300 st:0,$B,-128 ok t:170000 callst t:15000 callst")" "3|0|"
echo "$n checks, $fails failed"; [ $fails = 0 ]
