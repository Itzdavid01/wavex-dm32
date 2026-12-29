#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# The list toolkit's drawing (list rows of both kinds, Settings rows, the scroll bar and the hint), in Rust (src/rust/lists.rs) against its C twin
# (src/lists_app.c, "make LISTS=c"): lists of apps and Settings are drawn by both and compared pixel for pixel. Needs build/sim.
sim=${SIM:-build/sim}; twin=build/sim_listsc; fails=0
[ -f build/rust/pc/lists.o ] || { echo "ok   (the lists are built from the C twin: nothing to compare)"; exit 0; }
make -s -n sim LISTS=c EXTRA="$EXTRA -Wno-error=implicit-function-declaration" | sed "s|-o build/sim |-o $twin |" | sh 2>/dev/null || { echo "FAIL the simulator doesn't build with the C twin"; exit 1; }
python3 -I - "$sim" "$twin" <<'P' || fails=1
import hashlib, os, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
def shot(sim, run, tag):
    poke, script = run
    out = "/tmp/lists_test_%s_%d.rgb" % (tag, abs(hash(poke + script)) % 1000000)
    env = dict(os.environ, SIM_FLASH="/nonexistent", SIM_CODEC="1", SIM_POKE=poke)
    p = subprocess.run([sim, "quiet " + script, out], env=env, stdout=subprocess.PIPE, check=True)
    d = p.stdout + open(out, "rb").read(); os.unlink(out); return d
pokes = ["", "v0=1"]
SET = "apps p1 ok"
pre = ["open:203", "open:204", "open:205", "open:206", "open:207", "mycall aprsdemo open:207", "open:248", "inbox:dmr,1234567,hi_there inbox:aprs,K2ABC,hello_there_how_are_you_today_this_is_a_long_message_to_wrap inbox:dmr,7654321,yo open:248",
       "open:212", "pagedemo open:212", "open:226", "open:213", "open:216", "open:238", "open:243", "open:250", "mycall aprsdemo open:207 ok * back open:207",
       SET, SET + " down", SET + " down down", SET + " down down down down", SET + " up", SET + " up up", SET + " ok", SET + " down ok", SET + " down down ok", SET + " down down down ok", SET + " up ok", SET + " up up ok", SET + " up up up ok", SET + " up up up up ok"]
tails = ["", "t:300", "down", "up", "down down", "up up", "down down down down down down", "up up up up up up up", "down down down down down down down down down down down down down down down down", "ok", "ok back", "ok down ok", "p2", "p1", "p2 p2", "ok p2", "ok p2 p2", "ok p1", "ok p2 down p2", "ok #", "ok down down down p2 p2", "ok down down down down down down down", "ok down down down down down down down down down down down down down down ok",
         "ok down down down down down down down down down down down down down down down down down down ok p2", "back", "back back", "ok back back", "t:1500", "down t:1500", "ok down down down p2 t:1500"]
runs = [(p, "myid:2321234 vfo:438000000 vfomode:1 t:300 " + a + " t:300 " + t) for p in pokes for a in pre for t in tails]
def one(r): return r, shot(sys.argv[1], r, "a"), shot(sys.argv[2], r, "b")
bad = 0; seen = set()
with ThreadPoolExecutor(max_workers=8) as ex:
    for r, a, b in ex.map(one, runs):
        seen.add(hashlib.md5(a).hexdigest())
        if a != b: bad += 1; print("DIFF", r[0], r[1][:90])
ok = not bad and len(seen) >= 80
print(("ok   " if ok else "FAIL ") + "lists in Rust and in C: %d runs (%d different results), %d differ" % (len(runs), len(seen), bad))
sys.exit(0 if ok else 1)
P
rm -f $twin; exit $fails
