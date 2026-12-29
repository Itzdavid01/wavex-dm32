#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# Pager, the whole app in Rust (src/rust/pager.rs) against its C twin (src/pager_app.c, "make PAGER=c"): the same pages and keys are drawn by
# both (no pages, the list, a page read short and long, the channel changed, the capcode filter typed) and compared pixel for pixel. Needs build/sim.
sim=${SIM:-build/sim}; twin=build/sim_pagerc; fails=0
[ -f build/rust/pc/pager.o ] || { echo "ok   (Pager is built from the C twin: nothing to compare)"; exit 0; }
val() { printf '#include "ui.h"\nint v = (int)(%s);\n' "$1" | gcc -Isrc -S -o - -x c - | sed -n 's/.*\.\(word\|long\)[[:space:]]*\([0-9-]*\).*/\2/p' | head -1; }
n=0; for k in $(sed -n 's/^const \(K_[A-Z0-9_]*\): [a-z0-9_]* = \([0-9]*\);.*/\1=\2/p' src/rust/pager.rs); do
	n=$((n+1)); [ "${k#*=}" = "$(val "${k%%=*}")" ] || { echo "FAIL $k in Rust, $(val "${k%%=*}") in ui.h"; fails=1; }
done; [ $n = 0 ] || { echo "FAIL $n of 0 numbers found"; fails=1; }
make -s -n sim PAGER=c EXTRA="$EXTRA -Wno-error=implicit-function-declaration" | sed "s|-o build/sim |-o $twin |" | sh 2>/dev/null || { echo "FAIL the simulator doesn't build with the C twin"; exit 1; }
python3 -I - "$sim" "$twin" <<'P' || fails=1
import hashlib, os, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
def shot(sim, script, tag):
    out = "/tmp/pager_test_%s_%d.rgb" % (tag, abs(hash(script)) % 1000000)
    env = dict(os.environ, SIM_FLASH="/nonexistent", SIM_CODEC="1")
    p = subprocess.run([sim, "quiet " + script, out], env=env, stdout=subprocess.PIPE, check=True)
    d = p.stdout + open(out, "rb").read(); os.unlink(out); return d
pre = ["open:212", "pagedemo open:212", "open:212 pagedemo t:1500", "pagedemo set:0,3 open:212"]
tails = ["", "t:1000", "ok", "ok back", "ok ok", "ok t:1000", "ok down", "down", "down ok", "down down ok", "down down ok back down ok", "down down down ok", "up", "up ok", "down up ok",
         "p1", "p2", "p2 p2", "p1 p1 p1", "p2 p2 p2 p2 p2 p2 p2 p2", "p2 t:1000", "1", "1 2", "1 2 3 4 5 6 7", "1 2 3 4 5 6 7 8", "1 2 3 *", "1 2 3 # ", "1 2 3 4 5 6 7 * * # 5", "* 1", "# 1 1 1 ok", "1 2 3 ok", "1 2 3 ok back",
         "1 2 3 4 5 6 7 ok", "back", "ok back back", "p2 1 2 ok", "p2 ok", "ok p2", "ok 1", "ok *"]
runs = [p + " " + t for p in pre for t in tails]
def one(r): return r, shot(sys.argv[1], r, "a"), shot(sys.argv[2], r, "b")
bad = 0; seen = set()
with ThreadPoolExecutor(max_workers=8) as ex:
    for r, a, b in ex.map(one, runs):
        seen.add(hashlib.md5(a).hexdigest())
        if a != b: bad += 1; print("DIFF", r[:80])
ok = not bad and len(seen) >= 30
print(("ok   " if ok else "FAIL ") + "Pager in Rust and in C: %d runs (%d different results), %d differ" % (len(runs), len(seen), bad))
sys.exit(0 if ok else 1)
P
rm -f $twin; exit $fails
