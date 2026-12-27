#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# CB, the whole app in Rust (src/rust/cb.rs) against its C twin (src/cb_app.c, "make CB=c"): the same keys and waiting are drawn by
# both (on a zone, on the VFO, cbning, stopped on a signal) and compared pixel for pixel. Needs build/sim.
sim=${SIM:-build/sim}; twin=build/sim_cbc; fails=0
[ -f build/rust/pc/cb.o ] || { echo "ok   (CB is built from the C twin: nothing to compare)"; exit 0; }
val() { printf '#include "ui.h"\nint v = (int)(%s);\n' "$1" | gcc -Isrc -S -o - -x c - | sed -n 's/.*\.\(word\|long\)[[:space:]]*\([0-9-]*\).*/\2/p' | head -1; }
n=0; for k in $(sed -n 's/^const \(K_[A-Z0-9_]*\): [a-z0-9_]* = \([0-9]*\);.*/\1=\2/p' src/rust/cb.rs); do
	n=$((n+1)); [ "${k#*=}" = "$(val "${k%%=*}")" ] || { echo "FAIL $k in Rust, $(val "${k%%=*}") in ui.h"; fails=1; }
done; [ $n = 2 ] || { echo "FAIL $n of 2 numbers found"; fails=1; }
make -s -n sim CB=c EXTRA="$EXTRA" | sed "s|-o build/sim |-o $twin |" | sh 2>/dev/null || { echo "FAIL the simulator doesn't build with the C twin"; exit 1; }
python3 -I - "$sim" "$twin" <<'P' || fails=1
import hashlib, os, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
def shot(sim, script, tag):
    out = "/tmp/cb_test_%s_%d.rgb" % (tag, abs(hash(script)) % 1000000)
    env = dict(os.environ, SIM_FLASH="/nonexistent", SIM_CODEC="1")
    p = subprocess.run([sim, "quiet " + script, out], env=env, stdout=subprocess.PIPE, check=True)
    d = p.stdout + open(out, "rb").read(); os.unlink(out); return d
O = "open:229"
pre = ["", "set:61,1", "set:61,2", "set:61,4"]
tails = ["", "down", "down down down", "up", "up up t:300", "#", "# down", "# #", "down # up", "ok", "down ok", "back"]
runs = [p + " " + O + " " + t for p in pre for t in tails]
def one(r): return r, shot(sys.argv[1], r, "a"), shot(sys.argv[2], r, "b")
bad = 0; seen = set()
with ThreadPoolExecutor(max_workers=8) as ex:
    for r, a, b in ex.map(one, runs):
        seen.add(hashlib.md5(a).hexdigest())
        if a != b: bad += 1; print("DIFF", r)
ok = not bad and len(seen) >= 15
print(("ok   " if ok else "FAIL ") + "CB in Rust and in C: %d runs (%d different results), %d differ" % (len(runs), len(seen), bad))
sys.exit(0 if ok else 1)
P
rm -f $twin; exit $fails
