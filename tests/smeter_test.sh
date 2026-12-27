#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# The S-meter (Tools > S-meter), the whole app in Rust (src/rust/smeter.rs) against its C twin (src/smeter_app.c, "make SMETER=c"): the keys
# it reads are ui.h's, and the same signals, keys and waiting are drawn by both and compared pixel for pixel: the needle at every
# strength and as it moves (the old one erased), the peak and OK, the antenna check and #. Needs build/sim.
sim=${SIM:-build/sim}; twin=build/sim_smc; fails=0
[ -f build/rust/pc/smeter.o ] || { echo "ok   (the S-meter is built from the C twin: nothing to compare)"; exit 0; }
val() { printf '#include "ui.h"\nint v = (int)(%s);\n' "$1" | gcc -Isrc -S -o - -x c - | sed -n 's/.*\.\(word\|long\)[[:space:]]*\([0-9-]*\).*/\2/p' | head -1; }
n=0; for k in $(sed -n 's/^const \(K_[A-Z0-9_]*\): c_int = \([0-9]*\);.*/\1=\2/p' src/rust/smeter.rs); do
	n=$((n+1)); [ "${k#*=}" = "$(val "${k%%=*}")" ] || { echo "FAIL $k in Rust, $(val "${k%%=*}") in ui.h"; fails=1; }
done; [ $n = 2 ] || { echo "FAIL $n of 2 key numbers found"; fails=1; }
make -s -n sim SMETER=c EXTRA="$EXTRA" | sed "s|-o build/sim |-o $twin |" | sh 2>/dev/null || { echo "FAIL the simulator doesn't build with the C twin"; exit 1; }
python3 -I - "$sim" "$twin" <<'P' || fails=1
import hashlib, os, subprocess, sys
def shot(sim, script):
    env = dict(os.environ, SIM_FLASH="/nonexistent", SIM_CODEC="1")
    subprocess.run([sim, "quiet " + script, "/tmp/smeter_test.rgb"], env=env, stdout=subprocess.DEVNULL, check=True)
    return open("/tmp/smeter_test.rgb", "rb").read()
F = 446006250; ON = "vfo:%d st:0,%d,%%d t:1500 " % (F, F)
def sig(d): return ON % d
scripts = []
for d in (-150, -141, -130, -120, -110, -100, -93, -80, -73, -60, -53, -45, -41, -20):
    scripts.append(sig(d) + "open:103 t:500")				# the needle at every strength
for a, b in ((-120, -60), (-60, -120), (-100, -99), (-50, -140)):
    scripts.append(sig(a) + "open:103 t:500 st:0,%d,%d t:600" % (F, b))	# it moves: the old one erased
scripts.append(sig(-70) + "open:103 t:300 st:0,%d,-110 t:600 ok t:300" % F)		# the peak, then OK starts it again
scripts.append(sig(-70) + "open:103 t:300 st:0,%d,-110 t:600" % F)			# the peak stays
scripts.append(sig(-90) + "open:103 t:300 #" )						# antenna A saved
scripts.append(sig(-90) + "open:103 t:300 # st:0,%d,-80 t:600" % F)			# better than A: green
scripts.append(sig(-90) + "open:103 t:300 # st:0,%d,-105 t:600" % F)			# worse than A
scripts.append(sig(-90) + "open:103 t:300 # st:0,%d,-90 t:600" % F)			# the same
scripts.append(sig(-90) + "open:103 t:300 # # t:300")					# check off again
scripts.append(sig(-90) + "open:103 t:300 up down p1 p2 t:200")				# other keys do nothing
scripts.append(sig(-90) + "open:103 t:300 back t:200")					# Back: to Tools
bad = 0; seen = set()
for sc in scripts:
    a, b = shot(sys.argv[1], sc), shot(sys.argv[2], sc); seen.add(hashlib.md5(a).hexdigest())
    if a != b: bad += 1; print("DIFF", sc)
ok = not bad and len(seen) >= 20
print(("ok   " if ok else "FAIL ") + "S-meter in Rust and in C: %d runs (%d different pictures), %d differ" % (len(scripts), len(seen), bad))
sys.exit(0 if ok else 1)
P
rm -f $twin; exit $fails
