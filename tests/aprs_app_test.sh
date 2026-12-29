#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# The APRS app's screens (your callsign, typing, the symbol grid, the group, My beacon, the list and Setup), in Rust (src/rust/aprs.rs) against their C twin
# (src/aprs_app.c, "make APRS=c"): the same keys are drawn by both and compared pixel for pixel. Needs build/sim.
sim=${SIM:-build/sim}; twin=build/sim_aprsc; fails=0
[ -f build/rust/pc/aprs.o ] || { echo "ok   (APRS is built from the C twin: nothing to compare)"; exit 0; }
val() { printf '#include "ui.h"\nint v = (int)(%s);\n' "$1" | gcc -Isrc -S -o - -x c - | sed -n 's/.*\.\(word\|long\)[[:space:]]*\([0-9-]*\).*/\2/p' | head -1; }
n=0; for k in $(sed -n 's/^const \(K_[A-Z0-9_]*\): [a-z0-9_]* = \([0-9]*\);.*/\1=\2/p' src/rust/aprs.rs); do
	n=$((n+1)); [ "${k#*=}" = "$(val "${k%%=*}")" ] || { echo "FAIL $k in Rust, $(val "${k%%=*}") in ui.h"; fails=1; }
done; 
make -s -n sim APRS=c EXTRA="$EXTRA -Wno-error=implicit-function-declaration" | sed "s|-o build/sim |-o $twin |" | sh 2>/dev/null || { echo "FAIL the simulator doesn't build with the C twin"; exit 1; }
python3 -I - "$sim" "$twin" <<'P' || fails=1
import hashlib, os, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
def shot(sim, run, tag):
    poke, script = run
    out = "/tmp/aprs_test_%s_%d.rgb" % (tag, abs(hash(poke + script)) % 1000000)
    env = dict(os.environ, SIM_FLASH="/nonexistent", SIM_CODEC="1", SIM_POKE=poke)
    p = subprocess.run([sim, "quiet " + script, out], env=env, stdout=subprocess.PIPE, check=True)
    d = p.stdout + open(out, "rb").read(); os.unlink(out); return d
pokes = ["", "v0=1"]
pre = ["mycall aprsdemo aprsemerg t:300", "mycall gpsat:18.40,-66.10 aprsdemo aprsemerg t:300", "mycall aprsdemo aprsemerg t:300 open:207", "mycall aprsdemo", "mycall gpsat:18.40,-66.10 aprsdemo t:200", "open:207", "mycall open:207", "mycall aprsdemo open:207", "mycall gpsat:18.40,-66.10 aprsdemo open:207", "mycall gpsat:18.40,-66.10 aprsdemo open:207 down", "mycall aprsdemo open:207 down down down",
       "mycall aprsdemo open:207 ok * back", "mycall gpsat:18.40,-66.10 aprsdemo open:207 ok * back", "mycall aprsdemo open:207 ok * back down ok * back"]
tails = ["", "t:100", "t:600", "t:6000", "t:300", "t:1500", "9", "9 down", "9 down down down ok", "9 down down down down down ok", "9 ok", "9 p2", "9 p2 p2 p2 p2 p2 p2 p2 p2", "9 down down down down ok",
         "9 down down down down p1 ok", "9 down down down down ok ok", "9 down down down down ok down down ok", "9 down down down down ok down down down down down down ok",
         "9 down down down down down down down down down down down down down down down ok", "9 down down down down down down down down down down down down down down down down ok",
         "9 down down down down down down down down down down down down down down down down down ok 2 2 2 ok", "9 down down down down down down down down down down down down down down down down down down ok",
         "9 down down down down down down down down down down down down down down down down down down ok ok", "9 down down down down down down down down down down down down down down down down down down ok ok ok",
         "9 down down down down down down down down down down down down down down down down down down ok back", "9 ok down down ok", "9 back",
         "2", "2 t:1500", "2 p2", "2 #", "2 back", "2 * 2 3", "2 * 2 3 ok", "2 * back", "* 2 3", "* 2 3 ok", "* 2 2 2 2 3 3 p1 p2 back back ok", "*", "* p1", "* p2 p2", "* back back back",
         "ok", "ok down", "ok down down", "ok down down down", "ok down down down down", "down ok", "down down ok", "down down down ok", "down down down down ok", "down down down down down ok", "ok up", "ok t:1500", "ok 0", "ok #", "ok *", "ok * *", "ok ok", "ok 1",
         "1", "1 2 2 3", "1 2 2 3 4 4 5 5 6 6 7 7 8 8 9 9 0 0 1 1 2 2 3 3 4 4 5 5 6 6 7 7 8 8 9 9 0 0 1 1 2 2 3 3 4 4 5 5 6 6 7 7 8 8 9 9 0 0 1 1 2 2 3 3", "1 *", "1 * *", "1 up", "1 down", "1 p1", "1 p2", "1 2 2 3 ok", "1 2 2 3 ok t:2000", "1 #", "1 2 3 #", "1 2 #", "1 back", "ok ok 2 2", "ok ok 2 2 ok t:3000", "ok ok 2 3 4 5 6 ok t:5000",
         "5", "5 down", "5 down down up", "5 p2", "5 p1 p1", "5 ok", "5 ok back", "5 #", "5 * t:200", "5 0 t:200", "5 1", "5 down ok", "5 p2 1", "5 t:1500", "5 back",
         "1", "ok", "ok back", "down ok", "0", "0 back", "0 up", "0 up up", "0 down", "0 down down down", "0 down down down down down down down down down", "0 up up up up up up up up up up up", "0 p2", "0 p2 p2", "0 p1", "0 p1 p1 p1", "0 p2 up", "0 p2 p2 down down", "0 p2 down down down down", "0 ok", "0 #", "0 *", "0 t:1500", "0 2 3",
         "5 #", "5 # up", "5 # down down", "5 # p2", "5 # back", "5 down ok * back 5 #", "5 ok", "p2", "#", "t:2000", "9 down down down down down ok ok"]
runs = [(p, "myid:2321234 vfo:438000000 vfomode:1 t:300 " + a + " t:300 " + t) for p in pokes for a in pre for t in tails]
def one(r): return r, shot(sys.argv[1], r, "a"), shot(sys.argv[2], r, "b")
bad = 0; seen = set()
with ThreadPoolExecutor(max_workers=8) as ex:
    for r, a, b in ex.map(one, runs):
        seen.add(hashlib.md5(a).hexdigest())
        if a != b: bad += 1; print("DIFF", r[0], r[1][:90])
ok = not bad and len(seen) >= 110
print(("ok   " if ok else "FAIL ") + "APRS in Rust and in C: %d runs (%d different results), %d differ" % (len(runs), len(seen), bad))
sys.exit(0 if ok else 1)
P
rm -f $twin; exit $fails
