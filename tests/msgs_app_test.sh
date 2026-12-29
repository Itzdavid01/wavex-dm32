#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# Messages and the Inbox, the whole apps in Rust (src/rust/msgs.rs) against their C twin (src/msgs_app.c, "make MSGS=c"): the same keys are drawn by
# both (SSTV waiting, a frequency typed, kept, out of range, erased; the send page; SSDV with no picture, the frequency and speed changed, cleared) and compared pixel for pixel. Needs build/sim.
sim=${SIM:-build/sim}; twin=build/sim_msgsc; fails=0
[ -f build/rust/pc/msgs.o ] || { echo "ok   (Picture receive is built from the C twin: nothing to compare)"; exit 0; }
val() { printf '#include "ui.h"\nint v = (int)(%s);\n' "$1" | gcc -Isrc -S -o - -x c - | sed -n 's/.*\.\(word\|long\)[[:space:]]*\([0-9-]*\).*/\2/p' | head -1; }
n=0; for k in $(sed -n 's/^const \(K_[A-Z0-9_]*\): [a-z0-9_]* = \([0-9]*\);.*/\1=\2/p' src/rust/msgs.rs); do
	n=$((n+1)); [ "${k#*=}" = "$(val "${k%%=*}")" ] || { echo "FAIL $k in Rust, $(val "${k%%=*}") in ui.h"; fails=1; }
done; [ $n = 0 ] || { echo "FAIL $n of 0 numbers found"; fails=1; }
make -s -n sim MSGS=c EXTRA="$EXTRA -Wno-error=implicit-function-declaration" | sed "s|-o build/sim |-o $twin |" | sh 2>/dev/null || { echo "FAIL the simulator doesn't build with the C twin"; exit 1; }
python3 -I - "$sim" "$twin" <<'P' || fails=1
import hashlib, os, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
def shot(sim, script, tag):
    out = "/tmp/msgs_test_%s_%d.rgb" % (tag, abs(hash(script)) % 1000000)
    env = dict(os.environ, SIM_FLASH="/nonexistent", SIM_CODEC="1")
    p = subprocess.run([sim, "quiet " + script, out], env=env, stdout=subprocess.PIPE, check=True)
    d = p.stdout + open(out, "rb").read(); os.unlink(out); return d
pre = ["open:247", "open:248",
       "inbox:0,EA7JRS,Hello_there open:247", "inbox:0,EA7JRS,Hello_there open:248", "inbox:3,1234567,A_rather_long_message_that_has_to_wrap_over_several_lines_of_the_small_font_ok open:248",
       "inbox:0,EA7JRS-9,Short inbox:1,1234567,Page_one inbox:6,M17-CALL,Third_one open:248", "inbox:0,EA7JRS-9,Short inbox:1,1234567,Page_one inbox:6,M17-CALL,Third_one open:247",
       "inbox:4,Radio,Test inbox:5,DL1ABC,Hello_from_D-STAR inbox:2,98765,Flex open:248"]
tails = ["", "t:500", "ok", "ok t:500", "down", "up", "down down", "down up", "down ok", "down ok down", "down ok up", "ok back", "ok #", "ok ok", "down ok #", "1", "2", "3", "4", "5", "#", "back", "down back", "ok down down ok back back", "up up up", "* ", "0", "ok 1", "ok back down", "1 back", "2 back", "3 back"]
runs = [p + " " + t for p in pre for t in tails]
def one(r): return r, shot(sys.argv[1], r, "a"), shot(sys.argv[2], r, "b")
bad = 0; seen = set()
with ThreadPoolExecutor(max_workers=8) as ex:
    for r, a, b in ex.map(one, runs):
        seen.add(hashlib.md5(a).hexdigest())
        if a != b: bad += 1; print("DIFF", r[:80])
ok = not bad and len(seen) >= 20
print(("ok   " if ok else "FAIL ") + "Messages and Inbox in Rust and in C: %d runs (%d different results), %d differ" % (len(runs), len(seen), bad))
sys.exit(0 if ok else 1)
P
rm -f $twin; exit $fails
