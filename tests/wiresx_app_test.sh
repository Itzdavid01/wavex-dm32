#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# WIRES-X, the whole app in Rust (src/rust/wiresx.rs) against its C twin (src/wiresx_app.c, "make WIRESX=c"): the same node, digits and keys are drawn by
# both (not on YSF, the node page, a room typed, the rooms' list with its answers) and compared pixel for pixel. Needs build/sim.
sim=${SIM:-build/sim}; twin=build/sim_wiresxc; fails=0
[ -f build/rust/pc/wiresx.o ] || { echo "ok   (WIRES-X is built from the C twin: nothing to compare)"; exit 0; }
val() { printf '#include "ui.h"\nint v = (int)(%s);\n' "$1" | gcc -Isrc -S -o - -x c - | sed -n 's/.*\.\(word\|long\)[[:space:]]*\([0-9-]*\).*/\2/p' | head -1; }
n=0; for k in $(sed -n 's/^const \(K_[A-Z0-9_]*\): [a-z0-9_]* = \([0-9]*\);.*/\1=\2/p' src/rust/wiresx.rs); do
	n=$((n+1)); [ "${k#*=}" = "$(val "${k%%=*}")" ] || { echo "FAIL $k in Rust, $(val "${k%%=*}") in ui.h"; fails=1; }
done; [ $n = 0 ] || { echo "FAIL $n of 0 numbers found"; fails=1; }
make -s -n sim WIRESX=c EXTRA="$EXTRA -Wno-error=implicit-function-declaration" | sed "s|-o build/sim |-o $twin |" | sh 2>/dev/null || { echo "FAIL the simulator doesn't build with the C twin"; exit 1; }
python3 -I - "$sim" "$twin" <<'P' || fails=1
import hashlib, os, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
def shot(sim, script, tag):
    out = "/tmp/wiresx_test_%s_%d.rgb" % (tag, abs(hash(script)) % 1000000)
    env = dict(os.environ, SIM_FLASH="/nonexistent", SIM_CODEC="1")
    p = subprocess.run([sim, "quiet " + script, out], env=env, stdout=subprocess.PIPE, check=True)
    d = p.stdout + open(out, "rb").read(); os.unlink(out); return d
pre = ["open:234", "set:0,6 open:234", "mycall set:0,6 open:234", "mycall set:0,6 vfo:439500000 open:234 t:500", "mycall set:0,6 open:234 t:2000"]
tails = ["", "t:1000", "1", "1 2 3", "1 2 3 4 5", "1 2 3 4 5 6", "1 2 3 #", "1 2 3 4 5 #", "1 2 3 4 #", "#", "*", "ok", "ok t:600", "1 2 3 back", "1 2 3 4 5 back back back back back back", "back", "p1", "p2", "p1 t:1000", "p1 wxlist:5,5", "p1 wxlist:20,412",
         "p1 wxlist:20,412 down down", "p1 wxlist:20,412 down down ok", "p1 wxlist:20,412 down #", "p1 wxlist:20,412 p2", "p1 wxlist:20,412 p2 wxlist:20,412", "p1 wxlist:20,412 p2 wxlist:12,412 p1", "p1 wxlist:20,412 p1", "p1 wxlist:3,3,1", "p1 wxlist:3,3,1 p2",
         "p1 wxlist:20,412 back", "p1 wxlist:20,412 back back", "p1 wxlist:20,412 *", "p1 t:21000", "p1 t:21000 wxlist:7,7", "p2 wxlist:7,7", "p2 wxlist:7,7 down ok", "p2 t:5000 wxlist:20,40 up up", "p1 wxlist:20,412 5 ok", "p1 wxlist:20,412 t:3000"]
runs = [p + " " + t for p in pre for t in tails]
def one(r): return r, shot(sys.argv[1], r, "a"), shot(sys.argv[2], r, "b")
bad = 0; seen = set()
with ThreadPoolExecutor(max_workers=8) as ex:
    for r, a, b in ex.map(one, runs):
        seen.add(hashlib.md5(a).hexdigest())
        if a != b: bad += 1; print("DIFF", r[:80])
ok = not bad and len(seen) >= 30
print(("ok   " if ok else "FAIL ") + "WIRES-X in Rust and in C: %d runs (%d different results), %d differ" % (len(runs), len(seen), bad))
sys.exit(0 if ok else 1)
P
rm -f $twin; exit $fails
