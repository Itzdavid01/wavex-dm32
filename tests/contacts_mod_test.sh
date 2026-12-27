#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# Contacts, a whole app in Rust (src/rust/contacts.rs) against its C twin (src/contacts_ui.inc, "make CONTACTS=c"): the numbers it reads are
# ui.h's and the headers', the contact's layout is contacts.h's, and the same keys are run by both (every page, every row, the settings,
# the contact editor, the names, the receive lists), what they print and the picture at the end compared. (What the keys do is
# contacts_test.sh's and pick_test.sh's.) Needs build/sim.
sim=${SIM:-build/sim}; twin=build/sim_contactsc; fails=0
[ -f build/rust/pc/contacts.o ] || { echo "ok   (Contacts is built from the C twin: nothing to compare)"; exit 0; }
val() { r=$(printf '#include "ui.h"\nint v = (int)(%s);\n' "$1" | gcc -Isrc -S -o - -x c - | sed -n 's/.*\.\(word\|long\)[[:space:]]*\([0-9-]*\).*/\2/p' | head -1); echo "${r:-0}"; }
n=0; for k in $(sed -n 's/^const \(K_[A-Z0-9_]*\): [a-z0-9_]* = \([0-9]*\);.*/\1=\2/p' src/rust/contacts.rs); do
	n=$((n+1)); [ "${k#*=}" = "$(val "${k%%=*}")" ] || { echo "FAIL $k in Rust, $(val "${k%%=*}") in ui.h"; fails=1; }
done; [ $n = 12 ] || { echo "FAIL $n of 12 numbers found"; fails=1; }
hv() { r=$(printf '#include "contacts.h"\n#include "chans.h"\nint v = (int)(%s);\n' "$1" | gcc -Isrc -S -o - -x c - | sed -n 's/.*\.\(word\|long\)[[:space:]]*\([0-9-]*\).*/\2/p' | head -1); echo "${r:-0}"; }
for k in $(sed -n 's/^const \(\(CT_MAX\|CT_ID_MAX\|CH_RXG\|CH_RXG_N\|CH_TGN_MAX\|TGN_[A-Z0-9]*\)\): [a-z0-9_]* = \([0-9_]*\);.*/\1=\3/p' src/rust/contacts.rs); do
	w=$(echo "${k#*=}" | tr -d _); [ "$w" = "$(hv "${k%%=*}")" ] || { echo "FAIL $k in Rust, $(hv "${k%%=*}") in the headers"; fails=1; }
done
[ "$(sed -n 's/^const CONTACT_SIZE: usize = \([0-9]*\);.*/\1/p' src/rust/contacts.rs)" = "$(hv 'sizeof(contact_t)')" ] || { echo "FAIL contact_t's size"; fails=1; }
[ "$(sed -n 's/^const CT_NAME: usize = \([0-9]*\);.*/\1/p' src/rust/contacts.rs)" = "$(hv CT_NAME)" ] || { echo "FAIL CT_NAME"; fails=1; }
make -s -n sim CONTACTS=c EXTRA="$EXTRA" | sed "s|-o build/sim |-o $twin |" | sh 2>/dev/null || { echo "FAIL the simulator doesn't build with the C twin"; exit 1; }
python3 -I - "$sim" "$twin" <<'P' || fails=1
import hashlib, os, struct, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
def rec(name, rx, tg, ts):
    r = bytearray(40); r[0:len(name)] = name.encode(); struct.pack_into('<II', r, 14, rx, rx - 7600000)
    r[26] = 2; r[27] = 1; r[28] = 1 | (0x10 if ts == 2 else 0); struct.pack_into('<I', r, 30, tg); return bytes(r)
chs = [('AT1', 438000000, 2141, 1), ('AT2', 438100000, 9, 2)]
img = bytearray(b'\xFF' * (48 * 4096))
e = bytearray(24); e[0:2] = b'AT'; struct.pack_into('<HH', e, 16, 0, len(chs))
hdr = bytearray(16); hdr[0:4] = b'WXC1'; struct.pack_into('<HH', hdr, 4, 1, len(chs)); img[0:16] = hdr; img[16:40] = e
for i in range(len(chs)): struct.pack_into('<H', img, 4096 + 2 * i, i); img[3 * 4096 + 40 * i:3 * 4096 + 40 * i + 40] = rec(*chs[i])
path = "/tmp/contacts_mod_test.bin"; open(path, "wb").write(img)
def shot(sim, script, quiet, tag):
    out = "/tmp/contacts_mod_%s_%d.rgb" % (tag, abs(hash(script + str(quiet))) % 1000000)
    env = dict(os.environ, SIM_FLASH="/nonexistent", SIM_CH=path, SIM_POKE="v0=0,v1=4,x254=3")
    if quiet: env["SIM_CODEC"] = "1"
    p = subprocess.run([sim, ("quiet " if quiet else "") + script, out], env=env, stdout=subprocess.PIPE, check=True)
    d = p.stdout + open(out, "rb").read(); os.unlink(out); return d
