#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# Recent , the whole app in Rust (src/rust/recent.rs) against its C twin (src/recent_app.c, "make RECENT=c"): the numbers it reads
# are ui.h's, and the same keys and waiting are drawn by both and compared pixel for pixel. Needs build/sim.
sim=${SIM:-build/sim}; twin=build/sim_recentc; fails=0
[ -f build/rust/pc/recent.o ] || { echo "ok   (Recent is built from the C twin: nothing to compare)"; exit 0; }
val() { printf '#include "ui.h"\nint v = (int)(%s);\n' "$1" | gcc -Isrc -S -o - -x c - | sed -n 's/.*\.\(word\|long\)[[:space:]]*\([0-9-]*\).*/\2/p' | head -1; }
n=0; for k in $(sed -n 's/^const \(K_[A-Z0-9_]*\): [a-z0-9_]* = \([0-9]*\);.*/\1=\2/p' src/rust/recent.rs); do
	n=$((n+1)); [ "${k#*=}" = "$(val "${k%%=*}")" ] || { echo "FAIL $k in Rust, $(val "${k%%=*}") in ui.h"; fails=1; }
done; [ $n = 2 ] || { echo "FAIL $n of 2 numbers found"; fails=1; }
[ "$(printf '#include "icons.h"\nint v = IC_RECENT;\n' | gcc -Isrc -S -o - -x c - | sed -n 's/.*\.\(word\|long\)[[:space:]]*\([0-9-]*\).*/\2/p' | head -1)" = "$(sed -n 's/^const IC_RECENT: c_int = \([0-9]*\);.*/\1/p' src/rust/recent.rs)" ] || { echo "FAIL IC_RECENT in Rust is not icons.h's"; fails=1; }
make -s -n sim RECENT=c EXTRA="$EXTRA" | sed "s|-o build/sim |-o $twin |" | sh 2>/dev/null || { echo "FAIL the simulator doesn't build with the C twin"; exit 1; }
python3 -I - "$sim" "$twin" <<'P' || fails=1
import hashlib, os, subprocess, sys
def shot(sim, script, env2={}):
    env = dict(os.environ, SIM_FLASH="/nonexistent", SIM_CODEC="1", **env2)
    subprocess.run([sim, "quiet " + script, "/tmp/recent_test.rgb"], env=env, stdout=subprocess.DEVNULL, check=True)
    return open("/tmp/recent_test.rgb", "rb").read()
O = "open:206"
R = ["recent:CQ_WX,146520000,0,9,5,3", "recent:N0CALL-7_QSO,146940000,0,13,40,125", "recent:D_Smith,438137500,3106023,0,7,2", "recent:A_VERY_LONG_NAME_HERE,462562500,0,12,0,59", "recent:K,27185000,0,23,59,0",
     "recent:2M_CALL,146520000,0,1,15,8", "recent:Nine,145500000,3100,10,10,10", "recent:Ten,446000000,0,11,11,11", "recent:Eleven,147000000,0,15,30,1"]
runs = [(O, {}), (O + " down up", {}), (O + " ok", {})]
for n in (1, 2, 4, 6, 9):
    rs = " ".join(R[:n])
    for tail in ("", " down", " down down", " up", " up up down", " down down down down down down", " ok", " down ok", " #", " down down #", " p1 p2 1", " back", " up up up up up up up up up up"):
        runs.append((rs + " " + O + tail, {}))
    runs.append((rs + " set:18,1 " + O + " down", {}))
    runs.append((rs + " set:18,0 " + O + " down", {}))
bad = 0; seen = set()
for sc, e in runs:
    a, b = shot(sys.argv[1], sc, e), shot(sys.argv[2], sc, e); seen.add(hashlib.md5(a).hexdigest())
    if a != b: bad += 1; print("DIFF", sc, e)
ok = not bad and len(seen) >= 25
print(("ok   " if ok else "FAIL ") + "Recent in Rust and in C: %d runs (%d different pictures), %d differ" % (len(runs), len(seen), bad))
sys.exit(0 if ok else 1)
P
rm -f $twin; exit $fails
