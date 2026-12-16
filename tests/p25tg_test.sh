#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# What a P25 transmission is sent with (needs build/sim). A channel's own NAC goes out on that channel, the radio's
# elsewhere. # in the P25 app types one: on a channel with its own it is temporary, until another channel or the VFO
# is chosen; elsewhere it is the radio's, and saved. "p25ch" makes and selects a P25 channel (name, Hz, TG, NAC),
# "p25tx" prints the TG and NAC last given to the P25 transmitter.
sim=${SIM:-build/sim}; fails=0
run() { SIM_FLASH=/nonexistent SIM_DUMP="$2" $sim "myid:3136001 $CH $1" /tmp/p25tg_test.rgb565 | tr '\n' ' ' | sed 's/ $//'; }
check() { if [ "$2" = "$3" ]; then echo "ok   $1"; else echo "FAIL $1: got $2, want $3"; fails=$((fails+1)); fi; }
nac() { run "$1 $TX" | awk -F'|' '{ split($(NF-1), a, " "); print a[2] }'; }	# the NAC of the last over
# two channels with a NAC of their own and one without, in this order
CH="p25ch:Site,446000000,100,054 p25ch:Other,446100000,200,0F1 p25ch:Plain,446200000,300,0"
APP="open:200 t:100"		# the P25 app
HOME="open:-1 t:100"
TX="PTT t:100 p25tx PTTUP t:100"
A54="# 9 p2 5 4 ok"		# types A54: P2 turns the 9 into an A

# ---- which NAC goes out ----
check "a channel's own NAC" "$(nac "sel:0,0")" "054"
check "a channel without one: the radio's" "$(nac "sel:0,2")" "293"
check "the VFO: the radio's" "$(nac "vfo:446300000 vfomode:3")" "293"

# ---- a temporary NAC ----
check "typed on a channel with its own: sent" "$(nac "sel:0,0 $APP # 1 2 3 ok")" "123"
check "  still sent from the home screen" "$(nac "sel:0,0 $APP # 1 2 3 ok $HOME t:2000")" "123"
check "  it says how long it lasts" "$(run "sel:0,0 $APP # 1 2 3 ok msg")" "NAC on this channel (until you change channel)|"
check "P1 / P2 step the last digit typed, A to F too" "$(nac "sel:0,0 $APP $A54")" "A54"
check "  P1 from 1A0: 19F" "$(nac "sel:0,0 $APP # 1 9 p2 0 p1 ok")" "19F"
check "  nothing typed: from the NAC in use" "$(nac "sel:0,0 $APP # p2 ok")" "055"
check "  past FFF comes 001, and back" "$(nac "sel:0,0 $APP # 0 0 1 p1 ok") $(nac "sel:0,0 $APP # 0 0 1 p1 p2 ok")" "FFF 001"
check "# again: the NAC last heard" "$(nac "sel:0,0 p25call:100,1AF $APP # # ok")" "1AF"
check "  none heard: it says so, nothing changes" "$(run "sel:0,0 $APP # # msg") $(nac "sel:0,0 $APP # # ok")" "No NAC heard yet| 054"
check "Back: no change" "$(nac "sel:0,0 $APP # 1 2 3 back")" "054"
check "  and a temporary one stays" "$(nac "sel:0,0 $APP # 1 2 3 ok # 4 5 6 back")" "123"
check "OK with nothing typed: the channel's again" "$(nac "sel:0,0 $APP # 1 2 3 ok # ok")" "054"
check "  it says so" "$(run "sel:0,0 $APP # 1 2 3 ok # ok msg")" "Back to the channel's NAC|"
check "000 isn't taken: it says why" "$(run "sel:0,0 $APP # 0 0 0 ok msg") $(nac "sel:0,0 $APP # 0 0 0 ok")" "NAC 001-FFF| 054"
check "  and a temporary one stays" "$(nac "sel:0,0 $APP # 1 2 3 ok # 0 ok")" "123"

# ---- it ends on another channel and on the VFO ----
T="sel:0,0 $APP # 1 2 3 ok $HOME"
check "Up, and Down again: the channel's" "$(nac "$T up") $(nac "$T up down")" "0F1 054"
check "another channel chosen, and back" "$(nac "$T sel:0,1") $(nac "$T sel:0,1 sel:0,0")" "0F1 054"
check "Up and Down in the P25 app" "$(nac "sel:0,0 $APP # 1 2 3 ok up") $(nac "sel:0,0 $APP # 1 2 3 ok up down")" "0F1 054"
check "the VFO, and back" "$(nac "$T vfo:446300000 vfomode:3") $(nac "$T vfo:446300000 sel:0,0")" "293 054"
check "the same channel chosen again" "$(nac "$T sel:0,0")" "054"
check "* to side B and back" "$(nac "$T tap:* t:100 tap:* t:100")" "054"
check "the Call app and back: it stays" "$(nac "$T open:226 t:300 back t:300 $HOME")" "123"

# ---- elsewhere # sets the radio's, and saves it ----
check "typed on a channel without one: sent there" "$(nac "sel:0,2 $APP # 1 2 3 ok")" "123"
check "  and on the VFO, not on a channel with its own" "$(nac "sel:0,2 $APP # 1 2 3 ok vfo:446300000 vfomode:3") $(nac "sel:0,2 $APP # 1 2 3 ok sel:0,0")" "123 054"
check "  it says so and saves it" "$(run "sel:0,2 $APP # 1 2 3 ok msg" v20,v21)" "NAC set|v20=1 v21=35"
check "  OK with nothing typed changes nothing" "$(nac "sel:0,2 $APP # 1 2 3 ok # ok")" "123"
check "typed on the VFO: the same" "$(nac "vfo:446300000 vfomode:3 $APP # 1 2 3 ok sel:0,2")" "123"
check "a temporary one isn't the radio's" "$(nac "$T sel:0,2")" "293"

# ---- dual watch: side A keeps its own while B is on the receiver ----
DUAL="open:213 ok open:-1"; B=462562500
check "dual watch: B heard, then PTT on side A" "$(nac "$T $DUAL st:0,$B,-60 t:3000")" "123"
check "  B heard and quiet again" "$(nac "$T $DUAL st:0,$B,-60 t:3000 st:0,$B,-128 t:7000")" "123"
check "  (B was on the receiver)" "$(run "$T $DUAL st:0,$B,-60 t:3000 rvab" | cut -c1-8)" "2 GMRS 1"
[ $fails = 0 ] && echo "P25 TG and NAC: all passed" || { echo "P25 TG and NAC: $fails failed"; exit 1; }
