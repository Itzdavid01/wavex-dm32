#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# Reflectors' screens, the whole app in Rust (src/rust/gw.rs) against their C twin (src/gw_app.c, "make GW=c"): the same keys are drawn by
# both (SSTV waiting, a frequency typed, kept, out of range, erased; the send page; SSDV with no picture, the frequency and speed changed, cleared) and compared pixel for pixel. Needs build/sim.
sim=${SIM:-build/sim}; twin=build/sim_gwc; fails=0
[ -f build/rust/pc/gw.o ] || { echo "ok   (Picture receive is built from the C twin: nothing to compare)"; exit 0; }
val() { printf '#include "ui.h"\nint v = (int)(%s);\n' "$1" | gcc -Isrc -S -o - -x c - | sed -n 's/.*\.\(word\|long\)[[:space:]]*\([0-9-]*\).*/\2/p' | head -1; }
n=0; for k in $(sed -n 's/^const \(K_[A-Z0-9_]*\): [a-z0-9_]* = \([0-9]*\);.*/\1=\2/p' src/rust/gw.rs); do
	n=$((n+1)); [ "${k#*=}" = "$(val "${k%%=*}")" ] || { echo "FAIL $k in Rust, $(val "${k%%=*}") in ui.h"; fails=1; }
done; [ $n = 0 ] || { echo "FAIL $n of 0 numbers found"; fails=1; }
make -s -n sim GW=c EXTRA="$EXTRA -Wno-error=implicit-function-declaration" | sed "s|-o build/sim |-o $twin |" | sh 2>/dev/null || { echo "FAIL the simulator doesn't build with the C twin"; exit 1; }
python3 -I - "$sim" "$twin" <<'P' || fails=1
import hashlib, os, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
def shot(sim, run, tag):
    poke, script = run
    out = "/tmp/gw_test_%s_%d.rgb" % (tag, abs(hash(poke + script)) % 1000000)
    env = dict(os.environ, SIM_FLASH="/nonexistent", SIM_CODEC="1", SIM_POKE=poke)
    p = subprocess.run([sim, "quiet " + script, out], env=env, stdout=subprocess.PIPE, check=True)
    d = p.stdout + open(out, "rb").read(); os.unlink(out); return d
pokes = ["v0=8,f=1", "v0=8", "v0=7", "v0=3", "v0=2", "v0=1", "v0=6", "v0=0"]
tails = ["", "t:300", "down", "down down", "down down down down", "up", "ok", "ok t:200", "ok down ok", "down ok", "down down ok", "down down down ok", "down down down down ok", "down down down down down ok", "down down down down down down ok",
         "down down down down ok p2", "down down down down ok p1", "down down down down ok p2 p2", "down down down down ok 0 3 0", "down down down down ok p2 1 1 7", "down down down down ok p2 p2 9 9 down down down",
         "down down down down ok 0 3 0 ok", "down down down down ok 0 3 0 ok down", "down down down down ok 0 3 0 ok up", "down down down down ok 0 3 0 ok ok", "down down down down ok 0 3 0 ok back", "ok back", "ok ok back", "back",
         "ok down down down ok 2 2 2", "ok down down down ok 2 2 2 #", "ok down down down ok 2 2 2 ok", "ok down down down ok 2 2 2 ok 2 2", "ok down down ok 2 2", "ok down ok", "ok down down ok",
         "down down down down down down ok 1 2 3", "down down down down down down ok 1 2 3 #", "down down down down down down ok 1 2 3 ok", "down down down down down down ok 1 2 3 ok back",
         "down ok 4 0 0 1", "down ok 4 0 0 1 ok", "down ok 4 0 0 1 #", "down down ok 1 2", "down down ok 1 2 ok", "down down down ok 5 5 5", "down down down ok 5 5 5 ok", "down down ok 1 2 3 4 5 6 7", "down down down down down down down ok", "down down down down down down down ok 6 7",
         "down down down down down down down down ok", "down down down down down down down down down ok", "down down down down down down down down down down ok", "down down down down down down down down down down down ok", "down down down down down down down down down down down ok 1 2 3", "down down down down down down down down down down down ok 1 2 3 ok",
         "p1", "p2", "t:2000", "* ", "#"]
runs = [(p, "mycall vfo:438500000 open:245 t:300 " + t) for p in pokes for t in tails]
def one(r): return r, shot(sys.argv[1], r, "a"), shot(sys.argv[2], r, "b")
bad = 0; seen = set()
with ThreadPoolExecutor(max_workers=8) as ex:
    for r, a, b in ex.map(one, runs):
        seen.add(hashlib.md5(a).hexdigest())
        if a != b: bad += 1; print("DIFF", r[0], r[1][:90])
ok = not bad and len(seen) >= 20
print(("ok   " if ok else "FAIL ") + "Reflectors in Rust and in C: %d runs (%d different results), %d differ" % (len(runs), len(seen), bad))
sys.exit(0 if ok else 1)
P
rm -f $twin; exit $fails
