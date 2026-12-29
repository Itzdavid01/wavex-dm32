# SPDX-License-Identifier: GPL-3.0-or-later
# The transmit lock (Settings > Transmit lock, the key action 27, the PC link's 'l'): while it is on nothing transmits, whatever asked;
# off, transmit works as before; it is kept over a restart (a normal build) or comes back on at every start (-DWAVEX_TX_LOCK_AT_START,
# a private test build); turning it on while transmitting stops the transmission; the top bar says NO TX whenever it is on.
# Runs on the simulator (build/sim, and a second build with the private-build flag); needs make. SET_TXLOCK is Settings row 101.
import os, subprocess, sys, tempfile
SIM = os.environ.get("SIM", "build/sim"); W, H = 240, 320; ROW = 101; KEYACT = 27
fails = 0
def check(ok, what):
    global fails
    print(("ok   " if ok else "FAIL ") + what); fails += not ok
def sim(script, exe = SIM, setload = None, poke = None):
    env = dict(os.environ, SIM_FLASH = "/nonexistent", SIM_CODEC = "1")
    if poke: env["SIM_POKE"] = poke
    if setload: env["SIM_SETLOAD"] = setload
    out = subprocess.run([exe, "quiet " + script, "/tmp/txlock_test.rgb565"], env = env, stdout = subprocess.PIPE, check = True, text = True).stdout
    return out
def bar_red(exe = SIM):
    d = open("/tmp/txlock_test.rgb565", "rb").read(); n = 0
    for y in range(2, 20):
        for x in range(70, 134):
            v = d[(y * W + x) * 2] | d[(y * W + x) * 2 + 1] << 8
            r, g, b = (v >> 11) << 3, ((v >> 5) & 63) << 2, (v & 31) << 3
            n += r > 180 and g < 110 and b < 110
    return n
def f(out, i): return out.split("|")[i].strip()
# a fresh radio: unlocked, transmits, no mark
o = sim("txlock:? PTT t:300 txst pvstat"); red0 = bar_red()
check(f(o, 0) == "0" and f(o, 1) == "1" and int(f(o, 2).split()[3]) > 0, "fresh start: unlocked, PTT transmits (%s)" % o.strip())
check(red0 < 5, "fresh start: no NO TX mark in the top bar (%d red pixels)" % red0)
# the Settings row
o = sim("set:%d,1 txlock:? PTT t:300 txst pvstat why" % ROW); red1 = bar_red()
check(f(o, 0) == "1" and f(o, 1) == "0" and f(o, 2) == "0 0 0 0 0" and "Transmit lock is on" in o, "row On: locked, PTT refused and says why, no transmitter call (%s)" % o.strip().replace("\n", " / "))
check(red1 > 30, "row On: NO TX shows in the top bar (%d red pixels)" % red1)
o = sim("set:%d,1 set:%d,0 txlock:? PTT t:300 txst" % (ROW, ROW))
check(f(o, 0) == "0" and f(o, 1) == "1", "row On then Off: PTT transmits again")
# the key action
o = sim("kact:%d txlock:? kact:%d txlock:?" % (KEYACT, KEYACT))
check(f(o, 0) == "1" and f(o, 1) == "0", "key action %d: one press on, the next off" % KEYACT)
sim("kact:%d" % KEYACT); check(bar_red() > 30, "key action: NO TX shows after the press")
o = sim("kact:%d PTT t:300 txst pvstat" % KEYACT)
check(f(o, 0) == "0" and f(o, 1) == "0 0 0 0 0", "key action On: PTT refused, no transmitter call")
# every way to transmit with the lock on: PTT, every key, the Call sign ID app
o = sim("set:%d,1 PTT t:200 PTTUP sk1 sk2 p1 p2 ok 0 1 * # open:255 t:300 PTT t:300 PTTUP pvstat" % ROW)
check(f(o, 0).split()[3] == "0", "lock On: PTT, the keys and the Call sign ID app: no transmitter call (%s)" % o.strip().replace("\n", " "))
# while transmitting
o = sim("PTT t:300 txst set:%d,1 t:100 txst" % ROW)
check(f(o, 0) == "1" and f(o, 1) == "0", "lock turned on while transmitting: the transmission stops")
o = sim("PTT t:300 kact:%d t:100 txst" % KEYACT)
check(f(o, 0) == "0", "the key action turned on while transmitting: the transmission stops")
o = sim("PTT t:300 set:%d,1 t:100 set:%d,0 t:400 txst" % (ROW, ROW))
check(f(o, 0) == "0", "lock on then off with PTT still held: it does not start again by itself (a new press is needed)")
# digital: a DMR and a P25 over are stopped too, and with the lock on they do not start
for name, ch in (("DMR", "dmrch:A,446000000,3100"), ("P25", "p25ch:P,446000000,100,0,1,1")):
    o = sim("%s PTT t:600 txst set:%d,1 t:900 txst PTTUP t:300 txst" % (ch, ROW), poke = "d=3136001")
    check(f(o, 0) == "1" and f(o, 1) == "0" and f(o, 2) == "0", "%s: PTT transmits; the lock turned on during the over stops it" % name)
    o = sim("%s set:%d,1 PTT t:600 txst pvstat" % (ch, ROW), poke = "d=3136001")
    check(f(o, 0) == "0", "%s: with the lock on PTT does not transmit" % name)
# kept over a restart (the settings go to a file and come back, as at power-on)
d = tempfile.mkdtemp(); sf = os.path.join(d, "s.bin")
sim("set:%d,1 saveset:%s" % (ROW, sf))
o = sim("txlock:? txst PTT t:300 txst", setload = sf)
check(f(o, 0) == "1" and f(o, 2) == "0", "normal build: On is kept over a restart (locked at start, PTT refused)")
check(bar_red() > 30, "  and the top bar says NO TX at start")
sim("set:%d,1 set:%d,0 saveset:%s" % (ROW, ROW, sf))
o = sim("txlock:? PTT t:300 txst", setload = sf)
check(f(o, 0) == "0" and f(o, 1) == "1", "normal build: Off is kept over a restart too")
o = sim("txlock:1 saveset:%s" % sf); o = sim("txlock:?", setload = sf)
check(f(o, 0) == "0", "the PC link's 'l' is not kept over a restart")
# a private test build: on at every start, whatever was kept
out = "build/sim_txlock"
cmd = subprocess.run(["make", "-s", "-n", "sim", "EXTRA=-DWAVEX_TX_LOCK_AT_START"], stdout = subprocess.PIPE, check = True, text = True).stdout
cmd = cmd.replace("-o build/sim ", "-o %s " % out)
if subprocess.run(cmd, shell = True, stdout = subprocess.DEVNULL, stderr = subprocess.DEVNULL).returncode != 0: check(False, "the simulator builds with -DWAVEX_TX_LOCK_AT_START")
else:
    o = sim("txlock:? PTT t:300 txst", exe = out)
    check(f(o, 0) == "1" and f(o, 1) == "0", "private test build: fresh start is locked, PTT refused")
    o = sim("set:%d,0 txlock:? PTT t:300 txst saveset:%s" % (ROW, sf), exe = out)
    check(f(o, 0) == "0" and f(o, 1) == "1", "private test build: turned Off by hand, it transmits")
    o = sim("txlock:?", exe = out, setload = sf)
    check(f(o, 0) == "1", "private test build: Off was saved, and the next start is locked all the same")
    check(bar_red(out) > 30, "  and the top bar says NO TX")
sys.exit(1 if fails else 0)
