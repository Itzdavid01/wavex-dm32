#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# The land map's screen (the MAP tile), the whole of it in Rust (src/rust/mapscreen.rs) against its C twin (src/landmap_app.c,
# "make MAPSCREEN=c"): the numbers it reads are landmap.h's and ui.h's, and the same stations, zoom and keys are drawn by both and
# compared pixel for pixel. Needs build/sim.
sim=${SIM:-build/sim}; twin=build/sim_mapc; fails=0
[ -f build/rust/pc/mapscreen.o ] || { echo "ok   (the land map's screen is built from the C twin: nothing to compare)"; exit 0; }
val() { printf '#include "ui.h"\n#include "landmap.h"\nint v = (int)(%s);\n' "$1" | gcc -Isrc -S -o - -x c - | sed -n 's/.*\.\(word\|long\)[[:space:]]*\([0-9-]*\).*/\2/p' | head -1; }
n=0; for k in $(sed -n 's/^const \(\(K\|LM\)_[A-Z0-9_]*\): [a-z0-9_]* = \([0-9A-Fa-fx_]*\);.*/\1=\3/p' src/rust/mapscreen.rs ); do
	n=$((n+1)); v=$(echo "${k#*=}" | tr -d _); [ "$(($v))" = "$(val "${k%%=*}")" ] || { echo "FAIL $k in Rust, $(val "${k%%=*}") in the headers"; fails=1; }
done; [ $n = 11 ] || { echo "FAIL $n of 11 numbers found"; fails=1; }
make -s -n sim MAPSCREEN=c EXTRA="$EXTRA" | sed "s|-o build/sim |-o $twin |" | sh 2>/dev/null || { echo "FAIL the simulator doesn't build with the C twin"; exit 1; }
python3 -I - "$sim" "$twin" <<'P' || fails=1
import hashlib, os, subprocess, sys
STN = "KP4SJU-9>APRS:!1826.50N/06609.00W>San Juan mobile|NP3A>APRS:!1759.00N/06641.00W#Ponce digi|KP4MAY>APRS:=1812.00N/06703.00W-Mayaguez home|WP4VQ-7>APRS:!1818.60N/06530.00W>Culebra|KD2FX-5>APRS:!4044.00N/07355.00W[New York"
def shot(sim, script, stations):
    env = dict(os.environ, SIM_FLASH="/nonexistent", SIM_CODEC="1")
    if stations: env["SIM_APRS"] = STN
    subprocess.run([sim, "quiet " + ("aprsenv " if stations else "") + script, "/tmp/mapscreen_test.rgb"], env=env, stdout=subprocess.DEVNULL, check=True)
    return open("/tmp/mapscreen_test.rgb", "rb").read()
MAP = "open:256"
runs = []
for st in (False, True):
    for tail in ("", "t:300", "up", "up up", "up up up", "up up up up", "up up up down", "down", "p1", "p1 p1", "p2", "p2 p2 p2", "p1 up", "p1 p1 up up", "p2 up up up", "p1 p1 p1 up up up up t:300",
                 "ok", "ok back", "0", "0 back", "back", "1 2 3", "p1 ok", "p2 p2 up ok back up", "up p2 p1 p1 p1 p1 p1 p1 p1 p1 p1 p1"):
        runs.append((MAP + " " + tail, st))
bad = 0; seen = set()
for sc, st in runs:
    a, b = shot(sys.argv[1], sc, st), shot(sys.argv[2], sc, st); seen.add(hashlib.md5(a).hexdigest())
    if a != b: bad += 1; print("DIFF", sc, st)
ok = not bad and len(seen) >= 25
print(("ok   " if ok else "FAIL ") + "The land map's screen in Rust and in C: %d runs (%d different pictures), %d differ" % (len(runs), len(seen), bad))
sys.exit(0 if ok else 1)
P
rm -f $twin; exit $fails
