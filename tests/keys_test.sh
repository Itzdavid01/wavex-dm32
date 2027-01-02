#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# The test build's key settings (needs build/sim): the channel knob turns channels or zones (setting 86), P1 / P2 pressed on
# the home screen do a key action (87, 88), SK2 takes every choice SK1 does (41), and the Quick menu (key action 21; its nine
# slots 89-97). 1.7 put Quick settings at 16, so Prev zone is 17. "knob+" / "knob-" is a click of the knob.
sim=${SIM:-build/sim}; fails=0
run() { SIM_FLASH=/nonexistent $sim "myid:3136001 codec quiet $1" /tmp/keys_test.rgb565 | tr -d '\n'; }
check() { if [ "$2" = "$3" ]; then echo "ok   $1"; else echo "FAIL $1: got $2, want $3"; fails=$((fails+1)); fi; }
Z="zonech:A,A1,146500000 zonech:A,A2,146510000 zonech:B,B1,146600000 zonech:C,C1,146700000 sel:1,0"
ZA="zonech:A,A1,146500000 zonech:A,A2,146510000 zonech:B,B1,146600000 zonech:C,C1,146700000 sel:0,0"	# (sel:1,0 is zone B, sel:0,0 zone A's first channel)
# ---- the knob ----
check "knob: channels as always" "$(run "$ZA knob+ who knob- who")" "A2|A1|"
check "knob on zones: the next zone, the previous one" "$(run "$Z set:86,1 knob+ msg knob- msg knob- msg")" "Zone C|Zone B|Zone A|"
check "  the keys Up / Down still step channels" "$(run "$ZA set:86,1 up who down who")" "A2|A1|"
check "  on the VFO the knob still tunes it" "$(run "$Z set:86,1 vfo:146520000 knob+ hz")" "$(run "$Z vfo:146520000 up hz")"
# ---- 0 + knob: always the zones (HK6B-RadioFoundry-DM32 issue #2), whatever "Knob turns" says ----
check "0 + knob with the knob on channels: the next zone, the previous one" "$(run "$Z 0knob+ msg 0knob- msg 0knob- msg")" "Zone C|Zone B|Zone A|"
check "  with the knob on zones too" "$(run "$Z set:86,1 0knob+ msg 0knob- msg 0knob- msg")" "Zone C|Zone B|Zone A|"
check "  the 0 it typed is gone: the knob alone steps channels again" "$(run "$ZA 0knob+ msg 0knob- msg knob+ who")" "Zone B|Zone A|A2|"
check "  on the VFO no zone changes (the 0 starts a typed frequency there, as before)" "$(run "$Z vfo:146520000 0knob+ msg hz")" "|146520000|"
check "  the knob alone with the setting on channels: channels, as before" "$(run "$ZA knob+ who")" "A2|"
# ---- P1 / P2 on the home screen ----
check "P1 / P2 as always: squelch" "$(run "$Z p2 msg p1 msg")" "$(run "$Z p2 msg p1 msg")"
check "P1: the key's job (TX power)" "$(run "$Z set:87,9 p1 msg")" "TX power Mid|"
check "P2: Next zone" "$(run "$Z set:88,8 p2 msg")" "Zone C|"
check "P2 held with its own hold job, a quick press with its own short job" "$(run "$Z set:88,8 set:58,17 p2 msg hold:p2 msg")" "Zone C|Zone B|"
# ---- Do nothing (key action 22): the key is taken, nothing happens. Zone B's channel is "B1"; Next zone (8) is the control ----
check "Do nothing: the controls first, Next zone moves (P1, P2, SK1, SK2)" "$(run "$Z set:87,8 p1 who")$(run "$Z set:88,8 p2 who")$(run "$Z set:54,8 sk1 who")$(run "$Z set:41,8 sk2 who")" "C1|C1|C1|C1|"
check "  P1 key" "$(run "$Z set:87,22 p1 who")" "B1|"
check "  P2 key" "$(run "$Z set:88,22 p2 who")" "B1|"
check "  SK1 key" "$(run "$Z set:54,22 sk1 who")" "B1|"
check "  SK2 key" "$(run "$Z set:41,22 sk2 who")" "B1|"
check "  the held jobs: SK1, SK2, P1, P2 (the controls move, Do nothing stays)" "$(run "$Z set:55,8 hold:sk1 who")$(run "$Z set:56,8 hold:sk2 who")$(run "$Z set:57,8 hold:p1 who")$(run "$Z set:58,8 hold:p2 who")" "C1|C1|C1|C1|"
check "  the same held jobs with Do nothing" "$(run "$Z set:55,22 hold:sk1 who")$(run "$Z set:56,22 hold:sk2 who")$(run "$Z set:57,22 hold:p1 who")$(run "$Z set:58,22 hold:p2 who")" "B1|B1|B1|B1|"
check "  a held key with Do nothing leaves its short press alone" "$(run "$Z set:88,8 set:58,22 p2 who hold:p2 who")" "C1|C1|"
# ---- SK2 ----
check "SK2 as before: 2 is Monitor" "$(run "$Z set:41,2 sk2 msg")" "Monitor on|"
check "SK2: Next zone (8)" "$(run "$Z set:41,8 sk2 msg")" "Zone C|"
check "SK2: Prev zone (17)" "$(run "$Z set:41,17 sk2 msg")" "Zone A|"
check "SK2: TX power (9)" "$(run "$Z set:41,9 sk2 msg")" "TX power Mid|"
# ---- the quick menu ----
check "Quick menu on SK1: opens its app (not the home screen)" "$(run "$Z set:54,21 sk1 app" | grep -c "^home")" "0"
check "  key 6 is Next zone, as it comes" "$(run "$Z set:54,21 sk1 6 msg app")" "Zone C|home|"
check "  a slot of your own: key 1 as Prev zone" "$(run "$Z set:89,17 set:54,21 sk1 1 msg")" "Zone A|"
check "  OK runs the one picked: down, down, ok = key 4 (Dual watch)" "$(run "$Z set:54,21 sk1 down ok msg")" "Dual watch on|"
check "  Back closes it" "$(run "$Z set:54,21 sk1 back app")" "home|"
check "  the same on P2 held; key 6 inside" "$(run "$Z set:58,21 hold:p2 6 msg")" "Zone C|"
# (Pick contact taking a typed number: tests/contactkey_test.sh)
# ---- the PC saved settings: used at once ----
# x[206] is row 41 (SK2); rows 86 on (after 1.7's KISS row 85) are x[4 + row - 86] (the knob 86: wxs[12], settings.h; before the move x[4])
check "PC save: SK2 as saved (8, Next zone) works without a power cycle" "$(run "$Z poke:206,8 reapply sk2 msg")" "Zone C|"
check "  the same save not applied yet would still be FM radio" "$(run "$Z poke:206,8 sk2 app")" "$(run "$Z set:41,0 sk2 app")"
check "  the knob row saved as Zone" "$(run "$Z poke:4,1 reapply knob+ msg")" "Zone C|"
check "  a row changed on the radio afterwards keeps the others" "$(run "$Z poke:206,8 reapply set:86,1 sk2 msg knob+ msg")" "Zone C|Zone WaveX|"
# ---- where the rows are kept: the CPS (rowAt) and the radio must agree. Row 86 on: x[4 + row - 86]; SK2 (41): x[206]
dump() { SIM_FLASH=/nonexistent SIM_DUMP="$2" $sim "quiet $1" /tmp/keys_test.rgb565 | tr '\n' ' ' | sed 's/ $//'; }
check "rows kept in the extras block (settings.h): knob w12, P1 w13, P2 w14, quick menu 1 w15 and 9 w23; SK2 x206; x[4..15] shows them (the CPS reads them there)" "$(dump "set:86,1 set:87,9 set:88,8 set:89,17 set:97,20 set:41,8" "w12,w13,w14,w15,w23,x206,x4,x5,x15")" "w12=1 w13=9 w14=8 w15=17 w23=20 x206=8 x4=1 x5=9 x15=20"
# an older CPS writes the knob and key rows at x[4..15]: taken into the extras block and cleared, at power-on and after its save
check "  an older CPS (knob x4, P1 x5, P2 x6, quick menu 1 x7 at x[4..15]): moved to the extras block after its save" "$(run "$Z poke:4,1 poke:5,9 poke:6,8 poke:7,5 reapply knob+ msg")" "Zone C|"
check "  ... and shown again at x[4..7]" "$(SIM_FLASH=/nonexistent SIM_POKE="v0=0,x4=1,x5=9,x6=8,x7=5" SIM_DUMP="w12,w13,w14,w15,x4,x5,x6,x7" $sim "quiet t:200" /tmp/keys_test.rgb565 | tr '\n' ' ' | sed 's/ $//')" "w12=1 w13=9 w14=8 w15=5 x4=1 x5=9 x6=8 x7=5"
check "  a new radio: all of them 0 (defaults)" "$(SIM_FLASH=/nonexistent SIM_POKE="v0=0" SIM_DUMP="w12,w13,w14,w15,w16,w17,w18,w19,w20,w21,w22,w23" $sim "quiet t:200" /tmp/keys_test.rgb565 | tr '\n' ' ' | sed 's/ $//')" "w12=0 w13=0 w14=0 w15=0 w16=0 w17=0 w18=0 w19=0 w20=0 w21=0 w22=0 w23=0"
[ $fails = 0 ] && echo "keys: all passed" || { echo "keys: $fails failed"; exit 1; }
