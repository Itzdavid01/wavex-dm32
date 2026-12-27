#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# The band scope, the whole app in Rust (src/rust/scope.rs) against its C twin (src/scope_app.c, "make SCOPE=c"): the numbers it reads
# are ui.h's and radio.h's, and the same keys and waiting are drawn by both (signals set with st:) and compared pixel for pixel. Needs build/sim.
sim=${SIM:-build/sim}; twin=build/sim_scopec; fails=0
[ -f build/rust/pc/scope.o ] || { echo "ok   (the scope is built from the C twin: nothing to compare)"; exit 0; }
val() { printf '#include "ui.h"\n#include "radio.h"\nint v = (int)(%s);\n' "$1" | gcc -Isrc -S -o - -x c - | sed -n 's/.*\.\(word\|long\)[[:space:]]*\([0-9-]*\).*/\2/p' | head -1; }
n=0; for k in $(sed -n 's/^const \(K_[A-Z0-9_]*\): [a-z0-9_]* = \([0-9]*\);.*/\1=\2/p' src/rust/scope.rs); do
	n=$((n+1)); [ "${k#*=}" = "$(val "${k%%=*}")" ] || { echo "FAIL $k in Rust, $(val "${k%%=*}") in ui.h"; fails=1; }
done; [ $n = 11 ] || { echo "FAIL $n of 11 numbers found"; fails=1; }
[ "$(sed -n 's/^const SCOPE_N: usize = \([0-9]*\);.*/\1/p' src/rust/scope.rs)" = "$(val SCOPE_N)" ] || { echo "FAIL SCOPE_N"; fails=1; }
make -s -n sim SCOPE=c EXTRA="$EXTRA" | sed "s|-o build/sim |-o $twin |" | sh 2>/dev/null || { echo "FAIL the simulator doesn't build with the C twin"; exit 1; }
python3 -I - "$sim" "$twin" <<'P' || fails=1
import hashlib, os, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
def shot(sim, script, tag):
    out = "/tmp/scope_test_%s_%d.rgb" % (tag, abs(hash(script)) % 1000000)
    env = dict(os.environ, SIM_FLASH="/nonexistent", SIM_CODEC="1")
    p = subprocess.run([sim, "quiet " + script, out], env=env, stdout=subprocess.PIPE, check=True)
    d = p.stdout + open(out, "rb").read(); os.unlink(out); return d
O = "open:201"
S = ["st:0,146520000,-60", "st:0,146520000,-60 st:1,146560000,-85 st:2,146420000,-70", "st:0,146520000,-120", "st:0,146525000,-50 st:1,146480000,-95 st:2,146600000,-40"]
tails = ["t:100", "t:600", "t:3000", "t:10000", "t:3000 0", "t:3000 0 t:2000", "t:3000 0 0 t:1000", "t:3000 *", "t:3000 * * *", "t:3000 #", "t:3000 # # # #", "t:3000 p1", "t:3000 p2", "t:3000 p2 p2 p2 p1", "t:3000 1", "t:3000 1 1 1 t:2000",
         "t:3000 3", "t:3000 3 3 3 3 3 t:3000", "t:3000 5", "t:3000 5 t:2000", "t:3000 up t:1000", "t:3000 down t:1000", "t:3000 up up up t:2000", "t:3000 p2 5 t:2000", "t:3000 p2 ok", "t:3000 * * * ok", "t:3000 back", "t:3000 3 p2 0 *",
         "t:3000 0 # # # p2 t:500", "t:3000 1 p1 p1 * t:2500", "t:3000 3 3 up p2 t:2500 0 t:300"]
runs = [s + " vfo:146520000 " + O + " " + t for s in S for t in tails]
def one(r): return r, shot(sys.argv[1], r, "a"), shot(sys.argv[2], r, "b")
bad = 0; seen = set()
with ThreadPoolExecutor(max_workers=8) as ex:
    for r, a, b in ex.map(one, runs):
        seen.add(hashlib.md5(a).hexdigest())
        if a != b: bad += 1; print("DIFF", r)
ok = not bad and len(seen) >= 60
print(("ok   " if ok else "FAIL ") + "Scope in Rust and in C: %d runs (%d different results), %d differ" % (len(runs), len(seen), bad))
sys.exit(0 if ok else 1)
P
rm -f $twin; exit $fails
