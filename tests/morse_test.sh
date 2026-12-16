#!/bin/sh
# The Morse app's # on a digital channel: the tone goes through the voice encoder while the main loop runs on, any key or
# PTT stops it and does nothing else, the microphone is never let in. Needs build/sim ("mcw": the tone is in its place).
sim=${SIM:-build/sim}; fails=0; n=0; codec=1
run() { ${codec:+env SIM_CODEC=1} env SIM_FLASH=/nonexistent $sim "t:200 $1" /tmp/morse_test.rgb565 2>/dev/null | tr '\n' ' ' | sed 's/ $//'; }
check() { n=$((n+1)); if [ "$2" = "$3" ]; then echo "ok   $1"; else echo "FAIL $1"; echo "  got  $2"; echo "  want $3"; fails=$((fails+1)); fi; }
P25="myid:2321234 vfo:438000000 vfomode:3 t:300 open:225 t:100 3 t:1100"	# "D": -.. at 15 wpm: 1 s + 0.8 s + 0.5 s
check "P25: # sends, then the radio listens again by itself" "$(run "$P25 # msg t:2000 txst mcw t:1000 txst mcw msg")" "Sending on P25, 15 wpm Any key stops|1|1|0|0|Sent|"
check "  a key stops it, and types nothing" "$(run "$P25 # t:600 txst 5 t:300 txst mcw msg")" "1|0|0|Stopped|"
check "  PTT stops it; pressed again it is voice" "$(run "$P25 # t:600 PTT t:100 PTTUP t:300 txst mcw PTT t:100 txst mcw")" "0|0|1|0|"
check "  the radio stopped by itself (the layer's watchdog, four times): the microphone is back, not transmitting" "$(run "$P25 # t:200 phystall t:50 phystall t:50 phystall t:50 phystall t:100 txst mcw")" "0|0|"
check "P25 without an ID: refused, the microphone is back" "$(run "myid:0 vfo:438000000 vfomode:3 t:300 open:225 t:100 3 t:1100 # msg txst mcw")" "Set your radio ID (Contacts)|0|0|"
for m in "1 DMR" "2 NXDN" "4 NXDN" "6 YSF" "7 M17" "8 D-STAR"; do
	check "${m#* } (mode ${m% *}): sends, then listens again" "$(run "myid:2321234 mycall vfo:438000000 vfomode:1 t:50 vfomode:${m% *} t:300 open:225 t:100 3 t:1100 # msg t:2000 txst mcw t:4500 txst mcw msg")" "Sending on ${m#* }, 15 wpm Any key stops|1|1|0|0|Sent|"
	check "  a key stops it" "$(run "myid:2321234 mycall vfo:438000000 vfomode:1 t:50 vfomode:${m% *} t:300 open:225 t:100 3 t:1100 # t:600 5 t:3500 txst mcw msg")" "0|0|Stopped|"
done
check "dPMR: receive only, the microphone is back" "$(run "myid:2321234 vfo:438000000 vfomode:5 t:300 open:225 t:100 3 t:1100 # msg txst mcw")" "dPMR: receive only|0|0|"
codec=
for m in "1 DMR" "2 NXDN" "6 YSF"; do
	check "${m#* } without the voice codec: refused" "$(run "myid:2321234 mycall vfo:438000000 vfomode:1 t:50 vfomode:${m% *} t:300 open:225 t:100 3 t:1100 # msg txst mcw")" "No voice codec installed|0|0|"
done
check "FM: as before, its own tone generator" "$(run "vfo:146520000 t:300 open:225 t:100 3 t:1100 # mcw txst")" "0|0|"
echo "$n checks, $fails failed"; [ $fails = 0 ]
