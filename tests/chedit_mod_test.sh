#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# The channel editor, a whole app in Rust (src/rust/chedit.rs) against its C twin (src/chedit_app.c, "make CHEDIT=c"): the numbers it reads
# are ui.h's and the headers', the channel's layout is radio.h's, and the same keys are run by both (a channel of every mode, each row
# changed, typed into, saved and cancelled), the picture at the end compared. (What the keys do is the other tests'.) Needs build/sim.
sim=${SIM:-build/sim}; twin=build/sim_cheditc; fails=0
[ -f build/rust/pc/chedit.o ] || { echo "ok   (the channel editor is built from the C twin: nothing to compare)"; exit 0; }
val() { printf '#include "ui.h"\nint v = (int)(%s);\n' "$1" | gcc -Isrc -S -o - -x c - | sed -n 's/.*\.\(word\|long\)[[:space:]]*\([0-9-]*\).*/\2/p' | head -1; }
n=0; for k in $(sed -n 's/^const \(K_[A-Z0-9_]*\): [a-z0-9_]* = \([0-9]*\);.*/\1=\2/p' src/rust/chedit.rs); do
	n=$((n+1)); [ "${k#*=}" = "$(val "${k%%=*}")" ] || { echo "FAIL $k in Rust, $(val "${k%%=*}") in ui.h"; fails=1; }
done; [ $n = 10 ] || { echo "FAIL $n of 10 numbers found"; fails=1; }
hv() { r=$(printf '#include "chmode.h"\n#include "chans.h"\n#include "m17_refl.h"\n#include "dstar_refl.h"\nint v = (int)(%s);\n' "$1" | gcc -Isrc -S -o - -x c - | sed -n 's/.*\.\(word\|long\)[[:space:]]*\([0-9-]*\).*/\2/p' | head -1); echo "${r:-0}"; }
for k in $(sed -n 's/^const \(\(CHM\|TGN\|DSR\|DSUR\|M17TO\|DS\|CH\|M17REF\|DREF\)_[A-Z0-9_]*\): [a-z0-9_]* = \([0-9]*\);.*/\1=\3/p' src/rust/chedit.rs); do
	[ "${k#*=}" = "$(hv "${k%%=*}")" ] || { echo "FAIL $k in Rust, $(hv "${k%%=*}") in the headers"; fails=1; }
done
want=$(printf '#include <stdio.h>\n#include <stddef.h>\n#include "radio.h"\nint main(void){printf("%%zu",sizeof(chan_t));\n#define O(f) printf(", %%zu",offsetof(chan_t,f));\nO(name)O(rx)O(tx)O(rx_tone)O(tx_tone)O(digital)O(wide)O(cc)O(ts)O(group)O(tg)O(power)O(sq)O(am)O(rxg)O(skip)O(xt)O(xb)O(x28)\nreturn 0;}\n' > build/chlay.c; gcc -Isrc -o build/chlay build/chlay.c && build/chlay)
have=$(sed -n 's/^const CHAN_LAYOUT: \[usize; 20\] = \[\(.*\)\];.*/\1/p' src/rust/chedit.rs)
[ "$want" = "$have" ] || { echo "FAIL the channel's layout: $have in Rust, $want in radio.h"; fails=1; }
make -s -n sim CHEDIT=c EXTRA="$EXTRA" | sed "s|-o build/sim |-o $twin |" | sh 2>/dev/null || { echo "FAIL the simulator doesn't build with the C twin"; exit 1; }
python3 -I - "$sim" "$twin" <<'P' || fails=1
import hashlib, os, struct, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
def rec(name, rx, tx, mode, tg, ts, cc, am=0):
    r = bytearray(40); r[0:len(name)] = name.encode(); struct.pack_into('<II', r, 14, rx, tx)
    r[26] = 3 if mode else 1; r[27] = mode; r[28] = (cc | (0x10 if ts == 2 else 0)) if mode == 1 else 0
    struct.pack_into('<I', r, 30, tg); return bytes(r)
