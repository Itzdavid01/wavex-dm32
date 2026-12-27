#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# Signals , the whole app in Rust (src/rust/signals.rs) against its C twin (src/signals_app.c, "make SIGNALS=c"): the numbers it reads
# are ui.h's, and the same keys and waiting are drawn by both and compared pixel for pixel. Needs build/sim.
sim=${SIM:-build/sim}; twin=build/sim_signalsc; fails=0
[ -f build/rust/pc/signals.o ] || { echo "ok   (Signals is built from the C twin: nothing to compare)"; exit 0; }
make -s -n sim SIGNALS=c EXTRA="$EXTRA" | sed "s|-o build/sim |-o $twin |" | sh 2>/dev/null || { echo "FAIL the simulator doesn't build with the C twin"; exit 1; }
python3 -I - "$sim" "$twin" <<'P' || fails=1
import hashlib, os, subprocess, sys
def shot(sim, script, env2={}):
    env = dict(os.environ, SIM_FLASH="/nonexistent", SIM_CODEC="1", **env2)
    subprocess.run([sim, "quiet " + script, "/tmp/signals_test.rgb"], env=env, stdout=subprocess.DEVNULL, check=True)
    return open("/tmp/signals_test.rgb", "rb").read()
O = "open:220"
cw = ["", "CQ_CQ", "CQ_CQ_DE_N0CALL_K", "ABCDEFGHIJKLMNOPQRSTUVWXYZ_0123456789_ABCDEF"]
runs = [(O, {}), (O + " *", {})]
for c in cw:
    runs += [(O + " heard:" + c, {}), (O + " heard:" + c + " heard2:123A*#,1A2B,1,128,18,3", {}), (O + " heard:" + c + " heard2:-,0F00,1,0,0,2 *", {}), (O + " heard2:9,BEEF,5,0,25,1 t:600", {})]
bad = 0; seen = set()
for sc, e in runs:
    a, b = shot(sys.argv[1], sc, e), shot(sys.argv[2], sc, e); seen.add(hashlib.md5(a).hexdigest())
    if a != b: bad += 1; print("DIFF", sc, e)
ok = not bad and len(seen) >= 8
print(("ok   " if ok else "FAIL ") + "Signals in Rust and in C: %d runs (%d different pictures), %d differ" % (len(runs), len(seen), bad))
sys.exit(0 if ok else 1)
P
rm -f $twin; exit $fails
