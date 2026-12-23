#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# WaveX Custom: our 1.6 data moved onto 1.7 once, at the first start (migrate17.inc; needs build/sim).
# The channel area is made here as our 1.6 builds left it: zone Z with an FM channel, a P25 channel with our NAC 054
# in bytes 35-36 (byte 28 bit 7 clear), a P25 channel without a NAC, a DMR channel with bytes 35-36 used (its own ID)
# and a P25 channel already written by 1.7 (bit 7 set, RX NAC 123). SIM_TGN: our private contacts (kind 4) and a
# DMR talk group name. SIM_POKE: the key rows (x219 SK1 key, x220 SK1 hold, x221 SK2 hold, x222 P1 hold, x223 P2 hold)
# as 1.6 numbered them (16 Prev zone, 17-19 Next / Previous / Pick contact). "mig17" prints what this start moved
# (1 channels, 2 contacts, 4 keys), "ctof:<id>" a contact ("p" private), "tgnof:<kind>,<n>" a name, "nacnow" the NAC
# sent, "gate" whether a call heard plays.
sim=${SIM:-build/sim}; fails=0; IMG=/tmp/migrate17_test.bin
check() { if [ "$2" = "$3" ]; then echo "ok   $1"; else echo "FAIL $1: got $2, want $3"; fails=$((fails+1)); fi; }
python3 - "$IMG" <<'PY'
import struct, sys
def rec(name, rx, digital, b28=1, b35=b'', b22=None):
    r = bytearray(40); r[0:len(name)] = name.encode(); struct.pack_into('<II', r, 14, rx, rx); r[26] = 3; r[27] = digital; r[28] = b28
    struct.pack_into('<I', r, 30, 100); r[35:35 + len(b35)] = b35
    if b22: r[22:26] = b22
    return bytes(r)
recs = [rec('FM', 146520000, 0, 0), rec('P25 NAC', 446000000, 3, 1, b'\x54\x00'), rec('P25 none', 446100000, 3, 1),
        rec('DMR', 438000000, 1, 1, b'\x22\xd9\x2f'), rec('P25 new', 446200000, 3, 0x81, b'', struct.pack('<HH', 0x8123, 0))]
img = bytearray(b'\xFF' * (48 * 4096))
e = bytearray(24); e[0:1] = b'Z'; struct.pack_into('<HH', e, 16, 0, len(recs))
hdr = bytearray(16); hdr[0:4] = b'WXC1'; struct.pack_into('<HH', hdr, 4, 1, len(recs)); img[0:16] = hdr; img[16:40] = e
for i in range(len(recs)): struct.pack_into('<H', img, 4096 + 2 * i, i)
for i, r in enumerate(recs): img[3 * 4096 + 40 * i:3 * 4096 + 40 * i + 40] = r
open(sys.argv[1], 'wb').write(img)
PY
TGN="4:3136002=Bob,4:3136003=Carol,1:7000=Club"
KEYS="v0=0,x254=3,x219=18,x220=16,x221=19,x222=5,x223=17"
run() { SIM_FLASH=/nonexistent SIM_CH=$IMG SIM_TGN="$TGN" SIM_POKE="$1" SIM_DUMP="$3" $sim "quiet myid:3136001 $2" /tmp/migrate17_test.rgb565 | tr '\n' ' ' | sed 's/ $//'; }
check "from 1.6: channels, contacts and keys move" "$(run "$KEYS" "mig17")" "7|"
check "  the P25 NAC is sent; a call on another NAC plays (RX Any)" "$(run "$KEYS" "sel:0,1 t:100 nacnow p25call:100,2A5 t:200 gate")" "054|1|"
check "  PTT sends it" "$(run "$KEYS" "sel:0,1 t:100 PTT t:100 p25tx PTTUP")" "100 054|"
check "  a P25 channel without one: the radio's NAC" "$(run "$KEYS" "sel:0,2 t:100 nacnow")" "293|"
check "  one written by 1.7 keeps its own (RX 123)" "$(run "$KEYS" "sel:0,4 t:100 nacnow")" "123|"
check "  a DMR channel is left as it was" "$(run "$KEYS" "sel:0,3 t:100 who dst")" "DMR|100|"
check "  the private contacts are in Contacts, out of the names; a DMR name stays" \
	"$(run "$KEYS" "ctof:3136002 ctof:3136003 tgnof:4,3136002 tgnof:4,3136003 tgnof:1,7000 ctof:91")" "Bob p|Carol p|-|-|Club|Worldwide|"
check "  key choices from Prev zone on move one place, the rest stay; done once (w24)" \
	"$(run "$KEYS" "" "x219,x220,x221,x222,x223,w24")" "x219=19 x220=17 x221=20 x222=5 x223=18 w24=1"
check "  the keys work: SK1 Previous contact (18 in 1.6, 19 now): the last of 16 (14 built in, Bob, Carol)" "$(run "$KEYS" "dmrch:Rpt,438000000,3100 sk1 msg")" "16/16 Worldwide TG 91|"
check "  test build: SK2, P1 / P2 short and the quick menu slots move too (20 Quick menu, 21 Do nothing in 1.6)" \
	"$(run "$KEYS,x206=20,w13=21,w14=3,w15=17,w23=19" "" "x206,w13,w14,w15,w23")" "x206=21 w13=22 w14=3 w15=18 w23=20"
check "moved before (w24): nothing again" "$(run "$KEYS,w24=1" "mig17 sel:0,1 t:100 nacnow ctof:3136002 tgnof:4,3136002" "x220")" "0|293|-|Bob|x220=16"
R=$(SIM_CT_SEEDED=1 run "$KEYS" "mig17 sel:0,1 t:100 nacnow tgnof:4,3136002" "x220,w24")
check "a radio that has run 1.7 (Contacts marked): dPMR names and keys stay" "$R" "0|293|Bob|x220=16 w24=1"
check "a new radio: SK2 hold stays Quick settings" "$(SIM_FLASH=/nonexistent SIM_DUMP=x221,w24 $sim "quiet mig17" /tmp/migrate17_test.rgb565 | tr '\n' ' ' | sed 's/ $//')" "0|x221=16 w24=1"
echo "$fails failed"; [ $fails = 0 ]
