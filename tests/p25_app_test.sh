#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# P25, the whole app in Rust (src/rust/p25.rs) against its C twin (src/p25_app.c, "make P25=c"): the same calls and keys are drawn by
# both (off, listening, a call heard, a talk group or a NAC typed, trunking, the filter and the systems) and compared pixel for pixel. Needs build/sim.
sim=${SIM:-build/sim}; twin=build/sim_p25c; fails=0
[ -f build/rust/pc/p25.o ] || { echo "ok   (P25 is built from the C twin: nothing to compare)"; exit 0; }
val() { printf '#include "ui.h"\nint v = (int)(%s);\n' "$1" | gcc -Isrc -S -o - -x c - | sed -n 's/.*\.\(word\|long\)[[:space:]]*\([0-9-]*\).*/\2/p' | head -1; }
n=0; for k in $(sed -n 's/^const \(K_[A-Z0-9_]*\): [a-z0-9_]* = \([0-9]*\);.*/\1=\2/p' src/rust/p25.rs); do
	n=$((n+1)); [ "${k#*=}" = "$(val "${k%%=*}")" ] || { echo "FAIL $k in Rust, $(val "${k%%=*}") in ui.h"; fails=1; }
done; [ $n = 0 ] || { echo "FAIL $n of 0 numbers found"; fails=1; }
make -s -n sim P25=c EXTRA="$EXTRA -Wno-error=implicit-function-declaration" | sed "s|-o build/sim |-o $twin |" | sh 2>/dev/null || { echo "FAIL the simulator doesn't build with the C twin"; exit 1; }
python3 -I - "$sim" "$twin" <<'P' || fails=1
import hashlib, os, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
def shot(sim, script, tag):
    out = "/tmp/p25_test_%s_%d.rgb" % (tag, abs(hash(script)) % 1000000)
    env = dict(os.environ, SIM_FLASH="/nonexistent", SIM_CODEC="1")
    p = subprocess.run([sim, "quiet " + script, out], env=env, stdout=subprocess.PIPE, check=True)
    d = p.stdout + open(out, "rb").read(); os.unlink(out); return d
pre = ["open:200", "set:0,3 open:200", "set:0,3 vfo:851012500 open:200", "set:0,3 p25call:100 open:200", "set:0,3 p25call:4001,1AB open:200 t:1500", "set:0,3 open:200 p25call:777,293 t:1500",
       "set:0,3 p25call:100 t:500 p25end t:2000 p25call:200,100 t:500 p25end t:1200 p25call:300 t:300 p25end open:200", "set:0,3 open:200 t:3000"]
tails = ["", "*", "* 1 2 3", "* 1 2 3 ok", "* 9 9 9 9 9 9 9 ok", "* 6 5 5 3 5 ok", "* 0 ok", "* 1 2 back", "* 1 *", "# 1 2 3", "# 1 2 3 ok", "# p1", "# p2 p2", "# p2 p1 ok", "# #", "# ok", "# 4 5 6 back", "# 9 p2 5 4 ok", "# 1 2 3 4 5 ok",
         "# 0 0 0 ok", "# 1 2 3 4 back", "back", "0", "0 t:1000", "0 0", "0 t:2500 0", "1", "1 1", "1 1 1", "2", "3", "2 2 3", "4", "5", "ok", "ok ok", "up", "down", "up up", "t:1000", "t:3000"]
runs = [p + " " + t for p in pre for t in tails]
def one(r): return r, shot(sys.argv[1], r, "a"), shot(sys.argv[2], r, "b")
bad = 0; seen = set()
with ThreadPoolExecutor(max_workers=8) as ex:
    for r, a, b in ex.map(one, runs):
        seen.add(hashlib.md5(a).hexdigest())
        if a != b: bad += 1; print("DIFF", r[:80])
ok = not bad and len(seen) >= 40
print(("ok   " if ok else "FAIL ") + "P25 in Rust and in C: %d runs (%d different results), %d differ" % (len(runs), len(seen), bad))
sys.exit(0 if ok else 1)
P
rm -f $twin; exit $fails
