#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# Chats' screens, the whole app in Rust (src/rust/chats.rs) against their C twin (src/chats_app.c, "make CHATS=c"): the same keys are drawn by
# both (SSTV waiting, a frequency typed, kept, out of range, erased; the send page; SSDV with no picture, the frequency and speed changed, cleared) and compared pixel for pixel. Needs build/sim.
sim=${SIM:-build/sim}; twin=build/sim_chatsc; fails=0
[ -f build/rust/pc/chats.o ] || { echo "ok   (Picture receive is built from the C twin: nothing to compare)"; exit 0; }
val() { printf '#include "ui.h"\nint v = (int)(%s);\n' "$1" | gcc -Isrc -S -o - -x c - | sed -n 's/.*\.\(word\|long\)[[:space:]]*\([0-9-]*\).*/\2/p' | head -1; }
n=0; for k in $(sed -n 's/^const \(K_[A-Z0-9_]*\): [a-z0-9_]* = \([0-9]*\);.*/\1=\2/p' src/rust/chats.rs); do
	n=$((n+1)); [ "${k#*=}" = "$(val "${k%%=*}")" ] || { echo "FAIL $k in Rust, $(val "${k%%=*}") in ui.h"; fails=1; }
done; [ $n = 0 ] || { echo "FAIL $n of 0 numbers found"; fails=1; }
make -s -n sim CHATS=c EXTRA="$EXTRA -Wno-error=implicit-function-declaration" | sed "s|-o build/sim |-o $twin |" | sh 2>/dev/null || { echo "FAIL the simulator doesn't build with the C twin"; exit 1; }
python3 -I - "$sim" "$twin" <<'P' || fails=1
import hashlib, os, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
def shot(sim, run, tag):
    poke, script = run
    out = "/tmp/chats_test_%s_%d.rgb" % (tag, abs(hash(poke + script)) % 1000000)
    env = dict(os.environ, SIM_FLASH="/nonexistent", SIM_CODEC="1", SIM_POKE=poke)
    p = subprocess.run([sim, "quiet " + script, out], env=env, stdout=subprocess.PIPE, check=True)
    d = p.stdout + open(out, "rb").read(); os.unlink(out); return d
pokes = ["v0=1,d=2321234", "v0=0,d=2321234", "v0=1"]
pre = ["open:250", "dmrtext:1234567 open:250", "dmrtext:1234567 dmrtext:7654321 dmrtext:1234567 open:250", "dmrtext:1234567 dmrtext:7654321 dmrtext:1234567 dmrtext:1234567 dmrtext:1234567 dmrtext:1234567 dmrtext:1234567 dmrtext:1234567 open:250",
       "dmrtext:1234567 open:250 down ok", "dmrtext:1234567 dmrtext:7654321 open:250 down down ok", "dmrtext:1234567 open:250 ok", "dmrtext:1234567 open:250 ok 2 3 5", "dmrtext:1234567 open:250 ok 2 3 5 ok", "dmrtext:1234567 open:250 ok 2 3 5 6 7 8 9 ok", "dmrtext:1234567 open:250 ok down ok", "open:250 ok 9 9 ok"]
tails = ["", "t:300", "down", "up", "ok", "back", "back back", "2 2 2", "2 2 2 ok", "2 2 2 ok t:500", "2 2 2 ok t:3000", "2 2 2 ok 3 3 3 ok", "2 2 2 back", "2 2 2 *", "2 2 2 #", "2 2 2 ok up", "2 2 2 ok up up", "2 2 2 ok up down", "up up up", "2 3 4 5 6 7 8 9 2 3 4 5 6 7 8 9 2 3 4 5 6 7 8 9 2 3 4 5 6 7 8 9 ok", "2 2 2 2 2 2 2 2 2 2 2 2 2 2 2 2 2 2 2 2 2 2 2 2 2 2 2 2 2 2 2 2 2 2 2 2 2 2 2 2 2 2 2 2 2 2 2 2 2 2 2 2 2",
         "down ok", "down down ok", "down back", "down ok back", "down ok back back", "ok back", "t:2000", "dmrtext:5551212 t:300", "dmrtext:5551212 t:300 down", "dmrtext:5551212 t:300 back"]
runs = [(p, "myid:2321234 vfo:438000000 vfomode:1 t:300 " + a + " t:300 " + t) for p in pokes for a in pre for t in tails]
def one(r): return r, shot(sys.argv[1], r, "a"), shot(sys.argv[2], r, "b")
bad = 0; seen = set()
with ThreadPoolExecutor(max_workers=8) as ex:
    for r, a, b in ex.map(one, runs):
        seen.add(hashlib.md5(a).hexdigest())
        if a != b: bad += 1; print("DIFF", r[0], r[1][:90])
ok = not bad and len(seen) >= 30
print(("ok   " if ok else "FAIL ") + "Chats in Rust and in C: %d runs (%d different results), %d differ" % (len(runs), len(seen), bad))
sys.exit(0 if ok else 1)
P
rm -f $twin; exit $fails
