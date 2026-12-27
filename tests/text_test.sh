#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# Text (Tools), the whole app in Rust (src/rust/text.rs) against its C twin (src/text_app.c, "make TEXT=c"): the numbers it reads
# are ui.h's, and the same keys and waiting are drawn by both and compared pixel for pixel. Needs build/sim.
sim=${SIM:-build/sim}; twin=build/sim_textc; fails=0
[ -f build/rust/pc/text.o ] || { echo "ok   (Text is built from the C twin: nothing to compare)"; exit 0; }
val() { printf '#include "ui.h"\nint v = (int)(%s);\n' "$1" | gcc -Isrc -S -o - -x c - | sed -n 's/.*\.\(word\|long\)[[:space:]]*\([0-9-]*\).*/\2/p' | head -1; }
n=0; for k in $(sed -n 's/^const \(K_[A-Z0-9_]*\): [a-z0-9_]* = \([0-9]*\);.*/\1=\2/p' src/rust/text.rs); do
	n=$((n+1)); [ "${k#*=}" = "$(val "${k%%=*}")" ] || { echo "FAIL $k in Rust, $(val "${k%%=*}") in ui.h"; fails=1; }
done; [ $n = 7 ] || { echo "FAIL $n of 7 numbers found"; fails=1; }
u=$(printf '#include "icons.h"\nint v = (int)(IC_CHAT);\n' | gcc -Isrc -S -o - -x c - | sed -n 's/.*\.\(word\|long\)[[:space:]]*\([0-9-]*\).*/\2/p' | head -1); r=$(sed -n 's/^const IC_CHAT: c_int = \([0-9]*\);.*/\1/p' src/rust/text.rs); [ "$u" = "$r" ] || { echo "FAIL IC_CHAT: $r in Rust, $u"; fails=1; }
make -s -n sim TEXT=c EXTRA="$EXTRA" | sed "s|-o build/sim |-o $twin |" | sh 2>/dev/null || { echo "FAIL the simulator doesn't build with the C twin"; exit 1; }
python3 -I - "$sim" "$twin" <<'P' || fails=1
import hashlib, os, subprocess, sys
def shot(sim, script, env2={}):
    env = dict(os.environ, SIM_FLASH="/nonexistent", SIM_CODEC="1", **env2)
    subprocess.run([sim, "quiet " + script, "/tmp/text_test.rgb"], env=env, stdout=subprocess.DEVNULL, check=True)
    return open("/tmp/text_test.rgb", "rb").read()
runs = []
fm = ["", "wxmsg:7,1,HELLO_THERE", "wxmsg:7,1,HELLO wxmsg:0,2,SENDING_NOW wxmsg:0,3,DONE wxmsg:0,4,FAILED_ONE",
      "wxsync:12,9,3", "wxsync:12,9,3 wxmsg:9,1,A_VERY_LONG_TEXT_THAT_NEEDS_TO_WRAP_OVER_SEVERAL_LINES_OF_THE_BUBBLE wxmsg:0,3,OK"]
dm = ["dmrch:Rpt,438000000,3100 ", "dmrch:Rpt,438000000,3100 dmrmsg:3101,3100,1,HELLO_GROUP ", "dmrch:Rpt,438000000,3100 dmrmsg:3101,3100,1,A_LONG_DMR_TEXT_TO_THE_GROUP_THAT_WRAPS_OVER_LINES dmrmsg:3136001,3101,0,HI dmrtext:3199 ",
      "dmrch:Rpt,438000000,3100 set:54,20 "]
keys = ["", "2", "2 2 2", "2 t:1500 2", "2 3 4 5 6 7 8 9", "0 1", "p1", "p2", "p2 p2 p2", "p1 p1", "2 *", "2 2 #", "*", "2 3 ok", "p2 ok", "ok", "t:500", "down", "9 9 9 9 9 9 9 9 9 9 9 9 9 9 9 9 9 9 9 9 9 9 9 9 9 9 9 9 9 9 9 9 9 9 9 9 9 9 9 9 9 9 9 9 9 9 9 9 9 9 9 9 9"]
for pre in fm:
    for k in keys: runs.append((pre + " open:216 " + k, {}))
for pre in dm:
    for k in keys: runs.append((pre + " open:216 " + k, {}))
for i in range(0, 20):
    runs.append((" ".join("wxmsg:%d,%d,TEXT_NUMBER_%d_OF_MANY" % (i % 5, 1 + i % 4, i) for i in range(i + 1)) + " open:216", {}))

bad = 0; seen = set()
for sc, e in runs:
    a, b = shot(sys.argv[1], sc, e), shot(sys.argv[2], sc, e); seen.add(hashlib.md5(a).hexdigest())
    if a != b: bad += 1; print("DIFF", sc, e)
ok = not bad and len(seen) >= 60
print(("ok   " if ok else "FAIL ") + "Text in Rust and in C: %d runs (%d different pictures), %d differ" % (len(runs), len(seen), bad))
sys.exit(0 if ok else 1)
P
rm -f $twin; exit $fails
