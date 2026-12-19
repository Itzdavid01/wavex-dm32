#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# Custom's NAC typed in the P25 app (# there; ours since 1.6, kept on 1.7). On a channel that sets its own NAC (1.7's
# Edit channel) the one typed goes out, and is listened for, until another channel or the VFO is chosen; elsewhere it
# is the radio's NAC, and saved. "# #" takes the NAC last heard on this frequency. Needs build/sim. "p25ch" makes and
# selects a P25 channel (name, Hz, TG, TX NAC; 0 the radio's), "p25tx" prints the TG and NAC last given to the transmitter.
sim=${SIM:-build/sim}; fails=0
run() { SIM_FLASH=/nonexistent SIM_DUMP="$2" $sim "myid:3136001 $CH $1" /tmp/p25nac_test.rgb565 | tr '\n' ' ' | sed 's/ $//'; }
check() { if [ "$2" = "$3" ]; then echo "ok   $1"; else echo "FAIL $1: got $2, want $3"; fails=$((fails+1)); fi; }
nac() { run "$1 $TX" | awk -F'|' '{ split($(NF-1), a, " "); print a[2] }'; }	# the NAC of the last over
# two channels with a NAC of their own and one without, in this order
CH="p25ch:Site,446000000,100,054 p25ch:Other,446100000,200,0F1 p25ch:Plain,446200000,300,0"
APP="open:200 t:100"		# the P25 app
HOME="open:-1 t:100"
TX="PTT t:100 p25tx PTTUP t:100"

# ---- which NAC goes out (1.7's) ----
check "a channel's own NAC" "$(nac "sel:0,0")" "054"
check "a channel without one: the radio's" "$(nac "sel:0,2")" "293"

# ---- a temporary NAC ----
check "typed on a channel with its own: sent" "$(nac "sel:0,0 $APP # 1 2 3 ok")" "123"
check "  still sent from the home screen" "$(nac "sel:0,0 $APP # 1 2 3 ok $HOME t:2000")" "123"
check "  it says how long it lasts" "$(run "sel:0,0 $APP # 1 2 3 ok msg")" "NAC on this channel (until you change channel)|"
check "P1 / P2 step the last digit typed, A to F too" "$(nac "sel:0,0 $APP # 9 p2 5 4 ok")" "A54"
check "  P1 from 1A0: 19F" "$(nac "sel:0,0 $APP # 1 9 p2 0 p1 ok")" "19F"
check "  nothing typed: from the NAC in use" "$(nac "sel:0,0 $APP # p2 ok")" "055"
check "  past FFF comes 001, and back" "$(nac "sel:0,0 $APP # 0 0 1 p1 ok") $(nac "sel:0,0 $APP # 0 0 1 p1 p2 ok")" "FFF 001"
check "# again: the NAC last heard" "$(nac "sel:0,0 p25call:100,1AF p25end t:6000 $APP # # ok")" "1AF"
check "  none heard: it says so, nothing changes" "$(run "sel:0,0 $APP # # msg") $(nac "sel:0,0 $APP # # ok")" "No NAC heard yet| 054"
HEARD="p25call:100,1AF p25end t:6000"
check "  after an over of ours: still that one" "$(nac "sel:0,0 $HEARD $TX $APP # # ok")" "1AF"
check "  F7E, which every NAC may send, isn't one" "$(nac "sel:0,0 $HEARD p25call:100,F7E p25end t:6000 $APP # # ok")" "1AF"
check "  on another channel it isn't offered; back on this one it is" "$(run "sel:0,0 $HEARD sel:0,1 $APP # # msg") $(nac "sel:0,0 $HEARD sel:0,1 sel:0,0 $APP # # ok")" "No NAC heard yet| 1AF"
check "Back: no change" "$(nac "sel:0,0 $APP # 1 2 3 back")" "054"
check "  and a temporary one stays" "$(nac "sel:0,0 $APP # 1 2 3 ok # 4 5 6 back")" "123"
check "OK with nothing typed: the channel's again" "$(nac "sel:0,0 $APP # 1 2 3 ok # ok")" "054"
check "  it says so" "$(run "sel:0,0 $APP # 1 2 3 ok # ok msg")" "Back to the channel's NAC|"
check "000 isn't taken: it says why" "$(run "sel:0,0 $APP # 0 0 0 ok msg") $(nac "sel:0,0 $APP # 0 0 0 ok")" "NAC 001-FFF| 054"
check "the home screen shows the one sent" "$(run "sel:0,0 $APP # 1 2 3 ok $HOME nacnow")" "123|"

# ---- it is listened for too (1.7 mutes a call with another NAC on a channel that sets its own) ----
check "a call on the typed NAC plays" "$(run "sel:0,0 $APP # 1 2 3 ok $HOME p25call:100,123 gate")" "1|"
check "  one on the channel's own doesn't, while it is typed" "$(run "sel:0,0 $APP # 1 2 3 ok $HOME p25call:100,054 gate")" "0|"
check "  without it, the channel's own plays" "$(run "sel:0,0 p25call:100,054 gate")" "1|"

# ---- it ends on another channel and on the VFO ----
T="sel:0,0 $APP # 1 2 3 ok $HOME"
check "Up, and Down again: the channel's" "$(nac "$T up") $(nac "$T up down")" "0F1 054"
check "another channel chosen, and back" "$(nac "$T sel:0,1") $(nac "$T sel:0,1 sel:0,0")" "0F1 054"
check "the VFO, and back" "$(nac "$T vfo:446300000 vfomode:3") $(nac "$T vfo:446300000 sel:0,0")" "293 054"
check "the same channel chosen again" "$(nac "$T sel:0,0")" "054"
check "the Call app and back: it stays" "$(nac "$T open:226 t:300 back t:300 $HOME")" "123"

# ---- elsewhere # sets the radio's, and saves it ----
check "typed on a channel without one: sent there" "$(nac "sel:0,2 $APP # 1 2 3 ok")" "123"
check "  and on the VFO, not on a channel with its own" "$(nac "sel:0,2 $APP # 1 2 3 ok vfo:446300000 vfomode:3") $(nac "sel:0,2 $APP # 1 2 3 ok sel:0,0")" "123 054"
check "  it says so and saves it" "$(run "sel:0,2 $APP # 1 2 3 ok msg" v20,v21)" "NAC set|v20=1 v21=35"
check "  OK with nothing typed changes nothing" "$(nac "sel:0,2 $APP # 1 2 3 ok # ok")" "123"
check "a temporary one isn't the radio's" "$(nac "$T sel:0,2")" "293"

# ---- dual watch: side A keeps its own while B is on the receiver ----
DUAL="open:213 ok open:-1"; B=462562500
check "dual watch: B heard, then PTT on side A" "$(nac "$T $DUAL st:0,$B,-60 t:3000")" "123"
check "  B heard and quiet again" "$(nac "$T $DUAL st:0,$B,-60 t:3000 st:0,$B,-128 t:7000")" "123"

# ---- a NAC half typed is gone when the P25 app is left or the channel changes: 45 typed after it is 045 ----
HALF="sel:0,0 $APP # 1 2"; AGAIN="# 4 5 ok"
check "half typed, then home and the app again" "$(nac "$HALF $HOME $APP $AGAIN")" "045"
check "  another app" "$(nac "$HALF open:215 t:100 $APP $AGAIN")" "045"
check "  another channel chosen meanwhile: the next digit isn't taken as one" "$(nac "$HALF sel:0,1 0 $AGAIN")" "045"

[ $fails = 0 ] && echo "p25nac: all passed" || { echo "p25nac: $fails failed"; exit 1; }
