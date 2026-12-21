#!/bin/sh
# The call sign ID through the radio's own screens and keys (the simulator): when it plays, which call sign (by the TRANSMIT
# frequency), and the one promise: never keyed past the cap, any key or PTT stops it at once, nothing latches on.
# The logic itself is tests/callid_test.c. Needs build/sim.
sim=${SIM:-build/sim}; fails=0; n=0
run() { env SIM_CODEC=1 SIM_FLASH=/nonexistent ${POKE:+SIM_POKE="$POKE"} $sim "$1" /tmp/callid_test.rgb565 2>/dev/null | tr '\n' ' ' | sed 's/ $//'; }
check() { n=$((n+1)); if [ "$2" = "$3" ]; then echo "ok   $1"; else echo "FAIL $1"; echo "  got  $2"; echo "  want $3"; fails=$((fails+1)); fi; }
P25="myid:2321234 mycall vfo:438000000 vfomode:3 t:300"	# P25 on 438 MHz, the radio's call sign N0CALL
DMR="myid:2321234 mycall vfo:438000000 vfomode:1 t:300"
FM="mycall vfo:146520000 t:300"
OVER="PTT t:200 PTTUP"				# an over: PTT down for 0.2 s, let go

# ---- when
check "off: nothing after an over" "$(run "$P25 cidcfg:0,-,-,- $OVER t:600 cid txst")" "0 0 0|0|"
check "every over (P25): says it, keyed all the while, then listens by itself" "$(run "$P25 cidcfg:2,-,-,- $OVER t:100 cid txst t:2000 cid txst t:3000 cid txst cidok cidwhy msg")" "1 1 0|1|1 1 0|1|0 1 0|0|1||ID sent|"
check "  on DMR too" "$(run "$DMR cidcfg:2,-,-,- $OVER t:100 cid txst t:6000 cid txst cidok")" "1 1 0|1|0 1 0|0|1|"
check "  on FM (a ham band): Morse, a 700 Hz tone in the gaps of nothing" "$(run "$FM cidcfg:2,-,-,- $OVER t:100 cid txst t:600 cid t:3000 cid txst cidok t:1500 cid txst cidok")" "1 2 0|1|1 2 700|1 2 700|1|0|0 2 0|0|1|"
check "  planned: voice N0CALL 4 s, Morse under the cap" "$(run "$P25 cidcfg:2,-,-,- $OVER t:100 cidms")" "4040|"
# the clock: due after 9 minutes (10 less the margin), by the first release after it
check "when due: not at the first over" "$(run "$P25 cidcfg:1,-,-,- $OVER t:600 cid cidleft")" "0 0 0|539200|"
check "  not yet at 8:50" "$(run "$P25 cidcfg:1,-,-,- $OVER t:530000 PTT t:200 PTTUP t:300 cid txst")" "0 0 0|0|"
check "  after 9 minutes: the first release says it" "$(run "$P25 cidcfg:1,-,-,- $OVER t:540000 PTT t:200 PTTUP t:100 cid txst t:6000 cid txst cidok cidleft")" "1 1 0|1|0 1 0|0|1|0|"
check "  said whole: the clock starts again, the next over is not it" "$(run "$P25 cidcfg:1,-,-,- $OVER t:540000 PTT t:200 PTTUP t:6000 PTT t:200 PTTUP t:400 cid cidleft")" "0 1 0|539400|"
check "  cut off (a key): still due at the next release" "$(run "$P25 cidcfg:1,-,-,- $OVER t:540000 PTT t:200 PTTUP t:500 5 t:1500 PTT t:200 PTTUP t:100 cid")" "1 1 0|"

