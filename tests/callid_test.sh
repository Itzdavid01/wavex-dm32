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
check "  on FM (a ham band): Morse, a 700 Hz tone in the gaps of nothing" "$(run "$FM cidcfg:2,-,-,- $OVER t:100 cid txst t:580 cid t:2800 cid txst cidok t:1500 cid txst cidok")" "1 2 0|1|1 2 700|1 2 700|1|0|0 2 0|0|1|"
check "  planned: voice N0CALL 4 s, Morse under the cap" "$(run "$P25 cidcfg:2,-,-,- $OVER t:100 cidms")" "4840|"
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
case "$EXTRA" in *WAVEX_NO_MAP*) M= ;; *) M="MAP " ;; esac
check "the app is on the apps screen, last (the website's hide mask keeps its bits; MAP, the APRS map, after CALL ID)" "$(run "apps")" "DIGITAL SCOPE SCAN CONTACTS ZONES CHANNELS RECENT APRS SAT WEATHER REPEATERS FM PAGER DUAL CLOCK SIGNALS HUNT GAMES TOOLS GPS CB IMAGES MESSAGES CALL ID $M|"
check "live (the app's #), P25: sends the call sign and lets go" "$(run "$P25 cidcfg:0,-,-,- $APP # t:200 cid txst t:7000 cid txst cidok")" "1 1 0|1|0 1 0|0|1|"
check "live, FM ham band: Morse" "$(run "$FM cidcfg:0,-,-,- $APP # t:2000 cid t:5000 txst cidok")" "1 2 700|0|1|"
check "live: PTT stops it" "$(run "$P25 cidcfg:0,-,-,- $APP # t:300 PTT t:100 PTTUP t:800 cid txst")" "0 1 0|0|"
check "live: the key that started it (held, repeating) doesn't stop it; let go and pressed again it does" "$(run "$P25 cidcfg:0,-,-,- $APP rawkey:12 # t:300 # t:300 cid rawkey:0 t:20 cid 5 cid t:800 txst")" "1 1 0|1 1 0|2 1 0|0|"
check "live: on a GMRS FM channel: refused, not keyed" "$(run "mycall cidcfg:0,-,WRAB123,- vfo:462700000 t:300 $APP # t:200 txst cid msg")" "0|0 0 0|GMRS FM: no voice ID path yet|"
check "live: no call sign: refused, not keyed" "$(run "vfo:146520000 t:300 $APP # t:200 txst msg")" "0|No call sign set|"
check "live: while transmitting: not started" "$(run "$P25 cidcfg:0,-,-,- $APP PTT t:200 # t:100 cid txst")" "0 0 0|1|"
check "live by a held key (P1 held on the home screen: Settings > Keys): sends" "$(run "$P25 cidcfg:0,-,-,- set:57,26 hold:p1 t:100 cid txst t:7000 cid txst cidok")" "1 1 0|1|0 1 0|0|1|"
check "live: the voice codec is missing (DMR): refused, not keyed" "$(env SIM_FLASH=/nonexistent $sim "myid:2321234 mycall cidcfg:0,-,-,- vfo:438000000 vfomode:1 t:300 $APP # t:200 txst msg" /tmp/callid_test.rgb565 2>/dev/null | tr '\n' ' ' | sed 's/ $//')" "0|No voice codec installed|"
# ---- hear it first (0 in the app): through the speaker, the radio never keyed ("pvstat": speaker frames, with sound, speaker stops,
# times the transmitter was keyed, times the chip's tone was started)
Q="quiet"
pvok() { echo "$1" | awk -F'[ |]' '{ print ($1 > '"$2"' && $2 > '"$3"' && $3 == 0 && $4 == 0 && $5 == 0) ? "plays, never keyed" : "BAD: " $0 }'; }
check "hear it, P25 voice: sound goes to the speaker, the transmitter is never keyed" "$(pvok "$(run "$Q $P25 cidcfg:0,-,-,- $APP 0 t:6000 pvstat" | tr -d '|')" 150 100)" "plays, never keyed"
check "hear it, FM ham band: Morse through the speaker, the chip's tone and the transmitter never used" "$(pvok "$(run "$Q $FM cidcfg:0,-,-,- $APP 0 t:6000 pvstat" | tr -d '|')" 100 50)" "plays, never keyed"
check "hear it: not transmitting at any moment while it plays" "$(run "$Q $P25 cidcfg:0,-,-,- $APP 0 t:200 txst t:1500 txst t:5000 txst")" "0|0|0|"
check "hear it: no clock started, nothing said as sent (the clock left, said whole, the message)" "$(run "$Q $P25 cidcfg:1,-,-,- $APP 0 t:6000 cidleft cidok msg" | grep -ci "sent")" "0"
check "hear it: it changes nothing: a live ID afterwards works as before" "$(run "$Q $P25 cidcfg:0,-,-,- $APP 0 t:6000 # t:200 cid txst t:7000 cidok")" "1 1 0|1|1|"
A() { echo "$1" | awk -F'[ |]' '{print $1}'; }
check "hear it: a key stops it at once (no more frames)" "$(a=$(run "$Q $P25 cidcfg:0,-,-,- $APP 0 t:600 5 t:50 pvstat t:3000 pvstat"); echo "$a" | awk -F'|' '{ split($1,x," "); split($2,y," "); print (x[1] == y[1] && x[3] >= 1) ? "stopped" : "BAD " $0 }')" "stopped"
check "hear it: the key that started it (still down, repeating) doesn't stop it" "$(a=$(run "$Q $P25 cidcfg:0,-,-,- $APP rawkey:10 0 t:600 0 t:600 pvstat"); echo "$a" | awk -F'|' '{ split($1,x," "); print (x[1] > 30 && x[3] == 0) ? "kept playing" : "BAD " $0 }')" "kept playing"
check "hear it: PTT stops it and then works as usual (the radio keys for PTT, not for the preview)" "$(run "$Q $P25 cidcfg:0,-,-,- $APP 0 t:600 PTT t:300 txst pvstat PTTUP t:300 txst" | awk -F'|' '{ split($2,y," "); print $1 "|" y[3] ">=1 keyed " y[4] "|" $3 }')" "1|2>=1 keyed 0|0"
check "hear it: Back stops it and stays in the app" "$(run "$Q $P25 cidcfg:0,-,-,- $APP 0 t:600 back t:100 app" )" "55|"
check "hear it: another channel stops it" "$(a=$(run "$Q $P25 cidcfg:0,-,-,- $APP 0 t:600 modech:X,439000000,3 t:100 pvstat t:2000 pvstat"); echo "$a" | awk -F'|' '{ split($1,x," "); split($2,y," "); print (x[1] == y[1] && x[3] >= 1) ? "stopped" : "BAD " $0 }')" "stopped"
check "hear it: a call coming in stops it" "$(a=$(run "$Q $P25 cidcfg:0,-,-,- $APP 0 t:600 p25call:100 t:100 pvstat t:2000 pvstat"); echo "$a" | awk -F'|' '{ split($1,x," "); split($2,y," "); print (x[1] == y[1] && x[3] >= 1) ? "stopped" : "BAD " $0 }')" "stopped"
check "hear it: not while a call is coming in" "$(run "$Q $P25 cidcfg:0,-,-,- $APP p25call:100 0 pvstat msg")" "0 0 0 0 0|A call is coming in|"
check "hear it: not while transmitting (PTT held): nothing played, still transmitting" "$(run "$Q $P25 cidcfg:0,-,-,- $APP PTT t:200 0 t:300 pvstat txst" | awk -F'[ |]' '{ print $1 " " $2 " keyed " $4 " tx " $6 }')" "0 0 keyed 0 tx 1"
check "hear it: where an ID can't be said it gives the same reason: GMRS on FM" "$(run "$Q mycall cidcfg:0,-,WRAB123,- vfo:462700000 t:300 $APP 0 t:200 pvstat msg")" "0 0 0 0 0|GMRS FM: no voice ID path yet|"
check "hear it: no call sign" "$(run "$Q vfo:146520000 t:300 $APP 0 pvstat msg")" "0 0 0 0 0|No call sign set|"
check "hear it: FM outside the ham bands" "$(run "$Q mycall cidcfg:0,-,-,- vfo:100000000 t:300 $APP 0 pvstat msg")" "0 0 0 0 0|FM ID: ham bands only|"
check "hear it: leaving the app stops it" "$(a=$(run "$Q $P25 cidcfg:0,-,-,- $APP 0 t:600 open:3 t:100 pvstat t:2000 pvstat"); echo "$a" | awk -F'|' '{ split($1,x," "); split($2,y," "); print (x[1] == y[1] && x[3] >= 1) ? "stopped" : "BAD " $0 }')" "stopped"
# ---- the Morse pitch (row 5 of the app, saved.x[188]: low nibble = steps of 50 Hz from 700, -6..+6; the high nibble is kept)
DN="down down down down"
check "pitch: not set (an older radio): 700 Hz heard and sent" "$(run "$Q $FM cidcfg:0,-,-,- $APP 0 t:3000 pvhz wxget:9")" "700|0|"
check "pitch: OK on the row: 750, saved as step +1" "$(run "$Q $FM cidcfg:0,-,-,- $APP $DN ok t:50 wxget:9 0 t:3000 pvhz")" "1|750|"
check "pitch: P1 lowers it: 650 (step -1 is 15)" "$(run "$Q $FM cidcfg:0,-,-,- $APP $DN p1 t:50 wxget:9 0 t:3000 pvhz")" "15|650|"
check "pitch: the low end, 400, plays 400" "$(run "$Q $FM cidcfg:0,-,-,- $APP $DN p1 p1 p1 p1 p1 p1 t:50 wxget:9 0 t:3000 pvhz")" "10|400|"
check "pitch: the high end, 1000, plays 1000" "$(run "$Q $FM cidcfg:0,-,-,- $APP $DN p2 p2 p2 p2 p2 p2 t:50 wxget:9 0 t:3000 pvhz")" "6|1000|"
check "pitch: past the top it comes round to 400; below 400 to 1000" "$(run "$Q $FM cidcfg:0,-,-,- $APP $DN p2 p2 p2 p2 p2 p2 p2 wxget:9 p1 wxget:9")" "10|6|"
check "pitch: the other setting's bits (high nibble) are kept" "$(run "$Q $FM cidcfg:0,-,-,- wxs:9,160 $APP $DN ok wxget:9 p1 p1 wxget:9")" "161|175|"
check "pitch: a step out of the range (+7) reads 700" "$(run "$Q $FM cidcfg:0,-,-,- wxs:9,7 $APP 0 t:3000 pvhz")" "700|"
check "pitch: sent on the air too: live Morse tone is the chosen one (900 Hz = +4)" "$(run "$Q $FM cidcfg:0,-,-,- wxs:9,4 $APP # t:1000 cid txst")" "1 2 900|1|"
check "pitch: the preview doesn't change it, and keys no transmitter" "$(run "$Q $FM cidcfg:0,-,-,- wxs:9,4 $APP 0 t:3000 wxget:9 pvstat" | awk -F"|" '{ split($2,a," "); print $1 "|" a[4] "|" a[5] }')" "4|0|0"
echo "$n checks, $fails failed"; [ $fails = 0 ]
