#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# Tone, the whole app in Rust (src/rust/tone.rs) against its C twin (src/tone_app.c, "make TONE=c"): the same keys and waiting are drawn by
# both (on a zone, on the VFO, tonening, stopped on a signal) and compared pixel for pixel. Needs build/sim.
sim=${SIM:-build/sim}; twin=build/sim_tonec; fails=0
[ -f build/rust/pc/tone.o ] || { echo "ok   (Tone is built from the C twin: nothing to compare)"; exit 0; }
val() { printf '#include "ui.h"\nint v = (int)(%s);\n' "$1" | gcc -Isrc -S -o - -x c - | sed -n 's/.*\.\(word\|long\)[[:space:]]*\([0-9-]*\).*/\2/p' | head -1; }
n=0; for k in $(sed -n 's/^const \(K_[A-Z0-9_]*\): [a-z0-9_]* = \([0-9]*\);.*/\1=\2/p' src/rust/tone.rs); do
	n=$((n+1)); [ "${k#*=}" = "$(val "${k%%=*}")" ] || { echo "FAIL $k in Rust, $(val "${k%%=*}") in ui.h"; fails=1; }
done; [ $n = 3 ] || { echo "FAIL $n of 3 numbers found"; fails=1; }
make -s -n sim TONE=c EXTRA="$EXTRA" | sed "s|-o build/sim |-o $twin |" | sh 2>/dev/null || { echo "FAIL the simulator doesn't build with the C twin"; exit 1; }
python3 -I - "$sim" "$twin" <<'P' || fails=1
import hashlib, os, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
import struct
def mk():
    h = bytearray(b"\xff" * 4096); h[0:4] = b"WXRP"; h[4:7] = (9).to_bytes(3, "little"); h[8] = 32
    names = [b"W1AW Newington", b"K1ABC Boston", b"N2XYZ Albany", b"WB4DEF Miami", b"KC9GHI Chicago", b"W6JKL LA", b"AA7MNO Seattle", b"K0PQR Denver", b"N5STU Dallas"]
    tones = [1000, 1318, 0x8000 | 0x4000 | 0o23, 0x8000 | 0o71, 0, 1567, 885, 0x8000 | 0o155, 1273]
    r = b""
    for i, nm in enumerate(names):
        rx = 146940000 + 20000 * i; tx = rx + (600000 if i % 2 == 0 else -600000)
        rec = struct.pack("<IIHii", rx, tx, tones[i], int((41.7 - i * 1.3) * 1e5), int((-72.7 - i * 7.1) * 1e5)) + nm[:13].ljust(13, b"\0") + b"\0\0"
        rec = rec[:31] + bytes([i & 1]); assert len(rec) == 32; r += rec
    path = "/tmp/rpt_test_%d.bin" % os.getpid(); open(path, "wb").write(bytes(h) + r); return path
RPT = mk()
def shot(sim, script, tag):
    out = "/tmp/tone_test_%s_%d.rgb" % (tag, abs(hash(script)) % 1000000)
    env = dict(os.environ, SIM_FLASH="/nonexistent", SIM_CODEC="1", SIM_RPT=RPT)
    p = subprocess.run([sim, "quiet " + script, out], env=env, stdout=subprocess.PIPE, check=True)
    d = p.stdout + open(out, "rb").read(); os.unlink(out); return d
O = "open:224"
pre = ["", "vfo:146520000", "st:0,146520000,-60", "st:0,146520000,-100", "st:0,146520000,-40 vfo:446000000"]
tails = ["", "t:300", "t:1000", "t:3000", "t:10000", "*", "* t:600", "#", "# t:600", "# #", "ok", "t:300 ok", "back", "up", "down", "p1", "t:5000 * t:2000", "t:5000 # t:2000"]
runs = [p + " " + O + " " + t for p in pre for t in tails]
def one(r): return r, shot(sys.argv[1], r, "a"), shot(sys.argv[2], r, "b")
bad = 0; seen = set()
with ThreadPoolExecutor(max_workers=8) as ex:
    for r, a, b in ex.map(one, runs):
        seen.add(hashlib.md5(a).hexdigest())
        if a != b: bad += 1; print("DIFF", r)
ok = not bad and len(seen) >= 15
print(("ok   " if ok else "FAIL ") + "Tone in Rust and in C: %d runs (%d different results), %d differ" % (len(runs), len(seen), bad))
os.unlink(RPT); sys.exit(0 if ok else 1)
P
rm -f $twin; exit $fails
