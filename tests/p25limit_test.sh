#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# The channel editor and a P25 channel's talk group: P25 carries 1-65535 (0: none). A bigger one is refused with a message,
# never lowered. "tg" prints the talk group of the saved channel, "msg" the last message shown.
sim=${SIM:-build/sim}; fails=0
run() { SIM_FLASH=/nonexistent $sim "quiet $1" /tmp/p25limit_test.rgb565 | tr -d '\n'; }
check() { if [ "$2" = "$3" ]; then echo "ok   $1"; else echo "FAIL $1: got $2, want $3"; fails=$((fails+1)); fi; }
TGROW="down down down down down down down"	# from Name
ED="open:205 #"		# the editor on the channel the radio is on
P25="$ED down down down p1 p1 p1 down down down down"	# YSF -> P25, then to the talk group row
READ="sel:0,0 tg"
r=$(run "ysfch:Metro,440100000,100 $P25 6 5 5 3 5 ok back msg $READ"); check "65535 is saved" "$r" "Saved|65535/1|"
r=$(run "ysfch:Metro,440100000,100 $P25 6 5 5 3 6 ok msg back $READ"); check "65536: the message, and the old value kept" "$r" "Talk group 1-65535|100/1|"
r=$(run "ysfch:Metro,440100000,100 $P25 4 2 9 4 9 6 7 3 9 6 ok msg back $READ"); check "4294967396 (100 in 32 bits): refused too" "$r" "Talk group 1-65535|100/1|"
r=$(run "ysfch:Metro,440100000,100 $P25 6 5 5 3 6 down msg back $READ"); check "leaving the row with Down: refused too" "$r" "Talk group 1-65535|100/1|"
BIG="ysfch:Metro,440100000,3100000 $ED down down down p1 p1 p1"	# a YSF channel switched to P25
r=$(run "$BIG back msg $READ"); check "switched to P25 with 3100000: the message, not saved" "$r" "Talk group 1-65535|3100000/1|"
r=$(run "$BIG back 3 1 0 0 ok back msg $READ"); check "  still in the editor, on the talk group: 3100 is saved" "$r" "Saved|3100/1|"
r=$(run "$BIG back 0 ok back msg $READ"); check "  or 0, none" "$r" "Saved|0/1|"
r=$(run "$BIG back * msg $READ"); check "  or * leaves it as it was" "$r" "Not changed|3100000/1|"
NEW="ysfch:Metro,440100000,100 $ED back 5"	# a new channel, a copy of this one
r=$(run "$NEW down down down p1 p1 p1 down down down down 7 0 0 0 0 ok msg back msg sel:0,1 tg"); check "a new channel: refused the same" "$r" "Talk group 1-65535|Saved|100/1|"
DMR="$ED down down down p1 p1 p1 p1 p1 down down down down"
r=$(run "ysfch:Metro,440100000,100 $DMR 3 1 0 0 0 0 0 ok back msg $READ"); check "DMR: 3100000 is saved" "$r" "Saved|3100000/1|"
r=$(run "ysfch:Metro,440100000,100 $DMR 9 9 9 9 9 9 9 9 ok back msg $READ"); check "DMR: lowered to 16777215 as before" "$r" "Saved|16777215/1|"
r=$(run "ysfch:Metro,440100000,20 $ED $TGROW 1 2 0 ok back msg $READ"); check "YSF: the DG-ID lowered to 99 as before" "$r" "Saved|99/1|"
[ $fails = 0 ] && echo "P25 talk group limit: all passed" || { echo "P25 talk group limit: $fails failed"; exit 1; }
