#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# a test build (-DWAVEX_TX_LOCK_AT_START) has the transmit lock ON from the first instruction of every start: read tx_lock's
# initial value out of the ELF (.data, 1); the default build has it 0 (bss: the saved Settings > Transmit lock sets it at start). Needs the C-SKY toolchain: sh tests/tx_lock_start_test.sh
set -e
export PATH="$HOME/tc/csky-elf/bin:$PATH"
check() {	# $1 label, $2 expected: "1" in .data, "bss" for 0
	elf=build/wavex-dm32.elf
	line=$(csky-elf-nm -S -n $elf | awk '$4=="tx_lock"' | head -1); [ -n "$line" ] || { echo "FAIL: no tx_lock symbol"; exit 1; }
	set -- $line "$1" "$2"; addr=$1; type=$3; label=$5; want=$6
	if [ "$want" = 1 ]; then
		# (nm says t, not d, when .data also holds code that runs from RAM: the value below is read from .data at its address, so it must be there)
		case $type in [dDtT]) ;; *) echo "FAIL $label: tx_lock is not in .data ($type)"; exit 1;; esac
		hex=$(printf '%08x' $((0x$addr)))
		val=$(csky-elf-objdump -s -j .data $elf | awk -v a="$hex" 'NR>4 { s=strtonum("0x"$1); if (s<=strtonum("0x" a) && strtonum("0x" a) < s+16) { off=strtonum("0x" a)-s; b=""; for(i=2;i<=5;i++) b=b $i; print substr(b,1+2*off,2); exit } }')
		[ "$val" = 01 ] || { echo "FAIL $label: initial value $val, want 01"; exit 1; }
	else
		{ [ "$type" = b ] || [ "$type" = B ]; } || { echo "FAIL $label: tx_lock is not in .bss ($type)"; exit 1; }
	fi
	echo "ok   $label"
}
make clean >/dev/null 2>&1; make -j8 EXTRA=-DWAVEX_TX_LOCK_AT_START >/dev/null 2>&1; check "-DWAVEX_TX_LOCK_AT_START: transmit lock starts ON" 1
make clean >/dev/null 2>&1; make -j8 >/dev/null 2>&1; check "default build: starts as the setting says (0 until it is read)" bss
make clean >/dev/null 2>&1
