#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# Games (Snake, Tetris, Flappy, Pac-Man), the whole app in Rust (src/rust/games.rs) against its C twin (src/games_app.c, "make GAMES=c"): the same keys and ticks are drawn by
# both (menu, each game played, game over, back) and compared pixel for pixel. Needs build/sim.
sim=${SIM:-build/sim}; twin=build/sim_gamesc; fails=0
[ -f build/rust/pc/games.o ] || { echo "ok   (Games are built from the C twin: nothing to compare)"; exit 0; }
val() { printf '#include "ui.h"\nint v = (int)(%s);\n' "$1" | gcc -Isrc -S -o - -x c - | sed -n 's/.*\.\(word\|long\)[[:space:]]*\([0-9-]*\).*/\2/p' | head -1; }
n=0; for k in $(sed -n 's/^const \(K_[A-Z0-9_]*\): [a-z0-9_]* = \([0-9]*\);.*/\1=\2/p' src/rust/games.rs); do
	n=$((n+1)); [ "${k#*=}" = "$(val "${k%%=*}")" ] || { echo "FAIL $k in Rust, $(val "${k%%=*}") in ui.h"; fails=1; }
done; [ $n -gt 0 ] || { echo "FAIL no key numbers found"; fails=1; }
make -s -n sim GAMES=c EXTRA="$EXTRA -Wno-error=implicit-function-declaration" | sed "s|-o build/sim |-o $twin |" | sh 2>/dev/null || { echo "FAIL the simulator doesn't build with the C twin"; exit 1; }
python3 -I - "$sim" "$twin" <<'P' || fails=1
import hashlib, os, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
def shot(sim, run, tag):
    poke, script = run
    out = "/tmp/games_test_%s_%d.rgb" % (tag, abs(hash(poke + script)) % 1000000)
    env = dict(os.environ, SIM_FLASH="/nonexistent", SIM_CODEC="1", SIM_POKE=poke)
    p = subprocess.run([sim, "quiet " + script, out], env=env, stdout=subprocess.PIPE, check=True)
    d = p.stdout + open(out, "rb").read(); os.unlink(out); return d
pokes = ["", "v0=1"]
pre = ["open:222", "open:222 down", "open:222 up", "open:222 down down down", "open:222 down down ok", "open:222 ok", "open:222 1", "open:222 2", "open:222 3", "open:222 4"]
keys = ["", "2", "4", "6", "8", "p1", "p2", "up", "down", "0", "#", "ok", "5"]
tails = ["t:300", "t:3000", "t:30000", "back", "back back", "back down ok t:500", "ok t:600 6 t:600 8 t:600 4 t:600", "4 t:900 2 t:900 6 t:900", "2 t:2000 p2 t:2000 8 t:2000 p1 t:2000",
         "t:30000 ok t:2000", "t:60000 ok t:3000 back", "t:20000 back ok", "0 t:100 0 t:100 0 t:100 0 t:10000", "5 t:300 5 t:300 5 t:300 5 t:300 ok ok ok t:5000", "ok ok ok t:1000 # t:1000 # t:1000 0 t:1000 2 t:1000 4 t:1000 6 t:1000"]
runs = [(p, "myid:2321234 vfo:438000000 vfomode:1 t:300 " + a + " t:300 " + k + " t:300 " + t) for p in pokes for a in pre for k in keys for t in tails]
def one(r): return r, shot(sys.argv[1], r, "a"), shot(sys.argv[2], r, "b")
bad = 0; seen = set()
with ThreadPoolExecutor(max_workers=8) as ex:
    for r, a, b in ex.map(one, runs):
        seen.add(hashlib.md5(a).hexdigest())
        if a != b: bad += 1; print("DIFF", r[0], r[1][:90])
ok = not bad and len(seen) >= 40
print(("ok   " if ok else "FAIL ") + "Games in Rust and in C: %d runs (%d different results), %d differ" % (len(runs), len(seen), bad))
sys.exit(0 if ok else 1)
P
rm -f $twin; exit $fails
