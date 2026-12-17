#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# What a P25 transmission is sent with (needs build/sim). A channel's own talk group and NAC go out on that channel,
# the radio's elsewhere. # in the P25 app types one: on a channel with its own it is temporary, until another channel or the VFO
# is chosen; elsewhere it is the radio's, and saved. * there, and Reflectors, do the same with
# the talk group. "p25ch" makes and selects a P25 channel (name, Hz, TG, NAC), "dmrch" a DMR one (name, Hz, TG),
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
# the radio forgets the call heard whenever it tunes (an over, dual watch): the NAC last heard is kept, for its frequency
HEARD="p25call:100,1AF p25end t:6000"
check "  after an over of ours: still that one" "$(nac "sel:0,0 $HEARD $TX $APP # # ok")" "1AF"
check "  after dual watch looked at side B, and heard it" "$(nac "sel:0,0 $HEARD open:213 ok open:-1 st:0,462562500,-128 t:4000 $APP # # ok") $(nac "sel:0,0 $HEARD open:213 ok open:-1 st:0,462562500,-60 t:3000 st:0,462562500,-128 t:7000 $APP # # ok")" "1AF 1AF"
check "  F7E, which every NAC may send, isn't one" "$(nac "sel:0,0 $HEARD p25call:100,F7E p25end t:6000 $APP # # ok")" "1AF"
check "  on another channel it isn't offered; back on this one it is" "$(run "sel:0,0 $HEARD sel:0,1 $APP # # msg") $(nac "sel:0,0 $HEARD sel:0,1 sel:0,0 $APP # # ok")" "No NAC heard yet| 1AF"
check "  the VFO on that channel's frequency: it is" "$(nac "sel:0,0 $HEARD vfo:446000000 vfomode:3 $APP # # ok")" "1AF"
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

