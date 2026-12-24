#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# src/rust/callid.rs keeps callid.h's numbers under the same names: each one is compared with the header's (through the C compiler).
fails=0; n=0
val() { printf '#include "callid.h"\nint v = (int)(%s);\n' "$1" | gcc -Isrc -S -o - -x c - | sed -n 's/.*\.\(word\|long\)[[:space:]]*\([0-9-]*\).*/\2/p' | head -1; }
for d in $(sed -n 's/^const \(CID_[A-Z_]*\): [a-z0-9_]* = \([0-9]*\);.*/\1=\2/p' src/rust/callid.rs); do
	k=${d%%=*}; want=$(val "$k"); [ -n "$want" ] || want=0	# (gcc writes a 0 as .zero)
	n=$((n+1)); [ "${d#*=}" = "$want" ] || { echo "FAIL $k: ${d#*=} in Rust, $want in callid.h"; fails=$((fails+1)); }
done
[ $n -ge 20 ] || { echo "FAIL only $n numbers found"; fails=$((fails+1)); }
[ $fails = 0 ] && echo "ok   callid.rs has callid.h's numbers ($n)" || exit 1
