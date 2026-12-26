#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
# The check on settings.list (format: see the top of that file). Stops the build (exit 1) when two entries overlap without a
# "shares=", a name repeats, an entry leaves its area, or a plain number index into saved.x in the source has no entry.
#   python3 -I tools/settings_check.py [settings.list [source folder ...]]
import re, sys, os

def areas(root):
    h = open(os.path.join(root, "src/settings.h")).read()
    v = int(re.search(r"uint8_t v\[(\d+)\]", h).group(1)); x = int(re.search(r"uint8_t x\[(\d+)\]", h).group(1))
    w = int(re.search(r"#define WX_N (\d+)", h).group(1))
    return {"v": v, "x": x, "w": w}

def parse(path, size, err):
    es, names = [], {}
    for n, line in enumerate(open(path), 1):
        line = line.split("#")[0].split()
        if not line: continue
        where = "%s:%d" % (path, n)
        if len(line) < 4 or line[0] not in size or not line[1].isdigit() or not line[2].isdigit():
            err("%s: not 'AREA AT SIZE NAME': %s" % (where, " ".join(line))); continue
        e = dict(area=line[0], at=int(line[1]), size=int(line[2]), name=line[3], bits=None, shares=None, rows=set(), where=where)
        for t in line[4:]:
            k, _, val = t.partition("=")
            if k == "bits" and re.fullmatch(r"\d-\d", val) and int(val[0]) <= int(val[2]): e["bits"] = (int(val[0]), int(val[2]))
            elif k == "shares" and val: e["shares"] = val
            elif k == "row" and re.fullmatch(r"\d+(-\d+)?", val):
                a, _, b = val.partition("-"); e["rows"] |= set(range(int(a), int(b or a) + 1))
            else: err("%s: can't read '%s'" % (where, t))
        if e["size"] < 1 or e["at"] + e["size"] > size[e["area"]]:
            err("%s: %s is outside %s[%d]" % (where, e["name"], e["area"], size[e["area"]]))
        if e["bits"] and e["size"] != 1: err("%s: bits= needs size 1" % where)
        if e["name"] in names: err("%s: the name %s is used again (first at %s)" % (where, e["name"], names[e["name"]]["where"]))
        names[e["name"]] = e; es.append(e)
    return es, names

def overlap(a, b):
    if a["area"] != b["area"] or a["at"] + a["size"] <= b["at"] or b["at"] + b["size"] <= a["at"]: return False
    if a["bits"] and b["bits"] and (a["bits"][1] < b["bits"][0] or b["bits"][1] < a["bits"][0]): return False
    return True

def check(path, roots, say=print):
    bad = []
    err = lambda m: bad.append(m)
    size = areas(roots[0])
    es, names = parse(path, size, err)
    shared = []
    for i, a in enumerate(es):
        if a["shares"] and a["shares"] not in names: err("%s: %s shares=%s, which is not in the list" % (a["where"], a["name"], a["shares"]))
        for b in es[i + 1:]:
            if not overlap(a, b): continue
            if a["shares"] == b["name"] or b["shares"] == a["name"]: shared.append((a, b))
            else: err("OVERLAP: %s (%s %d..%d, %s) and %s (%s %d..%d, %s)" % (a["name"], a["area"], a["at"], a["at"] + a["size"] - 1, a["where"],
                                                                         b["name"], b["area"], b["at"], b["at"] + b["size"] - 1, b["where"]))
    for a, b in shared: say("shared on purpose: %s over %s (%s %d..%d)" % (a["name"] if a["shares"] == b["name"] else b["name"], b["name"] if a["shares"] == b["name"] else a["name"], a["area"], a["at"], a["at"] + a["size"] - 1))
    # every WXS_ name in settings.h starts a line of the list
    for m in re.finditer(r"WXS_\w+\s*=\s*(\d+)", open(os.path.join(roots[0], "src/settings.h")).read()):
        if not any(e["area"] == "w" and e["at"] == int(m.group(1)) for e in es): err("settings.h: WXS_ at %s starts no 'w' line of the list" % m.group(1))
    # every plain index into saved.x[N] (and xbits(N, ..)) in the source is on the list
    cover = {(e["area"], k) for e in es for k in range(e["at"], e["at"] + e["size"])}
    seen = set()
    for root in roots:
        for d, _, fs in os.walk(os.path.join(root, "src")):
            for f in fs:
                if not f.endswith((".c", ".inc", ".h", ".rs")): continue
                p = os.path.join(d, f)
                for n, line in enumerate(open(p, errors="replace"), 1):
                    code = line.split("//")[0]
                    for m in re.finditer(r"saved\.x\[(\d+)\]|xbits(?:_set)?\((\d+),", code):
                        k = int(m.group(1) or m.group(2))
                        if ("x", k) not in cover and (k, f) not in seen:
                            seen.add((k, f)); err("%s:%d: x[%d] is used here and is in no line of the list" % (p, n, k))
                    for m in re.finditer(r"wxs\[(\d+)\]", code):
                        k = int(m.group(1))
                        if ("w", k) not in cover and (k, f) not in seen:
                            seen.add((k, f)); err("%s:%d: wxs[%d] is used here and is in no line of the list" % (p, n, k))
    return bad

if __name__ == "__main__":
    path = sys.argv[1] if len(sys.argv) > 1 else "settings.list"
    roots = sys.argv[2:] or ["."]
    bad = check(path, roots)
    for m in bad: print("settings_check:", m)
    print("settings_check: %s" % ("%d problems, the build stops" % len(bad) if bad else "ok"))
    sys.exit(1 if bad else 0)
