#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# The Contacts app (needs build/sim): My IDs and privacy, your contacts A-Z with their mode, the built-in DMR groups you
# don't have as contacts; OK calls one in its own mode, in place of the channel's until you change channel. "contact"
# adds one (kind 1 DMR, 2 P25, 3 NXDN, 4 DMR private), "list" prints the rows shown, "gwtx" the TG last sent ("p": private).
sim=${SIM:-build/sim}; fails=0
run() { SIM_FLASH=/nonexistent $sim "myid:3136001 codec quiet $C $1" /tmp/contacts_test.rgb565 | tr -d '\n'; }
check() { if [ "$2" = "$3" ]; then echo "ok   $1"; else echo "FAIL $1: got $2, want $3"; fails=$((fails+1)); fi; }
C="contact:1,3100,USA contact:4,3341234,Ana contact:2,100,County contact:3,20,Fire"
TX="PTT t:100 gwtx PTTUP t:100"
APP="open:3"
D1="down"; D2="down down"; D3="down down down"; D4="down down down down"
B="Worldwide/DMR 91;N. America/DMR 93;Europe/DMR 92;Asia-Pacific/DMR 95;Regional/DMR 8;Local/DMR 9;Cluster/DMR 2;TAC 310/DMR 310;TAC 311/DMR 311;New England/DMR 3181;Parrot/DMR 9990;Echo/DMR 9998;USA bridge/DMR 31000;"

# ---- what it shows ----
check "no contacts: My IDs, then the built-in groups" "$(C= run "$APP list")" ">My IDs and privacy;Worldwide/DMR 91;N. America/DMR 93;USA/DMR 3100;Europe/DMR 92;Asia-Pacific/DMR 95;Regional/DMR 8;Local/DMR 9;Cluster/DMR 2;TAC 310/DMR 310;TAC 311/DMR 311;New England/DMR 3181;Parrot/DMR 9990;Echo/DMR 9998;USA bridge/DMR 31000;|"
check "yours A-Z with their mode; a built-in you have (3100) only once" "$(run "$APP list")" ">My IDs and privacy;Ana/Priv 3341234;County/P25 100;Fire/NXDN 20;USA/DMR 3100;$B|"
check "  names A-Z whatever their case" "$(C="contact:1,5,beta contact:1,6,Alpha contact:1,7,CHARLIE" run "$APP list" | cut -d';' -f2-4)" "Alpha/DMR 6;beta/DMR 5;CHARLIE/DMR 7"
check "My IDs and privacy opens the nine rows; Back comes back" "$(run "$APP ok list back list" | cut -d'|' -f1 | cut -d';' -f1,9) $(run "$APP ok back list" | cut -d';' -f1)" ">My DMR ID/3136001;Encrypt my TX/Off >My IDs and privacy"
check "  an ID is still typed there" "$(run "$APP ok ok 1 2 3 ok list" | cut -d';' -f1)" ">My DMR ID/123"

# ---- OK by mode ----
check "DMR group on a DMR channel: sent there, until another channel" "$(run "dmrch:D,446000000,91 $APP $D4 ok msg app $TX dmrch:E,446100000,92 $TX")" "Talk group on this channel(until you change channel)|home||3100||92|"
check "DMR private on a DMR channel: a private call" "$(run "dmrch:D,446000000,91 $APP $D1 ok msg $TX")" "Private call on this channel(until you change channel)||3341234p|"
check "DMR group off DMR: the DMR VFO with it" "$(run "zonech:F,F1,146520000 $APP $D4 ok who $TX")" "VFO||3100|"
check "DMR private off DMR: the DMR VFO, a private call" "$(run "zonech:F,F1,146520000 $APP $D1 ok who msg $TX")" "VFO|Private call on the DMR VFOPTT to talk||3341234p|"
check "a built-in group, as before" "$(run "dmrch:D,446000000,91 $APP $D4 down ok $TX")" "|91|"
check "P25 on a P25 channel: its temporary talk group" "$(run "p25ch:P,446100000,300,054 $APP $D2 ok msg $TX p25ch:Q,446200000,400,054 $TX")" "Talk group on this channel(until you change channel)||100||400|"
check "P25 on a P25 channel without its own: the radio's, saved" "$(run "p25ch:P,446100000,0,054 $APP $D2 ok msg $TX")" "Talk group set||100|"
check "P25 elsewhere: refused, stays in Contacts" "$(run "dmrch:D,446000000,91 $APP $D2 ok msg app")" "Go to a P25 channel first|3|"
check "NXDN on a NXDN channel: sent until another channel" "$(run "modech:N,446200000,2 $TX $APP $D3 ok msg $TX modech:N2,446300000,2 $TX")" "|1|Talk group on this channel(until you change channel)||20||1|"
check "  on NXDN 9600 too" "$(run "modech:N,446200000,4 $APP $D3 ok $TX")" "|20|"
check "NXDN elsewhere: refused" "$(run "dmrch:D,446000000,91 $APP $D3 ok msg")" "Go to a NXDN channel first|"
[ $fails = 0 ] && echo "contacts: all passed" || { echo "contacts: $fails failed"; exit 1; }
