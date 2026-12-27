#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# Key test (Tools), the whole app in Rust (src/rust/keytest.rs) against its C twin (src/keytest_app.c, "make KEYTEST=c"): the numbers it reads
# are ui.h's, and the same keys and waiting are drawn by both and compared pixel for pixel. Needs build/sim.
sim=${SIM:-build/sim}; twin=build/sim_keytestc; fails=0
[ -f build/rust/pc/keytest.o ] || { echo "ok   (Key test is built from the C twin: nothing to compare)"; exit 0; }
val() { printf '#include "ui.h"\nint v = (int)(%s);\n' "$1" | gcc -Isrc -S -o - -x c - | sed -n 's/.*\.\(word\|long\)[[:space:]]*\([0-9-]*\).*/\2/p' | head -1; }
n=0; for k in $(sed -n 's/^const \(K_[A-Z0-9_]*\): [a-z0-9_]* = \([0-9]*\);.*/\1=\2/p' src/rust/keytest.rs); do
	n=$((n+1)); [ "${k#*=}" = "$(val "${k%%=*}")" ] || { echo "FAIL $k in Rust, $(val "${k%%=*}") in ui.h"; fails=1; }
done; [ $n = 1 ] || { echo "FAIL $n of 1 numbers found"; fails=1; }
make -s -n sim KEYTEST=c EXTRA="$EXTRA" | sed "s|-o build/sim |-o $twin |" | sh 2>/dev/null || { echo "FAIL the simulator doesn't build with the C twin"; exit 1; }
python3 -I - "$sim" "$twin" <<'P' || fails=1
import hashlib, os, subprocess, sys
def shot(sim, script, env2={}):
    env = dict(os.environ, SIM_FLASH="/nonexistent", SIM_CODEC="1", **env2)
    subprocess.run([sim, "quiet " + script, "/tmp/keytest_test.rgb"], env=env, stdout=subprocess.DEVNULL, check=True)
    return open("/tmp/keytest_test.rgb", "rb").read()
O = "open:218"
runs = [(O, {})]
for k in ("0", "1", "2", "3", "4", "5", "6", "7", "8", "9", "*", "#", "ok", "up", "down", "p1", "p2", "sk1", "sk2"):
    runs.append((O + " tap:" + k, {}))
    runs.append((O + " hold:" + k, {}))
runs.append((O + " tap:ok tap:up tap:down tap:p1 tap:p2 tap:sk1", {}))
runs.append((O + " tap:back", {}))				# one Back: still here
runs.append((O + " tap:back tap:back", {}))			# two: still here
runs.append((O + " tap:back tap:back tap:1 tap:back tap:back", {}))	# another key between: the count starts again
runs.append((O + " tap:back tap:back tap:back", {}))		# three: Tools
runs.append((O + " tap:back tap:back tap:back tap:back", {}))	# and Back there leaves Tools
bad = 0; seen = set()
for sc, e in runs:
    a, b = shot(sys.argv[1], sc, e), shot(sys.argv[2], sc, e); seen.add(hashlib.md5(a).hexdigest())
    if a != b: bad += 1; print("DIFF", sc, e)
ok = not bad and len(seen) >= 10
print(("ok   " if ok else "FAIL ") + "Key test in Rust and in C: %d runs (%d different pictures), %d differ" % (len(runs), len(seen), bad))
sys.exit(0 if ok else 1)
P
rm -f $twin; exit $fails