chs = [('FM1', 146940000, 146340000, 0, 0, 1, 0), ('DMR1', 438000000, 438000000, 1, 2141, 1, 1), ('NXDN1', 439000000, 439000000, 2, 100, 1, 0), ('P25 1', 440000000, 440000000, 3, 1234, 1, 0),
       ('NXDN96', 441000000, 441000000, 4, 7, 1, 0), ('DPMR1', 442000000, 442000000, 5, 1234567, 1, 0), ('YSF1', 443000000, 443000000, 6, 12, 1, 0),
       ('M17 1', 444000000, 444000000, 7, 0, 1, 0), ('DSTAR1', 445000000, 445000000, 8, 0, 1, 0)]
img = bytearray(b'\xFF' * (48 * 4096))
e = bytearray(24); e[0:2] = b'AT'; struct.pack_into('<HH', e, 16, 0, len(chs))
hdr = bytearray(16); hdr[0:4] = b'WXC1'; struct.pack_into('<HH', hdr, 4, 1, len(chs)); img[0:16] = hdr; img[16:40] = e
for i in range(len(chs)): struct.pack_into('<H', img, 4096 + 2 * i, i); img[3 * 4096 + 40 * i:3 * 4096 + 40 * i + 40] = rec(*chs[i])
path = "/tmp/chedit_test.bin"; open(path, "wb").write(img)
def shot(sim, script, tag):
    out = "/tmp/chedit_test_%s_%d.rgb" % (tag, os.getpid() % 1000 + hash(script) % 100000)
    env = dict(os.environ, SIM_FLASH="/nonexistent", SIM_CODEC="1", SIM_CH=path)
    p = subprocess.run([sim, "quiet " + script, out], env=env, stdout=subprocess.PIPE, check=True)
    d = p.stdout + open(out, "rb").read(); os.unlink(out); return d
dn = lambda n: " ".join(["down"] * n)
runs = []
for i in range(len(chs)):
    op = "sel:0,%d open:205 # " % i
    for r in range(13):
        pre = (dn(r) + " ") if r else ""
        for seq in ["", "p2", "p1", "p2 p2", "ok", "ok 5", "ok 1 4 6 5 2 ok", "ok 2 2 2 ok", "5 5", "2 2 t:1500 2", "5 * 5 ok", "ok # p2"]:
            runs.append(op + pre + seq)
    for seq in ["back", "*", "down down p2 back", "p2 p2 p2 back", "p1 p1 back", "p2 down down down p2 down p2 down p2", "down down down down p2 p2 p2 p2 p2 p2 p2 p2 p2 p2 p2 p2",
                "down down down down p1 p1 p1 p1 p1 p1 p1 p1 p1 p1 p1 p1", "down down down down ok 1 2 3 4 5 6 7 8 9 ok back", "ok 9 9 9 ok back", "ok back back", "# #"]:
        runs.append(op + seq)
# a change of mode through every mode, then each row of the new mode
for i in (0, 1, 7, 8):
    op = "sel:0,%d open:205 # down down down " % i
    for m in range(1, 11):
        for r in range(0, 12, 2):
            runs.append(op + " ".join(["p2"] * m) + " " + dn(r) + " p2")
        runs.append(op + " ".join(["p2"] * m) + " back")
# a new channel (5 on the zone's list)
for i in (0, 1, 8):
    for seq in ["", "back", "*", "down down down p2 back", "p2 p2 back"]:
        runs.append("sel:0,%d open:205 5 " % i + seq)
def one(sc): return sc, shot(sys.argv[1], sc, "a"), shot(sys.argv[2], sc, "b")
bad = 0; seen = set()
with ThreadPoolExecutor(max_workers=8) as ex:
    for sc, a, b in ex.map(one, runs):
        seen.add(hashlib.md5(a).hexdigest())
        if a != b: bad += 1; print("DIFF", sc)
ok = not bad and len(seen) >= 150
print(("ok   " if ok else "FAIL ") + "Channel editor in Rust and in C: %d runs (%d different results), %d differ" % (len(runs), len(seen), bad))
sys.exit(0 if ok else 1)
P
rm -f $twin; exit $fails
