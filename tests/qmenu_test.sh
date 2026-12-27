#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# Quick menu (Tools), the whole app in Rust (src/rust/qmenu.rs) against its C twin (src/qmenu_app.c, "make QMENU=c"): the numbers it reads
# are ui.h's, and the same keys and waiting are drawn by both and compared pixel for pixel. Needs build/sim.
sim=${SIM:-build/sim}; twin=build/sim_qmenuc; fails=0
[ -f build/rust/pc/qmenu.o ] || { echo "ok   (Quick menu is built from the C twin: nothing to compare)"; exit 0; }
val() { printf '#include "ui.h"\nint v = (int)(%s);\n' "$1" | gcc -Isrc -S -o - -x c - | sed -n 's/.*\.\(word\|long\)[[:space:]]*\([0-9-]*\).*/\2/p' | head -1; }
n=0; for k in $(sed -n 's/^const \(K_[A-Z0-9_]*\): [a-z0-9_]* = \([0-9]*\);.*/\1=\2/p' src/rust/qmenu.rs); do
	n=$((n+1)); [ "${k#*=}" = "$(val "${k%%=*}")" ] || { echo "FAIL $k in Rust, $(val "${k%%=*}") in ui.h"; fails=1; }
done; [ $n = 8 ] || { echo "FAIL $n of 8 numbers found"; fails=1; }
for d in KEYACT_QMENU QMSLOT_N; do u=$(sed -n "s/^#define $d \([0-9]*\).*/\1/p" src/ui.c); r=$(sed -n "s/^const $d: c_int = \([0-9]*\);.*/\1/p" src/rust/qmenu.rs); [ "$u" = "$r" ] || { echo "FAIL $d: $r in Rust, $u in ui.c"; fails=1; }; done
make -s -n sim QMENU=c EXTRA="$EXTRA" | sed "s|-o build/sim |-o $twin |" | sh 2>/dev/null || { echo "FAIL the simulator doesn't build with the C twin"; exit 1; }
python3 -I - "$sim" "$twin" <<'P' || fails=1
import hashlib, os, subprocess, sys
def shot(sim, script, env2={}):
    env = dict(os.environ, SIM_FLASH="/nonexistent", SIM_CODEC="1", **env2)
    subprocess.run([sim, "quiet " + script, "/tmp/qmenu_test.rgb"], env=env, stdout=subprocess.DEVNULL, check=True)
    return open("/tmp/qmenu_test.rgb", "rb").read()
runs = []
base = "open:254"
keys = ["", "down", "up", "down down", "p2", "p1", "p2 p2 down", "up up up", "down down down down down", "p1 p1 p1", "2", "5", "ok", "back"]
for pre in ["", "set:89,3 set:90,0 set:91,21 set:92,22 set:93,23 set:94,5 set:95,17 set:96,19 set:97,9 "]:
    for k in keys:
        runs.append((pre + base + " " + k, {}))
        runs.append((pre + base + " " + k + " t:500", {}))
for v in range(0, 24):
    runs.append(("set:89,%d set:90,%d set:91,%d " % (v, (v + 7) % 24, (v + 13) % 24) + base, {}))

bad = 0; seen = set()
for sc, e in runs:
    a, b = shot(sys.argv[1], sc, e), shot(sys.argv[2], sc, e); seen.add(hashlib.md5(a).hexdigest())
    if a != b: bad += 1; print("DIFF", sc, e)
ok = not bad and len(seen) >= 12
print(("ok   " if ok else "FAIL ") + "Quick menu in Rust and in C: %d runs (%d different pictures), %d differ" % (len(runs), len(seen), bad))
sys.exit(0 if ok else 1)
P
rm -f $twin; exit $fails
