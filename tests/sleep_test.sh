#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# The sleep timer (Tools), the whole app in Rust (src/rust/sleep.rs) against its C twin (src/sleep_app.c, "make SLEEP=c"): the numbers it reads
# are ui.h's, and the same keys and waiting are drawn by both and compared pixel for pixel. Needs build/sim.
sim=${SIM:-build/sim}; twin=build/sim_sleepc; fails=0
[ -f build/rust/pc/sleep.o ] || { echo "ok   (The sleep timer is built from the C twin: nothing to compare)"; exit 0; }
make -s -n sim SLEEP=c EXTRA="$EXTRA" | sed "s|-o build/sim |-o $twin |" | sh 2>/dev/null || { echo "FAIL the simulator doesn't build with the C twin"; exit 1; }
python3 -I - "$sim" "$twin" <<'P' || fails=1
import hashlib, os, subprocess, sys
def shot(sim, script):
    env = dict(os.environ, SIM_FLASH="/nonexistent", SIM_CODEC="1")
    o = subprocess.run([sim, "quiet " + script, "/tmp/sleep_test.rgb"], env=env, stdout=subprocess.PIPE, check=True).stdout
    return o + open("/tmp/sleep_test.rgb", "rb").read()
S = "set:49,%d "
runs = ["sleepdue", "t:600000 sleepdue"]
for v, m in ((1, 15), (2, 30), (3, 60), (4, 120)):
    ms = m * 60000
    for d in (0, 1000, 30000, ms - 61000, ms - 59000, ms - 5000, ms - 1, ms, ms + 3000):
        runs.append(S % v + ("t:%d sleepdue" % d if d else "sleepdue"))
        if d == ms - 61000: runs.append(S % v + "t:%d t:3000 sleepdue" % d)
runs += [S % 1 + "t:300000 set:49,0 t:900000 sleepdue", S % 2 + "t:300000 set:49,1 t:700000 sleepdue", S % 1 + "t:60000 set:49,1 t:880000 sleepdue", S % 1 + "t:60000 set:49,1 t:850000 sleepdue"]
bad = 0; seen = set()
for sc in runs:
    a, b = shot(sys.argv[1], sc), shot(sys.argv[2], sc); seen.add(hashlib.md5(a).hexdigest())
    if a != b: bad += 1; print("DIFF", sc)
ok = not bad and len(seen) >= 3
print(("ok   " if ok else "FAIL ") + "The sleep timer in Rust and in C: %d runs (%d different results), %d differ" % (len(runs), len(seen), bad))
sys.exit(0 if ok else 1)
P
rm -f $twin; exit $fails
