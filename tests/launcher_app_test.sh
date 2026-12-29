#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# The launcher's screens (the app grid with its pages, tiles and dock, the power-on PIN, About), in Rust (src/rust/launcher.rs) against their C twin
# (src/launcher_app.c, "make LAUNCHER=c"): the same keys are drawn by both and compared pixel for pixel. Needs build/sim.
sim=${SIM:-build/sim}; twin=build/sim_launcherc; fails=0
[ -f build/rust/pc/launcher.o ] || { echo "ok   (the launcher is built from the C twin: nothing to compare)"; exit 0; }
make -s -n sim LAUNCHER=c EXTRA="$EXTRA -Wno-error=implicit-function-declaration" | sed "s|-o build/sim |-o $twin |" | sh 2>/dev/null || { echo "FAIL the simulator doesn't build with the C twin"; exit 1; }
python3 -I - "$sim" "$twin" <<'P' || fails=1
import hashlib, os, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
def shot(sim, run, tag):
    poke, script = run
    out = "/tmp/launcher_test_%s_%d.rgb" % (tag, abs(hash(poke + script)) % 1000000)
    env = dict(os.environ, SIM_FLASH="/nonexistent", SIM_CODEC="1", SIM_POKE=poke)
    p = subprocess.run([sim, "quiet " + script, out], env=env, stdout=subprocess.PIPE, check=True)
    d = p.stdout + open(out, "rb").read(); os.unlink(out); return d
pokes = ["", "v0=1"]
pre = ["apps", "inbox:dmr,1234567,hi_there apps", "inbox:dmr,1234567,hi_there inbox:aprs,K2ABC,hello inbox:dmr,7654321,yo apps", "mycall aprsdemo apps", "set:30,1", "set:30,1 1 1 1 1", "set:30,1 1 2 3 4 1 2 3 4", "set:30,1 1 2 3 4 1 2 3 5", "set:30,1 1 2 3 4 1 2 3 5 1 2 3 4"]
tails = ["", "t:300", "down", "up", "down down", "up up", "p1", "p2", "p1 p1", "p2 p2", "p2 p2 p2 p2 p2 p2 p2 p2 p2 p2", "p1 p1 p1 p1 p1 p1 p1 p1 p1 p1 p1", "0", "0 0", "0 0 0", "down down down down", "down down down down down down down down down down down down",
         "up up up up up", "up up up up up up up up up up up up", "1", "2", "3 back", "ok back", "ok back down", "back", "p1 ok", "p1 p1 ok", "p1 p1 p1 ok", "p1 p1 p1 ok down ok", "p1 ok up ok", "p1 ok up ok back back", "p1 ok up ok back back back",
         "p2 p2 p2 p2 down down up up", "down p2 up p1", "0 p2 down 0 up", "9", "9 back", "4 back", "5 back", "6 back", "7 back", "8 back", "0 9 back", "0 0 1 back", "1 1 1", "2 2 2", "3 3 3", "3 4 5 6", "back 1", "t:2000 down"]
runs = [(p, "myid:2321234 vfo:438000000 vfomode:1 t:300 " + a + " t:300 " + t) for p in pokes for a in pre for t in tails]
def one(r): return r, shot(sys.argv[1], r, "a"), shot(sys.argv[2], r, "b")
bad = 0; seen = set()
with ThreadPoolExecutor(max_workers=8) as ex:
    for r, a, b in ex.map(one, runs):
        seen.add(hashlib.md5(a).hexdigest())
        if a != b: bad += 1; print("DIFF", r[0], r[1][:90])
ok = not bad and len(seen) >= 40
print(("ok   " if ok else "FAIL ") + "launcher in Rust and in C: %d runs (%d different results), %d differ" % (len(runs), len(seen), bad))
sys.exit(0 if ok else 1)
P
rm -f $twin; exit $fails
