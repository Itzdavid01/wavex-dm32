#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# Key action 28, "Set NAC": the P25 app's NAC entry opened from a key (SK1 key is setting 54). On a P25 channel that sets
# its own NAC the typed one is sent until another channel; on the VFO set to P25 (and a P25 channel without one) it is the
# radio's, kept. On any other mode it says so and changes nothing. 27 is the transmit lock (another branch): here it does
# nothing. "nacnow" prints the NAC P25 sends. Needs build/sim.
sim=${SIM:-build/sim}; fails=0
run() { SIM_FLASH=/nonexistent SIM_CODEC=1 $sim "quiet $1" /tmp/nac_key_test.rgb565 | tr '\n' ' ' | sed 's/ $//'; }
check() { if [ "$2" = "$3" ]; then echo "ok   $1"; else echo "FAIL $1: got $2, want $3"; fails=$((fails+1)); fi; }
P="p25ch:P,446000000,100,054"
check "channel with its own NAC 054: typing 2 A 5 and OK sends 2A5" "$(run "$P set:54,28 sk1 t:200 2 9 5 ok t:200 nacnow")" "295|"
check "  P2 steps to the letters: 9 P2 ... (A54: 9, P2, 5, 4)" "$(run "$P set:54,28 sk1 t:200 9 p2 5 4 ok t:200 nacnow")" "A54|"
check "  Back leaves it as it was" "$(run "$P set:54,28 sk1 t:200 2 9 5 back t:200 nacnow")" "054|"
check "  OK with nothing typed: the channel's own" "$(run "$P set:54,28 sk1 t:200 2 9 5 ok t:200 back back back t:200 sk1 t:200 ok t:200 nacnow")" "054|"
check "  another channel drops it" "$(run "$P set:54,28 sk1 t:200 2 9 5 ok t:200 p25ch:Q,446100000,100,054 t:100 nacnow")" "054|"
check "P25 channel with the radio's NAC: typed one is the radio's" "$(run "p25ch:P,446000000,100,0 set:54,28 sk1 t:200 1 2 3 ok t:200 nacnow")" "123|"
check "the VFO set to P25: the radio's NAC" "$(run "vfo:446000000 vfomode:3 set:54,28 sk1 t:200 4 5 6 ok t:200 nacnow")" "456|"
check "a DMR channel: says why, nothing typed is taken, no NAC change" "$(run "dmrch:D,438000000,3100 set:54,28 sk1 t:200 msg 2 9 5 ok t:200 nacnow")" "Set NAC: on a P25 channel or the VFO set to P25|293|"
check "an FM channel: says why" "$(run "down down set:54,28 sk1 t:200 msg")" "Set NAC: on a P25 channel or the VFO set to P25|"
check "key action 27 (the transmit lock's place) does nothing here: no app opens, the NAC is the channel's" "$(run "$P set:54,27 sk1 t:200 msg nacnow")" "|054|"
check "a value past the list (a newer build's key) does nothing too, as before" "$(run "$P set:54,40 sk1 t:200 msg nacnow")" "|054|"
check "the PC link says so: 'N' byte 14 bit 0 is set in port.c (a source check; there is no PC-link harness on this branch)" "$(grep -c 'o\[14\] = 1;' src/port.c)" "1"
[ $fails = 0 ] && echo "nac key: all passed" || { echo "nac key: $fails failed"; exit 1; }
