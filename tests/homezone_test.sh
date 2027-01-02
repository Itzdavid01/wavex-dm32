#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# The home screen's bottom card is the zone (name, "place / count", "VFO" on the VFO), and the top bar's battery shows its
# percentage inside (needs build/sim). The screen dump is RGB565, 240 x 320: the bottom card is rows 279-311, the battery
# is columns 194-226 of rows 9-24 (the screen dump has the safe area offset: +10, +5). Looks only at whether regions changed: the pictures are checked by eye (tools/shot.py).
sim=${SIM:-build/sim}; fails=0; out=/tmp/homezone_test
run() { SIM_FLASH=/nonexistent $sim "quiet $1" $out.$2 >/dev/null 2>&1 || echo "sim failed: $1"; }
crop() { python3 -I -c "
import sys
d=open(sys.argv[1],'rb').read(); x0,x1,y0,y1=map(int,sys.argv[2:6])
sys.stdout.buffer.write(b''.join(d[(y*240+x0)*2:(y*240+x1)*2] for y in range(y0,y1)))" "$@"; }
differ() { if [ "$(crop $out.$2 $3 | md5sum)" != "$(crop $out.$4 $3 | md5sum)" ]; then echo "ok   $1"; else echo "FAIL $1"; fails=$((fails+1)); fi; }
same()   { if [ "$(crop $out.$2 $3 | md5sum)" = "$(crop $out.$4 $3 | md5sum)" ]; then echo "ok   $1"; else echo "FAIL $1"; fails=$((fails+1)); fi; }
CARD="14 226 279 311"; BAT="192 232 8 26"
run "zonech:Alpha,A1,146500000 zonech:Alpha,A2,146510000 batt:84 t:1500" a
run "zonech:Beta,B1,146500000 batt:84 t:1500" b
run "zonech:Alpha,A1,146500000 zonech:Alpha,A2,146510000 sel:0,0 batt:84 t:1500" c
run "vfo:146520000 batt:84 t:1500" v
run "zonech:Alpha,A1,146500000 zonech:Alpha,A2,146510000 batt:85 t:1500" d
run "zonech:Alpha,A1,146500000 zonech:Alpha,A2,146510000 batt:0 t:1500" e
differ "the card shows the zone: another zone's name differs" a "$CARD" b
differ "  the place in the zone: channel 1 of 2 and 2 of 2 differ" a "$CARD" c
differ "  on the VFO the card says VFO" a "$CARD" v
differ "the battery shows its percentage: 84 and 85 differ" a "$BAT" d
differ "  no reading: an empty outline" a "$BAT" e
same   "the card does not show the battery: 84 and 85 leave it as it was" a "$CARD" d
# A message ("No channel 9", a toast) takes the bottom card's place for its time (1.5 s), and the zone comes back after it. The
# zone card used to be drawn over it at once.
Z2="zonech:Alpha,A1,146500000 zonech:Alpha,A2,146510000"
run "$Z2 t:1500" base
run "$Z2 t:1500 9 t:100" t1
run "$Z2 t:1500 9 t:1000" t2
run "$Z2 t:1500 9 t:2000" t3
# the zone's icon is teal: teal pixels in the card mean the zone is showing (a message there is white on grey)
teal() { python3 -I -c "
import sys
d=open(sys.argv[1],'rb').read(); n=0
for y in range(279,311):
    for x in range(14,226):
        v=d[(y*240+x)*2]|(d[(y*240+x)*2+1]<<8)
        if (v>>11)<=16 and ((v>>5)&63)>=36 and (v&31)>=18: n+=1
print(n)" $1; }
has_zone() { [ "$(teal $out.$2)" -gt 20 ] && echo "ok   $1" || { echo "FAIL $1"; fails=$((fails+1)); }; }
no_zone()  { [ "$(teal $out.$2)" -eq 0 ] && echo "ok   $1" || { echo "FAIL $1 ($(teal $out.$2) teal pixels)"; fails=$((fails+1)); }; }
has_zone "the zone shows at rest" base
no_zone  "a message stays up at once: no zone over it (100 ms)" t1
no_zone  "  and after 1 s" t2
has_zone "  the zone is back when the message's time is over (2 s)" t3
# The digits keep the text colour wherever the level ends (they were once cut in two at 61, 55, 35...): the white pixels
# in the digit rows are exactly the digits' own, whatever the percentage. bat_digit's rows from src/ui.c, 5 x 7 each
white() { python3 -I -c "
import sys
d=open(sys.argv[1],'rb').read(); n=0
for y in range(13,20):
    for x in range(196,223):
        i=(y*240+x)*2
        if d[i]==255 and d[i+1]==255: n+=1
print(n)" $1; }
DIG="14,17,17,17,17,17,14 4,12,4,4,4,4,14 14,17,1,2,4,8,31 30,1,1,14,1,1,30 2,6,10,18,31,2,2 31,16,30,1,1,17,14 6,8,16,30,17,17,14 31,1,2,4,8,8,8 14,17,17,14,17,17,14 14,17,17,15,1,2,12"
want() { python3 -I -c "
import sys
t=[[int(v) for v in r.split(',')] for r in sys.argv[1].split()]
print(sum(bin(v).count('1') for ch in sys.argv[2] for v in t[int(ch)]))" "$DIG" $1; }
for b in 100 90 80 70 61 55 50 45 35 25 20 9 5; do
	run "zonech:Alpha,A1,146500000 batt:$b t:1500" w
	got=$(white $out.w); exp=$(want $b)
	if [ "$got" = "$exp" ]; then echo "ok   battery $b: the digits are the digits ($got pixels)"; else echo "FAIL battery $b: $got text pixels, want $exp"; fails=$((fails+1)); fi
done
for b in 0 1 7 9 10 15 50 99 100; do run "zonech:Alpha,A1,146500000 batt:$b t:1500" x; [ -s $out.x ] && echo "ok   battery $b draws" || { echo "FAIL battery $b"; fails=$((fails+1)); }; done
[ $fails = 0 ] && echo "homezone: all passed" || { echo "homezone: $fails failed"; exit 1; }
