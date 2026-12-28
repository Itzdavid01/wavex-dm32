#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# The find, the whole app in Rust (src/rust/find.rs) against its C twin (src/find_app.c, "make FIND=c"): the same keys and waiting are drawn by
# both (on a zone, on the VFO, findning, stopped on a signal) and compared pixel for pixel. Needs build/sim.
sim=${SIM:-build/sim}; twin=build/sim_findc; fails=0
[ -f build/rust/pc/find.o ] || { echo "ok   (The find is built from the C twin: nothing to compare)"; exit 0; }
val() { printf '#include "ui.h"\nint v = (int)(%s);\n' "$1" | gcc -Isrc -S -o - -x c - | sed -n 's/.*\.\(word\|long\)[[:space:]]*\([0-9-]*\).*/\2/p' | head -1; }
n=0; for k in $(sed -n 's/^const \(K_[A-Z0-9_]*\): [a-z0-9_]* = \([0-9]*\);.*/\1=\2/p' src/rust/find.rs); do
	n=$((n+1)); [ "${k#*=}" = "$(val "${k%%=*}")" ] || { echo "FAIL $k in Rust, $(val "${k%%=*}") in ui.h"; fails=1; }
done; [ $n = 5 ] || { echo "FAIL $n of 5 numbers found"; fails=1; }
make -s -n sim FIND=c EXTRA="$EXTRA -Wno-error=implicit-function-declaration" | sed "s|-o build/sim |-o $twin |" | sh 2>/dev/null || { echo "FAIL the simulator doesn't build with the C twin"; exit 1; }
python3 -I - "$sim" "$twin" <<'P' || fails=1
import hashlib, os, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
import struct
def mk():
    h = bytearray(b"\xff" * 4096); h[0:4] = b"WXRP"; h[4:7] = (9).to_bytes(3, "little"); h[8] = 32
    names = [b"W1AW Newington", b"K1ABC Boston", b"N2XYZ Albany", b"WB4DEF Miami", b"KC9GHI Chicago", b"W6JKL LA", b"AA7MNO Seattle", b"K0PQR Denver", b"N5STU Dallas"]
    finds = [1000, 1318, 0x8000 | 0x4000 | 0o23, 0x8000 | 0o71, 0, 1567, 885, 0x8000 | 0o155, 1273]
    r = b""
    for i, nm in enumerate(names):
        rx = 146940000 + 20000 * i; tx = rx + (600000 if i % 2 == 0 else -600000)
        rec = struct.pack("<IIHii", rx, tx, finds[i], int((41.7 - i * 1.3) * 1e5), int((-72.7 - i * 7.1) * 1e5)) + nm[:13].ljust(13, b"\0") + b"\0\0"
        rec = rec[:31] + bytes([i & 1]); assert len(rec) == 32; r += rec
    path = "/tmp/rpt_test_%d.bin" % os.getpid(); open(path, "wb").write(bytes(h) + r); return path
RPT = mk()
def shot(sim, script, tag):
    out = "/tmp/find_test_%s_%d.rgb" % (tag, abs(hash(script)) % 1000000)
    env = dict(os.environ, SIM_FLASH="/nonexistent", SIM_CODEC="1", SIM_RPT=RPT)
    p = subprocess.run([sim, "quiet " + script, out], env=env, stdout=subprocess.PIPE, check=True)
    d = p.stdout + open(out, "rb").read(); os.unlink(out); return d
pre = ["open:237"]
tails = ["", "2", "2 2", "2 2 2", "5", "5 5 5", "7 7", "3 3 3 3", "2 down", "2 down down", "2 up", "6 6 down down down down up", "2 back", "2 2 back back", "back", "9 9 9 9 9 9 9 9 9 9 9 9 9", "1", "0 2", "4 4 3 3 5 5 5", "8 8 8 ok", "2 down ok", "0 0 0 0", "2 3 4 5 6 7 8 9"]
runs = [p + " " + t for p in pre for t in tails]
def one(r): return r, shot(sys.argv[1], r, "a"), shot(sys.argv[2], r, "b")
bad = 0; seen = set()
with ThreadPoolExecutor(max_workers=8) as ex:
    for r, a, b in ex.map(one, runs):
        seen.add(hashlib.md5(a).hexdigest())
        if a != b: bad += 1; print("DIFF", r)
ok = not bad and len(seen) >= 8
print(("ok   " if ok else "FAIL ") + "The find in Rust and in C: %d runs (%d different results), %d differ" % (len(runs), len(seen), bad))
os.unlink(RPT); sys.exit(0 if ok else 1)
P
rm -f $twin; exit $fails
