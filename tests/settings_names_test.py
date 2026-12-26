#!/usr/bin/env python3
# settings.list: it passes; the build stops on an overlap, a repeated name, a line outside its area, a "shares=" that names nothing,
# two lines on the same bits, a byte of saved.x used in the source with no line, a WXS_ name with no line; and every Settings row
# writes only the bytes its line says (measured in the simulator).   Needs build/sim.   python3 -I tests/settings_names_test.py
import subprocess, sys, os, tempfile, shutil
sys.path.insert(0, "tools")
import settings_check as sc
sim = os.environ.get("SIM", "build/sim")
fails = checks = 0
def check(ok, what):
    global fails, checks
    checks += 1
    if not ok: fails += 1; print("FAIL", what)
base = open("settings.list").read()
tmp = tempfile.mkdtemp()
root = os.path.join(tmp, "root"); os.makedirs(root + "/src")
shutil.copy("src/settings.h", root + "/src/settings.h")
def problems(extra="", text=None, code=""):
    open(tmp + "/s.list", "w").write((base if text is None else text) + extra)
    open(root + "/src/t.c", "w").write(code)
    return sc.check(tmp + "/s.list", [root], say=lambda m: None)
check(problems() == [], "the real list is clean: %s" % problems())
r = subprocess.run([sys.executable, "-I", "tools/settings_check.py", "settings.list", "."], capture_output=True, text=True)
check(r.returncode == 0 and "ok" in r.stdout, "the tool exits 0 on the real list")
bad = problems("\nx 51 1 dup\n")
check(any("OVERLAP" in m for m in bad), "an overlapping line stops the build: %s" % bad)
open(tmp + "/o.list", "w").write(base + "\nx 51 1 dup\n")
r = subprocess.run([sys.executable, "-I", "tools/settings_check.py", tmp + "/o.list", "."], capture_output=True, text=True)
check(r.returncode == 1 and "the build stops" in r.stdout, "the tool exits 1 on an overlap: rc %d" % r.returncode)
check(any("OVERLAP" in m for m in problems("\nx 0 3 wide\n")), "an overlap of a few bytes (x 0..2 over x 2) is found")
check(any("again" in m for m in problems("\nw 30 1 mdc_id\n")), "a repeated name is found")
check(any("outside" in m for m in problems("\nx 255 1 past\n")), "a line past the end of saved.x is found")
check(any("outside" in m for m in problems("\nw 48 1 past\n")), "a line past the end of the extras block is found")
check(any("not in the list" in m for m in problems("\nw 30 1 mine shares=nothing\n")), "shares= naming nothing is found")
check(any("OVERLAP" in m for m in problems("\nx 45 1 allbits\n")), "a whole byte over a byte kept in bits is found")
check(any("OVERLAP" in m for m in problems("\nx 45 1 two bits=2-3\n")), "two lines on the same bits (x[45] 2) are found")
check(problems("\nw 30 1 spare\n") == [], "a free byte of the extras block is accepted (saved.x has none left)")
nosst = "\n".join(l for l in base.split("\n") if " sstv_hz" not in l)
check(any("no line of the list" in m for m in problems(text=nosst, code="int f(void) { return saved.x[60]; }\n")), "a byte of saved.x used in the source with no line is found")
check(not any("no line" in m for m in problems(code="int f(void) { return saved.x[60]; }\n")), "a byte with a line passes")
check(any("WXS_" in m for m in problems(text="\n".join(l for l in base.split("\n") if " wx_lay" not in l))), "a WXS_ name with no line is found")
out = []
sc.check("settings.list", ["."], say=out.append)
check(out == ["shared on purpose: key_rows_mirror over p25_systems (x 4..15)"], "the overlaps that exist today, all declared: %s" % out)
# every Settings row writes only what its line says
X = " ".join("xget:%d" % i for i in range(255)); W = " ".join("wxget:%d" % i for i in range(48)); V = " ".join("vget:%d" % i for i in range(24))
env = dict(os.environ, SIM_CODEC="1", SIM_FLASH="/nonexistent")
def run(cmd):
    o = subprocess.run([sim, cmd + " " + V + " " + X + " " + W, "/tmp/settings_names.rgb565"], capture_output=True, text=True, env=env).stdout.strip().split("\n")[-1]
    return [int(v) for v in o.strip("|").split("|")][-(24 + 255 + 48):]
es, _ = sc.parse("settings.list", sc.areas("."), print)
def at(k): return ("v", k) if k < 24 else ("x", k - 24) if k < 24 + 255 else ("w", k - 24 - 255)
b0 = run("")
rows = {r for e in es for r in e["rows"]}
for i in range(102):
    ch = set()
    for val in (1, 2, 3): ch |= {k for k, (p, q) in enumerate(zip(b0, run("set:%d,%d" % (i, val)))) if p != q}
    mine = {(e["area"], k) for e in es if i in e["rows"] for k in range(e["at"], e["at"] + e["size"])}
    check(i == 83 or i in rows, "Settings row %d has a line (row=%d)" % (i, i))
    check({at(k) for k in ch} <= mine, "row %d writes only %s, it wrote %s" % (i, sorted(mine), sorted(at(k) for k in ch)))
shutil.rmtree(tmp)
print("settings_names_test: %d checks, %d failed" % (checks, fails)); sys.exit(1 if fails else 0)
