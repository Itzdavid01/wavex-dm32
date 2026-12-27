#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# Reference (Tools > Reference), the whole app in Rust (src/rust/reference.rs) against its C twin (src/reference_app.c, "make REFERENCE=c"):
# the keys it reads are ui.h's, and every page, scrolled every way, is drawn by both and compared pixel for pixel. Needs build/sim.
sim=${SIM:-build/sim}; twin=build/sim_refc; fails=0
[ -f build/rust/pc/reference.o ] || { echo "ok   (Reference is built from the C twin: nothing to compare)"; exit 0; }
val() { printf '#include "ui.h"\nint v = (int)(%s);\n' "$1" | gcc -Isrc -S -o - -x c - | sed -n 's/.*\.\(word\|long\)[[:space:]]*\([0-9-]*\).*/\2/p' | head -1; }
n=0; for k in $(sed -n 's/^const \(K_[A-Z0-9_]*\): c_int = \([0-9]*\);.*/\1=\2/p' src/rust/reference.rs); do
	n=$((n+1)); [ "${k#*=}" = "$(val "${k%%=*}")" ] || { echo "FAIL $k in Rust, $(val "${k%%=*}") in ui.h"; fails=1; }
done; [ $n = 4 ] || { echo "FAIL $n of 4 key numbers found"; fails=1; }
make -s -n sim REFERENCE=c EXTRA="$EXTRA" | sed "s|-o build/sim |-o $twin |" | sh 2>/dev/null || { echo "FAIL the simulator doesn't build with the C twin"; exit 1; }
python3 -I - "$sim" "$twin" <<'P' || fails=1
import hashlib, os, subprocess, sys
def shot(sim, script):
    env = dict(os.environ, SIM_FLASH="/nonexistent", SIM_CODEC="1")
    subprocess.run([sim, "quiet " + script, "/tmp/reference_test.rgb"], env=env, stdout=subprocess.DEVNULL, check=True)
    return open("/tmp/reference_test.rgb", "rb").read()
scripts = []
for page in range(9):			# nine: the ninth is the first again (P2 wraps)
    pre = "open:108" + " p2" * page
    scripts += [pre] + [pre + " down" * d for d in range(1, 14)] + [pre + " down" * 12 + " up" * 3, pre + " p1", pre + " up", pre + " down ok back"]
bad = 0; seen = set()
for sc in scripts:
    a, b = shot(sys.argv[1], sc), shot(sys.argv[2], sc); seen.add(hashlib.md5(a).hexdigest())
    if a != b: bad += 1; print("DIFF", sc)
ok = not bad and len(seen) >= 12
print(("ok   " if ok else "FAIL ") + "Reference in Rust and in C: %d screens (%d different pictures), %d differ" % (len(scripts), len(seen), bad))
sys.exit(0 if ok else 1)
P
rm -f $twin; exit $fails
