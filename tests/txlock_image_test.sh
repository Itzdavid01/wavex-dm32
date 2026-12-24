#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# The transmit lock in the BUILT radio image (tests/image/txlock_test.c): at a start as this build should have it (LOCKED=1: on, the test
# builds with -DWAVEX_TX_LOCK_AT_START; LOCKED=0: off until the setting is read), and every function that sets the
# transmitter up stops at it. Fails too if the image has such a function that is not on the list here.
# LOCKED=0|1 sh tests/txlock_image_test.sh [folder of the image]
[ -n "$LOCKED" ] || { echo "say which build it should be: LOCKED=1 (locked at every start) or LOCKED=0"; exit 1; }
dir=${1:-build}; T=${CROSS:-$HOME/tc/csky-elf/bin/csky-elf-}; o=${OUT:-build/image}; elf=$dir/wavex-dm32.elf; export IMAGE=$dir/wavex-dm32.bin
F=rf_tx_on,phy_tx_begin,dmr_tx,dmr_raw_begin,send_reply,send_udp_pre
mkdir -p "$o" && python3 -I - "$T" "$elf" "$F" "$o/txlock_gen.h" > "$o/txlock_stubs" <<'P' || exit 1
import re, subprocess, sys
t, elf, f, out = sys.argv[1:]; f = f.split(','); keep = {'tx_policy_ok', 'tx_policy', 'tx_hw_ok', 'memset', 'memcpy'}
dis = subprocess.run([t + 'objdump', '-d', '--no-show-raw-insn', elf], capture_output=True, text=True, errors='replace', check=True).stdout
calls, at = {}, None
for l in dis.split('\n'):
    m = re.match(r'[0-9a-f]+ <(.+)>:', l)
    if m: at = calls.setdefault(m[1], set()); continue
    m = re.search(r'\tb\w+\s.*<([\w.]+)>', l)
    if m and at is not None: at.add(m[1])
ups = {k for k, v in calls.items() if v & {'rf_dmr_tx_setup', 'c7_fm_tx'}}
if ups != set(f): sys.exit('FAIL the functions that set the transmitter up are %s, not %s' % (sorted(ups), sorted(f)))
stubs = sorted(set().union(*(calls[x] for x in f)) - keep - set(f))
names = {m[2]: m[1] for m in re.finditer(r'^([0-9a-f]+) \w (\S+)$', subprocess.run([t + 'nm', elf], capture_output=True, text=True, check=True).stdout, re.M)}
with open(out, 'w') as h:
    h.write(''.join('STUB(%s)\n' % s for s in stubs))
    h.write('static uint32_t adr(const char *n)\n{\n' + ''.join('\tif (!strcmp(n, "%s")) return 0x%s;\n' % (k, names[k]) for k in f + ['tx_policy_ok', 'tx_lock', 'section', 'rf', 'active', 'txpol']) + '\tprintf("FAIL no %s\\n", n); exit(1);\n}\n')
print(','.join(stubs))
P
python3 -I tests/image/csky2c.py "${T}objdump" "$elf" "$o/txlock.c" "$F,tx_policy_ok" "$(cat "$o/txlock_stubs")" &&
gcc -O1 -w -I"$o" -Itests/image -Isrc -o "$o/txlock" "$o/txlock.c" tests/image/image.c tests/image/txlock_test.c && "$o/txlock"
