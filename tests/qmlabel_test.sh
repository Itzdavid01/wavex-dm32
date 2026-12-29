#!/bin/sh
# The quick menu's short label for each key action sits at the key action's own number (Set NAC, action 28, was at 29: blank).
# Checked in the source: the 29th entry (index 28) of qm_short is "Set NAC".
set -u
n=$(awk '/qm_short\[\] = /,/};/' src/qmenu.inc | tr -d '\n' | sed 's/.*= { //; s/ };.*//' | python3 -c 'import sys,re; l=re.findall(r"\"[^\"]*\"", sys.stdin.read()); print(l.index("\"Set NAC\""), len(l))')
if [ "$n" = "28 29" ]; then echo "ok   quick menu label: Set NAC at index 28, 29 labels (key actions 0-28)"; else echo "FAIL quick menu label: got '$n', want '28 29'"; exit 1; fi
