#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# FM radio, the whole app in Rust (src/rust/fm.rs) against its C twin (src/fm_app.c, "make FM=c"): the same keys are drawn by both (off, the chip that
# does not answer, a frequency typed, the presets saved, opened, picked and deleted, P1 P2 tuning) and compared pixel for pixel. Needs build/sim.
sim=${SIM:-build/sim}; twin=build/sim_fmc; fails=0
[ -f build/rust/pc/fm.o ] || { echo "ok   (FM radio is built from the C twin: nothing to compare)"; exit 0; }
val() { printf '#include "ui.h"\nint v = (int)(%s);\n' "$1" | gcc -Isrc -S -o - -x c - | sed -n 's/.*\.\(word\|long\)[[:space:]]*\([0-9-]*\).*/\2/p' | head -1; }
n=0; for k in $(sed -n 's/^const \(K_[A-Z0-9_]*\): [a-z0-9_]* = \([0-9]*\);.*/\1=\2/p' src/rust/fm.rs); do
	n=$((n+1)); [ "${k#*=}" = "$(val "${k%%=*}")" ] || { echo "FAIL $k in Rust, $(val "${k%%=*}") in ui.h"; fails=1; }
done; [ $n = 0 ] || { echo "FAIL $n of 0 numbers found"; fails=1; }
make -s -n sim FM=c EXTRA="$EXTRA -Wno-error=implicit-function-declaration" | sed "s|-o build/sim |-o $twin |" | sh 2>/dev/null || { echo "FAIL the simulator doesn't build with the C twin"; exit 1; }
python3 -I - "$sim" "$twin" <<'P' || fails=1
import hashlib, os, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
def shot(sim, script, tag):
    out = "/tmp/fm_test_%s_%d.rgb" % (tag, abs(hash(script)) % 1000000)
    env = dict(os.environ, SIM_FLASH="/nonexistent", SIM_CODEC="1")
    p = subprocess.run([sim, "quiet " + script, out], env=env, stdout=subprocess.PIPE, check=True)
    d = p.stdout + open(out, "rb").read(); os.unlink(out); return d
pre = ["rdsdemo open:211 ok", "rdsdemo open:211 ok t:2000", "rdsdemo open:211 ok p2 # ", "rdsdemo t:100 open:211 ok 1 0 1 1", "open:211 ok rdsdemo t:2000", "open:211", "open:211 ok", "open:211 ok t:3000", "open:211 ok p2", "open:211 ok p1 p1", "open:211 p2 p2 p2", "open:211 1 0 1", "open:211 1 0 1 1", "open:211 9 9 9", "open:211 9", "open:211 2", "open:211 1 5 0 0",
       "open:211 ok # # *", "open:211 ok p2 # p2 # p2 # *", "open:211 ok p2 # p2 # p2 # p2 # p2 # p2 # p2 # p2 # p2 # p2 # *", "open:211 *", "open:211 ok 1 0 1 1 * 1 0 0 9 # p2 #"]
tails = ["", "t:1000", "t:5000", "ok", "ok ok", "up", "down", "ok up", "ok down", "p1", "p2", "p1 p2 p2", "back", "# ", "*", "* *", "* down", "* down down", "* up", "* ok", "* 1", "* 2", "* 9", "* back", "* # ",
         "* down *", "* down down *", "* down ok", "* down down ok", "* back *", "* 1 back", "1", "1 0", "1 0 1", "1 0 1 1", "1 0 1 1 back", "1 0 1 *", "1 0 1 * *", "1 0 1 ok", "9 9", "9 9 9", "9 9 9 ok", "9 back", "0 0 0 ok", "9 8 7 ok", "1 1 0 0 ok", "1 1 0 0",
         "ok t:4000", "p2 t:2500 ok", "# t:1000", "* # t:3000", "back back"]
runs = [p + " " + t for p in pre for t in tails]
def one(r): return r, shot(sys.argv[1], r, "a"), shot(sys.argv[2], r, "b")
bad = 0; seen = set()
with ThreadPoolExecutor(max_workers=8) as ex:
    for r, a, b in ex.map(one, runs):
        seen.add(hashlib.md5(a).hexdigest())
        if a != b: bad += 1; print("DIFF", r[:80])
ok = not bad and len(seen) >= 40
print(("ok   " if ok else "FAIL ") + "FM radio in Rust and in C: %d runs (%d different results), %d differ" % (len(runs), len(seen), bad))
sys.exit(0 if ok else 1)
P
rm -f $twin; exit $fails
