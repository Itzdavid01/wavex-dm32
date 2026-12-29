#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# Weather, the whole app in Rust (src/rust/weather.rs) against its C twin (src/weather_app.c, "make WEATHER=c"): the same pages and keys are drawn by
# both (the NOAA channels, SAME alerts heard and read in full, APRS weather stations, the four area codes typed) and compared pixel for pixel. Needs build/sim.
sim=${SIM:-build/sim}; twin=build/sim_weatherc; fails=0
[ -f build/rust/pc/weather.o ] || { echo "ok   (Weather is built from the C twin: nothing to compare)"; exit 0; }
val() { printf '#include "ui.h"\nint v = (int)(%s);\n' "$1" | gcc -Isrc -S -o - -x c - | sed -n 's/.*\.\(word\|long\)[[:space:]]*\([0-9-]*\).*/\2/p' | head -1; }
n=0; for k in $(sed -n 's/^const \(K_[A-Z0-9_]*\): [a-z0-9_]* = \([0-9]*\);.*/\1=\2/p' src/rust/weather.rs); do
	n=$((n+1)); [ "${k#*=}" = "$(val "${k%%=*}")" ] || { echo "FAIL $k in Rust, $(val "${k%%=*}") in ui.h"; fails=1; }
done; [ $n = 0 ] || { echo "FAIL $n of 0 numbers found"; fails=1; }
make -s -n sim WEATHER=c EXTRA="$EXTRA -Wno-error=implicit-function-declaration" | sed "s|-o build/sim |-o $twin |" | sh 2>/dev/null || { echo "FAIL the simulator doesn't build with the C twin"; exit 1; }
python3 -I - "$sim" "$twin" <<'P' || fails=1
import hashlib, os, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
def shot(sim, script, tag):
    out = "/tmp/weather_test_%s_%d.rgb" % (tag, abs(hash(script)) % 1000000)
    env = dict(os.environ, SIM_FLASH="/nonexistent", SIM_CODEC="1", SIM_APRS="WX9AAA>APRS:!4038.50N/07410.20W_090/012g010t041r000p000P000h80b09870Cold|WX1BBB-3>APRS:!4120.00N/07300.00W_000/000g000t099h20b10200Hot|WX5CCC>APRS:@092345z4245.00N/07100.00W_180/003t060b10100 Plain|WX6DDD>APRS:!3500.00N/08000.00W_270/020g030t032h95b09900Windy|WX7EEE>APRS:!3000.00N/09000.00W_315/008t075h40b10250Far|WX8FFF>APRS:!2500.00N/08000.00W_045/002t085h60b10150Farther")
    p = subprocess.run([sim, "quiet " + script, out], env=env, stdout=subprocess.PIPE, check=True)
    d = p.stdout + open(out, "rb").read(); os.unlink(out); return d
H1 = "same:ZCZC-WXR-TOR-036047+0030-3631405-KOKX/NWS- "
H2 = "same:ZCZC-WXR-SVR-036047-036081+0100-3631410-KOKX/NWS- "
H3 = "same:ZCZC-CIV-CEM-012001-012003-012005-012007+0600-3631415-KJAX/NWS- "
H4 = "same:ZCZC-WXR-RWT-099999+0015-3631420-KXYZ/NWS- "
pre = ["open:209", "t:5000 open:209", H1 + "open:209 p2", H1 + H2 + "open:209 p2", H1 + H2 + H3 + H4 + "open:209 p2", H1 + "open:209 p1 p1 1 2 2 4 5 6 p2 p2 p2 p2",
       "aprsenv open:209 p2 p2", "aprsenv open:209 p1 p1 p1 1 2 3 4 5 7 p2 p1", H1 + H2 + "aprsenv open:209 p1", "aprsenv open:209 p2 p2 p2 p2", "gpsat:40.7,-74.0 aprsenv open:209 p2 p2", "gpsat:40.7,-74.0 aprsenv aprsdemo open:209 p1 p1",
       "set:0,3 open:209", "open:209 p1 1 2 3 4 5 6 p2 p2", "open:209 p1 4 4 4 4 4 4 down 5 5 5 5 5 5 up up 1 2 3 * * #"]
tails = ["", "t:1000", "t:4500", "t:9000", "ok", "down", "up", "down down", "up up up", "down ok", "down down ok", "ok back", "down ok back", "ok down", "down down down down down down down",
         "p2", "p2 down", "p2 down down ok", "p2 p2", "p2 p2 down", "p2 p2 ok", "p2 p2 down down down ok", "p2 p2 up ok back", "p2 p2 t:1000", "p2 p2 down t:1500", "p2 p2 down down down down down ok",
         "p2 p2 p2", "p2 p2 p2 1", "p2 p2 p2 1 2 3 4 5 6", "p2 p2 p2 1 2 3", "p2 p2 p2 1 2 3 *", "p2 p2 p2 1 2 3 back", "p2 p2 p2 down 4 5 6 7 8 9", "p2 p2 p2 down 4 5 6 7 8 9 #", "p2 p2 p2 up 1", "p2 p2 p2 *", "p2 p2 p2 # down 9",
         "p2 p2 p2 p2", "p1", "p1 p1", "p1 p1 down", "p1 p1 down ok", "p1 p1 ok back", "p1 p1 p1 p1", "back", "p2 back", "p2 p2 back", "p2 p2 p2 back"]
runs = [p + " " + t for p in pre for t in tails]
def one(r): return r, shot(sys.argv[1], r, "a"), shot(sys.argv[2], r, "b")
bad = 0; seen = set()
with ThreadPoolExecutor(max_workers=8) as ex:
    for r, a, b in ex.map(one, runs):
        seen.add(hashlib.md5(a).hexdigest())
        if a != b: bad += 1; print("DIFF", r[:80])
ok = not bad and len(seen) >= 60
print(("ok   " if ok else "FAIL ") + "Weather in Rust and in C: %d runs (%d different results), %d differ" % (len(runs), len(seen), bad))
sys.exit(0 if ok else 1)
P
rm -f $twin; exit $fails
