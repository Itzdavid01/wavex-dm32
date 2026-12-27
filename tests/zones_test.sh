#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# Channels and Zones, the whole apps in Rust (src/rust/zones.rs) against their C twin (src/zones_app.c, "make ZONES=c"): the numbers it
# reads are ui.h's, and the same keys are run by both, what they print and the picture at the end compared. (What the keys do is
# the other tests'.) Needs build/sim.
sim=${SIM:-build/sim}; twin=build/sim_zonesc; fails=0
[ -f build/rust/pc/zones.o ] || { echo "ok   (Zones is built from the C twin: nothing to compare)"; exit 0; }
val() { printf '#include "ui.h"\nint v = (int)(%s);\n' "$1" | gcc -Isrc -S -o - -x c - | sed -n 's/.*\.\(word\|long\)[[:space:]]*\([0-9-]*\).*/\2/p' | head -1; }
n=0; for k in $(sed -n 's/^const \(K_[A-Z0-9_]*\): [a-z0-9_]* = \([0-9]*\);.*/\1=\2/p' src/rust/zones.rs); do
	n=$((n+1)); [ "${k#*=}" = "$(val "${k%%=*}")" ] || { echo "FAIL $k in Rust, $(val "${k%%=*}") in ui.h"; fails=1; }
done; [ $n = 17 ] || { echo "FAIL $n of 17 numbers found"; fails=1; }
for d in ZONE_MEM ZONE_RPT; do
	u=$(sed -n "s/^#define $d \([0-9]*\).*/\1/p" src/radio.h); r=$(sed -n "s/^const $d: c_int = \([0-9]*\);.*/\1/p" src/rust/zones.rs)
	[ "$u" = "$r" ] || { echo "FAIL $d: $r in Rust, $u in radio.h"; fails=1; }
done
u=$(printf '#include "icons.h"\nint v = (int)(IC_CHANNELS);\n' | gcc -Isrc -S -o - -x c - | sed -n 's/.*\.\(word\|long\)[[:space:]]*\([0-9-]*\).*/\2/p' | head -1); r=$(sed -n 's/^const IC_CHANNELS: c_int = \([0-9]*\);.*/\1/p' src/rust/zones.rs)
[ "$u" = "$r" ] || { echo "FAIL IC_CHANNELS: $r in Rust, $u"; fails=1; }
make -s -n sim ZONES=c EXTRA="$EXTRA" | sed "s|-o build/sim |-o $twin |" | sh 2>/dev/null || { echo "FAIL the simulator doesn't build with the C twin"; exit 1; }
python3 -I - "$sim" "$twin" <<'P' || fails=1
import hashlib, os, struct, subprocess, sys
def rec(name, rx, tx, mode, tg, ts, cc):
    r = bytearray(40); r[0:len(name)] = name.encode(); struct.pack_into('<II', r, 14, rx, tx)
    r[26] = 3 if mode else 1; r[27] = mode; r[28] = (cc | (0x10 if ts == 2 else 0)) if mode == 1 else 0
    struct.pack_into('<I', r, 30, tg); return bytes(r)
chs = [('AT1', 438000000, 438000000, 1, 2141, 1, 1), ('AT2', 439000000, 439000000, 2, 100, 1, 0), ('AT3', 146940000, 146940000, 0, 0, 1, 0), ('A LONGER NAME HERE', 147000000, 147600000, 3, 7, 1, 0)]
img = bytearray(b'\xFF' * (48 * 4096))
e = bytearray(24); e[0:2] = b'AT'; struct.pack_into('<HH', e, 16, 0, len(chs))
hdr = bytearray(16); hdr[0:4] = b'WXC1'; struct.pack_into('<HH', hdr, 4, 1, len(chs)); img[0:16] = hdr; img[16:40] = e
for i in range(len(chs)): struct.pack_into('<H', img, 4096 + 2 * i, i); img[3 * 4096 + 40 * i:3 * 4096 + 40 * i + 40] = rec(*chs[i])
open("/tmp/zones_test.bin", "wb").write(img)
def shot(sim, script, env2):
    env = dict(os.environ, SIM_FLASH="/nonexistent", SIM_CODEC="1", SIM_CH="/tmp/zones_test.bin", **env2)
    p = subprocess.run([sim, "quiet " + script, "/tmp/zones_test.rgb"], env=env, stdout=subprocess.PIPE, check=True)
    return p.stdout + open("/tmp/zones_test.rgb", "rb").read()
runs = []
zk = ["", "down", "down down", "up", "ok", "down ok", "down down ok", "0", "down 0", "0 0", "#", "*", "* *", "down *", "down * *", "7", "down down 7", "7 2 2 2 #", "7 2 3 ok", "7 back", "5", "down down 5", "p1", "t:500", "down down down down down down", "up up up", "ok back", "ok p2", "ok p1 p1 p1", "ok 1"]
ck = ["", "down", "up", "ok", "1", "3", "9", "7", "7 7", "4", "4 4", "5", "#", "*", "* *", "t:2500 *", "* t:500 *", "2", "8", "down 2", "down 8", "down down 8", "down down down 8", "down 8 down 8", "0", "p1", "p2", "p2 p2 p2", "back", "back back", "down down down down down down down down 9", "9 3"]
for k in zk: runs.append(("open:204 " + k, {}))
for k in ck: runs.append(("sel:3,0 open:205 " + k, {}))
for k in ck: runs.append(("sel:0,0 open:205 " + k, {}))
for k in ck: runs.append(("sel:1,0 open:205 " + k, {}))
for k in ["#", "# 2 2 2", "# 2 2 2 ok", "# 2 3 4 5 6 7 8 9 #", "# 0 back", "# 5 5 t:1500 5 ok", "# ok", "# back", "# 2 back back", "8"]: runs.append(("sel:1,0 open:205 " + k, {}))
bad = 0; seen = set()
for sc, e in runs:
    a, b = shot(sys.argv[1], sc, e), shot(sys.argv[2], sc, e); seen.add(hashlib.md5(a).hexdigest())
    if a != b: bad += 1; print("DIFF", sc, e)
ok = not bad and len(seen) >= 40
print(("ok   " if ok else "FAIL ") + "Channels and Zones in Rust and in C: %d runs (%d different results), %d differ" % (len(runs), len(seen), bad))
sys.exit(0 if ok else 1)
P
rm -f $twin; exit $fails
