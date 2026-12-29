#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# VOR (Tools > VOR), the whole app in Rust (src/rust/vor.rs) against its C twin (src/vor_app.c, "make VOR=c"): the same keys are drawn by both (no position,
# the nearest list in four places, a VOR's page with the ident heard right and wrong, no signal, the way to it) and compared pixel for pixel. Needs build/sim.
sim=${SIM:-build/sim}; twin=build/sim_vorc; fails=0
[ -f build/rust/pc/vor.o ] || { echo "ok   (VOR is built from the C twin: nothing to compare)"; exit 0; }
val() { printf '#include "ui.h"\nint v = (int)(%s);\n' "$1" | gcc -Isrc -S -o - -x c - | sed -n 's/.*\.\(word\|long\)[[:space:]]*\([0-9-]*\).*/\2/p' | head -1; }
n=0; for k in $(sed -n 's/^const \(K_[A-Z0-9_]*\): [a-z0-9_]* = \([0-9]*\);.*/\1=\2/p' src/rust/vor.rs); do
	n=$((n+1)); [ "${k#*=}" = "$(val "${k%%=*}")" ] || { echo "FAIL $k in Rust, $(val "${k%%=*}") in ui.h"; fails=1; }
done; [ $n = 0 ] || { echo "FAIL $n of 0 numbers found"; fails=1; }
make -s -n sim VOR=c EXTRA="$EXTRA -Wno-error=implicit-function-declaration" | sed "s|-o build/sim |-o $twin |" | sh 2>/dev/null || { echo "FAIL the simulator doesn't build with the C twin"; exit 1; }
python3 -I - "$sim" "$twin" <<'P' || fails=1
import hashlib, os, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
def shot(sim, script, tag):
    out = "/tmp/vor_test_%s_%d.rgb" % (tag, abs(hash(script)) % 1000000)
    env = dict(os.environ, SIM_FLASH="/nonexistent", SIM_CODEC="1")
    p = subprocess.run([sim, "quiet " + script, out], env=env, stdout=subprocess.PIPE, check=True)
    d = p.stdout + open(out, "rb").read(); os.unlink(out); return d
near = "gpsat:40.64,-73.78 "
pre = ["open:238", "open:238 t:300", "heard:ABCD open:238", near + "open:238", near + "open:238 t:300", near + "open:238 t:1000", "gpsat:51.5,-0.1 open:238", "gpsat:-33.9,151.2 open:238", "gpsat:35.7,139.7 open:238", "gpsat:64.1,-21.9 open:238",
       near + "vfo:113900000 open:238", near + "vfo:113900000 heard:JFK open:238", near + "vfo:113900000 heard:JFK rx:60 open:238", near + "vfo:113900000 heard:XQZW open:238", near + "vfo:113900000 rx:40 open:238", near + "vfo:113900000 heard:J open:238",
       near + "vfo:146520000 open:238", near + "vfo:113900000 utc:261228120000 open:238", near + "utc:261228120000 open:238", "vfo:113900000 open:238", "vfo:113900000 heard:JFK open:238"]
tails = ["", "t:300", "t:600", "t:1000", "ok", "ok t:300", "ok t:600", "ok back", "ok back back", "down", "up", "down down", "up up", "down ok", "up ok", "down down ok", "ok down", "ok up", "ok down down", "ok up up", "ok down ok back down ok", "ok ok",
         "back", "p1", "p2", "ok p2", "ok 5", "ok back ok", "ok down back", "ok down down back down", "ok down t:300 heard:ABC t:300", "ok heard:JFK t:300", "ok heard:ZZZZ t:300", "ok rx:55 t:300", "down down down down down down down ok", "ok #"]
runs = [p + " " + t for p in pre for t in tails]
def one(r): return r, shot(sys.argv[1], r, "a"), shot(sys.argv[2], r, "b")
bad = 0; seen = set()
with ThreadPoolExecutor(max_workers=8) as ex:
    for r, a, b in ex.map(one, runs):
        seen.add(hashlib.md5(a).hexdigest())
        if a != b: bad += 1; print("DIFF", r[:80])
ok = not bad and len(seen) >= 40
print(("ok   " if ok else "FAIL ") + "VOR in Rust and in C: %d runs (%d different results), %d differ" % (len(runs), len(seen), bad))
sys.exit(0 if ok else 1)
P
rm -f $twin; exit $fails
