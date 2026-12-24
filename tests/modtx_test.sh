#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# A module that never lets the transmitter go (it answers PTT up and its key action with "keep it keyed", and then does nothing):
# the firmware itself (src/mod.inc) ends the transmission after 9 s. The radio still works after it. Needs the sim's gcc line.
fails=0; o=build/modtx_sim
check() { if [ "$2" = "$3" ]; then echo "ok   $1"; else echo "FAIL $1"; echo "  got  $2"; echo "  want $3"; fails=$((fails+1)); fi; }
run() { SIM_CODEC=1 SIM_FLASH=/nonexistent $o "$1" build/modtx.rgb565 2>/dev/null | tr '\n' ' ' | sed 's/ $//'; }
{ sed 's/^const module_t callid_module/static const module_t was_module/' src/callid_app.c
  echo 'static void st_action(void) { mod_tx_start(); }'
  echo 'static int st_end(void) { return 1; }'
  echo 'const module_t callid_module = { .open = 0, .action = st_action, .tx_end = st_end, .draw = 0 };'
  echo 'const void *const was_used = &was_module;'; } > build/modtx_app.c
make -n sim EXTRA= | grep -m1 '^gcc.*sim/sim.c' | sed "s#-o build/sim #-o $o -Isrc #; s#src/callid_app.c#build/modtx_app.c#" > build/modtx.sh
rm -f $o; sh build/modtx.sh > build/modtx.txt 2>&1; [ -x $o ] || { grep -E "error|undefined" build/modtx.txt | head -5; echo "FAIL modtx: the simulator did not build"; exit 1; }
V="myid:2321234 mycall vfo:438000000 t:300"
check "held after an over: still keyed at 8 s, ended by the firmware by 9.5 s, and it stays ended" "$(run "$V PTT t:200 PTTUP t:8000 txst t:1500 txst t:5000 txst")" "1|0|0|"
check "  the next over works and is ended the same way" "$(run "$V PTT t:200 PTTUP t:10000 txst PTT t:200 txst PTTUP t:8000 txst t:1500 txst")" "0|1|1|0|"
check "keyed by its key action: the same" "$(run "$V set:57,26 t:100 hold:p1 t:300 txst t:7500 txst t:2000 txst t:5000 txst")" "1|1|0|0|"
check "a plain over is not touched: PTT held for 15 s" "$(run "$V PTT t:15000 txst PTTUP t:300")" "1|"
rm -f $o build/modtx*
[ $fails = 0 ] && echo "modtx: all passed" || { echo "modtx: $fails failed"; exit 1; }
