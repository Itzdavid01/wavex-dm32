#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# The home screen's place of the contact in use ("  2/5") after Next / Previous contact; "kact:18" / "kact:19" press them, "cypos"
# prints what the screen appends, "tg" the talk group in use. DMR channel (nothing but the built-in talk groups as contacts).
# Needs build/sim.
sim=${SIM:-build/sim}; fails=0; n=0
run() { SIM_FLASH=/nonexistent SIM_CODEC=1 SIM_POKE="v0=0,v1=4,x254=5" $sim "quiet modech:D1,438000000,1 t:300 $1" /tmp/contactpos_test.rgb565 | tr -d '\n'; }
check() { n=$((n+1)); if [ "$2" = "$3" ]; then echo "ok   $1"; else echo "FAIL $1"; echo "  got  $2"; echo "  want $3"; fails=$((fails+1)); fi; }
check "the channel's own: no place" "$(run cypos)" "[]|"
case "$(run "kact:18 cypos")" in "[  1/"*"]|") echo "ok   Next contact: 1/N"; n=$((n+1));; *) echo "FAIL Next contact: $(run "kact:18 cypos")"; fails=$((fails+1));; esac
check "  Previous contact from the channel's own: the last, N/N" "$(run "kact:19 cypos" | sed 's/^\[  \([0-9]*\)\/\1\]|$/last|/')" "last|"
check "  past the last: the channel's own again" "$(run "kact:19 kact:18 cypos")" "[]|"
check "  another channel clears it" "$(run "kact:18 modech:D2,438100000,1 t:300 cypos")" "[]|"
[ $fails = 0 ] && echo "contactpos: all passed" || { echo "contactpos: $fails failed"; exit 1; }
