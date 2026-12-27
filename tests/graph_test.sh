#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# The Signal graph (Tools > Signal graph), the whole app in Rust (src/rust/graph.rs) against its C twin (src/graph_app.c, "make GRAPH=c"): the keys
# it reads are ui.h's, and the same signals, keys and waiting are drawn by both and compared pixel for pixel: the trace at
# every strength and as it moves, OK (auto / fixed scale), Up and Down (the time across), a whole sweep and the auto rescale. Needs build/sim.
sim=${SIM:-build/sim}; twin=build/sim_grc; fails=0
[ -f build/rust/pc/graph.o ] || { echo "ok   (the Signal graph is built from the C twin: nothing to compare)"; exit 0; }
val() { printf '#include "ui.h"\nint v = (int)(%s);\n' "$1" | gcc -Isrc -S -o - -x c - | sed -n 's/.*\.\(word\|long\)[[:space:]]*\([0-9-]*\).*/\2/p' | head -1; }
n=0; for k in $(sed -n 's/^const \(K_[A-Z0-9_]*\): c_int = \([0-9]*\);.*/\1=\2/p' src/rust/graph.rs); do
	n=$((n+1)); [ "${k#*=}" = "$(val "${k%%=*}")" ] || { echo "FAIL $k in Rust, $(val "${k%%=*}") in ui.h"; fails=1; }
done; [ $n = 3 ] || { echo "FAIL $n of 3 key numbers found"; fails=1; }
make -s -n sim GRAPH=c EXTRA="$EXTRA" | sed "s|-o build/sim |-o $twin |" | sh 2>/dev/null || { echo "FAIL the simulator doesn't build with the C twin"; exit 1; }
python3 -I - "$sim" "$twin" <<'P' || fails=1
import hashlib, os, subprocess, sys
def shot(sim, script):
    env = dict(os.environ, SIM_FLASH="/nonexistent", SIM_CODEC="1")
    subprocess.run([sim, "quiet " + script, "/tmp/graph_test.rgb"], env=env, stdout=subprocess.DEVNULL, check=True)
    return open("/tmp/graph_test.rgb", "rb").read()
F = 446006250; ON = "vfo:%d st:0,%d,%%d t:300 " % (F, F)
def sig(d): return ON % d
scripts = []
for d in (-150, -125, -110, -100, -90, -79, -70, -45):
    scripts.append(sig(d) + "open:100 t:1500")			# the value and the trace at every strength
for a, b in ((-120, -60), (-60, -120), (-100, -99), (-50, -140)):
    scripts.append(sig(a) + "open:100 t:1000 st:0,%d,%d t:1500" % (F, b))	# it moves: the trace joined up
scripts.append(sig(-90) + "open:100 t:300 ok t:300")		# fixed scale / auto
scripts.append(sig(-90) + "open:100 t:300 ok ok t:300")
scripts.append(sig(-90) + "open:100 t:300 up t:300 up t:300")	# the time across: 30 s, 2 s
scripts.append(sig(-90) + "open:100 t:300 down t:300 down down t:300")
scripts.append(sig(-90) + "open:100 t:300 up up up up up t:300")
scripts.append(sig(-90) + "open:100 t:300 p1 p2 0 t:200")	# other keys do nothing
scripts.append(sig(-90) + "open:100 t:300 back t:200")		# Back: to Tools
for w in ("", "down down down", "down down down down"):	# a whole sweep (2 s, 5 s windows) with a signal that moves, and the auto rescale
    scripts.append(sig(-100) + "open:100 %s t:900 st:0,%d,-70 t:900 st:0,%d,-115 t:4000 ok t:3000 st:0,%d,-60 t:9000" % (w, F, F, F))
scripts.append(sig(-100) + "open:100 down down down down t:2500 st:0,%d,-70 t:2500 st:0,%d,-100 t:2500 ok t:2500 ok t:2500" % (F, F))
bad = 0; seen = set()
for sc in scripts:
    a, b = shot(sys.argv[1], sc), shot(sys.argv[2], sc); seen.add(hashlib.md5(a).hexdigest())
    if a != b: bad += 1; print("DIFF", sc)
ok = not bad and len(seen) >= 14
print(("ok   " if ok else "FAIL ") + "Signal graph in Rust and in C: %d runs (%d different pictures), %d differ" % (len(scripts), len(seen), bad))
sys.exit(0 if ok else 1)
P
rm -f $twin; exit $fails
