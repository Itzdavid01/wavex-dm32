#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# Waypoints , the whole app in Rust (src/rust/waypts_app.rs) against its C twin (src/waypts_app.c, "make WAYPTS=c"): the numbers it reads
# are ui.h's, and the same keys and waiting are drawn by both and compared pixel for pixel. Needs build/sim.
sim=${SIM:-build/sim}; twin=build/sim_wpc; fails=0
[ -f build/rust/pc/waypts_app.o ] || { echo "ok   (Waypoints is built from the C twin: nothing to compare)"; exit 0; }
val() { printf '#include "ui.h"\nint v = (int)(%s);\n' "$1" | gcc -Isrc -S -o - -x c - | sed -n 's/.*\.\(word\|long\)[[:space:]]*\([0-9-]*\).*/\2/p' | head -1; }
n=0; for k in $(sed -n 's/^const \(K_[A-Z0-9_]*\): [a-z0-9_]* = \([0-9]*\);.*/\1=\2/p' src/rust/waypts_app.rs); do
	n=$((n+1)); [ "${k#*=}" = "$(val "${k%%=*}")" ] || { echo "FAIL $k in Rust, $(val "${k%%=*}") in ui.h"; fails=1; }
done; [ $n = 9 ] || { echo "FAIL $n of 9 numbers found"; fails=1; }
make -s -n sim WAYPTS=c EXTRA="$EXTRA" | sed "s|-o build/sim |-o $twin |" | sh 2>/dev/null || { echo "FAIL the simulator doesn't build with the C twin"; exit 1; }
python3 -I - "$sim" "$twin" <<'P' || fails=1
import hashlib, os, subprocess, sys
def shot(sim, script, env2={}):
    env = dict(os.environ, SIM_FLASH="/nonexistent", SIM_CODEC="1", **env2)
    subprocess.run([sim, "quiet " + script, "/tmp/waypts_test.rgb"], env=env, stdout=subprocess.DEVNULL, check=True)
    return open("/tmp/waypts_test.rgb", "rb").read()
W = "open:106"
A = "gpsat:36.53,-6.29 t:1500 "
tails = ["", "t:2500", "down", "ok", "down ok", "down ok ok", "down ok 9 9 ok", "down ok 4 5 * 1 2 3 ok 1 2 3 # * 4 5 ok", "down ok 4 5 * 1 2 3 ok 1 2 3 # * 4 5 ok 4 4 7 7 ok", "down ok 1 2 3 4 5 6 7 8 9 0 * * 1 # # # back back back",
         "down ok 4 5 ok 1 8 1 ok", "down ok 9 1 ok", "down ok 3 6 * 5 ok 6 * 2 9 ok 4 ok", "down ok # 3 3 ok", "down ok back", "back",
         "ok", "ok t:300", "ok down", "ok ok", "ok ok t:2500", "ok ok t:5000", "ok ok #", "ok ok p1 p2", "ok ok up down", "ok ok back", "ok ok back t:300", "ok ok 0", "ok ok 0 7 7 7 ok", "ok ok 0 back back back back back back",
         "ok ok 0 ok", "ok ok * t:300", "ok ok * *", "ok ok * t:3500 *", "ok ok ok", "ok ok ok ok", "ok ok ok t:3500 ok", "ok ok 1 2 3", "ok ok back down", "ok 0", "ok 0 5 5 ok", "ok 0 5 5 5 5 5 5 5 5 5 5 5 5 5 5 5 ok", "ok #", "ok *", "ok * t:500", "ok * t:3500", "ok * *", "ok * * ok",
         "ok ok back ok ok back ok ok back", "ok back ok back ok back down ok 1 1 ok 2 2 ok back ok ok p2 p2 p1 * *"]
runs = []
for tail in tails:
    runs.append((A + W + " " + tail, {}))
    runs.append((W + " " + tail, {}))
for tail in ("ok ok t:1000 gpsat:36.5301,-6.29 t:2500", "ok ok t:1000 gpsat:36.60,-6.30 t:2500", "ok ok t:1000 gpsat:36.531,-6.29 t:2500 ok", "ok ok t:1000 gpsat:37.00,-5.00 t:2500", "ok ok t:1000 gpsat:36.53,-6.27 t:2500 gpsat:36.53,-6.29 t:2500", "ok ok gpsmove t:2500", "ok ok gpsat:36.5303,-6.2903 t:2500 gpsmove t:2500", "ok ok gpslost:20 t:2500",
             "ok t:300 gpsat:36.60,-6.30 t:2500", "ok ok ok ok gpsat:36.60,-6.30 t:2500 ok ok", "ok ok gpsat:36.5290,-6.29 t:2500 t:2500"):
    runs.append((A + W + " " + tail, {}))
bad = 0; seen = set()
for sc, e in runs:
    a, b = shot(sys.argv[1], sc, e), shot(sys.argv[2], sc, e); seen.add(hashlib.md5(a).hexdigest())
    if a != b: bad += 1; print("DIFF", sc, e)
ok = not bad and len(seen) >= 40
print(("ok   " if ok else "FAIL ") + "Waypoints in Rust and in C: %d runs (%d different pictures), %d differ" % (len(runs), len(seen), bad))
sys.exit(0 if ok else 1)
P
rm -f $twin; exit $fails
