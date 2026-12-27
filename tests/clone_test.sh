#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# Clone to radio , the whole app in Rust (src/rust/clone.rs) against its C twin (src/clone_app.c, "make CLONE=c"): the numbers it reads
# are ui.h's, and the same keys and waiting are drawn by both and compared pixel for pixel. Needs build/sim.
sim=${SIM:-build/sim}; twin=build/sim_clonec; fails=0
[ -f build/rust/pc/clone.o ] || { echo "ok   (Clone to radio is built from the C twin: nothing to compare)"; exit 0; }
val() { printf '#include "ui.h"\nint v = (int)(%s);\n' "$1" | gcc -Isrc -S -o - -x c - | sed -n 's/.*\.\(word\|long\)[[:space:]]*\([0-9-]*\).*/\2/p' | head -1; }
n=0; for k in $(sed -n 's/^const \(K_[A-Z0-9_]*\): [a-z0-9_]* = \([0-9]*\);.*/\1=\2/p' src/rust/clone.rs); do
	n=$((n+1)); [ "${k#*=}" = "$(val "${k%%=*}")" ] || { echo "FAIL $k in Rust, $(val "${k%%=*}") in ui.h"; fails=1; }
done; [ $n = 1 ] || { echo "FAIL $n of 1 numbers found"; fails=1; }
[ "$(printf '#include "icons.h"\nint v = IC_DUAL;\n' | gcc -Isrc -S -o - -x c - | sed -n 's/.*\.\(word\|long\)[[:space:]]*\([0-9-]*\).*/\2/p' | head -1)" = "$(sed -n 's/^const IC_DUAL: c_int = \([0-9]*\);.*/\1/p' src/rust/clone.rs)" ] || { echo "FAIL IC_DUAL in Rust is not icons.h's"; fails=1; }
make -s -n sim CLONE=c EXTRA="$EXTRA" | sed "s|-o build/sim |-o $twin |" | sh 2>/dev/null || { echo "FAIL the simulator doesn't build with the C twin"; exit 1; }
python3 -I - "$sim" "$twin" <<'P' || fails=1
import hashlib, os, subprocess, sys
def shot(sim, script, env2={}):
    env = dict(os.environ, SIM_FLASH="/nonexistent", SIM_CODEC="1", **env2)
    subprocess.run([sim, "quiet " + script, "/tmp/clone_test.rgb"], env=env, stdout=subprocess.DEVNULL, check=True)
    return open("/tmp/clone_test.rgb", "rb").read()
O = "open:230"
runs = []
for e in ({}, {"SIM_CLONE": ""}, {"SIM_CLONE": "Other radio didn't answer"}):
    runs += [(O, e), (O + " t:300", e), (O + " ok", e), (O + " ok t:1000", e), (O + " ok t:5000", e), (O + " up down p1 p2 1 t:200", e), (O + " back t:200", e)]
bad = 0; seen = set()
for sc, e in runs:
    a, b = shot(sys.argv[1], sc, e), shot(sys.argv[2], sc, e); seen.add(hashlib.md5(a).hexdigest())
    if a != b: bad += 1; print("DIFF", sc, e)
ok = not bad and len(seen) >= 6
print(("ok   " if ok else "FAIL ") + "Clone to radio in Rust and in C: %d runs (%d different pictures), %d differ" % (len(runs), len(seen), bad))
sys.exit(0 if ok else 1)
P
rm -f $twin; exit $fails
