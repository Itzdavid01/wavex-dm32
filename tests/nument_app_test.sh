#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# Number entry, the whole app in Rust (src/rust/nument.rs) against its C twin (src/nument_app.c, "make NUMENT=c"): the same digits and keys are drawn by
# both (an offset, a talk group, the UTC offset with and without a time, the APRS frequency, a talk group here; saved and refused) and compared pixel for pixel. Needs build/sim.
sim=${SIM:-build/sim}; twin=build/sim_numentc; fails=0
[ -f build/rust/pc/nument.o ] || { echo "ok   (Number entry is built from the C twin: nothing to compare)"; exit 0; }
val() { printf '#include "ui.h"\nint v = (int)(%s);\n' "$1" | gcc -Isrc -S -o - -x c - | sed -n 's/.*\.\(word\|long\)[[:space:]]*\([0-9-]*\).*/\2/p' | head -1; }
n=0; for k in $(sed -n 's/^const \(K_[A-Z0-9_]*\): [a-z0-9_]* = \([0-9]*\);.*/\1=\2/p' src/rust/nument.rs); do
	n=$((n+1)); [ "${k#*=}" = "$(val "${k%%=*}")" ] || { echo "FAIL $k in Rust, $(val "${k%%=*}") in ui.h"; fails=1; }
done; [ $n = 7 ] || { echo "FAIL $n of 7 numbers found"; fails=1; }
make -s -n sim NUMENT=c EXTRA="$EXTRA -Wno-error=implicit-function-declaration" | sed "s|-o build/sim |-o $twin |" | sh 2>/dev/null || { echo "FAIL the simulator doesn't build with the C twin"; exit 1; }
python3 -I - "$sim" "$twin" <<'P' || fails=1
import hashlib, os, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
def shot(sim, script, tag):
    out = "/tmp/nument_test_%s_%d.rgb" % (tag, abs(hash(script)) % 1000000)
    env = dict(os.environ, SIM_FLASH="/nonexistent", SIM_CODEC="1")
    p = subprocess.run([sim, "quiet " + script, out], env=env, stdout=subprocess.PIPE, check=True)
    d = p.stdout + open(out, "rb").read(); os.unlink(out); return d
pre = ["nument:1", "nument:2", "nument:3", "nument:4", "nument:5", "gpsat:41.7,-72.7 nument:3", "utc:261214180500 nument:3", "gpsat:41.7,-72.7 nument:5", "gpsat:41.7,-72.7 nument:2"]
tails = ["", "1 2 3", "7 6 0 0", "7 6 0 0 ok", "7 6 0 0 ok t:500", "# 5 ok", "# 7 6 0 0 ok", "back", "back back", "ok", "1 2 3 ok", "1 2 3 back", "1 2 3 back back back back",
         "up", "up up up", "down", "down down", "down up", "# up", "# down", "5 4 5", "5 4 5 ok", "5 4 5 # ok", "9 9", "9 9 ok", "1 4 0 0", "1 4 0 0 ok", "1 5 0 0 ok", "1 4 4 6 3", "1 4 4 6 3 ok", "1 4 4 6 3 0 ok",
         "1 4 4 6 3 0 back", "1 4 4 6 3 0 back back ok", "9 9 9 9 ok", "1 2 3 4 5 6 7", "1 2 3 4 5 6 7 ok", "1 6 7 7 7 2 1 5 ok", "1 6 7 7 7 2 1 6 ok", "6 5 5 3 5 ok", "6 5 5 3 6 ok", "ok back", "5 up", "up 4"]
runs = [p + " " + t for p in pre for t in tails]
def one(r): return r, shot(sys.argv[1], r, "a"), shot(sys.argv[2], r, "b")
bad = 0; seen = set()
with ThreadPoolExecutor(max_workers=8) as ex:
    for r, a, b in ex.map(one, runs):
        seen.add(hashlib.md5(a).hexdigest())
        if a != b: bad += 1; print("DIFF", r[:70])
ok = not bad and len(seen) >= 60
print(("ok   " if ok else "FAIL ") + "Number entry in Rust and in C: %d runs (%d different results), %d differ" % (len(runs), len(seen), bad))
sys.exit(0 if ok else 1)
P
rm -f $twin; exit $fails
