#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# Satellites (Apps > SAT), the whole app in Rust (src/rust/sat.rs) against its C twin (src/sat_app.c, "make SAT=c"): the same keys are drawn by both (no fix, the list at
# three times and places, a satellite's figures, sky and pointing pages, tuned, trimmed, the tone) and compared pixel for pixel. Needs build/sim.
sim=${SIM:-build/sim}; twin=build/sim_satc; fails=0
[ -f build/rust/pc/sat.o ] || { echo "ok   (Satellites is built from the C twin: nothing to compare)"; exit 0; }
val() { printf '#include "ui.h"\nint v = (int)(%s);\n' "$1" | gcc -Isrc -S -o - -x c - | sed -n 's/.*\.\(word\|long\)[[:space:]]*\([0-9-]*\).*/\2/p' | head -1; }
n=0; for k in $(sed -n 's/^const \(K_[A-Z0-9_]*\): [a-z0-9_]* = \([0-9]*\);.*/\1=\2/p' src/rust/sat.rs); do
	n=$((n+1)); [ "${k#*=}" = "$(val "${k%%=*}")" ] || { echo "FAIL $k in Rust, $(val "${k%%=*}") in ui.h"; fails=1; }
done; [ $n = 0 ] || { echo "FAIL $n of 0 numbers found"; fails=1; }
make -s -n sim SAT=c EXTRA="$EXTRA -Wno-error=implicit-function-declaration" | sed "s|-o build/sim |-o $twin |" | sh 2>/dev/null || { echo "FAIL the simulator doesn't build with the C twin"; exit 1; }
python3 -I - "$sim" "$twin" <<'P' || fails=1
import hashlib, os, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
def shot(sim, script, tag):
    out = "/tmp/sat_test_%s_%d.rgb" % (tag, abs(hash(script)) % 1000000)
    env = dict(os.environ, SIM_FLASH="/nonexistent", SIM_CODEC="1")
    p = subprocess.run([sim, "quiet " + script, out], env=env, stdout=subprocess.PIPE, check=True)
    d = p.stdout + open(out, "rb").read(); os.unlink(out); return d
A = "gpsat:45.00,-10.00 utc:261214180500 t:2000 "
pre = ["open:208", "open:208 t:2000", "utc:261214180500 open:208 t:2000", "gpsat:45.00,-10.00 open:208 t:2000", A + "open:208 t:2000", A + "open:208 t:8000", A + "open:208 t:20000",
       "gpsat:45.00,-10.00 utc:261214230000 t:2000 open:208 t:2000", "gpsat:45.00,-10.00 utc:261215030000 t:2000 open:208 t:3000", "gpsat:-33.90,151.20 utc:261214180500 t:2000 open:208 t:3000",
       "gpsat:64.10,-21.90 utc:261214120000 t:2000 open:208 t:3000", "gpsat:0.00,0.00 utc:270601000000 t:2000 open:208 t:3000", "gpsat:45.00,-10.00 utc:270601000000 t:2000 open:208 t:2000"]
tails = ["", "t:1000", "t:5000", "down", "down down", "up", "ok", "ok t:1000", "ok t:6000", "ok t:30000", "down ok", "down down ok", "down down down ok", "down down down down ok", "ok ok", "ok ok t:1000", "ok down", "ok down t:1000", "ok down down", "ok down down t:2000",
         "ok down down down", "ok up", "ok up up", "ok *", "ok * * *", "ok #", "ok # # # #", "ok # *", "ok 0", "ok 0 0", "ok ok *", "ok ok # 0", "ok down 0", "ok down ok", "ok down down ok", "ok down ok *", "ok down down # #", "ok back", "ok back down ok", "ok back back", "ok ok back", "ok t:3000 t:3000",
         "ok down t:3000 down t:3000", "ok down down t:3000 down", "back", "5", "ok 5", "ok p1", "ok p2"]
runs = [p + " " + t for p in pre for t in tails]
def one(r): return r, shot(sys.argv[1], r, "a"), shot(sys.argv[2], r, "b")
bad = 0; seen = set()
with ThreadPoolExecutor(max_workers=8) as ex:
    for r, a, b in ex.map(one, runs):
        seen.add(hashlib.md5(a).hexdigest())
        if a != b: bad += 1; print("DIFF", r[:80])
ok = not bad and len(seen) >= 40
print(("ok   " if ok else "FAIL ") + "Satellites in Rust and in C: %d runs (%d different results), %d differ" % (len(runs), len(seen), bad))
sys.exit(0 if ok else 1)
P
rm -f $twin; exit $fails
