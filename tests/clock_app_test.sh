#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# Clock, the whole app in Rust (src/rust/clock.rs) against its C twin (src/clock_app.c, "make CLOCK=c"): the same time, keys and waiting are drawn by
# both (no time, the GPS time in 12 and 24 h, the stopwatch, the timer, the time typed, the radio's clock page) and compared pixel for pixel. Needs build/sim.
sim=${SIM:-build/sim}; twin=build/sim_clockc; fails=0
[ -f build/rust/pc/clock.o ] || { echo "ok   (Clock is built from the C twin: nothing to compare)"; exit 0; }
val() { printf '#include "ui.h"\nint v = (int)(%s);\n' "$1" | gcc -Isrc -S -o - -x c - | sed -n 's/.*\.\(word\|long\)[[:space:]]*\([0-9-]*\).*/\2/p' | head -1; }
n=0; for k in $(sed -n 's/^const \(K_[A-Z0-9_]*\): [a-z0-9_]* = \([0-9]*\);.*/\1=\2/p' src/rust/clock.rs); do
	n=$((n+1)); [ "${k#*=}" = "$(val "${k%%=*}")" ] || { echo "FAIL $k in Rust, $(val "${k%%=*}") in ui.h"; fails=1; }
done; [ $n = 6 ] || { echo "FAIL $n of 6 numbers found"; fails=1; }
make -s -n sim CLOCK=c EXTRA="$EXTRA -Wno-error=implicit-function-declaration" | sed "s|-o build/sim |-o $twin |" | sh 2>/dev/null || { echo "FAIL the simulator doesn't build with the C twin"; exit 1; }
python3 -I - "$sim" "$twin" <<'P' || fails=1
import hashlib, os, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
import re
src = open("src/ui.c").read(); en = src[src.index("enum { SET_MODE"):]; en = en[:en.index("}")]
HOURS = [x.strip() for x in en[en.index("{") + 1:].replace("\n", " ").split(",")].index("SET_HOURS")
def shot(sim, script, tag):
    out = "/tmp/clock_test_%s_%d.rgb" % (tag, abs(hash(script)) % 1000000)
    env = dict(os.environ, SIM_FLASH="/nonexistent", SIM_CODEC="1")
    p = subprocess.run([sim, "quiet " + script, out], env=env, stdout=subprocess.PIPE, check=True)
    d = p.stdout + open(out, "rb").read(); os.unlink(out); return d
pre = ["open:214", "gpsat:41.7,-72.7 open:214", "gpsat:41.7,-72.7 tz:6 open:214", "gpsat:41.7,-72.7 tz:0 open:214", "utc:261214180500 open:214", "utc:261214180500 tz:11 set:%d,1 open:214" % HOURS, "gpsat:41.7,-72.7 set:%d,0 open:214" % HOURS,
       "gpsat:41.7,-72.7 t:5000 open:214", "gpsat:41.7,-72.7 open:214 t:100000", "gpsat:41.7,-72.7 t:70000 open:214", "gpsat:41.7,-72.7 t:6000000 open:214"]
tails = ["", "t:1000", "ok", "ok t:350", "ok t:1500 ok", "ok t:1500 ok t:500 *", "*", "# t:1000", "# 1 5", "# 1 5 ok t:3000", "# 1 5 ok t:3000 ok", "# 2 ok t:121000", "# 1 ok t:61000 ok",
         "# 1 ok t:61000 5 # #", "# * ok", "up", "up t:1100", "up t:2500", "up ok", "up back", "up 5", "up up", "down", "down down", "down 1", "down 1 2", "down 1 2 3 0", "down 1 2 3 0 ok", "down 1 2 3 0 ok t:2000",
       "down 1 2 3 0 0 1 0 1 2 6 ok", "down 2 5 9 9 ok", "down 1 2 3 0 0 1 * * 2 ok", "down 9 9 9 9 0 0 0 0 0 0 0 ok", "down 1 2 3 * * * * *", "down 1 2 3 0 0 3 1 2 7 4 ok", "down t:1000", "down * 1 ok", "down up", "down 1 2 3 up", "back"]
runs = [p + " " + t for p in pre for t in tails]
def one(r): return r, shot(sys.argv[1], r, "a"), shot(sys.argv[2], r, "b")
bad = 0; seen = set()
with ThreadPoolExecutor(max_workers=8) as ex:
    for r, a, b in ex.map(one, runs):
        seen.add(hashlib.md5(a).hexdigest())
        if a != b: bad += 1; print("DIFF", r[:70])
ok = not bad and len(seen) >= 60
print(("ok   " if ok else "FAIL ") + "Clock in Rust and in C: %d runs (%d different results), %d differ" % (len(runs), len(seen), bad))
sys.exit(0 if ok else 1)
P
rm -f $twin; exit $fails
