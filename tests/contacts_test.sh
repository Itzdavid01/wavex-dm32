#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# The Contacts app (needs build/sim): My IDs and privacy, your contacts A-Z with their mode, the built-in DMR groups you
# don't have as contacts; OK calls one in its own mode, in place of the channel's until you change channel. "contact"
# adds one (kind 1 DMR, 2 P25, 3 NXDN, 4 DMR private), "list" prints the rows shown, "gwtx" the TG last sent ("p": private).
sim=${SIM:-build/sim}; fails=0
run() { SIM_FLASH=/nonexistent $sim "myid:3136001 codec quiet $C $1" /tmp/contacts_test.rgb565 | tr -d '\n'; }
heard() { SIM_FLASH=/nonexistent $sim "myid:3136001 quiet $C $1" /tmp/contacts_test.rgb565 | tr -d '\n'; }	# (no codec: tuning DMR fakes a call from 3106789 on 91)
check() { if [ "$2" = "$3" ]; then echo "ok   $1"; else echo "FAIL $1: got $2, want $3"; fails=$((fails+1)); fi; }
C="contact:1,3100,USA contact:4,3341234,Ana contact:2,100,County contact:3,20,Fire"
TX="PTT t:100 gwtx PTTUP t:100"
APP="open:3"
D1="down down"; D2="down down down"; D3="down down down down"; D4="down down down down down"	# (the n-th contact: below My IDs and privacy, Contact lists)
B="Worldwide/DMR 91;N. America/DMR 93;Europe/DMR 92;Asia-Pacific/DMR 95;Regional/DMR 8;Local/DMR 9;Cluster/DMR 2;TAC 310/DMR 310;TAC 311/DMR 311;New England/DMR 3181;Parrot/DMR 9990;Echo/DMR 9998;USA bridge/DMR 31000;"

# ---- what it shows ----
check "no contacts: My IDs, then the built-in groups" "$(C= run "$APP list")" ">My IDs and privacy;Contact lists/0 lists;Worldwide/DMR 91;N. America/DMR 93;USA/DMR 3100;Europe/DMR 92;Asia-Pacific/DMR 95;Regional/DMR 8;Local/DMR 9;Cluster/DMR 2;TAC 310/DMR 310;TAC 311/DMR 311;New England/DMR 3181;Parrot/DMR 9990;Echo/DMR 9998;USA bridge/DMR 31000;|"
check "yours A-Z with their mode; a built-in you have (3100) only once" "$(run "$APP list")" ">My IDs and privacy;Contact lists/0 lists;Ana/Priv 3341234;County/P25 100;Fire/NXDN 20;USA/DMR 3100;$B|"
check "  names A-Z whatever their case" "$(C="contact:1,5,beta contact:1,6,Alpha contact:1,7,CHARLIE" run "$APP list" | cut -d';' -f3-5)" "Alpha/DMR 6;beta/DMR 5;CHARLIE/DMR 7"
check "My IDs and privacy opens the nine rows; Back comes back" "$(run "$APP ok list back list" | cut -d'|' -f1 | cut -d';' -f1,9) $(run "$APP ok back list" | cut -d';' -f1)" ">My DMR ID/3136001;Encrypt my TX/Off >My IDs and privacy"
check "  an ID is still typed there" "$(run "$APP ok ok 1 2 3 ok list" | cut -d';' -f1)" ">My DMR ID/123"

