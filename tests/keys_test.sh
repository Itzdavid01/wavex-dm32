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
# ---- P1 / P2 on the home screen ----
check "P1 / P2 as always: squelch" "$(run "$Z p2 msg p1 msg")" "$(run "$Z p2 msg p1 msg")"
check "P1: the key's job (TX power)" "$(run "$Z set:87,9 p1 msg")" "TX power Mid|"
check "P2: Next zone" "$(run "$Z set:88,8 p2 msg")" "Zone C|"
check "P2 held with its own hold job, a quick press with its own short job" "$(run "$Z set:88,8 set:58,17 p2 msg hold:p2 msg")" "Zone C|Zone B|"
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
# x[206] is row 41 (SK2); rows 86 on (after 1.7's KISS row 85) are x[4 + row - 86] (the knob 86: x[4])
check "PC save: SK2 as saved (8, Next zone) works without a power cycle" "$(run "$Z poke:206,8 reapply sk2 msg")" "Zone C|"
check "  the same save not applied yet would still be FM radio" "$(run "$Z poke:206,8 sk2 app")" "$(run "$Z set:41,0 sk2 app")"
check "  the knob row saved as Zone" "$(run "$Z poke:4,1 reapply knob+ msg")" "Zone C|"
check "  a row changed on the radio afterwards keeps the others" "$(run "$Z poke:206,8 reapply set:86,1 sk2 msg knob+ msg")" "Zone C|Zone WaveX|"
# ---- where the rows are kept: the CPS (rowAt) and the radio must agree. Row 86 on: x[4 + row - 86]; SK2 (41): x[206]
dump() { SIM_FLASH=/nonexistent SIM_DUMP="$2" $sim "quiet $1" /tmp/keys_test.rgb565 | tr '\n' ' ' | sed 's/ $//'; }
check "rows kept where the CPS writes them: knob x4, P1 x5, P2 x6, quick menu 1 x7 and 9 x15, SK2 x206" "$(dump "set:86,1 set:87,9 set:88,8 set:89,17 set:97,20 set:41,8" "x4,x5,x6,x7,x15,x206")" "x4=1 x5=9 x6=8 x7=17 x15=20 x206=8"
check "  a new radio: all of them 0 (defaults)" "$(SIM_FLASH=/nonexistent SIM_POKE="v0=0" SIM_DUMP="x4,x5,x6,x7,x8,x9,x10,x11,x12,x13,x14,x15" $sim "quiet t:200" /tmp/keys_test.rgb565 | tr '\n' ' ' | sed 's/ $//')" "x4=0 x5=0 x6=0 x7=0 x8=0 x9=0 x10=0 x11=0 x12=0 x13=0 x14=0 x15=0"
[ $fails = 0 ] && echo "keys: all passed" || { echo "keys: $fails failed"; exit 1; }
