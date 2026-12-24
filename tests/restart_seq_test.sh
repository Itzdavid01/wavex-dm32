#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# the register writes of the PC link's 'X' restart through the real src/port.c: sh tests/restart_seq_test.sh
set -e
mkdir -p build/hostport
sed 's|^#define REG(a).*|volatile uint32_t *host_reg(uintptr_t a);\n#define REG(a) (*host_reg((uintptr_t)(a)))|' src/hw.h > build/hostport/hw.h
cp src/port.c build/hostport/port.c
gcc -O0 -w -DPORT_HOST_TEST -Isrc -o build/restart_seq_test tests/restart_seq_test.c tests/port_link_stubs.c build/hostport/port.c
build/restart_seq_test
# and with the Rust restart built in ('j'): 'X' the same, then 'j' itself
gcc -O0 -w -DPORT_HOST_TEST -DWAVEX_RESTART -Isrc -o build/restart_seq_test tests/restart_seq_test.c tests/port_link_stubs.c build/hostport/port.c -Wl,--defsym=restart_chip=0,--defsym=rf_transmitting=0,--defsym=dmr_transmitting=0
build/restart_seq_test
gcc -c -O0 -w -Dtrack_flush=no_tf -Dsettings_flush=no_sf -Dirq_off=no_io -o build/hostport/stubs.o tests/port_link_stubs.c
gcc -O0 -w -DPORT_HOST_TEST -DWAVEX_RESTART -Isrc -o build/restart_cmd_test tests/restart_cmd_test.c build/hostport/stubs.o build/hostport/port.c
build/restart_cmd_test
