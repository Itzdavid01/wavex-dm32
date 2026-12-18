#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# The home screen's bottom card is the zone (name, "place / count", "VFO" on the VFO), and the top bar's battery shows its
# percentage inside (needs build/sim). The screen dump is RGB565, 240 x 320: the bottom card is rows 274-306, the battery
# is columns 184-216 of rows 4-19. Looks only at whether regions changed: the pictures are checked by eye (tools/shot.py).
sim=${SIM:-build/sim}; fails=0; out=/tmp/homezone_test
run() { SIM_FLASH=/nonexistent $sim "quiet $1" $out.$2 >/dev/null 2>&1 || echo "sim failed: $1"; }
crop() { python3 -I -c "
import sys
d=open(sys.argv[1],'rb').read(); x0,x1,y0,y1=map(int,sys.argv[2:6])
sys.stdout.buffer.write(b''.join(d[(y*240+x0)*2:(y*240+x1)*2] for y in range(y0,y1)))" "$@"; }
differ() { if [ "$(crop $out.$2 $3 | md5sum)" != "$(crop $out.$4 $3 | md5sum)" ]; then echo "ok   $1"; else echo "FAIL $1"; fails=$((fails+1)); fi; }
same()   { if [ "$(crop $out.$2 $3 | md5sum)" = "$(crop $out.$4 $3 | md5sum)" ]; then echo "ok   $1"; else echo "FAIL $1"; fails=$((fails+1)); fi; }
CARD="4 216 274 306"; BAT="184 216 4 19"; REST="4 216 28 270"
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
for b in 0 1 7 9 10 15 50 99 100; do run "zonech:Alpha,A1,146500000 batt:$b t:1500" x; [ -s $out.x ] && echo "ok   battery $b draws" || { echo "FAIL battery $b"; fails=$((fails+1)); }; done
[ $fails = 0 ] && echo "homezone: all passed" || { echo "homezone: $fails failed"; exit 1; }
