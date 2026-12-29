#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# GPS, the whole app in Rust (src/rust/gps.rs) against its C twin (src/gps_app.c, "make GPS=c"): the same satellites, fixes, keys and waiting are drawn by
# both (no data, a sky of three constellations, a lost fix, units, degrees and minutes, GPS off, the compass page) and compared pixel for pixel. Needs build/sim.
sim=${SIM:-build/sim}; twin=build/sim_gpsc; fails=0
[ -f build/rust/pc/gps.o ] || { echo "ok   (GPS is built from the C twin: nothing to compare)"; exit 0; }
val() { printf '#include "ui.h"\nint v = (int)(%s);\n' "$1" | gcc -Isrc -S -o - -x c - | sed -n 's/.*\.\(word\|long\)[[:space:]]*\([0-9-]*\).*/\2/p' | head -1; }
n=0; for k in $(sed -n 's/^const \(K_[A-Z0-9_]*\): [a-z0-9_]* = \([0-9]*\);.*/\1=\2/p' src/rust/gps.rs); do
	n=$((n+1)); [ "${k#*=}" = "$(val "${k%%=*}")" ] || { echo "FAIL $k in Rust, $(val "${k%%=*}") in ui.h"; fails=1; }
done; [ $n = 4 ] || { echo "FAIL $n of 4 numbers found"; fails=1; }
make -s -n sim GPS=c EXTRA="$EXTRA -Wno-error=implicit-function-declaration" | sed "s|-o build/sim |-o $twin |" | sh 2>/dev/null || { echo "FAIL the simulator doesn't build with the C twin"; exit 1; }
python3 -I - "$sim" "$twin" <<'P' || fails=1
import hashlib, os, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
def shot(sim, script, tag):
    out = "/tmp/gps_test_%s_%d.rgb" % (tag, abs(hash(script)) % 1000000)
    env = dict(os.environ, SIM_FLASH="/nonexistent", SIM_CODEC="1")
    p = subprocess.run([sim, "quiet " + script, out], env=env, stdout=subprocess.PIPE, check=True)
    d = p.stdout + open(out, "rb").read(); os.unlink(out); return d
sky = ("nmea:GPGSV,3,1,11,05,45,120,40,07,20,300,25,13,70,010,45,15,10,200,0 nmea:GPGSV,3,2,11,18,33,250,31,21,62,80,38,24,5,330,12,29,88,0,50 "
       "nmea:GPGSV,3,3,11,30,15,150,18,31,50,45,36,32,25,270,22 nmea:GLGSV,1,1,04,65,30,45,33,66,60,160,28,70,12,250,20,71,40,100,0 "
       "nmea:GAGSV,1,1,03,02,55,200,34,11,20,20,27,19,75,300,41 nmea:GBGSV,1,1,03,06,28,90,30,09,48,180,26,14,8,330,15 ")
used = "nmea:GNGSA,A,3,05,07,13,18,21,29,31,,,,,,%s "
few = "nmea:GPGSV,1,1,03,05,45,120,40,07,20,300,25,13,70,010,45 nmea:GNGSA,A,2,05,07,13,,,,,,,,,,3.0,%s,2.0,1 "
fix = "gpsat:41.7,-72.7 "
pre = ["open:217", fix + "open:217", sky + fix + "open:217", sky + used % "1.8,0.9,1.5,1" + fix + "open:217", sky + used % "3.2,2.5,2.0,1" + fix + "open:217",
       sky + used % "9.0,6.0,5.0,1" + fix + "open:217", few % "1.5" + fix + "open:217", few % "2.5" + fix + "open:217", "gpsat:-33.9,151.2 " + sky + used % "1.8,0.9,1.5,1" + "open:217",
       "gpsat:41.7,-72.7 t:20000 open:217", sky + fix + "t:25000 open:217", sky + fix + "open:217 t:61000", sky + fix + "open:217 t:3700000"]
tails = ["", "ok", "ok ok", "ok ok ok", "#", "# #", "*", "* *", "* t:2000", "ok #", "t:1000", "ok t:1000", "# t:2500", "down", "down down", "up", "p1", "p2", "p1 p1",
         "down ok", "down #", "down up", "down down down", "back", "ok back", "* ok #", "t:6000", "t:12000 ok"]
runs = [p + " " + t for p in pre for t in tails]
def one(r): return r, shot(sys.argv[1], r, "a"), shot(sys.argv[2], r, "b")
bad = 0; seen = set()
with ThreadPoolExecutor(max_workers=8) as ex:
    for r, a, b in ex.map(one, runs):
        seen.add(hashlib.md5(a).hexdigest())
        if a != b: bad += 1; print("DIFF", r[:60], "...", r[-40:])
ok = not bad and len(seen) >= 40
print(("ok   " if ok else "FAIL ") + "GPS in Rust and in C: %d runs (%d different results), %d differ" % (len(runs), len(seen), bad))
sys.exit(0 if ok else 1)
P
rm -f $twin; exit $fails
