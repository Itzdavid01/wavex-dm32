#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# Network (Tools), the whole app in Rust (src/rust/net.rs) against its C twin (src/net_app.c, "make NET=c"): the numbers it reads
# are ui.h's, and the same keys and waiting are drawn by both and compared pixel for pixel. Needs build/sim.
sim=${SIM:-build/sim}; twin=build/sim_netc; fails=0
[ -f build/rust/pc/net.o ] || { echo "ok   (Network is built from the C twin: nothing to compare)"; exit 0; }
val() { printf '#include "ui.h"\nint v = (int)(%s);\n' "$1" | gcc -Isrc -S -o - -x c - | sed -n 's/.*\.\(word\|long\)[[:space:]]*\([0-9-]*\).*/\2/p' | head -1; }
n=0; for k in $(sed -n 's/^const \(K_[A-Z0-9_]*\): [a-z0-9_]* = \([0-9]*\);.*/\1=\2/p' src/rust/net.rs); do
	n=$((n+1)); [ "${k#*=}" = "$(val "${k%%=*}")" ] || { echo "FAIL $k in Rust, $(val "${k%%=*}") in ui.h"; fails=1; }
done; [ $n = 1 ] || { echo "FAIL $n of 1 numbers found"; fails=1; }
make -s -n sim NET=c EXTRA="$EXTRA" | sed "s|-o build/sim |-o $twin |" | sh 2>/dev/null || { echo "FAIL the simulator doesn't build with the C twin"; exit 1; }
python3 -I - "$sim" "$twin" <<'P' || fails=1
import hashlib, os, subprocess, sys
def shot(sim, script, env2={}):
    env = dict(os.environ, SIM_FLASH="/nonexistent", SIM_CODEC="1", **env2)
    subprocess.run([sim, "quiet " + script, "/tmp/net_test.rgb"], env=env, stdout=subprocess.DEVNULL, check=True)
    return open("/tmp/net_test.rgb", "rb").read()
runs = []
for env in ("0,0,0", "5,0,0", "5,1,0", "5,1,37", "5,0,12", "3,1,5"):
    e = {"SIM_NET": env}
    runs += [("open:235", e), ("open:235 t:600", e), ("open:235 ok", e), ("open:235 ok t:800", e), ("open:235 up down p1 p2", e)]
bad = 0; seen = set()
for sc, e in runs:
    a, b = shot(sys.argv[1], sc, e), shot(sys.argv[2], sc, e); seen.add(hashlib.md5(a).hexdigest())
    if a != b: bad += 1; print("DIFF", sc, e)
ok = not bad and len(seen) >= 5
print(("ok   " if ok else "FAIL ") + "Network in Rust and in C: %d runs (%d different pictures), %d differ" % (len(runs), len(seen), bad))
sys.exit(0 if ok else 1)
P
rm -f $twin; exit $fails
