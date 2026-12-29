#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# Morse and the CW beacon, the whole apps in Rust (src/rust/morse.rs) against their C twin (src/morse_app.c, "make MORSE=c"): the same keys are drawn by
# both (SSTV waiting, a frequency typed, kept, out of range, erased; the send page; SSDV with no picture, the frequency and speed changed, cleared) and compared pixel for pixel. Needs build/sim.
sim=${SIM:-build/sim}; twin=build/sim_morsec; fails=0
[ -f build/rust/pc/morse.o ] || { echo "ok   (Picture receive is built from the C twin: nothing to compare)"; exit 0; }
val() { printf '#include "ui.h"\nint v = (int)(%s);\n' "$1" | gcc -Isrc -S -o - -x c - | sed -n 's/.*\.\(word\|long\)[[:space:]]*\([0-9-]*\).*/\2/p' | head -1; }
n=0; for k in $(sed -n 's/^const \(K_[A-Z0-9_]*\): [a-z0-9_]* = \([0-9]*\);.*/\1=\2/p' src/rust/morse.rs); do
	n=$((n+1)); [ "${k#*=}" = "$(val "${k%%=*}")" ] || { echo "FAIL $k in Rust, $(val "${k%%=*}") in ui.h"; fails=1; }
done; [ $n = 0 ] || { echo "FAIL $n of 0 numbers found"; fails=1; }
make -s -n sim MORSE=c EXTRA="$EXTRA -Wno-error=implicit-function-declaration" | sed "s|-o build/sim |-o $twin |" | sh 2>/dev/null || { echo "FAIL the simulator doesn't build with the C twin"; exit 1; }
python3 -I - "$sim" "$twin" <<'P' || fails=1
import hashlib, os, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
def shot(sim, script, tag):
    out = "/tmp/morse_test_%s_%d.rgb" % (tag, abs(hash(script)) % 1000000)
    env = dict(os.environ, SIM_FLASH="/nonexistent", SIM_CODEC="1")
    p = subprocess.run([sim, "quiet " + script, out], env=env, stdout=subprocess.PIPE, check=True)
    d = p.stdout + open(out, "rb").read(); os.unlink(out); return d
pre = ["open:225", "open:225 3 3 3 2 2", "open:225 4 4 6 6 6 6 7 7 7", "open:225 5 5 5 5 5 5 5 5 5 5 5 5 5 5 5 5 5 5 5 5 5 5 5 5 5 5 5 5 5 5 5 5 5 5 5", "open:225 p1 p1 p2", "open:225 down", "open:225 up", "mycall open:225 down", "mycall open:225 down down"]
tails = ["", "t:500", "4 4", "4 4 t:1500", "back", "4 4 back", "4 4 back back back", "p1", "p2 p2 p2", "p1 p1 p1 p1 p1 p1 p1 p1 p1 p1 p1 p1 p1 p1 p1 p1 p1 p1", "*", "* *", "* * *", "* t:300 *",
         "down", "down down", "down down down down down down", "down up", "down p2", "down down p2", "down down down p2", "down down down down p2 p2", "down ok", "down ok ok", "down p1", "down down ok", "down down p1 p1", "down down down ok ok ok ok",
         "down down down down ok ok ok", "down down down down p1 p1 p1 p1 p1 p1", "down ok ok ok ok ok ok ok ok", "down p2 p2 p2 p2 p2", "down t:1000", "down t:5000", "down p2 t:1000", "down ok ok t:2000", "down down ok ok t:1000", "down down down ok t:1000",
         "down up up", "down up", "down up down", "down down up back"]
runs = [p + " " + t for p in pre for t in tails]
def one(r): return r, shot(sys.argv[1], r, "a"), shot(sys.argv[2], r, "b")
bad = 0; seen = set()
with ThreadPoolExecutor(max_workers=8) as ex:
    for r, a, b in ex.map(one, runs):
        seen.add(hashlib.md5(a).hexdigest())
        if a != b: bad += 1; print("DIFF", r[:80])
ok = not bad and len(seen) >= 20
print(("ok   " if ok else "FAIL ") + "Morse in Rust and in C: %d runs (%d different results), %d differ" % (len(runs), len(seen), bad))
sys.exit(0 if ok else 1)
P
rm -f $twin; exit $fails
