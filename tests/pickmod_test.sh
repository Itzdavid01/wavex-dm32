#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# Next / Previous / Pick contact and Pick time slot / color code / RAN, the whole apps in Rust (src/rust/pick.rs) against their C twin
# (src/pick_app.c, "make PICK=c"): the numbers it reads are ui.h's, and the same keys are run by both, what they print and the
# picture at the end compared. (What the keys do is tests/contactkey_test.sh and tests/pick_test.sh.) Needs build/sim.
sim=${SIM:-build/sim}; twin=build/sim_pickc; fails=0
[ -f build/rust/pc/pick.o ] || { echo "ok   (Pick is built from the C twin: nothing to compare)"; exit 0; }
val() { printf '#include "ui.h"\nint v = (int)(%s);\n' "$1" | gcc -Isrc -S -o - -x c - | sed -n 's/.*\.\(word\|long\)[[:space:]]*\([0-9-]*\).*/\2/p' | head -1; }
n=0; for k in $(sed -n 's/^const \(K_[A-Z0-9_]*\): [a-z0-9_]* = \([0-9]*\);.*/\1=\2/p' src/rust/pick.rs); do
	n=$((n+1)); [ "${k#*=}" = "$(val "${k%%=*}")" ] || { echo "FAIL $k in Rust, $(val "${k%%=*}") in ui.h"; fails=1; }
done; [ $n = 8 ] || { echo "FAIL $n of 8 numbers found"; fails=1; }
u=$(sed -n 's/^#define CH_RXG_N \([0-9]*\).*/\1/p' src/chans.h); r=$(sed -n 's/^const CH_RXG_N: usize = \([0-9]*\);.*/\1/p' src/rust/pick.rs)
[ "$u" = "$r" ] || { echo "FAIL CH_RXG_N: $r in Rust, $u in chans.h"; fails=1; }
make -s -n sim PICK=c EXTRA="$EXTRA" | sed "s|-o build/sim |-o $twin |" | sh 2>/dev/null || { echo "FAIL the simulator doesn't build with the C twin"; exit 1; }
python3 -I - "$sim" "$twin" <<'P' || fails=1
import hashlib, os, struct, subprocess, sys
img = bytearray(b'\xFF' * (48 * 4096))
def rec(name, rx, tx, mode, tg, ts, cc):
    r = bytearray(40); r[0:len(name)] = name.encode(); struct.pack_into('<II', r, 14, rx, tx)
    r[26] = 3 if mode else 1; r[27] = mode; r[28] = (cc | (0x10 if ts == 2 else 0)) if mode == 1 else 0
    struct.pack_into('<I', r, 30, tg); return bytes(r)
chs = [('AT1', 438000000, 438000000, 1, 2141, 1, 1), ('AT2', 439000000, 439000000, 2, 100, 1, 0), ('AT3', 146940000, 146940000, 0, 0, 1, 0)]
e = bytearray(24); e[0:2] = b'AT'; struct.pack_into('<HH', e, 16, 0, len(chs))
hdr = bytearray(16); hdr[0:4] = b'WXC1'; struct.pack_into('<HH', hdr, 4, 1, len(chs)); img[0:16] = hdr; img[16:40] = e
for i in range(len(chs)): struct.pack_into('<H', img, 4096 + 2 * i, i); img[3 * 4096 + 40 * i:3 * 4096 + 40 * i + 40] = rec(*chs[i])
open("/tmp/pickmod_test.bin", "wb").write(img)
def shot(sim, script, env2):
    env = dict(os.environ, SIM_FLASH="/nonexistent", SIM_CODEC="1", **env2)
    p = subprocess.run([sim, "quiet " + script, "/tmp/pickmod_test.rgb"], env=env, stdout=subprocess.PIPE, check=True)
    return p.stdout + open("/tmp/pickmod_test.rgb", "rb").read()
DMR = "myid:3136001 dmrch:Rpt,438000000,3100 "; R = "myid:3136001 rxg:1,Mine,3100/91/9 dmrch:Rpt,438000000,3100,1 "
runs = []
for pre in (DMR, R):
    for k in ["sk1", "sk1 msg sk1 msg", "sk1 sk1 sk1 sk1 sk1", "down down ok", "down ok", "3 1 2 0 ok", "3 1 2 * ok", "5 5 back back down ok", "up ok", "down down down down ok", "9 9 9 9 9 9 9 9 9 ok", "back", "5 down", "down down"]:
        for a in (18, 19, 20):
            runs.append((pre + "set:54,%d sk1 t:200 %s t:200 dst" % (a, k) if a != 20 else pre + "set:54,20 sk1 t:100 %s t:200 dst" % k, {}))
runs += [("p25ch:P,446000000,100,0 tgname:2,100,Site tgname:2,200,County set:54,%d sk1 t:100 %s msg" % (a, k), {}) for a in (18, 19, 20) for k in ("sk1", "down ok", "7 7 7 7 7 7 ok")]
runs += [("vfo:146520000 set:54,%d sk1 msg sk1 t:300 down ok" % a, {}) for a in (18, 19, 20)]
AT = "open:4 down ok ok"
for w in (23, 24, 25):
    env = {"SIM_CH": "/tmp/pickmod_test.bin", "SIM_POKE": "v0=0,v1=4,x254=5,w24=1,x221=%d" % w}
    for k in ["", "down down ok", "down", "1 2 ok", "1 6 ok", "5 ok", "1 2 back 3 ok", "up up", "# ", "down down down ok", "7 ok", "back", "* ", "nxch:N1,439000000,100,1 t:300 hold:sk2 t:300 1 2 ok", "nxch:N1,439000000,100,1 t:300 hold:sk2 t:300 down down down ok"]:
        for pre in ("hold:sk2 t:300 ", "down down t:300 hold:sk2 t:300 ", ""):
            runs.append((AT + " t:300 " + pre + k + " t:300 tg cc ran", env))
bad = 0; seen = set()
for sc, e in runs:
    a, b = shot(sys.argv[1], sc, e), shot(sys.argv[2], sc, e); seen.add(hashlib.md5(a).hexdigest())
    if a != b: bad += 1; print("DIFF", sc, e)
ok = not bad and len(seen) >= 40
print(("ok   " if ok else "FAIL ") + "Pick contact and Pick slot / color / RAN in Rust and in C: %d runs (%d different results), %d differ" % (len(runs), len(seen), bad))
sys.exit(0 if ok else 1)
P
rm -f $twin; exit $fails