# ---- which call sign: by the transmit frequency
check "2 m: the radio's call sign" "$(run "$FM cidcfg:2,-,-,- cidcall txhz")" "N0CALL|146520000|"
check "2 m: the one typed in the app beats Settings'" "$(run "$FM cidcfg:2,W1ABC,-,- cidcall")" "W1ABC|"
check "GMRS simplex channel (a normal one, GMRS 1): the GMRS call sign" "$(run "mycall cidcfg:2,W1ABC,WRAB123,- chsel:0,11 t:300 txhz cidcall")" "462562500|WRAB123|"
check "GMRS repeater: receive 462.700, transmit 467.700 (VFO +5 MHz): the GMRS call sign" "$(run "mycall cidcfg:2,W1ABC,WRAB123,- vfo:462700000 set:4,3 t:300 txhz cidcall")" "467700000|WRAB123|"
POKE="m0=462700000,T0=467700000,R0=1413,U0=1413"
check "GMRS repeater as a custom channel with tones: the GMRS call sign" "$(run "mycall cidcfg:2,W1ABC,WRAB123,- chsel:1,0 t:300 txhz cidcall")" "467700000|WRAB123|"
POKE="m0=146940000,T0=146340000,R0=1000,U0=1000"
check "2 m repeater as a custom channel with tones: the ham call sign" "$(run "mycall cidcfg:2,W1ABC,WRAB123,- chsel:1,0 t:300 txhz cidcall")" "146340000|W1ABC|"
POKE=
check "receive on GMRS but transmit elsewhere (-5 MHz): not the GMRS call sign" "$(run "mycall cidcfg:2,W1ABC,WRAB123,- vfo:462700000 set:4,4 t:300 txhz cidcall")" "457700000|W1ABC|"
check "receive elsewhere but transmit on GMRS: the GMRS call sign" "$(run "mycall cidcfg:2,W1ABC,WRAB123,- vfo:457700000 set:4,3 t:300 txhz cidcall")" "462700000|WRAB123|"
check "GMRS with no GMRS call sign: none, never the ham one" "$(run "mycall cidcfg:2,W1ABC,-,- vfo:462700000 t:300 cidcall")" "|"
check "  and after an over, it says why and lets the radio go" "$(run "mycall cidcfg:2,W1ABC,-,- vfo:462700000 t:300 $OVER t:100 cid txst msg")" "0 0 0|0|No GMRS call sign set|"
check "GMRS is FM here: no voice path yet, said so, the radio lets go" "$(run "mycall cidcfg:2,-,WRAB123,- vfo:462700000 t:300 $OVER t:100 cid txst msg")" "0 0 0|0|GMRS FM: no voice ID path yet|"
check "temporary call sign: used on the kind of frequency it was set on" "$(run "$FM cidcfg:2,W1ABC,WRAB123,K9XYZ cidcall vfo:462700000 cidcall")" "K9XYZ|WRAB123|"
check "no call sign anywhere: says so, the radio lets go" "$(run "vfo:146520000 t:300 cidcfg:2,-,-,- $OVER t:100 cid txst msg")" "0 0 0|0|No call sign set|"
check "the clock of each call sign is its own: a GMRS over doesn't start the ham one" "$(run "$FM cidcfg:1,-,WRAB123,- vfo:462700000 t:300 $OVER vfo:146520000 t:300 cidleft")" "0|"

