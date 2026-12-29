#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# Picture receive (Images > SSTV and SSDV), the whole apps in Rust (src/rust/sstv.rs) against their C twin (src/sstv_app.c, "make SSTV=c"): the same keys are drawn by
# both (SSTV waiting, a frequency typed, kept, out of range, erased; the send page; SSDV with no picture, the frequency and speed changed, cleared) and compared pixel for pixel. Needs build/sim.
sim=${SIM:-build/sim}; twin=build/sim_sstvc; fails=0
[ -f build/rust/pc/sstv.o ] || { echo "ok   (Picture receive is built from the C twin: nothing to compare)"; exit 0; }
val() { printf '#include "ui.h"\nint v = (int)(%s);\n' "$1" | gcc -Isrc -S -o - -x c - | sed -n 's/.*\.\(word\|long\)[[:space:]]*\([0-9-]*\).*/\2/p' | head -1; }
n=0; for k in $(sed -n 's/^const \(K_[A-Z0-9_]*\): [a-z0-9_]* = \([0-9]*\);.*/\1=\2/p' src/rust/sstv.rs); do
	n=$((n+1)); [ "${k#*=}" = "$(val "${k%%=*}")" ] || { echo "FAIL $k in Rust, $(val "${k%%=*}") in ui.h"; fails=1; }
done; [ $n = 0 ] || { echo "FAIL $n of 0 numbers found"; fails=1; }
make -s -n sim SSTV=c EXTRA="$EXTRA -Wno-error=implicit-function-declaration" | sed "s|-o build/sim |-o $twin |" | sh 2>/dev/null || { echo "FAIL the simulator doesn't build with the C twin"; exit 1; }
python3 -I - "$sim" "$twin" <<'P' || fails=1
import hashlib, os, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
def shot(sim, script, tag):
    out = "/tmp/sstv_test_%s_%d.rgb" % (tag, abs(hash(script)) % 1000000)
    env = dict(os.environ, SIM_FLASH="/nonexistent", SIM_CODEC="1")
    p = subprocess.run([sim, "quiet " + script, out], env=env, stdout=subprocess.PIPE, check=True)
    d = p.stdout + open(out, "rb").read(); os.unlink(out); return d
pre = ["open:243", "open:243 t:500", "open:246", "open:246 t:500", "vfo:145500000 open:243", "vfo:145500000 open:246", "open:243 1 4 5", "open:246 p2", "mycall vfo:145500000 open:243 #", "mycall vfo:439000000 open:243 #", "mycall vfo:145800000 open:243 #", "open:243 #", "mycall vfo:145500000 open:243 # down", "mycall vfo:145500000 open:243 # up up", "mycall vfo:145500000 open:243 # *", "mycall vfo:145500000 open:243 # * *"]
tails = ["", "t:1000", "t:5000", "1", "1 4 3 4", "1 4 3 4 0", "1 4 3 4 *", "4 3 4 * 0 0 0", "4 3 4 * 0 0 0 ok", "1 4 5 * 8 ok", "9 9 9 9 ok", "9 ok", "ok", "1 back", "1 2 back back", "1 2 3 4 5 6 7 8 9 0 1 2 ok", "1 * * 2 ok", "* 1", "* ", "back",
         "#", "# t:500", "# down", "# up", "# down down", "# * ", "# back", "# 1", "# ok", "# # ", "# back open:243", "p1", "p2", "p1 p1", "p2 p2", "p1 t:1000", "*", "* *", "* t:500", "0", "0 t:500", "0 p2 * 0", "p2 * 0 t:300", "down", "up", "ok", "1 1 1 ok t:500"]
runs = [p + " " + t for p in pre for t in tails]
def one(r): return r, shot(sys.argv[1], r, "a"), shot(sys.argv[2], r, "b")
bad = 0; seen = set()
with ThreadPoolExecutor(max_workers=8) as ex:
    for r, a, b in ex.map(one, runs):
        seen.add(hashlib.md5(a).hexdigest())
        if a != b: bad += 1; print("DIFF", r[:80])
ok = not bad and len(seen) >= 25
print(("ok   " if ok else "FAIL ") + "Picture receive in Rust and in C: %d runs (%d different results), %d differ" % (len(runs), len(seen), bad))
sys.exit(0 if ok else 1)
P
rm -f $twin; exit $fails
