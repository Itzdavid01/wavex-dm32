#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# the PC link's framing for 'l' and 'g' through the real src/port.c (tests/port_link_test.c), on this firmware and on the release 3
# one (no 'l', no 'g'): sh tests/port_link_test.sh [old port.c, default: git show f9e3eef:src/port.c]
set -e
mkdir -p build/hostport build/hostold
sed 's|^#define REG(a).*|volatile uint32_t *host_reg(uintptr_t a);\n#define REG(a) (*host_reg((uintptr_t)(a)))|' src/hw.h > build/hostport/hw.h
cp build/hostport/hw.h build/hostold/hw.h
cp src/port.c build/hostport/port.c
gcc -O0 -w -Isrc -o build/port_link_test tests/port_link_test.c tests/port_link_stubs.c build/hostport/port.c
build/port_link_test
if [ -n "$1" ]; then cp "$1" build/hostold/port.c; else git show f9e3eef:src/port.c > build/hostold/port.c 2>/dev/null || exit 0; fi
gcc -O0 -w -Isrc -o build/port_link_test_old tests/port_link_test.c tests/port_link_stubs.c build/hostold/port.c
build/port_link_test_old old
