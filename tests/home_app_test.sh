#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# The classic home screen's parts (name, frequency, pills, S-meter, info line, zone card), in Rust (src/rust/home.rs) against their C twin
# (src/home_app.c, "make HOMESCR=c"): the same keys are drawn by both and compared pixel for pixel. Needs build/sim.
sim=${SIM:-build/sim}; twin=build/sim_homec; fails=0
[ -f build/rust/pc/home.o ] || { echo "ok   (the home is built from the C twin: nothing to compare)"; exit 0; }
make -s -n sim HOMESCR=c EXTRA="$EXTRA -Wno-error=implicit-function-declaration" | sed "s|-o build/sim |-o $twin |" | sh 2>/dev/null || { echo "FAIL the simulator doesn't build with the C twin"; exit 1; }
python3 -I - "$sim" "$twin" <<'P' || fails=1
import hashlib, os, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
def shot(sim, run, tag):
    poke, script = run
    out = "/tmp/home_test_%s_%d.rgb" % (tag, abs(hash(poke + script)) % 1000000)
    env = dict(os.environ, SIM_FLASH="/nonexistent", SIM_CODEC="1", SIM_POKE=poke)
    p = subprocess.run([sim, "quiet " + script, out], env=env, stdout=subprocess.PIPE, check=True)
    d = p.stdout + open(out, "rb").read(); os.unlink(out); return d
pokes = ["", "v0=1"]
pre = ["", "batt:1", "batt:15", "batt:21", "batt:55", "batt:100 rx:6", "batt:100 rx:6 gpsat:18.40,-66.10", "gpsat:18.40,-66.10", "gpsat:18.40,-66.10 batt:35", "txlock:1", "txlock:1 batt:9", "dmrtext:1234567", "dmrtext:1234567 txlock:1", "dmrtext:1234567 dmrtext:2328888 batt:60 gpsat:18.4,-66.1", "dmrtext:1234567 txlock:1 gpsat:18.4,-66.1", "rx:2", "rx:6", "rx:9", "rx:12", "rx:15", "mon", "vfo:446100000", "vfo:446103125", "vfo:146520000 tone:885", "vfo:146520000 dcs:023", "vfo:146520000 tone:885 mon", "vfo:121500000",
       "vfo:438000000 vfomode:1", "vfo:438000000 vfomode:2", "vfo:438000000 vfomode:3", "vfo:438000000 vfomode:4", "vfo:438000000 vfomode:5", "vfo:438000000 vfomode:6", "vfo:438000000 vfomode:7", "vfo:438000000 vfomode:8", "vfo:438000000 vfomode:9",
       "vfo:438000000 vfomode:1 dmrcall:123456,91,1", "vfo:438000000 vfomode:1 dmrcall:777777,3100,0", "vfo:438000000 vfomode:1 dmrcall:1234,91,1 rx:8", "vfo:438000000 vfomode:2 rx:6", "vfo:438000000 vfomode:3 rx:6", "vfo:438000000 vfomode:5 rx:6", "vfo:438000000 vfomode:6 rx:6", "vfo:438000000 vfomode:7 rx:6", "vfo:438000000 vfomode:8 rx:6", "vfo:438000000 vfomode:4 rx:6", "vfo:438000000 vfomode:1 rx:6",
       "zonech:Alpha,A1,146500000", "zonech:A_zone_with_a_rather_long_name_indeed,A_channel_name_too_long_for_it,146500000", "zonech:Alpha,A1,146500000 zonech:Alpha,A2,146510000 rx:7", "dmrch:Rpt,438000000,3100", "dmrch:Rpt,438000000,3100 rx:9", "p25ch:P,446000000,100,0", "modech:Dee,146520000,8", "modech:Dst,146520000,7", "modech:Eff,146520000,0",
       "chsel:0,3", "chsel:1,0", "batt:50", "t:600"]
tails = ["toast:Hi", "toast:Saved", "toast:A_longer_message_that_needs_two_lines_to_fit", "toast:One|Two", "toast:Squelch_off|and_more", "toast:A_very_long_message_that_goes_on_and_on_and_on_with_no_end_in_sight_at_all_here", "toast:Averyveryverylongwordwithoutanyspacesatalltofit", "toast:Hi t:2000", "toast:Hi down", "toast:Hi apps", "apps toast:Saved", "apps toast:A_longer_message_that_needs_two_lines_to_fit", "apps ok toast:One|Two",  "hold:back", "hold:back t:300", "hold:back down", "", "t:300", "1", "1 4", "1 4 6", "1 4 6 5", "1 4 6 5 2 0", "1 4 6 5 2 0 0", "1 4 6 5 2 0 0 back", "4 3 8", "4 3 8 0 0 0 0", "ok", "p1", "p2", "down", "up", "down down", "up up", "rx:4", "rx:11", "rx:14 t:300", "hold:p1", "ptt", "ptt t:300", "ptt t:900", "ptt ptt", "mon", "back", "ok ok", "p2 p2 p2", "p1 p1", "tone:1000", "dcs:023"]
runs = [(p, "myid:2321234 t:300 " + a + " t:300 " + t) for p in pokes for a in pre for t in tails]
def one(r): return r, shot(sys.argv[1], r, "a"), shot(sys.argv[2], r, "b")
bad = 0; seen = set()
with ThreadPoolExecutor(max_workers=8) as ex:
    for r, a, b in ex.map(one, runs):
        seen.add(hashlib.md5(a).hexdigest())
        if a != b: bad += 1; print("DIFF", r[0], r[1][:90])
ok = not bad and len(seen) >= 250
print(("ok   " if ok else "FAIL ") + "home in Rust and in C: %d runs (%d different results), %d differ" % (len(runs), len(seen), bad))
sys.exit(0 if ok else 1)
P
rm -f $twin; exit $fails
