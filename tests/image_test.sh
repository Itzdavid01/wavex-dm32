#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# The Rust modules (the call sign ID, the land map) in the BUILT radio image (build/wavex-dm32.elf and .bin, after "make"), run on this PC from its own machine code
# (tests/image/csky2c.py): callid_test.c's checks on the logic, then the whole module from the firmware's hooks down, beside src/callid.c.
# Not in "make test", which needs no C-SKY compiler.   sh tests/image_test.sh [folder of the image]
dir=${1:-build}; OBJDUMP=${OBJDUMP:-$HOME/tc/csky-elf/bin/csky-elf-objdump}; o=${OUT:-build/image}; export IMAGE=$dir/wavex-dm32.bin
mkdir -p "$o"
LOGIC=$(sed -n 's/.*GO("\(cid_[a-z_]*\)".*/\1/p' tests/image/callid_shim.c | sort -u | paste -sd,)
STUBS=$(sed -n 's/^void stub_\([a-z0-9_]*\)(void).*/\1/p' tests/image/app_test.c | paste -sd,)
APP=callid_live,cid_tick_ui,callid_raw,callid_first,callid_ptt,cid_over_begins,cid_release,mcw_fill,mcw_on,cid_fill,cid_done_ok
# a module left out of the image (WAVEX_NO_CALLID, WAVEX_NO_MAP) is not looked for
SYMS=$("${OBJDUMP%objdump}nm" "$dir/wavex-dm32.elf") || exit 1
has() { echo "$SYMS" | grep -q " $1\$" || { echo "not in this image: $1"; return 1; }; }
rm -f "$o/logic.txt" "$o/app.txt" "$o/lm.txt"
# the land map: landmap_test.c on the image's logic, compared with the C twin; then its module
has landmap_module && (LM=$(sed -n 's/.*GO("\(lm_[a-z_]*\)".*/\1/p' tests/image/landmap_shim.c | sort -u | paste -sd,)
 LS=$(sed -n 's/^void stub_\([a-z0-9_]*\)(void).*/\1/p' tests/image/landmap_app_test.c | paste -sd,)
 python3 -I tests/image/csky2c.py "$OBJDUMP" "$dir/wavex-dm32.elf" "$o/lm.c" "$LM" &&
 gcc -O2 -w -DROUNDS=300 -Isrc -o "$o/lm_pc" tests/landmap_test.c src/landmap.c src/mapdata_pr.c -lm && "$o/lm_pc" "$o/lm_pc.txt" > /dev/null &&
 gcc -O2 -w -DROUNDS=300 -Itests/image -Isrc -o "$o/lm" "$o/lm.c" tests/image/image.c tests/image/landmap_shim.c tests/landmap_test.c src/mapdata_pr.c -lm && "$o/lm" "$o/lm_image.txt" &&
 cmp "$o/lm_pc.txt" "$o/lm_image.txt" && echo "ok   the image's map logic gives landmap.c's answers ($(wc -w < "$o/lm_pc.txt") numbers)" &&
 python3 -I tests/image/csky2c.py "$OBJDUMP" "$dir/wavex-dm32.elf" "$o/lma.c" map_open,map_draw,map_key "$LS" &&
 gcc -O2 -w -Itests/image -Isrc -o "$o/lma" "$o/lma.c" tests/image/image.c tests/image/landmap_app_test.c src/landmap_app.c src/landmap.c src/mapdata_pr.c src/fmath.c -lm && "$o/lma"; echo "exit $?") > "$o/lm.txt" 2>&1 &
has callid_module && (python3 -I tests/image/csky2c.py "$OBJDUMP" "$dir/wavex-dm32.elf" "$o/logic.c" "$LOGIC" &&
 gcc -O2 -w -DIMAGE_TEST -DSTRESS=${STRESS:-300} -Itests/image -Isrc -o "$o/logic" "$o/logic.c" tests/image/image.c tests/image/callid_shim.c tests/callid_test.c src/c2/codec2_hifi_3200_dec.c src/c2/pack.c -lm &&
 "$o/logic"; echo "exit $?") > "$o/logic.txt" 2>&1 &
has callid_module && (python3 -I tests/image/csky2c.py "$OBJDUMP" "$dir/wavex-dm32.elf" "$o/app.c" "$APP" "$STUBS" &&
 gcc -O2 -w -Itests/image -Isrc -o "$o/app" "$o/app.c" tests/image/image.c tests/image/app_test.c src/callid.c src/c2/codec2_hifi_3200_dec.c src/c2/pack.c -lm &&
 "$o/app"; echo "exit $?") > "$o/app.txt" 2>&1 &
wait
cd "$o" && r=$(ls logic.txt app.txt lm.txt 2>/dev/null)
[ -n "$r" ] || exit 0
cat $r
[ "$(for f in $r; do tail -n1 $f; done | sort -u)" = "exit 0" ]