# ---- never latched on: any key, PTT, a change, the cap
for m in "P25|$P25|2" "DMR|$DMR|0" "FM Morse|$FM|0"; do
	name=${m%%|*}; rest=${m#*|}; pre=${rest%|*}; air=${rest##*|}	# air: the state just after a stop (2: the over's end is still going out, 0: it is out)
	meth=$([ "$name" = "FM Morse" ] && echo 2 || echo 1)
	for at in 100 500 1500 3000; do
		go="$pre cidcfg:2,-,-,- $OVER t:$at"
		check "$name: a key $at ms in stops it at once, then the radio is quiet and the microphone is back" "$(run "$go 5 cid t:700 cid txst mcw")" "$air $meth 0|0 $meth 0|0|0|"
		check "$name: PTT pressed $at ms in stops it; let go and pressed again it talks (nothing latched)" "$(run "$go PTT t:100 PTTUP t:700 txst cidcfg:0,-,-,- PTT t:200 txst PTTUP t:700 txst")" "0|1|0|"
		check "$name: the key as the scanner sees it, $at ms in" "$(run "$go rawkey:7 t:700 cid txst cidwhy")" "0 $meth 0|0|Stopped|"
	done
	check "$name: a channel change (frequency) mid-ID ends it" "$(run "$pre cidcfg:2,-,-,- $OVER t:800 vfo:$([ "$name" = "FM Morse" ] && echo 146580000 || echo 438012500) t:800 txst cid")" "0|0 $meth 0|"
	check "$name: low battery before it: no ID, the over ends as usual" "$(run "$pre cidcfg:2,-,-,- batt:5 $OVER t:600 cid txst msg")" "0 0 0|0|Battery low: no ID|"
	check "$name: the battery falls mid-ID: stopped" "$(run "$pre cidcfg:2,-,-,- batt:80 $OVER t:800 batt:5 t:800 cid txst cidwhy")" "0 $meth 0|0|Battery low|"
done
check "P25: a mode change mid-ID ends it" "$(run "$P25 cidcfg:2,-,-,- $OVER t:800 vfomode:1 t:800 txst cid")" "0|0 1 0|"
# the hard cap: the voice coder stops asking for samples; nothing else would end it
check "cap: a stuck source can't hold the radio: keyed at 7.8 s, down by 8.2 s (P25)" "$(run "$P25 cidcfg:2,-,-,- stallpcm:1 $OVER t:100 cid txst t:7700 txst t:700 cid txst cidwhy")" "1 1 0|1|1|0 1 0|0|Time limit|"
# (PTT latch: the press that ends the over is still down as the ID starts, and must not stop it)
check "PTT latch: the press that ends the over doesn't stop its ID; the next press does" "$(run "$P25 cidcfg:2,-,-,- set:33,1 set:11,2 PTT t:100 PTTUP t:200 txst PTT t:100 cid PTTUP t:1500 cid txst PTT cid PTTUP t:800 txst")" "1|1 1 0|1 1 0|1|2 1 0|0|"

# ---- by a key (live): a transmission of its own
APP="open:255"	# 200 + A_CALLID (Test: after Pick screens and the quick menu)
check "the app is on the apps screen, last (the website's hide mask keeps its bits)" "$(run "apps")" "DIGITAL SCOPE SCAN CONTACTS ZONES CHANNELS RECENT APRS SAT WEATHER REPEATERS FM PAGER DUAL CLOCK SIGNALS HUNT GAMES TOOLS GPS CB IMAGES MESSAGES CALL ID |"
check "live (the app's #), P25: sends the call sign and lets go" "$(run "$P25 cidcfg:0,-,-,- $APP # t:200 cid txst t:7000 cid txst cidok")" "1 1 0|1|0 1 0|0|1|"
check "live, FM ham band: Morse" "$(run "$FM cidcfg:0,-,-,- $APP # t:2000 cid t:5000 txst cidok")" "1 2 700|0|1|"
check "live: PTT stops it" "$(run "$P25 cidcfg:0,-,-,- $APP # t:300 PTT t:100 PTTUP t:800 cid txst")" "0 1 0|0|"
check "live: the key that started it (held, repeating) doesn't stop it; let go and pressed again it does" "$(run "$P25 cidcfg:0,-,-,- $APP rawkey:12 # t:300 # t:300 cid rawkey:0 t:20 cid 5 cid t:800 txst")" "1 1 0|1 1 0|2 1 0|0|"
check "live: on a GMRS FM channel: refused, not keyed" "$(run "mycall cidcfg:0,-,WRAB123,- vfo:462700000 t:300 $APP # t:200 txst cid msg")" "0|0 0 0|GMRS FM: no voice ID path yet|"
check "live: no call sign: refused, not keyed" "$(run "vfo:146520000 t:300 $APP # t:200 txst msg")" "0|No call sign set|"
check "live: while transmitting: not started" "$(run "$P25 cidcfg:0,-,-,- $APP PTT t:200 # t:100 cid txst")" "0 0 0|1|"
check "live by a held key (P1 held on the home screen: Settings > Keys): sends" "$(run "$P25 cidcfg:0,-,-,- set:57,26 hold:p1 t:100 cid txst t:7000 cid txst cidok")" "1 1 0|1|0 1 0|0|1|"
check "live: the voice codec is missing (DMR): refused, not keyed" "$(env SIM_FLASH=/nonexistent $sim "myid:2321234 mycall cidcfg:0,-,-,- vfo:438000000 vfomode:1 t:300 $APP # t:200 txst msg" /tmp/callid_test.rgb565 2>/dev/null | tr '\n' ' ' | sed 's/ $//')" "0|No voice codec installed|"
echo "$n checks, $fails failed"; [ $fails = 0 ]
