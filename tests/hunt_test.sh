#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# Hunt , the whole app in Rust (src/rust/hunt.rs) against its C twin (src/hunt_app.c, "make HUNT=c"): the numbers it reads
# are ui.h's, and the same keys and waiting are drawn by both and compared pixel for pixel. Needs build/sim.
sim=${SIM:-build/sim}; twin=build/sim_huntc; fails=0
[ -f build/rust/pc/hunt.o ] || { echo "ok   (Hunt is built from the C twin: nothing to compare)"; exit 0; }
val() { printf '#include "ui.h"\nint v = (int)(%s);\n' "$1" | gcc -Isrc -S -o - -x c - | sed -n 's/.*\.\(word\|long\)[[:space:]]*\([0-9-]*\).*/\2/p' | head -1; }
n=0; for k in $(sed -n 's/^const \(K_[A-Z0-9_]*\): [a-z0-9_]* = \([0-9]*\);.*/\1=\2/p' src/rust/hunt.rs); do
	n=$((n+1)); [ "${k#*=}" = "$(val "${k%%=*}")" ] || { echo "FAIL $k in Rust, $(val "${k%%=*}") in ui.h"; fails=1; }
done; [ $n = 6 ] || { echo "FAIL $n of 6 numbers found"; fails=1; }
make -s -n sim HUNT=c EXTRA="$EXTRA" | sed "s|-o build/sim |-o $twin |" | sh 2>/dev/null || { echo "FAIL the simulator doesn't build with the C twin"; exit 1; }
python3 -I - "$sim" "$twin" <<'P' || fails=1
import hashlib, os, subprocess, sys
def shot(sim, script, env2={}):
    env = dict(os.environ, SIM_FLASH="/nonexistent", SIM_CODEC="1", **env2)
    subprocess.run([sim, "quiet " + script, "/tmp/hunt_test.rgb"], env=env, stdout=subprocess.DEVNULL, check=True)
    return open("/tmp/hunt_test.rgb", "rb").read()
O = "open:221"
S = ["st:0,146520000,-60", "st:0,446000000,-95", "st:0,146520000,-60 st:1,162550000,-85 st:2,446000000,-70", "st:0,146520000,-120"]
runs = []
for s in S:
    for tail in ("t:500", "t:5000", "t:15000", "t:40000", "t:40000 ok", "t:40000 1", "t:40000 2 ", "t:40000 3", "t:40000 *", "t:40000 * t:300", "t:40000 0 t:500", "t:40000 0 0 t:500",
                 "t:200 # t:300", "t:200 # t:2000", "t:200 # * t:300", "t:200 # 0 t:600", "t:200 # 0 0 t:600", "t:200 # # t:3000", "t:200 # ok", "t:200 # 1", "t:200 up down p1 p2 t:200", "t:200 back", "t:90000", "t:200 # t:300 st:0,146520000,-40 t:600 st:0,146520000,-100 t:900 *"):
        runs.append((s + " vfo:146520000 " + O + " " + tail, {}))
bad = 0; seen = set()
for sc, e in runs:
    a, b = shot(sys.argv[1], sc, e), shot(sys.argv[2], sc, e); seen.add(hashlib.md5(a).hexdigest())
    if a != b: bad += 1; print("DIFF", sc, e)
ok = not bad and len(seen) >= 25
print(("ok   " if ok else "FAIL ") + "Hunt in Rust and in C: %d runs (%d different pictures), %d differ" % (len(runs), len(seen), bad))
sys.exit(0 if ok else 1)
P
rm -f $twin; exit $fails
