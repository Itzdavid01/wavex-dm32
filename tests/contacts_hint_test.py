# Contacts: every page says P1 / P2 change the page, and every RX list (empty or not) says Hear only On / Off with 8 to switch it. The
# simulator draws the screen to a file; the keys line is at the bottom: it must have text, none of it cut at either edge (the
# hint wraps onto two lines when it is long), and the Hear only line must change when 8 switches it. Needs build/sim.
import os, subprocess, sys
SIM = os.environ.get("SIM", "build/sim"); W, H = 240, 320; SAFE = 220
def shot(script):
    env = dict(os.environ, SIM_FLASH="/nonexistent", SIM_CODEC="1", SIM_POKE="v0=0,v1=4,x254=5")
    subprocess.run([SIM, "quiet rxg:1,Mine,3100/91 p25ch:P,446000000,100,0,1,1 " + script, "/tmp/contacts_hint_test.rgb565"], env=env, stdout=subprocess.DEVNULL, check=True)
    d = open("/tmp/contacts_hint_test.rgb565", "rb").read()
    return [[d[(y * W + x) * 2] | d[(y * W + x) * 2 + 1] << 8 for x in range(W)] for y in range(H)]
OFF = (W - SAFE) // 2		# the screen is 240 wide, the safe area 220 in the middle
def band(px, y0=245, y1=300): return [row[OFF:OFF + SAFE] for row in px[y0:y1]]
def lit(rows):		# pixels that are not the row's own background (the commonest colour in it)
    n = 0
    for r in rows:
        bg = max(set(r), key = r.count); n += sum(1 for v in r if v != bg)
    return n
fails = 0; n = 0
def check(ok, what):
    global fails, n
    n += 1
    if ok: print("ok   " + what)
    else: print("FAIL " + what); fails += 1
def hint_ok(script, what, *_):
    px = shot(script)
    y0 = max(y for y in range(H) if max(set(px[y][OFF:OFF + SAFE]), key = px[y][OFF:OFF + SAFE].count) != 0) + 5	# below the last row with a card in it
    b = band(px, y0, H)
    check(lit(b) > 200, what + ": a keys line is drawn")
    edge = sum(1 for r in b for x in (0, 1, 2, SAFE - 3, SAFE - 2, SAFE - 1) if r[x] != max(set(r), key = r.count))
    check(edge == 0, what + ": none of it is cut at the edges (%d lit pixels there)" % edge)
    return b
pages = ["P25 page", "NXDN page", "dPMR page", "YSF page", "FM IDs page", "RX lists page", "DMR page"]	# (the app opens on the P25 page: a P25 channel is tuned)
bands = {}
for i, name in enumerate(pages):
    bands[name] = hint_ok("open:203 " + "p2 " * i, name, *((284, 318) if i in (4, 5) else (245, 300)))
bands["DMR contact"] = hint_ok("open:203 p2 p2 p2 p2 p2 p2 down down", "DMR page on a contact")
L = "open:203 p2 p2 p2 p2 p2 "
on = hint_ok(L + "ok", "RX list with groups, Hear only on", 250, 318)
# (8 raises a toast over this line for 1.5 s: wait it out)
off = hint_ok(L + "ok 8 t:3000", "RX list with groups, Hear only off", 250, 318)
check(on != off, "8 changes the Hear only line")
e_on = hint_ok(L + "down ok", "an empty RX list, Hear only on", 280, 318)
e_off = hint_ok(L + "down ok 8 t:3000", "an empty RX list, Hear only off", 280, 318)
check(e_on != e_off, "8 changes the Hear only line of an empty list too")
check(lit(e_on) > 100 and lit(e_off) > 100, "the empty list shows its Hear only line")
print("contacts hints: %d checks, %d failed" % (n, fails)); sys.exit(1 if fails else 0)
