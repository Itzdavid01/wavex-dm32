#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# Next contact, Previous contact and Pick contact on a key (cycle.inc; needs build/sim). Setting 54 is the SK1 key's
# action: 18 Next, 19 Previous, 20 Pick. Without a receive list a DMR channel goes through your contacts (1.7 puts the
# built-in talk groups there: 14, Asia-Pacific 95 first, Cluster 2 next, USA bridge 31000 and Worldwide 91 last), P25
# through the P25 talk groups named; with one, its talk groups first, then those; past the last, the channel's own again.
# "dst" prints what PTT talks to now, "p25tx" what the last P25 over was sent with.
sim=${SIM:-build/sim}; fails=0
run() { SIM_FLASH=/nonexistent $sim "quiet myid:3136001 $1" /tmp/contactkey_test.rgb565 | tr '\n' ' ' | sed 's/ $//'; }
check() { if [ "$2" = "$3" ]; then echo "ok   $1"; else echo "FAIL $1: got $2, want $3"; fails=$((fails+1)); fi; }
DMR="dmrch:Rpt,438000000,3100"
check "DMR, Next: your contacts in order" "$(run "$DMR dst set:54,18 sk1 msg dst sk1 msg dst")" "3100|1/14 Asia-Pacific TG 95|95|2/14 Cluster TG 2|2|"
check "  Previous from the channel's own: the last one" "$(run "$DMR set:54,19 sk1 msg dst sk1 msg")" "14/14 Worldwide TG 91|91|13/14 USA bridge TG 31000|"
check "  another channel: its own; back again: the first one's own" "$(run "$DMR dmrch:Other,438100000,9 set:54,18 sk1 dst down t:100 who dst up t:100 who dst")" "95|Rpt|3100|Other|9|"
R="rxg:1,Mine,3100/91/9 dmrch:Rpt,438000000,3100,1"
check "a receive list: its talk groups first, then your contacts (3100 and 91 once only)" "$(run "$R set:54,18 sk1 msg sk1 msg sk1 msg sk1 msg dst")" "1/14 USA TG 3100|2/14 Worldwide TG 91|3/14 Local TG 9|4/14 Asia-Pacific TG 95|95|"
check "  Previous from the channel's own: the last contact" "$(run "$R set:54,19 sk1 msg dst")" "14/14 USA bridge TG 31000|31000|"
check "  Pick contact: the list's groups, then the contacts" "$(run "$R set:54,20 sk1 down down down down ok msg dst")" "4/14 Asia-Pacific TG 95|95|"
check "P25: the P25 talk groups named, and PTT sends the one chosen" "$(run "tgname:2,100,Site tgname:2,200,County p25ch:P,446000000,100,0 set:54,18 sk1 msg sk1 msg PTT t:100 p25tx PTTUP")" "1/2 Site TG 100|2/2 County TG 200|200 293|"
check "  with a receive list, Previous: its last" "$(run "rxg:1,Mine,3100/91 p25ch:P,446000000,100,0,1 set:54,19 sk1 msg PTT t:100 p25tx PTTUP")" "2/2 Worldwide TG 91|91 293|"
check "  none named: says so" "$(run "p25ch:P,446000000,100,0 set:54,18 sk1 msg dst")" "No contacts of this mode|100|"
check "FM: says where it works" "$(run "vfo:146520000 set:54,18 sk1 msg")" "Contacts: on DMR, P25, NXDN or dPMR|"
check "Pick contact: the list, OK talks to the one picked" "$(run "$DMR set:54,20 sk1 down down ok msg dst")" "2/14 Cluster TG 2|2|"
check "  its first row is the channel's own" "$(run "$DMR set:54,18 sk1 set:54,20 sk1 up ok msg dst")" "The channel's own TG 3100|3100|"
# test build: a number typed in Pick contact
check "Pick contact, typed: a talk group" "$(run "$DMR set:54,20 sk1 3 1 2 0 ok msg dst")" "Typed TG 3120|3120|"
check "  * makes it a private call" "$(run "$DMR set:54,20 sk1 3 1 2 * ok msg dst")" "Typed ID 312|p312|"
check "  P25 above 65535: refused, the channel's own stays" "$(run "p25ch:P,446000000,100,0 tgname:2,5,X set:54,20 sk1 7 7 7 7 7 7 ok msg dst")" "Talk group 1-65535|100|"
check "  Back deletes the digits, then the list again" "$(run "$DMR set:54,20 sk1 5 5 back back down ok msg dst")" "1/14 Asia-Pacific TG 95|95|"
echo "$fails failed"; [ $fails = 0 ]
