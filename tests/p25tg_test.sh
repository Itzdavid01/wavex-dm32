#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# What a P25 transmission is sent with (needs build/sim). A channel's own talk group and NAC go out on that channel,
# the radio's elsewhere. # in the P25 app types one: on a channel with its own it is temporary, until another channel or the VFO
# is chosen; elsewhere it is the radio's, and saved. "p25ch" makes and selects a P25 channel (name, Hz, TG, NAC),
# "p25tx" prints the TG and NAC last given to the P25 transmitter, "phystall" makes the physical layer stop in an over.
sim=${SIM:-build/sim}; fails=0
run() { SIM_FLASH=/nonexistent SIM_DUMP="$2" $sim "myid:3136001 $CH $1" /tmp/p25tg_test.rgb565 | tr '\n' ' ' | sed 's/ $//'; }
check() { if [ "$2" = "$3" ]; then echo "ok   $1"; else echo "FAIL $1: got $2, want $3"; fails=$((fails+1)); fi; }
nac() { run "$1 $TX" | awk -F'|' '{ split($(NF-1), a, " "); print a[2] }'; }	# the NAC of the last over
last() { run "$1 $TX" | awk -F'|' '{ print $(NF-1) }' | sed 's/^ *//'; }	# the TG and NAC of the last over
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

# ---- which talk group goes out (the radio's is 1 until one is typed) ----
check "the channel's own TG" "$(last "sel:0,0") / $(last "sel:0,1")" "100 054 / 200 0F1"
check "a channel without one: the radio's, with the channel's NAC" "$(last "p25ch:NacOnly,446400000,0,054")" "1 054"
check "a channel with a TG only: the radio's NAC" "$(last "sel:0,2")" "300 293"
check "  with neither: both the radio's" "$(last "p25ch:Bare,446400000,0,0 $APP * 7 7 ok")" "77 293"
check "the VFO: the radio's, not the DMR talk group" "$(last "sel:0,0 vfo:446300000 vfomode:3") / $(last "vfo:446300000 vfomode:3 $APP * 7 7 ok")" "1 293 / 77 293"

# ---- an over that starts again after a stall keeps what it started with ----
check "the channel changed meanwhile: still the first one's" "$(run "sel:0,0 PTT t:100 sel:0,1 phystall t:100 txst p25tx")" "1|100 054|"
check "  the next over: the new channel's" "$(last "sel:0,0 PTT t:100 sel:0,1 phystall t:100 PTTUP t:100")" "200 0F1"
GW="open:245 t:100"		# Reflectors on P25: Talk group, Unlink (9999), Parrot
check "a gateway command's too" "$(run "sel:0,0 $GW down ok t:200 phystall t:100 txst p25tx")" "1|9999 054|"

# ---- gateway commands: once, with their own talk group ----
check "unlink, then the next over" "$(run "sel:0,0 $GW down ok p25tx t:2000 txst $TX")" "9999 054|0|100 054|"
check "link to TG 555, then the next over" "$(run "sel:0,0 $GW ok 5 5 5 ok p25tx t:2000 txst $TX")" "555 054|0|100 054|"

# ---- a talk group P25 can't carry ----
BIG="p25ch:Big,446400000,65536,054"
check "65535 goes out" "$(last "p25ch:Top,446400000,65535,054")" "65535 054"
check "above it PTT is refused, nothing is sent" "$(run "$BIG PTT t:100 txst msg p25tx")" "0|Talk group 1-65535|0 000|"
check "  a gateway command has its own: it goes out" "$(run "$BIG $GW down ok p25tx")" "9999 054|"

# ---- always a group call ----
check "a channel whose Call row says Private" "$(run "p25ch:Priv,446400000,100,054,0 PTT t:100 gwtx p25tx")" "|100|100 054|"

# ---- the screens show the talk group that goes out: the same picture whether it is the channel's or typed as the radio's ----
pic() { run "$1" > /dev/null; cksum < /tmp/p25tg_test.rgb565; }
same() { if [ "$(pic "$2")" = "$(pic "$3")" ]; then echo "ok   $1"; else echo "FAIL $1: the pictures differ"; fails=$((fails+1)); fi; }
differ() { if [ "$(pic "$2")" != "$(pic "$3")" ]; then echo "ok   $1"; else echo "FAIL $1: the same picture"; fails=$((fails+1)); fi; }
OWN="p25ch:Same,446400000,300,0"; NONE="p25ch:Same,446400000,0,0"; R300="$APP * 3 0 0 ok"
for a in "home screen|$HOME" "P25 app|$HOME $APP" "Reflectors|$HOME $GW"; do n=${a%%|*}; a=${a#*|}
	same "$n: the channel's TG, as the radio's 300" "$OWN $APP $a" "$NONE $R300 $a"
	differ "  another channel TG, another picture" "$OWN $APP $a" "p25ch:Same,446400000,301,0 $APP $a"
done
same "home screen after a call: as before it" "$OWN $HOME p25call:100 p25end t:6000" "$OWN $HOME t:6300"
same "  during the call: the call's, whatever the channel's" "$OWN $HOME p25call:100" "$NONE $HOME p25call:100"
differ "  another call, another picture" "$OWN $HOME p25call:100" "$OWN $HOME p25call:101"
same "home screen, Up: the new channel's, at once" "sel:0,0 $HOME t:2000 up" "sel:0,1 $HOME t:2000"
same "  a channel chosen from elsewhere too (the PC, a scan)" "sel:0,0 $HOME t:2000 sel:0,1 t:500" "sel:0,1 $HOME t:2500"

[ $fails = 0 ] && echo "P25 TG and NAC: all passed" || { echo "P25 TG and NAC: $fails failed"; exit 1; }