# ---- a temporary talk group: * in the P25 app ----
tg() { last "$1" | cut -d' ' -f1; }	# the TG of the last over
check "typed on a channel with its own: sent" "$(last "sel:0,0 $APP * 7 7 ok")" "77 054"
check "  still sent from the home screen" "$(last "sel:0,0 $APP * 7 7 ok $HOME t:2000")" "77 054"
check "  it says how long it lasts, and isn't saved" "$(run "sel:0,0 $APP * 7 7 ok msg" v22,v23)" "Talk group on this channel (until you change channel)|v22=0 v23=0"
check "OK with nothing typed: the channel's again" "$(tg "sel:0,0 $APP * 7 7 ok * ok")" "100"
check "  it says so" "$(run "sel:0,0 $APP * 7 7 ok * ok msg")" "Back to the channel's talk group|"
check "Back, or * again with nothing typed: no change" "$(tg "sel:0,0 $APP * 7 7 ok * 8 8 back") $(tg "sel:0,0 $APP * 7 7 ok * *")" "77 77"
G="sel:0,0 $APP * 7 7 ok $HOME"
check "it isn't the radio's, nor the channel's" "$(tg "$G p25ch:NacOnly,446400000,0,054") $(tg "$G sel:0,0")" "1 100"
check "the TG leaves a temporary NAC alone" "$(last "sel:0,0 $APP # 1 2 3 ok * 7 7 ok") / $(last "sel:0,0 $APP # 1 2 3 ok * 7 7 ok * ok")" "77 123 / 100 123"
check "  and the NAC a temporary TG" "$(last "sel:0,0 $APP * 7 7 ok # 1 2 3 ok") / $(last "sel:0,0 $APP * 7 7 ok # 1 2 3 ok # ok")" "77 123 / 77 054"
check "an over started with it keeps it after a stall" "$(run "$G PTT t:100 sel:0,1 phystall t:100 txst p25tx")" "1|77 054|"
check "a channel with a TG P25 can't carry: a temporary one goes out" "$(last "p25ch:Big,446400000,65536,054 $APP * 7 7 ok")" "77 054"
# it ends where a temporary NAC does: both are set here, and go or stay together
B2="sel:0,0 $APP * 7 7 ok # 1 2 3 ok $HOME"
TGROW="down down down down down down down"	# in the channel editor, from Name
check "Up, and Down again: the channel's" "$(last "$B2 up") / $(last "$B2 up down")" "200 0F1 / 100 054"
check "another channel chosen, and back" "$(last "$B2 sel:0,1") / $(last "$B2 sel:0,1 sel:0,0")" "200 0F1 / 100 054"
check "the VFO, and back" "$(last "$B2 vfo:446300000 vfomode:3") / $(last "$B2 vfo:446300000 sel:0,0")" "1 293 / 100 054"
check "* to side B and back" "$(last "$B2 tap:* t:100 tap:* t:100")" "100 054"
RING="open:4 0 xs:26,1"		# this zone and WaveX in channel mode: SK1 held goes round them
check "SK1 held, to the next zone and back" "$(run "$RING $B2 hold:sk1 who hold:sk1 who $TX")" "2M CALL|Site|100 054|"
check "Up past the end of the zone, and back" "$(run "$RING sel:0,2 $APP * 7 7 ok $HOME up who down who $TX")" "2M CALL|Plain|300 293|"
check "the Call app and back: both stay" "$(last "$B2 open:226 t:300 back t:300 $HOME")" "77 123"
check "dual watch: B heard, then PTT on side A" "$(last "$B2 $DUAL st:0,$B,-60 t:3000")" "77 123"
check "  B heard and quiet again" "$(last "$B2 $DUAL st:0,$B,-60 t:3000 st:0,$B,-128 t:7000")" "77 123"
check "the same channel chosen again in the list" "$(last "$B2 open:205 ok")" "100 054"
# an app that takes the radio to its own frequency brings it back with both
for a in "APRS 207" "Pager 212" "SSTV 243" "SSDV 246"; do
	check "${a% *} and back: both stay" "$(run "$B2 open:${a#* } t:300 hz back t:300 $HOME who $TX" | sed 's/^[0-9]*|//')" "Site|77 123|"
	check "  a channel chosen meanwhile, then this one: the channel's" "$(last "$B2 open:${a#* } t:300 sel:0,1 back t:300 sel:0,0")" "100 054"
done
check "Weather, no station heard: both stay" "$(last "quiet $B2 open:209 t:300 back t:300 $HOME")" "77 123"
check "APRS opened on the VFO after it: the channel's" "$(last "$B2 vfo:446300000 open:207 t:300 back t:300 sel:0,0")" "100 054"
# a scan that has been on another channel ends them, also when it stops where it began
check "scan, round to the same channel" "$(run "quiet $B2 # t:80 who t:80 who t:80 # who $TX")" "Other|Plain|Site|100 054|"
check "  stopped before it moved: both stay" "$(run "quiet $B2 # # who $TX")" "Site|77 123|"
# the channel list changed: zone and place may be another channel's now. Any change ends them
LIST="$B2 open:205"
check "the channel deleted: the next one's, in its place" "$(last "$LIST * * $HOME")" "200 0F1"
check "  another one deleted" "$(last "$LIST down down * * $HOME")" "100 054"
check "the channel moved down: the one in its place" "$(last "$LIST 8 $HOME")" "200 0F1"
check "a new channel in its place" "$(run "sel:0,1 $APP * 7 7 ok # 1 2 3 ok open:205 up 5 $TGROW 5 5 ok back msg $HOME $TX")" "Saved|55 0F1|"
check "the channel's TG edited" "$(run "$LIST # $TGROW 3 3 ok back msg $HOME $TX")" "Saved|33 054|"
check "  only looked at, left with *: both stay" "$(run "$LIST # $TGROW * msg back $HOME $TX")" "Not changed|77 123|"
check "a zone made" "$(last "$B2 open:204 # $HOME")" "100 054"
check "  and deleted again" "$(run "$B2 open:204 # $HOME $APP * 7 7 ok # 1 2 3 ok open:204 down * * msg $HOME $TX")" "Zone deleted|100 054|"
check "the PC writes the channels while APRS has the radio" "$(last "$B2 open:207 t:300 chload back t:300 $HOME")" "100 054"
check "  or the Call app" "$(last "$B2 open:226 t:300 chload back t:300 $HOME")" "100 054"
# elsewhere * sets the radio's, and saves it
check "typed on a channel without one, or the VFO: the radio's" "$(last "p25ch:NacOnly,446400000,0,054 $APP * 7 7 ok vfo:446300000 vfomode:3")" "77 293"
check "  it says so and saves it" "$(run "p25ch:NacOnly,446400000,0,054 $APP * 2 5 8 ok msg" v22,v23)" "Talk group set|v22=1 v23=2"
check "  OK with nothing typed changes nothing, and says nothing" "$(run "p25ch:NacOnly,446400000,0,054 $APP * 7 7 ok t:3000 * ok $TX")" "77 054|"

# above 65535 it says why and changes nothing (and the number typed isn't cut to one that fits)
for n in "6 5 5 3 6" "9 9 9 9 9" "7 0 0 0 0 0 1 2" 0; do
	check "$n isn't taken: it says why" "$(run "sel:0,0 $APP * $n ok msg $TX")" "Talk group 1-65535|100 054|"
done
check "  a temporary one stays" "$(tg "sel:0,0 $APP * 7 7 ok * 6 5 5 3 6 ok")" "77"
check "  nor as the radio's" "$(run "p25ch:NacOnly,446400000,0,054 $APP * 7 7 ok * 6 5 5 3 6 ok msg $TX" v22,v23)" "Talk group 1-65535|77 054|v22=0 v23=77"
check "65535 is" "$(tg "sel:0,0 $APP * 6 5 5 3 5 ok")" "65535"

# ---- a number half typed is gone when the P25 app is left or the channel changes: 45 typed after it is 45 ----
for a in "a talk group|*|45 054|45 0F1" "a NAC|#|100 045|200 045"; do n=${a%%|*}; a=${a#*|}; e=${a%%|*}; a=${a#*|}; w=${a%|*}; o=${a#*|}
	HALF="sel:0,0 $APP $e 1 2"; AGAIN="$e 4 5 ok"
	check "$n half typed, then home and the app again" "$(last "$HALF $HOME $APP $AGAIN")" "$w"
	check "  another app" "$(last "$HALF open:215 t:100 $APP $AGAIN")" "$w"
	check "  Back twice" "$(last "$HALF back back t:100 $APP $AGAIN")" "$w"
	check "  SK2 (the flashlight), and back" "$(run "set:41,1 $HALF sk2 t:100 back t:100 $APP $AGAIN $TX")" "$w|"
	check "  another channel chosen meanwhile: the next digit isn't taken as one, nor as a command" "$(last "$HALF sel:0,1 0 $AGAIN")" "$o"
	check "  the PC wrote the channels meanwhile" "$(last "$HALF chload sel:0,0 0 $AGAIN")" "$w"
done

# ---- an over that starts again after a stall keeps what it started with ----
check "the channel changed meanwhile: still the first one's" "$(run "sel:0,0 PTT t:100 sel:0,1 phystall t:100 txst p25tx")" "1|100 054|"
check "  on the frequency it started on" "$(run "sel:0,0 PTT t:100 phyhz sel:0,1 phystall t:100 txst phyhz PTTUP t:100 PTT t:100 phyhz")" "446000000|1|446000000|446100000|"
check "  the next over: the new channel's" "$(last "sel:0,0 PTT t:100 sel:0,1 phystall t:100 PTTUP t:100")" "200 0F1"
GW="open:245 t:100"		# Reflectors on P25: Talk group, Unlink (9999), Parrot
check "a gateway command's too" "$(run "sel:0,0 $GW down ok t:200 phystall t:100 txst p25tx")" "1|9999 054|"

# ---- gateway commands: once, with their own talk group ----
check "unlink, then the next over" "$(run "sel:0,0 $GW down ok p25tx t:2000 txst $TX")" "9999 054|0|100 054|"

# ---- Reflectors: the talk group and the parrot (10) as * in the P25 app sets them ----
LINK="$GW ok 5 5 5 ok"; PARROT="$GW down down ok"; W="p25ch:NacOnly,446400000,0,054"
check "parrot on a channel with its own TG: sent, from the home screen too" "$(last "sel:0,0 $PARROT") / $(last "sel:0,0 $PARROT $HOME")" "10 054 / 10 054"
check "  until another channel; it says so, and isn't saved" "$(tg "sel:0,0 $PARROT up up sel:0,0") $(run "sel:0,0 $PARROT msg" v22,v23)" "100 PTT: talk to the parrot (until you change channel)|v22=0 v23=0"
check "  elsewhere: the radio's, saved" "$(run "$W $PARROT msg $TX" v22,v23)" "PTT: talk to the parrot|10 054|v22=0 v23=10"
check "link to TG 555 there: sent at once, and by the next over from the home screen" "$(run "sel:0,0 $LINK p25tx t:2000 txst $HOME $TX")" "555 054|0|555 054|"
check "  until another channel; it says so, and isn't saved" "$(tg "sel:0,0 $LINK t:2000 sel:0,1 sel:0,0") $(run "sel:0,0 $LINK msg" v22,v23)" "100 Linking... (until you change channel)|v22=0 v23=0"
check "  elsewhere: the radio's, saved" "$(run "$W $LINK msg t:2000 $TX" v22,v23)" "Linking...|555 054|v22=2 v23=43"
check "  a temporary NAC stays" "$(last "sel:0,0 $APP # 1 2 3 ok $LINK t:2000") / $(last "sel:0,0 $APP # 1 2 3 ok $PARROT")" "555 123 / 10 123"
check "unlink: once, then the temporary one again" "$(run "sel:0,0 $APP * 7 7 ok $GW down ok p25tx t:2000 $TX")" "9999 054|77 054|"

# ---- a talk group P25 can't carry ----
BIG="p25ch:Big,446400000,65536,054"
check "65535 goes out" "$(last "p25ch:Top,446400000,65535,054")" "65535 054"
check "above it PTT is refused, nothing is sent" "$(run "$BIG PTT t:100 txst msg p25tx")" "0|Talk group 1-65535|0 000|"
check "  a gateway command has its own: it goes out" "$(run "$BIG $GW down ok p25tx")" "9999 054|"

# ---- DMR channels have a temporary talk group too (91 from Contacts here), and keep it longer, as before: also after
# Up / Down and SK1. Neither kind is sent on the other's channels. The zone: D1 (TG 500), P1 (P25, TG 100), D2 (TG 600) ----
dmr() { SIM_CODEC=1 CH="dmrch:D1,438000000,500 p25ch:P1,446000000,100,054 dmrch:D2,438100000,600" run "$1" | sed 's/||*/|/g; s/^|//'; }
C91="open:203 down down ok t:100"; DTX="PTT t:300 gwtx PTTUP t:2500"; PTX="PTT t:300 p25tx PTTUP t:2500"	# (C91: Contacts, below My IDs and privacy and Contact lists: 91, the first built-in group)
check "DMR: from Contacts, sent, until another channel is chosen or the VFO" "$(dmr "sel:0,0 $C91 $DTX sel:0,0 $DTX") $(dmr "sel:0,0 $C91 vfo:438000000 sel:0,0 $DTX")" "91|500| 500|"
check "  past a P25 channel to the next DMR one: kept, not sent on P25" "$(dmr "sel:0,0 $C91 up $PTX up $DTX tg")" "100 054|91|91/1|"
check "  OK with nothing typed on that P25 channel doesn't end it" "$(dmr "sel:0,0 $C91 up $APP * ok $HOME up $DTX")" "91|"
check "  SK1 held, round the zones: kept" "$(dmr "$RING sel:0,0 $C91 hold:sk1 hold:sk1 $DTX")" "91|"
check "  the Call app and back: kept; * to side B and back: not" "$(dmr "sel:0,0 $C91 open:226 t:300 back t:300 $HOME $DTX") $(dmr "sel:0,0 $C91 tap:* t:100 tap:* t:100 $DTX")" "91| 500|"
check "  a temporary one typed on that P25 channel doesn't end it" "$(dmr "sel:0,0 $C91 up $APP * 7 7 ok $HOME $PTX up $DTX")" "77 054|91|"
check "P25: not sent on the next DMR channel, which has its own" "$(dmr "sel:0,1 $APP * 7 7 ok $HOME $PTX up $DTX tg")" "77 054|600|600/1|"

# ---- the repeater list (P25 ones A, TG 100, and B, TG 200): GPS puts the nearest first, so B comes to A's place ----
python3 - /tmp/p25tg_test.rpt <<'PY'
import struct, sys
def rec(name, rx, tg, nac, lat, lon):
    r = bytearray(48); r[0:len(name)] = name.encode(); struct.pack_into('<II', r, 14, rx, rx); r[26] = 2; r[27] = 3; r[28] = 1
    struct.pack_into('<I', r, 30, tg); struct.pack_into('<H', r, 35, nac); struct.pack_into('<ii', r, 40, lat, lon); return bytes(r)
recs = [rec('A', 446000000, 100, 0x054, 4200000, -7400000), rec('B', 446100000, 200, 0x0F1, 4071000, -7400000)]
img = bytearray(b'\xFF' * 8192); img[0:12] = b'WXRP' + struct.pack('<II', len(recs), 48)
for i, r in enumerate(recs): img[4096 + 48 * i:4096 + 48 * i + 48] = r
open(sys.argv[1], 'wb').write(img)
PY
rpt() { SIM_RPT=/tmp/p25tg_test.rpt CH="zone:2" run "$APP * 7 7 ok # 1 2 3 ok $HOME $1 $HOME $TX"; }
check "a repeater's: sent on it, also after a look at the list" "$(rpt "") $(rpt "open:210 t:100")" "77 123| 77 123|"
check "  the list in another order: the one in its place has its own" "$(rpt "gpsat:40.71,-74.0 open:210 t:100")" "200 0F1|"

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
for a in "home screen|$HOME" "P25 app|$HOME $APP" "Reflectors|$HOME $GW"; do n=${a%%|*}; a=${a#*|}
	same "$n: a temporary TG, as a channel's 300" "p25ch:Same,446400000,100,0 $R300 t:4000 $a" "$OWN $APP t:4000 $a"
done
for a in "parrot|$PARROT" "link|$LINK t:500"; do	# (all else on the screen is the same)
	differ "${a%%|*}: \"until you change channel\" can be read on the screen" "$OWN ${a#*|}" "$NONE ${a#*|}"
done
same "home screen after a call: as before it" "$OWN $HOME p25call:100 p25end t:6000" "$OWN $HOME t:6300"
same "  during the call: the call's, whatever the channel's" "$OWN $HOME p25call:100" "$NONE $HOME p25call:100"
differ "  another call, another picture" "$OWN $HOME p25call:100" "$OWN $HOME p25call:101"
same "home screen, Up: the new channel's, at once" "sel:0,0 $HOME t:2000 up" "sel:0,1 $HOME t:2000"
same "  a channel chosen from elsewhere too (the PC, a scan)" "sel:0,0 $HOME t:2000 sel:0,1 t:500" "sel:0,1 $HOME t:2500"

[ $fails = 0 ] && echo "P25 TG and NAC: all passed" || { echo "P25 TG and NAC: $fails failed"; exit 1; }
