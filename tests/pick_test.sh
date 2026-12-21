#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# Pick time slot, Pick color code and Pick RAN (key actions 23-25 of the test build; here on SK2 held, x[221]): a list and
# typed digits, a temporary override of the channel in use, gone when another channel is chosen, and * on the home screen.
# Zone AT: AT1 DMR TG 2141 slot 1 colour code 1, AT2 NXDN TG 100, AT3 FM. "tg" prints the talk group / slot, "cc" the colour
# code, "ran" the NXDN RAN in use, "gate" whether the call heard plays. Needs build/sim.
sim=${SIM:-build/sim}; fails=0; n=0
python3 - /tmp/pick_test.bin <<'PY'
import struct, sys
def rec(name, rx, tx, mode, tg, ts, cc):
    r = bytearray(40); r[0:len(name)] = name.encode(); struct.pack_into('<II', r, 14, rx, tx)
    r[26] = 3 if mode else 1; r[27] = mode; r[28] = (cc | (0x10 if ts == 2 else 0)) if mode == 1 else 0
    struct.pack_into('<I', r, 30, tg); return bytes(r)
chs = [('AT1', 438000000, 438000000, 1, 2141, 1, 1), ('AT2', 439000000, 439000000, 2, 100, 1, 0), ('AT3', 146940000, 146940000, 0, 0, 1, 0)]
img = bytearray(b'\xFF' * (48 * 4096))
e = bytearray(24); e[0:2] = b'AT'; struct.pack_into('<HH', e, 16, 0, len(chs))
hdr = bytearray(16); hdr[0:4] = b'WXC1'; struct.pack_into('<HH', hdr, 4, 1, len(chs)); img[0:16] = hdr; img[16:40] = e
for i in range(len(chs)): struct.pack_into('<H', img, 4096 + 2 * i, i); img[3 * 4096 + 40 * i:3 * 4096 + 40 * i + 40] = rec(*chs[i])
open(sys.argv[1], 'wb').write(img)
PY
AT="open:4 down ok ok"
run() { SIM_FLASH=/nonexistent SIM_CODEC=1 SIM_CH=/tmp/pick_test.bin SIM_POKE="v0=0,v1=4,x254=5,x19=1,x221=$2" $sim "quiet $AT t:300 $1" /tmp/pick_test.rgb565 | tr -d '\n'; }
check() { n=$((n+1)); if [ "$2" = "$3" ]; then echo "ok   $1"; else echo "FAIL $1"; echo "  got  $2"; echo "  want $3"; fails=$((fails+1)); fi; }
TS=23; CC=24; RAN=25
check "DMR channel as it is" "$(run "tg cc" $TS)" "2141/1|1|"
check "Pick time slot: the list, Time slot 2 (down, down, OK)" "$(run "hold:sk2 t:300 down down ok t:300 tg" $TS)" "2141/2|"
check "  # puts the channel's own back" "$(run "hold:sk2 t:300 down down ok t:300 hold:sk2 t:300 # t:300 tg" $TS)" "2141/1|"
check "  another channel: gone, and still gone when back" "$(run "hold:sk2 t:300 down down ok t:300 down t:300 up t:300 tg" $TS)" "2141/1|"
check "Pick color code: type 5" "$(run "hold:sk2 t:300 5 ok t:300 cc" $CC)" "5|"
check "  type 12" "$(run "hold:sk2 t:300 1 2 ok t:300 cc" $CC)" "12|"
check "  16 is refused, nothing changes" "$(run "hold:sk2 t:300 1 6 ok t:300 cc" $CC)" "1|"
check "  Back deletes a digit: 1 2 back 3 = 13" "$(run "hold:sk2 t:300 1 2 back 3 ok t:300 cc" $CC)" "13|"
check "  from the list: color code 0 is the first row after the own (down, down, OK)" "$(run "hold:sk2 t:300 down down ok t:300 cc" $CC)" "1|"
check "  the slot is kept when the colour code is picked" "$(run "hold:sk2 t:300 7 ok t:300 tg" $CC)" "2141/1|"
check "Pick color code on an FM channel says why and changes nothing" "$(run "down down t:300 hold:sk2 t:300 5 ok t:300 cc" $CC)" "0|"
check "Pick RAN on a DMR channel: nothing opens, RAN stays" "$(run "hold:sk2 t:300 ran" $RAN)" "1|"
check "Pick RAN: type 12 on the NXDN channel" "$(run "nxch:N1,439000000,100,1 t:300 ran hold:sk2 t:300 1 2 ok t:300 ran" $RAN)" "1|12|"
check "  Pick RAN: from the list, RAN 2 is the third row (down, down, down, OK)" "$(run "nxch:N1,439000000,100,1 t:300 hold:sk2 t:300 down down down ok t:300 ran" $RAN)" "2|"
check "  a call on another RAN is muted, on the picked one it plays" "$(run "nxch:N1,439000000,100,1 t:300 hold:sk2 t:300 1 2 ok t:300 nxcall:12,100 gate nxcall:7,100 gate" $RAN)" "1|0|"
check "  another channel: the RAN is the channel's again" "$(run "nxch:N1,439000000,100,1 t:300 hold:sk2 t:300 1 2 ok t:300 sel:0,0 t:300 sel:0,3 t:300 ran" $RAN)" "1|"
[ $fails = 0 ] && echo "pick: all passed" || { echo "pick: $fails failed"; exit 1; }
