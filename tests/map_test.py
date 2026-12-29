# SPDX-License-Identifier: GPL-3.0-or-later
# The MAP tile: a Puerto Rico land map with the APRS stations on it. It opens on the island with no GPS fix and no station heard, the
# keys line is drawn and not cut at the edges, a station is a dot where its position is (the chosen one orange), Up Dn zoom, OK opens
# the station's card and Back returns to the map, 0 goes to the station list, Back on the map leaves the app. Needs build/sim.
import os, subprocess, sys
SIM = os.environ.get("SIM", "build/sim"); W, H = 240, 320; SAFE = 220; OFF = 10
MAP = "open:256"		# the MAP tile (A_MAP = 56)
STN = "KP4SJU-9>APRS:!1826.50N/06609.00W>San Juan mobile|NP3A>APRS:!1759.00N/06641.00W#Ponce digi|KP4MAY>APRS:=1812.00N/06703.00W-Mayaguez home|WP4VQ-7>APRS:!1818.60N/06530.00W>Culebra|KD2FX-5>APRS:!4044.00N/07355.00W[New York"
def shot(script, stations = True):
    env = dict(os.environ, SIM_FLASH="/nonexistent", SIM_CODEC="1")
    if stations: env["SIM_APRS"] = STN
    subprocess.run([SIM, "quiet " + ("aprsenv " if stations else "") + script, "/tmp/map_test.rgb565"], env=env, stdout=subprocess.DEVNULL, check=True)
    d = open("/tmp/map_test.rgb565", "rb").read()
    return [[d[(y * W + x) * 2] | d[(y * W + x) * 2 + 1] << 8 for x in range(W)] for y in range(H)]
def count(px, y0, y1, pred): return sum(1 for y in range(y0, y1) for x in range(W) if pred(px[y][x]))
def rgb(v): return ((v >> 11) << 3, ((v >> 5) & 63) << 2, (v & 31) << 3)
LAND = lambda v: (lambda c: abs(c[0] - 46) < 12 and abs(c[1] - 82) < 12 and abs(c[2] - 58) < 12)(rgb(v))
ORANGE = lambda v: (lambda c: c[0] > 200 and 80 < c[1] < 190 and c[2] < 80)(rgb(v))
GREEN = lambda v: (lambda c: c[0] < 90 and c[1] > 170 and c[2] < 120)(rgb(v))
fails = 0
def check(ok, what):
    global fails
    print(("ok   " if ok else "FAIL ") + what); fails += not ok
def keys_ok(px, what):
    rows = [r[OFF:OFF + SAFE] for r in px[276:310]]
    lit = sum(1 for r in rows for v in r if v != 0)
    edge = sum(1 for r in rows for x in (0, 1, 2, SAFE - 3, SAFE - 2, SAFE - 1) if r[x] != 0)
    check(lit > 300, what + ": a keys line is drawn"); check(edge == 0, what + ": none of it is cut at the edges (%d)" % edge)
e = shot(MAP, False)
land = count(e, 54, 256, LAND)
check(land > 3000, "empty (no station, no GPS): Puerto Rico's land is drawn (%d pixels)" % land)
check(count(e, 54, 256, ORANGE) + count(e, 54, 256, GREEN) == 0, "empty: no station dots")
keys_ok(e, "empty")
s = shot(MAP)
check(count(s, 54, 256, ORANGE) > 20, "with stations: the chosen one is an orange dot")
check(count(s, 54, 256, GREEN) > 60, "with stations: the others are green dots")
check(count(s, 54, 256, LAND) > 3000, "with stations: the land is there")
keys_ok(s, "with stations")
z = shot(MAP + " up up", True)
check(count(z, 54, 256, LAND) > count(s, 54, 256, LAND), "Up Up: zoomed in (more of the view is land)")
check(count(z, 54, 256, GREEN) == 0 or count(z, 54, 256, ORANGE) > 20, "zoomed: the chosen station is in view")
z2 = shot(MAP + " up up down down", True)
check(z2 == s, "Down Down: back to the whole island")
nxt = shot(MAP + " p2", True)
check(nxt != s, "P2: another station is chosen")
card = shot(MAP + " ok", True)
check(card != s, "OK: the station's card opens")
back = shot(MAP + " ok back", True)
check(back == s, "Back from the card: the map again")
lst = shot(MAP + " 0", True)
check(lst != s and count(lst, 54, 256, LAND) == 0, "0: the station list")
home = shot(MAP + " back", True)
check(count(home, 54, 256, LAND) == 0 and home != s, "Back: the app is left")
# close stations (five within 30 km of San Juan, one far): no label may cover a dot, all dots show, the chosen name always shows
CLOSE = "KP4SJU-9>APRS:!1826.50N/06609.00W>a|WP4VQ-7>APRS:!1818.60N/06530.00W>b|KP4BAY>APRS:!1823.00N/06603.00W>c|KP4CAR>APRS:!1826.00N/06556.00W>d|KP4TOA>APRS:!1823.50N/06613.00W>e|NP3A>APRS:!1759.00N/06641.00W>f"
def shot_close(script):
    env = dict(os.environ, SIM_FLASH="/nonexistent", SIM_CODEC="1", SIM_APRS=CLOSE)
    subprocess.run([SIM, "quiet aprsenv " + script, "/tmp/map_test.rgb565"], env=env, stdout=subprocess.DEVNULL, check=True)
    d = open("/tmp/map_test.rgb565", "rb").read()
    return [[d[(y * W + x) * 2] | d[(y * W + x) * 2 + 1] << 8 for x in range(W)] for y in range(H)]
WHITE = lambda v: min(rgb(v)) > 200
orange, white, green = [], [], []
for k in range(6):
    px = shot_close(MAP + " p2" * k)
    orange.append(count(px, 54, 256, ORANGE)); white.append(count(px, 54, 256, WHITE)); green.append(count(px, 54, 256, GREEN))
check(all(o > 0 for o in orange) and max(orange) - min(orange) < 12, "close stations: the chosen dot is whole whichever is chosen (orange pixels %s)" % orange)
check(all(w > 40 for w in white), "close stations: the chosen station's name shows, each time (name pixels %s)" % white)
check(all(g > 120 for g in green), "close stations: the other dots are all there (green pixels %s)" % green)
base = shot_close(MAP)
dim = lambda v: (lambda c: 90 < min(c) and max(c) < 200)(rgb(v))
names = sum(1 for y in range(54, 256) for x in range(W) if WHITE(base[y][x]))
check(names < 600, "close stations: only the chosen name is white, the others are left out where they would cover something (%d pixels)" % names)
# far-apart stations (the island's four): every name shows beside its dot, not only the chosen one's (a dot's own circle used to block its name)
far = shot(MAP)
check(count(far, 54, 256, dim) > 300, "far-apart stations: the other stations' names show too (grey name pixels %d; 106 before the fix)" % count(far, 54, 256, dim))
sys.exit(1 if fails else 0)
