#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# The tile home screen's pieces (seven-segment digits, chips, tiles, the call card), in Rust (src/rust/home.rs) against their C twin
# (src/home_app.c, "make HOMESCR=c"): the same keys are drawn by both and compared pixel for pixel. Needs build/sim.
sim=${SIM:-build/sim}; twin=build/sim_hkc; fails=0
case "$EXTRA" in *WAVEX_CLASSIC_HOME*) echo "ok   (a Classic build: no tile home screen)"; exit 0;; esac
[ -f build/rust/pc/home.o ] || { echo "ok   (the home is built from the C twin: nothing to compare)"; exit 0; }
make -s -n sim HOMESCR=c EXTRA="$EXTRA -Wno-error=implicit-function-declaration" | sed "s|-o build/sim |-o $twin |" | sh 2>/dev/null || { echo "FAIL the simulator doesn't build with the C twin"; exit 1; }
python3 -I - "$sim" "$twin" <<'P' || fails=1
import hashlib, os, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
def shot(sim, run, tag):
    poke, script = run
    out = "/tmp/hk_test_%s_%d.rgb" % (tag, abs(hash(poke + script)) % 1000000)
    env = dict(os.environ, SIM_FLASH="/nonexistent", SIM_CODEC="1", SIM_POKE=poke)
    p = subprocess.run([sim, "quiet " + script, out], env=env, stdout=subprocess.PIPE, check=True)
    d = p.stdout + open(out, "rb").read(); os.unlink(out); return d
pokes = ["", "v0=1"]
pre = ["hk:1", "hk:2", "hk:3", "hk:1 rx:3", "hk:1 rx:9", "hk:1 rx:15", "hk:1 mon", "hk:1 vfo:446100000", "hk:1 vfo:146520000 tone:885", "hk:1 vfo:146520000 dcs:023", "hk:1 vfo:121500000", "hk:1 vfo:438000000 vfomode:1", "hk:1 vfo:438000000 vfomode:1 rx:6 dmrcall:123456,91,1", "hk:1 vfo:438000000 vfomode:1 rx:6 dmrcall:777777,3100,0", "hk:1 vfo:438000000 vfomode:2", "hk:1 vfo:438000000 vfomode:2 rx:6", "hk:1 vfo:438000000 vfomode:3", "hk:1 vfo:438000000 vfomode:3 rx:6", "hk:1 vfo:438000000 vfomode:4 rx:6",
       "hk:1 vfo:438000000 vfomode:5", "hk:1 vfo:438000000 vfomode:6", "hk:1 vfo:438000000 vfomode:7", "hk:1 vfo:438000000 vfomode:8", "hk:1 vfo:438000000 vfomode:9",
       "hk:1 zonech:Alpha,A1,146500000", "hk:1 zonech:A_zone_with_a_rather_long_name_indeed,A_channel_name_too_long_for_it,146500000 rx:7", "hk:1 dmrch:Rpt,438000000,3100", "hk:1 dmrch:Rpt,438000000,3100 rx:9", "hk:1 p25ch:P,446000000,100,0", "hk:1 modech:Dee,146520000,8", "hk:1 chsel:0,3", "hk:1 chsel:1,0"]
tails = ["", "t:300", "1", "1 4", "1 4 6", "1 4 6 5 2 0", "4 3 8 0 0 0 0", "1 4 6 5 2 0 0 back", "*", "ok", "p1", "p2", "down", "up", "rx:4", "rx:11 t:300", "ptt", "ptt t:300", "ptt t:900", "mon", "toast:Hi", "toast:One|Two", "apps", "back", "p2 p2", "hold:back"]
runs = [(p, "myid:2321234 t:300 " + a + " t:300 " + t) for p in pokes for a in pre for t in tails]
def one(r): return r, shot(sys.argv[1], r, "a"), shot(sys.argv[2], r, "b")
bad = 0; seen = set()
with ThreadPoolExecutor(max_workers=8) as ex:
    for r, a, b in ex.map(one, runs):
        seen.add(hashlib.md5(a).hexdigest())
        if a != b: bad += 1; print("DIFF", r[0], r[1][:90])
ok = not bad and len(seen) >= 150
print(("ok   " if ok else "FAIL ") + "home in Rust and in C: %d runs (%d different results), %d differ" % (len(runs), len(seen), bad))
sys.exit(0 if ok else 1)
P
rm -f $twin; exit $fails