pre = "open:4 down ok ok t:300 "
names = "tgname:1,8,ALPHA tgname:1,3,BRAVO tgname:2,101,FOO tgname:3,2002,BAR tgname:4,1234567,DPM tgname:5,99,ROOM "
tabs = ["", "p2", "p2 p2", "p2 p2 p2", "p2 p2 p2 p2", "p2 p2 p2 p2 p2", "p2 p2 p2 p2 p2 p2", "p1"]
dn = lambda n: " ".join(["down"] * n)
seqs = ["", "down", "down down", "down down down", "up", "ok", "down ok", "down down ok", "up ok", "up ok ok", "up ok 1 2 3 ok", "up ok 2 2 3 3 ok",
        "up ok down ok", "up ok down down ok", "up ok down down down ok", "up ok down down down down ok", "up ok 1 2 3 4 5 back", "up ok 5 back back",
        "down #", "down # 1 2 3 4 ok", "down # 1 2 3 4 ok 2 2 2 ok", "down ok 5 6 ok ok", "down down #", "down down # 5 5 ok", "down down 7", "down down 7 ok", "down down 7 down ok",
        "down down *", "down down * *", "down down 0", "down down down 7 down ok", "down down down 0", "ok back", "ok ok", "ok 5 5 ok back", "# back", "# 1 2 back back",
        "8", "0", "* *", "down down down down", "down down down down ok", "down down down down #", "down down down down * *", "down down down down 7", "down down down down 7 ok",
        "ok 5 6 6 6 down 2 4 3 1 1 1 1 ok back", "ok 5 down 1 2 ok down ok back", "ok down 9 9 9 9 9 9 9 9 9 ok", "ok *", "ok back", "ok 2 2 2 down 5 5 5 5 5 5 5 ok ok back", "ok 5 6 ok back",
        "ok down ok ok", "ok down ok ok back", "ok back back", "# 2 2 2 ok", "# 7 7 7 7 7 7 7 ok", "down down down down down down", "down down down down down down down ok"]
rx = ["ok", "ok #", "ok # 1 2 3 ok", "ok # 1 2 3 ok #", "ok 0 5 5 ok", "ok 0 5 5 ok back", "ok 8", "ok 8 8", "ok # 5 ok * *", "ok # 5 ok *", "down ok", "down ok #", "down ok # 7 ok # 8 ok # 9 ok",
      "ok # 1 ok # 1 ok", "ok back", "ok # back back", "down down down ok # 4 ok 0 3 3 ok"]
runs = []
for t in tabs:
    for s in seqs: runs.append((pre + names + "open:203 " + t + " " + s, True))
for t in tabs[:1] + tabs[6:7]:
    for s in rx: runs.append((pre + names + "open:203 " + t + " " + s, True))
for s in rx: runs.append((pre + names + "open:203 p2 p2 p2 p2 p2 p2 " + s, True))
# the last caller (without the codec the simulator makes up a call from 3106789), the sleeping contacts' hint
for s in ["down", "down ok", "down #", "down # 1 2 3 4 5 6 7 ok back", "down 0", "down 7", "down 7 ok", "down down", "down down ok", "down down 0", "down down 7 ok"]:
    runs.append((pre.replace("t:300", "t:3000 t:3000") + "open:203 " + s, False))
def one(r): return r, shot(sys.argv[1], r[0], r[1], "a"), shot(sys.argv[2], r[0], r[1], "b")
bad = 0; seen = set()
with ThreadPoolExecutor(max_workers=8) as ex:
    for r, a, b in ex.map(one, runs):
        seen.add(hashlib.md5(a).hexdigest())
        if a != b: bad += 1; print("DIFF", r[0])
ok = not bad and len(seen) >= 100
print(("ok   " if ok else "FAIL ") + "Contacts in Rust and in C: %d runs (%d different results), %d differ" % (len(runs), len(seen), bad))
sys.exit(0 if ok else 1)
P
rm -f $twin; exit $fails
