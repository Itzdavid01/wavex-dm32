#!/bin/sh
# 1.8 test10 (wavex-uv32 #203: "sends every few seconds on the DMR talk group, with everything Off"): what the radio may
# send by itself on a DMR channel. "autotx" prints DMR voice key-ups / positions since the last time, "fmtx" FM key-ups.
set -u
sim=${SIM:-build/sim}
tmp=$(mktemp -d "${TMPDIR:-/tmp}/selftx.XXXXXX") || exit 1
trap 'rm -rf "$tmp"' EXIT HUP INT TERM
fails=0; count=0
python3 - "$tmp/ch.bin" <<'PY'
import struct, sys
r = bytearray(40); r[0:3] = b'AT1'; struct.pack_into('<II', r, 14, 438000000, 430400000)
r[26] = 2; r[27] = 1; r[28] = 1; struct.pack_into('<I', r, 30, 2321)
img = bytearray(b'\xFF' * (48 * 4096))
e = bytearray(24); e[0:2] = b'AT'; struct.pack_into('<HH', e, 16, 0, 1)
h = bytearray(16); h[0:4] = b'WXC1'; struct.pack_into('<HH', h, 4, 1, 1); img[0:16] = h; img[16:40] = e
struct.pack_into('<H', img, 4096, 0); img[3 * 4096:3 * 4096 + 40] = r
open(sys.argv[1], 'wb').write(img)
PY
dmr() { SIM_FLASH=/nonexistent SIM_CODEC=1 SIM_CH="$tmp/ch.bin" SIM_POKE="v0=0,v1=4,x254=3,x57=0" "$sim" "quiet open:4 down ok ok open:-1 mycall st:0,438000000,-60 $1" "$tmp/s" | tr -d '\n'; }
fm() { SIM_FLASH=/nonexistent "$sim" "quiet zone:0 mycall $1" "$tmp/s" | tr -d '\n'; }
check() {
  count=$((count+1))
  if [ "$2" = "$3" ]; then printf 'ok   %s\n' "$1"
  else printf 'FAIL %s\n  got:  %s\n  want: %s\n' "$1" "$2" "$3"; fails=$((fails+1)); fi
}
check 'on the DMR channel, everything Off: nothing in 10 min' "$(dmr 'who gps autotx t:600000 autotx')" 'AT1|0/0|0/0|'
check 'emergency, Beeps, Beacon Off, no GPS: nothing keyed (24 calls a minute before)' "$(dmr 'auto:l=1,e=1 autotx t:60000 autotx')" '0/0|0/0|'
check 'emergency, Open mic: nothing keyed' "$(dmr 'auto:l=2,e=1 autotx t:130000 autotx')" '0/0|0/0|'
check 'emergency with a fix: its position still goes, once a minute' "$(dmr 'gps auto:l=1,e=1 autotx t:300000 autotx')" '0/0|0/4|'
check 'man down with Beeps: nothing keyed' "$(dmr 'auto:l=1,m=1 t:290000 autotx t:90000 autotx')" '0/0|0/0|'
check 'the Morse app CW beacon, fox and ARTS: nothing keyed' "$(dmr 'auto:c=1 t:120000 autotx auto:c=2 t:300000 autotx auto:c=3 t:60000 autotx')" '0/0|0/0|0/0|'
check 'After TX: one position after an over, then none' "$(dmr 'gps t:1000 auto:b=4 autotx PTT t:2000 PTTUP t:60000 autotx t:600000 autotx')" '0/0|1/1|0/0|'
check 'Share GPS: one position after an over, then none' "$(dmr 'gps t:1000 set:40,1 autotx PTT t:2000 PTTUP t:60000 autotx t:900000 autotx')" '0/0|1/1|0/0|'
check 'Share GPS and a timed beacon: only the beacons (one more after a beacon before)' "$(dmr 'gps set:40,1 auto:b=1 t:1000 autotx t:920000 autotx')" '0/0|0/3|'
check 'FM: the emergency beeps still go out, and stop with it' "$(fm 'fmtx auto:l=1,e=1 t:60000 fmtx auto:e=0 t:60000 fmtx')" '0|25|0|'
check 'FM: the CW beacon still goes out' "$(fm 'auto:c=1 t:75000 fmtx')" '2|'
printf 'selftx_test: %d checks, %d failed\n' "$count" "$fails"
[ "$fails" -eq 0 ]
