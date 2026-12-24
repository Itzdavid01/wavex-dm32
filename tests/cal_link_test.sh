#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# the read-only calibration command 'a' through the real src/port.c (tests/cal_link_test.c): sh tests/cal_link_test.sh
set -e
mkdir -p build/hostport
sed 's|^#define REG(a).*|volatile uint32_t *host_reg(uintptr_t a);\n#define REG(a) (*host_reg((uintptr_t)(a)))|' src/hw.h > build/hostport/hw.h
cp src/port.c build/hostport/port.c
gcc -O0 -w -Isrc -o build/cal_link_test tests/cal_link_test.c tests/port_link_stubs.c build/hostport/port.c
build/cal_link_test