# ---- OK by mode ----
check "DMR group on a DMR channel: sent there, until another channel" "$(run "dmrch:D,446000000,91 $APP $D4 ok msg app $TX dmrch:E,446100000,92 $TX")" "Talk group on this channel(until you change channel)|home||3100||92|"
check "DMR private on a DMR channel: a private call" "$(run "dmrch:D,446000000,91 $APP $D1 ok msg $TX")" "Private call on this channel(until you change channel)||3341234p|"
check "DMR group off DMR: the DMR VFO with it" "$(run "zonech:F,F1,146520000 $APP $D4 ok who $TX")" "VFO||3100|"
check "DMR private off DMR: the DMR VFO, a private call" "$(run "zonech:F,F1,146520000 $APP $D1 ok who msg $TX")" "VFO|Private call on the DMR VFOPTT to talk||3341234p|"
check "a built-in group, as before" "$(run "dmrch:D,446000000,91 $APP $D4 down ok $TX")" "|91|"
check "P25 on a P25 channel: its temporary talk group" "$(run "p25ch:P,446100000,300,054 $APP $D2 ok msg $TX p25ch:Q,446200000,400,054 $TX")" "Talk group on this channel(until you change channel)||100||400|"
check "P25 on a P25 channel without its own: until another channel too" "$(run "p25ch:P,446100000,0,054 $APP $D2 ok msg $TX p25ch:Q,446200000,0,054 $TX")" "Talk group on this channel(until you change channel)||100||1|"
check "P25 elsewhere: refused, stays in Contacts" "$(run "dmrch:D,446000000,91 $APP $D2 ok msg app")" "Go to a P25 channel first|3|"
check "NXDN on a NXDN channel: sent until another channel" "$(run "modech:N,446200000,2 $TX $APP $D3 ok msg $TX modech:N2,446300000,2 $TX")" "|1|Talk group on this channel(until you change channel)||20||1|"
check "  on NXDN 9600 too" "$(run "modech:N,446200000,4 $APP $D3 ok $TX")" "|20|"
check "NXDN elsewhere: refused" "$(run "dmrch:D,446000000,91 $APP $D3 ok msg")" "Go to a NXDN channel first|"
# ---- adding, changing and deleting on the radio ----
L3() { cut -d';' -f1,3,4; }	# (My IDs and privacy, then the first two contacts: Contact lists left out)
E="My IDs and privacy"
check "# with nothing heard: straight to its mode" "$(C= run "$APP # list")" ">DMR talk group;DMR private (a person);P25 talk group;NXDN talk group;|"
check "  mode, number, name: saved, picked in the list" "$(C= run "$APP # down ok 3 1 0 0 ok 2 6 6 ok msg list" | L3)" "Saved|$E;>AN/Priv 3100;Worldwide/DMR 91"
check "  a built-in group's number brings its name" "$(C= run "$APP # ok 9 1 ok ok list" | L3)" "$E;>Worldwide/DMR 91;N. America/DMR 93"
check "  no name: refused" "$(C= run "$APP # ok 5 ok ok msg")" "Type a name|"
check "  no number: refused" "$(C= run "$APP # ok ok msg")" "Type its number|"
check "  P25 takes 1-65535: a digit more is not taken" "$(C= run "$APP # down down ok 6 5 5 3 5 9 ok 2 ok list" | L3)" "$E;>A/P25 65535;Worldwide/DMR 91"
check "  Back deletes, then goes a step back, then out" "$(C= run "$APP # ok 1 2 back back back back app list" | cut -d'|' -f1-2 | L3)" "3|>$E;Worldwide/DMR 91;N. America/DMR 93"
check "  a number already there: refused" "$(run "$APP # ok 3 1 0 0 ok 2 ok msg")" "Already a contact|"
check "# after a call: the group and the caller heard" "$(C= heard "dmrch:D,446000000,91 t:1000 $APP # list")" ">New contact;Group heard/DMR 91;Caller heard/Priv 3106789;|"
check "  the caller, its name made up, saved with OK" "$(C= heard "dmrch:D,446000000,91 t:1000 $APP # down down ok ok list" | L3)" "$E;>ID 3106789/Priv 3106789;Worldwide/DMR 91"
check "Recent: 0 adds the caller" "$(C= heard "dmrch:D,446000000,91 t:3000 callend t:3000 open:6 0 ok app list" | L3)" "3|$E;>ID 3106789/Priv 3106789;Worldwide/DMR 91"
check "7 changes one: its name kept, a new number" "$(run "$APP $D4 7 ok 9 9 ok ok list" | cut -d';' -f3-7)" "Ana/Priv 3341234;County/P25 100;Fire/NXDN 20;>USA/DMR 99;Worldwide/DMR 91"
check "  its mode and name" "$(run "$APP $D4 7 down down ok ok # # # 2 ok list" | cut -d';' -f3-7)" ">A/P25 3100;Ana/Priv 3341234;County/P25 100;Fire/NXDN 20;Worldwide/DMR 91"
check "  Back at its mode: nothing changed" "$(run "$APP $D4 7 back list" | cut -d';' -f6)" ">USA/DMR 3100"
check "* once: it asks; * again: deleted" "$(run "$APP $D4 * msg list" | cut -d';' -f1,6) $(run "$APP $D4 * * msg list" | cut -d';' -f1,6)" "* again: delete it|$E;>USA/DMR 3100 Deleted|$E;>Worldwide/DMR 91"
check "  the second * after 3 s only asks again" "$(run "$APP $D4 * t:3500 * msg")" "* again: delete it|"
check "  another key between: only asks again" "$(run "$APP $D4 * up down * msg")" "* again: delete it|"
check "  a built-in group: not deleted" "$(run "$APP $D4 down * * msg")" "Built in: it can't be deleted|"
# ---- the cycle: Next contact (17), Previous contact (18), Pick contact (19) on SK1 (setting 54) ----
K="contact:1,330,PR"
N="set:54,17 sk1"
check "Next contact, no list: every DMR contact A-Z (private too), then the channel's own" "$(run "$K dmrch:D,446000000,91 $TX $N $TX sk1 $TX sk1 $TX sk1 $TX")" "|91||3341234p||330||3100||91|"
check "  Previous contact: the other way" "$(run "$K dmrch:D,446000000,91 set:54,18 sk1 $TX sk1 $TX")" "|3100||330|"
check "  with the channel's list: its DMR ones in its order, a P25 one passed over" "$(run "$K clist:Home clmem:1,1,330 clmem:1,2,100 clmem:1,4,3341234 dmrch:D,446000000,91 chclist:1 $N $TX sk1 $TX sk1 $TX")" "|330||3341234p||91|"
check "  a contact deleted is passed over" "$(run "$K clist:Home clmem:1,1,330 clmem:1,1,3100 dmrch:D,446000000,91 chclist:1 $APP $D4 down * * open:-1 $N $TX sk1 $TX")" "|330||91|"
check "  another channel: back to its own, the cycle from the start" "$(run "$K dmrch:D,446000000,91 $N sk1 dmrch:E,446100000,92 $TX sk1 $TX")" "|92||3341234p|"
check "  P25: its contacts, then back" "$(run "$K contact:2,200,State p25ch:P,446100000,300,054 $N $TX sk1 $TX sk1 $TX")" "|100||200||300|"
check "  NXDN" "$(run "modech:N,446200000,2 $N $TX sk1 $TX")" "|20||1|"
check "  the DMR VFO: round to its own group" "$(run "$K vfo:446000000 vfomode:1 $N sk1 sk1 sk1 $TX")" "|91|"
check "  FM: says so" "$(run "zonech:F,F1,146520000 $N msg")" "Contacts: on DMR, P25 or NXDN|"
check "  an empty list: says so" "$(run "clist:Empty dmrch:D,446000000,91 chclist:1 $N msg")" "No contacts of this modein the channel's list|"
check "  after OK in the app, Next goes on from there" "$(run "$K dmrch:D,446000000,91 $APP $D4 ok set:54,17 sk1 $TX")" "|3100|"
check "Pick contact: the channel's own first, the one in use picked" "$(run "$K dmrch:D,446000000,91 $N set:54,19 sk1 list")" "The channel's own;>Ana/Priv 3341234;PR/DMR 330;USA/DMR 3100;|"
check "  OK uses one" "$(run "$K dmrch:D,446000000,91 set:54,19 sk1 down down ok app $TX")" "home||330|"
check "  OK on the channel's own: back to it" "$(run "$K dmrch:D,446000000,91 $N set:54,19 sk1 up ok $TX")" "|91|"
# ---- Hear only: a channel whose contact list has it plays only that list's groups of its mode ----
L="clist:Home clmem:1,1,3100 clmem:1,2,100 clmem:1,3,20"
check "Hear only, DMR: a group not in the list isn't played; without Hear only it is" "$(heard "$L dmrch:D,446000000,91 chclist:1 t:300 heard clhear:1 dmrch:E,446000000,91 chclist:1 t:300 heard")" "heard|-|"
check "  DMR: one in the list is" "$(heard "$L clmem:1,1,91 clhear:1 dmrch:D,446000000,91 chclist:1 t:300 heard")" "heard|"
check "  DMR: a private call to you always is" "$(SIM_DMRPRIV=3136001 SIM_FLASH=/nonexistent $sim "myid:3136001 quiet $C $L clhear:1 dmrch:D,446000000,91 chclist:1 t:300 heard" /tmp/contacts_test.rgb565 | tr -d '\n')" "heard|"
check "  DMR: an old receive list still works; a Hear only list wins over it" "$(heard "$L clhear:1 dmrch:D,446000000,91 chrxg:91 t:300 heard chrxg:92 t:300 heard chclist:1 chrxg:91 t:300 heard")" "heard|-|-|"
check "  DMR: the VFO has no list: every group" "$(heard "$L clhear:1 dmrch:D,446000000,91 chclist:1 t:300 heard vfo:446000000 vfomode:1 t:300 heard")" "-|heard|"
check "  P25: 200 isn't, 100 is" "$(heard "$L clhear:1 p25ch:P,446100000,0,054 chclist:1 sel:0,0 p25call:200 heard p25end t:2000 p25call:100 heard")" "-|heard|"
check "  P25 without Hear only: every group" "$(heard "$L p25ch:P,446100000,0,054 chclist:1 sel:0,0 p25call:200 heard")" "heard|"
check "  NXDN: 30 isn't, 20 is" "$(heard "$L clhear:1 modech:N,446200000,2 chclist:1 sel:0,0 nxcall:30 heard nxcall:20 heard")" "-|heard|"
# ---- Contact lists on the radio: Contacts > Contact lists (the row below My IDs and privacy) ----
LS="$APP down ok"			# the lists
MK="$LS ok 4 6 ok"			# a list named "GM" made
check "Contact lists: New list, a name, saved" "$(run "$MK msg list")" "Saved|New list;>GM/0 contacts;|"
check "  no name: not saved" "$(run "$LS ok ok msg")" "Type a name|"
check "  7 renames it" "$(run "$MK 7 # # 2 ok msg list")" "Saved|New list;>A/0 contacts;|"
check "  * once asks, * again deletes it" "$(run "$MK * msg * msg list")" "* again: delete it|Deleted|>New list;|"
check "  Back: to Contacts, on Contact lists" "$(run "$MK back list" | cut -d';' -f1-2)" "My IDs and privacy;>Contact lists/1 list"
check "0 on a contact: no lists yet: says so" "$(run "$APP $D1 0 msg")" "No lists yet:Contact lists, New list|"
check "  else the list to add it to; back on the contact" "$(run "$MK back up $D1 0 list ok msg list" | cut -d';' -f1-4)" ">GM/0 contacts;|Added to the list|My IDs and privacy;Contact lists/1 list;>Ana/Priv 3341234"
check "  again: already in it" "$(run "$MK back up $D1 0 ok 0 ok msg")" "Already in that list|"
IN="$MK back up $D1 0 ok down down 0 ok up up up ok down ok"	# Ana and Fire in GM, GM open
check "In a list: Hear only, then its contacts in order" "$(run "$IN list")" ">Hear only/Off;Ana/Priv 3341234;Fire/NXDN 20;|"
check "  OK on Hear only: on" "$(run "$IN ok list" | cut -d';' -f1)" ">Hear only/On"
check "  # adds one at the end (the ones not in it)" "$(run "$IN # list ok msg list")" ">County/P25 100;USA/DMR 3100;|Added|Hear only/Off;Ana/Priv 3341234;Fire/NXDN 20;>County/P25 100;|"
check "  * twice takes one out" "$(run "$IN down * * msg list")" "Taken out|Hear only/Off;>Fire/NXDN 20;|"
check "  the lists show their size" "$(run "$IN ok back list")" "New list;>GM/2 contacts, hear only;|"
check "Channel editor: Contact list steps through none and the lists; saved" "$(run "$MK clist:Two dmrch:D,446000000,91 open:205 # up p2 list p2 back chcl" | sed 's/.*;>//')" "Contact list/GM;|cl2|"
check "  a list deleted: its channels have none" "$(run "$MK dmrch:D,446000000,91 chclist:1 chcl $LS down * * chcl")" "cl1|cl0|"
check "  Hear only turned on in the app: the channel plays only its groups at once" "$(heard "$MK dmrch:D,446000000,91 chclist:1 t:300 heard $LS down ok ok t:300 heard")" "heard|-|"
[ $fails = 0 ] && echo "contacts: all passed" || { echo "contacts: $fails failed"; exit 1; }
