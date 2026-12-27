#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# Freq counter (Tools), the whole app in Rust (src/rust/fcount.rs) against its C twin (src/fcount_app.c, "make FCOUNT=c"): the numbers it reads
# are ui.h's, and the same keys and waiting are drawn by both and compared pixel for pixel. Needs build/sim.
sim=${SIM:-build/sim}; twin=build/sim_fcountc; fails=0
[ -f build/rust/pc/fcount.o ] || { echo "ok   (Freq counter is built from the C twin: nothing to compare)"; exit 0; }
val() { printf '#include "ui.h"\nint v = (int)(%s);\n' "$1" | gcc -Isrc -S -o - -x c - | sed -n 's/.*\.\(word\|long\)[[:space:]]*\([0-9-]*\).*/\2/p' | head -1; }
n=0; for k in $(sed -n 's/^const \(K_[A-Z0-9_]*\): [a-z0-9_]* = \([0-9]*\);.*/\1=\2/p' src/rust/fcount.rs); do
	n=$((n+1)); [ "${k#*=}" = "$(val "${k%%=*}")" ] || { echo "FAIL $k in Rust, $(val "${k%%=*}") in ui.h"; fails=1; }
done; [ $n = 1 ] || { echo "FAIL $n of 1 numbers found"; fails=1; }
make -s -n sim FCOUNT=c EXTRA="$EXTRA" | sed "s|-o build/sim |-o $twin |" | sh 2>/dev/null || { echo "FAIL the simulator doesn't build with the C twin"; exit 1; }
python3 -I - "$sim" "$twin" <<'P' || fails=1
import hashlib, os, subprocess, sys
def shot(sim, script, env2={}):
    env = dict(os.environ, SIM_FLASH="/nonexistent", SIM_CODEC="1", **env2)
    subprocess.run([sim, "quiet " + script, "/tmp/fcount_test.rgb"], env=env, stdout=subprocess.DEVNULL, check=True)
    return open("/tmp/fcount_test.rgb", "rb").read()
O = "open:239"
runs = []
for v in ("0", "14452", "44639", "7"):
    env = {"SIM_COUNTER": v}
    runs += [(O, env), (O + " t:300", env), (O + " t:900", env), (O + " t:2000", env), (O + " ok", env), (O + " t:900 ok hz", env), (O + " t:900 back", env), (O + " t:900 up down p1 p2", env)]
bad = 0; seen = set()
for sc, e in runs:
    a, b = shot(sys.argv[1], sc, e), shot(sys.argv[2], sc, e); seen.add(hashlib.md5(a).hexdigest())
    if a != b: bad += 1; print("DIFF", sc, e)
ok = not bad and len(seen) >= 6
print(("ok   " if ok else "FAIL ") + "Freq counter in Rust and in C: %d runs (%d different pictures), %d differ" % (len(runs), len(seen), bad))
sys.exit(0 if ok else 1)
P
rm -f $twin; exit $fails
