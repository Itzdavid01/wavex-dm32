#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# The Call app's screens, the whole app in Rust (src/rust/call.rs) against their C twin (src/call_app.c, "make CALL=c"): the same keys are drawn by
# both (SSTV waiting, a frequency typed, kept, out of range, erased; the send page; SSDV with no picture, the frequency and speed changed, cleared) and compared pixel for pixel. Needs build/sim.
sim=${SIM:-build/sim}; twin=build/sim_callc; fails=0
[ -f build/rust/pc/call.o ] || { echo "ok   (Picture receive is built from the C twin: nothing to compare)"; exit 0; }
val() { printf '#include "ui.h"\nint v = (int)(%s);\n' "$1" | gcc -Isrc -S -o - -x c - | sed -n 's/.*\.\(word\|long\)[[:space:]]*\([0-9-]*\).*/\2/p' | head -1; }
n=0; for k in $(sed -n 's/^const \(K_[A-Z0-9_]*\): [a-z0-9_]* = \([0-9]*\);.*/\1=\2/p' src/rust/call.rs); do
	n=$((n+1)); [ "${k#*=}" = "$(val "${k%%=*}")" ] || { echo "FAIL $k in Rust, $(val "${k%%=*}") in ui.h"; fails=1; }
done; [ $n = 0 ] || { echo "FAIL $n of 0 numbers found"; fails=1; }
make -s -n sim CALL=c EXTRA="$EXTRA -Wno-error=implicit-function-declaration" | sed "s|-o build/sim |-o $twin |" | sh 2>/dev/null || { echo "FAIL the simulator doesn't build with the C twin"; exit 1; }
python3 -I - "$sim" "$twin" <<'P' || fails=1
import hashlib, os, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
def shot(sim, script, tag):
    out = "/tmp/call_test_%s_%d.rgb" % (tag, abs(hash(script)) % 1000000)
    env = dict(os.environ, SIM_FLASH="/nonexistent", SIM_CODEC="1")
    p = subprocess.run([sim, "quiet " + script, out], env=env, stdout=subprocess.PIPE, check=True)
    d = p.stdout + open(out, "rb").read(); os.unlink(out); return d
D = "2 3 2 9 9 9 9"
pre = ["open:226", "myid:2321234 open:226", "myid:2321234 open:226 1 2 3 4 5 6 7 8 9", "myid:2321234 open:226 1 2 3 4 5 6 7 8 9 0 1 2 3 4 5 6 7 8 9 0", "myid:2321234 open:226 3 1 3 6 0 0 1", "myid:2321234 open:226 " + D, "myid:2321234 open:226 8 8 8 back",
       "myid:2321234 t:200 sig:R t:300", "myid:2321234 t:200 sig:R t:300 ok t:300", "myid:2321234 open:226 " + D + " ok t:500", "myid:2321234 open:226 " + D + " ok t:5000", "myid:2321234 open:226 " + D + " ok t:2000 back t:300 p1",
       "myid:2321234 open:226 p1", "myid:2321234 open:226 p1 p1", "myid:2321234 open:226 p2", "myid:2321234 open:226 " + D + " ok t:1000 back t:2000 open:226 p1 down up"]
tails = ["", "t:500", "ok", "ok t:300", "down", "up", "down down", "p1", "p2", "p1 p1", "p1 p2", "p1 p1 p1", "back", "back back", "* ", "#", "1 *", "1 #", "5 p1", "5 p2", "7 9 ok", "ok t:2000", "ok t:5000 p1 p2 t:1500", "ok t:300 p1 p1", "ok t:300 p2 t:600 p2 t:600",
         "ok t:3000 ok t:300", "ok t:3000 back t:300", "ok t:3000 back t:2000", "ok t:3000 back t:300 p1", "ok t:20000", "ok t:34000", "ok t:34000 t:3000", "t:5000", "t:20000", "0 1 2", "ok down ok", "down ok t:300", "ok p1 p1 ok", "p1 down ok t:300", "p1 p1 down ok t:300",
         "sig:R t:500", "sig:R t:500 ok t:2000", "sig:R t:500 back t:300", "sig:R t:9000", "sig:R t:500 ok p1 t:300", "sig:A t:300", "sig:D t:300", "sig:E t:300", "sig:L t:300", "sig:P t:300", "sig:Q t:300"]
runs = [p + " " + t for p in pre for t in tails]
def one(r): return r, shot(sys.argv[1], r, "a"), shot(sys.argv[2], r, "b")
bad = 0; seen = set()
with ThreadPoolExecutor(max_workers=8) as ex:
    for r, a, b in ex.map(one, runs):
        seen.add(hashlib.md5(a).hexdigest())
        if a != b: bad += 1; print("DIFF", r[:80])
ok = not bad and len(seen) >= 40
print(("ok   " if ok else "FAIL ") + "Call in Rust and in C: %d runs (%d different results), %d differ" % (len(runs), len(seen), bad))
sys.exit(0 if ok else 1)
P
rm -f $twin; exit $fails
