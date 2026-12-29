#!/bin/sh
# upstream 1.8 (#241), adapted: dual watch's short look at B ends on a key or a refused PTT; sides A and B each keep their own
# default squelch (x[150] bits 1-4). (Its tone finder checks are left out: a different change.)
set -u
sim=${SIM:-build/sim}
tmp=$(mktemp -d "${TMPDIR:-/tmp}/s241.XXXXXX") || exit 1
trap 'rm -rf "$tmp"' EXIT HUP INT TERM
fails=0; count=0
run() { SIM_FLASH="$tmp/no-flash.bin" SIM_POKE="${2:-}" "$sim" "$1" "$tmp/screen.rgb565" | tr -d '\n'; }
check() {
  count=$((count+1))
  if [ "$2" = "$3" ]; then printf 'ok   %s\n' "$1"
  else printf 'FAIL %s\n  got:  %s\n  want: %s\n' "$1" "$2" "$3"; fails=$((fails+1)); fi
}
B='GMRS 1 462562500 0'; V='VFO 145500000 0'; M='2M CALL 146520000 0'; D='open:213 ok open:-1'
check 'a key during a short look at B: A again first' \
 "$(run "t:100 vfo:145500000 $D t:300 rfhz st:0,145512500,-60 up rfhz t:100 rvab rfhz")" \
 "462562500 0 0|145512500 0 0|1 VFO 145512500 0 sq4 / $B t0|145512500 0 0|"
check 'refused PTT during a short look at B: A again' \
 "$(run 't:100 vfo:156800000 open:213 ok open:-1 t:300 rfhz PTT rfhz t:20 rfhz')" \
 "462562500 0 0|156800000 0 0|156800000 0 0|"
check 'squelch per side' \
 "$(run 't:100 vfo:145500000 rvab set:1,3 rvab tap:* t:100 rvab set:1,7 rvab tap:* t:100 rvab')" \
 "0 $V sq4 / $B t0|0 $V sq3 / $B t0|0 $B sq4 / $V t0|0 $B sq7 / $V t0|0 $V sq3 / $B t0|"
check 'dual watch uses the other side squelch' \
 "$(run "t:100 vfo:145500000 set:1,7 tap:* t:100 set:1,0 tap:* t:100 $D t:1000 rvab")" "2 $B sq0 / $V t0|"
check 'a 1.7 radio: both sides start with its squelch' \
 "$(run 't:100 rvab tap:* t:100 rvab tap:* t:100 rvab' 'v0=0,v1=7,x254=5,x150=0,f=1')" \
 "0 VFO 146520000 0 sq7 / $B t0|0 $B sq7 / VFO 146520000 0 t0|0 VFO 146520000 0 sq7 / $B t0|"
check 'saved squelch of the other side' \
 "$(run 't:100 rvab tap:* t:100 rvab tap:* t:100 rvab' 'v0=0,v1=7,x254=5,x150=6,f=1')" \
 "0 VFO 146520000 0 sq7 / $B t0|0 $B sq2 / VFO 146520000 0 t0|0 VFO 146520000 0 sq7 / $B t0|"
check 'saved squelch 0 is not unset' \
 "$(run 't:100 rvab tap:* t:100 rvab tap:* t:100 rvab' 'v0=0,v1=7,x254=5,x150=2,f=1')" \
 "0 VFO 146520000 0 sq7 / $B t0|0 $B sq0 / VFO 146520000 0 t0|0 VFO 146520000 0 sq7 / $B t0|"
printf 'sides241_test: %d checks, %d failed\n' "$count" "$fails"
[ "$fails" -eq 0 ]
