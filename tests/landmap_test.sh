#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# The land map's logic: the C twin and, if it was built (build/rust/pc/landmap.o), the Rust one: the rules, then the same answers.
cc="gcc -O2 -Wall -Wextra -Wno-unused-parameter -fsanitize=address,undefined -Isrc tests/landmap_test.c src/mapdata_pr.c -lm"; r=build/rust/pc/landmap.o; fails=0
$cc src/landmap.c -o build/landmap_test && ./build/landmap_test build/landmap_c.txt || fails=1
[ -f $r ] || exit $fails
val() { printf '#include "landmap.h"\nint v = (int)(%s);\n' "$1" | gcc -Isrc -S -o - -x c - | sed -n 's/.*\.\(word\|long\)[[:space:]]*\([0-9-]*\).*/\2/p' | head -1; }
n=0; for k in $(sed -n 's/^const \(LM_[A-Z0-9_]*\): [a-z0-9]* = \([0-9A-Fa-fx]*\);.*/\1=\2/p' src/rust/landmap.rs); do
	n=$((n+1)); [ "$((${k#*=}))" = "$(val "${k%%=*}")" ] || { echo "FAIL $k in Rust, $(val "${k%%=*}") in landmap.h"; fails=1; }
done; [ $n = 7 ] || { echo "FAIL $n of 7 numbers found"; fails=1; }
$cc $r -o build/landmap_test_rs && ./build/landmap_test_rs build/landmap_rs.txt || fails=1
cmp build/landmap_c.txt build/landmap_rs.txt && echo "ok   landmap.rs and landmap.c give the same answers ($(wc -w < build/landmap_c.txt) numbers)" || { echo "FAIL landmap.rs and landmap.c differ"; fails=1; }
rm -f build/landmap_c.txt build/landmap_rs.txt; exit $fails
