#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# 7 on a contact in Contacts: "Add to which list" (the 16 receive lists), OK puts its number in that list. "rxget:n" prints
# list n as name=tg/tg/. Needs build/sim. Contacts on the DMR page: row 1 is "+ New contact", then the contacts by name.
sim=${SIM:-build/sim}; fails=0; n=0
P="v0=0,v1=4,x254=5"
run() { SIM_FLASH=/nonexistent SIM_CODEC=1 SIM_POKE="$P" $sim "quiet $1" /tmp/contactlist_test.rgb565 | tr -d '\n'; }
check() { n=$((n+1)); if [ "$2" = "$3" ]; then echo "ok   $1"; else echo "FAIL $1"; echo "  got  $2"; echo "  want $3"; fails=$((fails+1)); fi; }
CT="open:203"
JOSE="ok 5 6 6 6 7 7 7 7 3 3 down 2 4 3 1 1 1 1 ok back"
check "no list yet" "$(run "rxget:3")" "=|"
check "7 on a contact, list 3: its number is in list 3" "$(run "$CT $JOSE 7 down down ok rxget:3")" "=2431111/|"
check "  the same contact again: refused, still once" "$(run "$CT $JOSE 7 down down ok 7 down down ok rxget:3")" "=2431111/|"
check "  Back cancels: nothing added" "$(run "$CT $JOSE 7 down down back rxget:3")" "=|"
check "  a built-in talk group (Asia-Pacific 95) into list 1" "$(run "$CT down 7 ok rxget:1")" "=95/|"
check "  added after what is there" "$(run "rxg:1,MINE,5/6 $CT down 7 ok rxget:1")" "MINE=5/6/95/|"
check "  a full list (12) refuses" "$(run "rxg:1,FULL,1/2/3/4/5/6/7/8/9/10/11/12 $CT down 7 ok rxget:1")" "FULL=1/2/3/4/5/6/7/8/9/10/11/12/|"
[ $fails = 0 ] && echo "contactlist: all passed" || { echo "contactlist: $fails failed"; exit 1; }
