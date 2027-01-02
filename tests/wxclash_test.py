#!/usr/bin/env python3
# Settings bytes that two things used to share (found on Test 940c539). Every Settings row is changed in turn and the saved
# bytes compared: a row writes only its own byte of saved.x (never the P25 systems x[4..19], the typed talk group x[130..133]);
# the knob / P1 / P2 / quick menu rows write only the extras block (settings.h wxs); the Call sign ID and the Transmit lock write only wxs and not
# a byte of saved.x. Needs build/sim.   python3 -I tests/wxclash_test.py
import subprocess, sys, os
sim = os.environ.get("SIM", "build/sim")
X = " ".join("xget:%d" % i for i in range(255)); W = " ".join("wxget:%d" % i for i in range(48))
env = dict(os.environ, SIM_CODEC="1", SIM_FLASH="/nonexistent")
def run(cmd):
    o = subprocess.run([sim, cmd + " " + X + " " + W, "/tmp/wxclash.rgb565"], capture_output=True, text=True, env=env).stdout.strip().split("\n")[-1]
    return [int(v) for v in o.strip("|").split("|")][-303:]
base = run("")
fails = checks = 0
def check(ok, what):
    global fails, checks
    checks += 1
    if not ok: fails += 1; print("FAIL", what)
def changed(a, b): return [i for i in range(len(a)) if a[i] != b[i]]
for i in range(101):
    d = changed(base, run("set:%d,1" % i))
    xs = [k for k in d if k < 255]; ws = [k - 255 for k in d if k >= 255]
    if 86 <= i <= 97:		# SET_KNOB .. SET_QM9
        check(xs == [4 + i - 86] and ws == [12 + i - 86], "row %d (knob / key): writes wxs[%d] and its mirror x[%d] (the CPS reads it there), got x%s w%s" % (i, 12 + i - 86, 4 + i - 86, xs, ws))
    else:
        check(not ws, "row %d writes the extras block: %s" % (i, ws))
        check(not [k for k in xs if 4 <= k <= 19 or 130 <= k <= 133], "row %d writes a P25 system or the typed talk group: %s" % (i, xs))
        if 19 <= i <= 27: check(set(xs) <= {51 + i - 19, 113}, "row %d: only its own byte x[%d]: %s" % (i, 51 + i - 19, xs))
        if i == 28: check(xs in ([188], []), "the Theme row owns x[188]: %s" % xs)
d = changed(base, run("set:101,1"))
check([k for k in d if k < 255] == [] and [k - 255 for k in d if k >= 255] == [26], "Transmit lock (row 101): writes only wxs[26], never saved.x (so not the CPS's and no clash): %s" % d)
d = changed(base, run("open:255 cidcfg:2,KB1ABC,N0CALL,-"))
if "WAVEX_NO_CALLID" not in os.environ.get("EXTRA", ""): check([k for k in d if k < 255] == [] and [k - 255 for k in d if k >= 255], "Call sign ID: only wxs changes, never saved.x: %s" % d)
d = changed(base, run("open:255 p1 p1"))
check([k for k in d if k < 255] == [], "the Morse pitch keys don't write saved.x: %s" % d)
print("wxclash_test: %d checks, %d failed" % (checks, fails)); sys.exit(1 if fails else 0)
