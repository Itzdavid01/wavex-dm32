#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# The test build's key settings (needs build/sim): the channel knob turns channels or zones (setting 85), P1 / P2 pressed on
# the home screen do a key action (86, 87), SK2 takes every choice SK1 does (41), the Quick menu (key action 20; its nine
# slots 88-96) and Pick contact taking a typed number (key action 19). "knob+" / "knob-" is a click of the knob.
sim=${SIM:-build/sim}; fails=0
run() { SIM_FLASH=/nonexistent $sim "myid:3136001 codec quiet $1" /tmp/keys_test.rgb565 | tr -d '\n'; }
check() { if [ "$2" = "$3" ]; then echo "ok   $1"; else echo "FAIL $1: got $2, want $3"; fails=$((fails+1)); fi; }
Z="zonech:A,A1,146500000 zonech:A,A2,146510000 zonech:B,B1,146600000 zonech:C,C1,146700000 sel:1,0"
ZA="zonech:A,A1,146500000 zonech:A,A2,146510000 zonech:B,B1,146600000 zonech:C,C1,146700000 sel:0,0"	# (sel:1,0 is zone B, sel:0,0 zone A's first channel)
# ---- the knob ----
check "knob: channels as always" "$(run "$ZA knob+ who knob- who")" "A2|A1|"
check "knob on zones: the next zone, the previous one" "$(run "$Z set:85,1 knob+ msg knob- msg knob- msg")" "Zone C|Zone B|Zone A|"
check "  the keys Up / Down still step channels" "$(run "$ZA set:85,1 up who down who")" "A2|A1|"
check "  on the VFO the knob still tunes it" "$(run "$Z set:85,1 vfo:146520000 knob+ hz")" "$(run "$Z vfo:146520000 up hz")"
# ---- 0 + knob: always the zones (HK6B-RadioFoundry-DM32 issue #2), whatever "Knob turns" says ----
check "0 + knob with the knob on channels: the next zone, the previous one" "$(run "$Z 0knob+ msg 0knob- msg 0knob- msg")" "Zone C|Zone B|Zone A|"
check "  with the knob on zones too" "$(run "$Z set:85,1 0knob+ msg 0knob- msg 0knob- msg")" "Zone C|Zone B|Zone A|"
check "  the 0 it typed is gone: the knob alone steps channels again" "$(run "$ZA 0knob+ msg 0knob- msg knob+ who")" "Zone B|Zone A|A2|"
check "  on the VFO no zone changes (the 0 starts a typed frequency there, as before)" "$(run "$Z vfo:146520000 0knob+ msg hz")" "|146520000|"
check "  the knob alone with the setting on channels: channels, as before" "$(run "$ZA knob+ who")" "A2|"
# ---- P1 / P2 on the home screen ----
check "P1 / P2 as always: squelch" "$(run "$Z p2 msg p1 msg")" "$(run "$Z p2 msg p1 msg")"
check "P1: the key's job (TX power)" "$(run "$Z set:86,9 p1 msg")" "TX power Mid|"
check "P2: Next zone" "$(run "$Z set:87,8 p2 msg")" "Zone C|"
check "P2 held with its own hold job, a quick press with its own short job" "$(run "$Z set:87,8 set:58,16 p2 msg hold:p2 msg")" "Zone C|Zone B|"
# ---- Do nothing (key action 21): the key is taken, nothing happens. Zone B's channel is "B1"; Next zone (8) is the control ----
check "Do nothing: the controls first, Next zone moves (P1, P2, SK1, SK2)" "$(run "$Z set:86,8 p1 who")$(run "$Z set:87,8 p2 who")$(run "$Z set:54,8 sk1 who")$(run "$Z set:41,8 sk2 who")" "C1|C1|C1|C1|"
check "  P1 key" "$(run "$Z set:86,21 p1 who")" "B1|"
check "  P2 key" "$(run "$Z set:87,21 p2 who")" "B1|"
check "  SK1 key" "$(run "$Z set:54,21 sk1 who")" "B1|"
check "  SK2 key" "$(run "$Z set:41,21 sk2 who")" "B1|"
check "  the held jobs: SK1, SK2, P1, P2 (the controls move, Do nothing stays)" "$(run "$Z set:55,8 hold:sk1 who")$(run "$Z set:56,8 hold:sk2 who")$(run "$Z set:57,8 hold:p1 who")$(run "$Z set:58,8 hold:p2 who")" "C1|C1|C1|C1|"
check "  the same held jobs with Do nothing" "$(run "$Z set:55,21 hold:sk1 who")$(run "$Z set:56,21 hold:sk2 who")$(run "$Z set:57,21 hold:p1 who")$(run "$Z set:58,21 hold:p2 who")" "B1|B1|B1|B1|"
check "  a held key with Do nothing leaves its short press alone" "$(run "$Z set:87,8 set:58,21 p2 who hold:p2 who")" "C1|C1|"
# ---- SK2 ----
check "SK2 as before: 2 is Monitor" "$(run "$Z set:41,2 sk2 msg")" "Monitor on|"
check "SK2: Next zone (8)" "$(run "$Z set:41,8 sk2 msg")" "Zone C|"
check "SK2: Prev zone (16)" "$(run "$Z set:41,16 sk2 msg")" "Zone A|"
check "SK2: TX power (9)" "$(run "$Z set:41,9 sk2 msg")" "TX power Mid|"
# ---- the quick menu ----
check "Quick menu on SK1: opens its app (not the home screen)" "$(run "$Z set:54,20 sk1 app" | grep -c "^home")" "0"
check "  key 6 is Next zone, as it comes" "$(run "$Z set:54,20 sk1 6 msg app")" "Zone C|home|"
check "  a slot of your own: key 1 as Prev zone" "$(run "$Z set:88,16 set:54,20 sk1 1 msg")" "Zone A|"
check "  OK runs the one picked: down, down, ok = key 4 (Dual watch)" "$(run "$Z set:54,20 sk1 down ok msg")" "Dual watch on|"
check "  Back closes it" "$(run "$Z set:54,20 sk1 back app")" "home|"
check "  the same on P2 held; key 6 inside" "$(run "$Z set:58,20 hold:p2 6 msg")" "Zone C|"
# ---- Pick contact: a number typed ----
K="contact:1,3100,USA dmrch:D,446000000,91 set:54,19"
check "Pick contact: type 1234, OK: that group, until another channel" "$(run "$K sk1 1 2 3 4 ok tg")" "1234/1|"
check "  Back deletes a digit" "$(run "$K sk1 1 2 3 4 back 5 ok tg")" "1235/1|"
check "  * turns it into a private call" "$(run "$K sk1 5 5 * ok msg")" "Calling ID 55|"
check "  Up goes back to the list (typing dropped; it wraps to the last contact)" "$(run "$K sk1 1 2 up ok tg")" "3100/1|"
check "  0 is not a number" "$(run "$K sk1 0 ok tg")" "91/1|"
# ---- the PC saved settings: used at once ----
# x[206] is row 41 (SK2); rows 85 on are x[4 + row - 85] (the knob 85: x[4])
check "PC save: SK2 as saved (8, Next zone) works without a power cycle" "$(run "$Z poke:206,8 reapply sk2 msg")" "Zone C|"
check "  the same save not applied yet would still be FM radio" "$(run "$Z poke:206,8 sk2 app")" "$(run "$Z set:41,0 sk2 app")"
check "  the knob row saved as Zone" "$(run "$Z poke:4,1 reapply knob+ msg")" "Zone C|"
check "  a row changed on the radio afterwards keeps the others" "$(run "$Z poke:206,8 reapply set:85,1 sk2 msg knob+ msg")" "Zone C|Zone WaveX|"
# ---- where the rows are kept: the CPS (rowAt) and the radio must agree. Row 85 on: x[4 + row - 85]; SK2 (41): x[206]
dump() { SIM_FLASH=/nonexistent SIM_DUMP="$2" $sim "quiet $1" /tmp/keys_test.rgb565 | tr '\n' ' ' | sed 's/ $//'; }
check "rows kept where the CPS writes them: knob x4, P1 x5, P2 x6, quick menu 1 x7 and 9 x15, SK2 x206" "$(dump "set:85,1 set:86,9 set:87,8 set:88,16 set:96,19 set:41,8" "x4,x5,x6,x7,x15,x206")" "x4=1 x5=9 x6=8 x7=16 x15=19 x206=8"
check "  a new radio: all of them 0 (defaults)" "$(SIM_FLASH=/nonexistent SIM_POKE="v0=0" SIM_DUMP="x4,x5,x6,x7,x8,x9,x10,x11,x12,x13,x14,x15" $sim "quiet t:200" /tmp/keys_test.rgb565 | tr '\n' ' ' | sed 's/ $//')" "x4=0 x5=0 x6=0 x7=0 x8=0 x9=0 x10=0 x11=0 x12=0 x13=0 x14=0 x15=0"
[ $fails = 0 ] && echo "keys: all passed" || { echo "keys: $fails failed"; exit 1; }
