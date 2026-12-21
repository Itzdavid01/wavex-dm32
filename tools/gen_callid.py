#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
# WaveX DM-32: src/callid_clips.h, the 36 spoken clips of the call sign ID (A-Z as the ICAO phonetic words, 0-9 as digits).
#   python3 tools/gen_callid.py > src/callid_clips.h
# Each word is spoken by Flite's "kal16" voice (through ffmpeg's flite filter: ffmpeg built with libflite is needed on the
# PC, not on the radio), cut to the word, levelled, and coded with the radio's own Codec 2 3200 bit/s coder (the same
# code as M17: tools/callid_enc.c built from src/c2). 8 bytes a 20 ms frame, so the whole set is about 7 kB of program.
# Flite is permissively licensed (BSD-style); the audio it made is data, not code. Rerun this instead of editing the table.
import array, math, os, subprocess, sys, tempfile
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
WORDS = ["Alpha", "Bravo", "Charlie", "Delta", "Echo", "Foxtrot", "Golf", "Hotel", "India", "Juliet", "Kilo", "Lima", "Mike",
         "November", "Oscar", "Papa", "Quebec", "Romeo", "Sierra", "Tango", "Uniform", "Victor", "Whiskey", "X-ray", "Yankee",
         "Zulu", "Zero", "One", "Two", "Three", "Four", "Five", "Six", "Seven", "Eight", "Niner"]
SPOKEN = {"X-ray": "x ray", "Niner": "niner", "Juliet": "juliet"}
FRAME = 160
PEAK = 20000		# the loudest sample of every clip before coding (of 32767)
EDGE = 0.04		# seconds of silence kept each side of the word's sound
GATE = 0.02		# of the peak: below it is silence

def say(word, tmp):
    raw = os.path.join(tmp, "w.raw")
    text = SPOKEN.get(word, word.lower())
    subprocess.run(["ffmpeg", "-hide_banner", "-loglevel", "error", "-y", "-f", "lavfi", "-i",
                    "flite=text='%s':voice=kal16" % text, "-ar", "8000", "-ac", "1", "-f", "s16le", raw], check=True)
    a = array.array("h"); a.frombytes(open(raw, "rb").read())
    return a

def shape(a):
    pk = max(abs(x) for x in a) or 1
    lim = GATE * pk
    lo = next(i for i, x in enumerate(a) if abs(x) > lim)
    hi = len(a) - next(i for i, x in enumerate(reversed(a)) if abs(x) > lim)
    e = int(EDGE * 8000)
    a = a[max(0, lo - e):min(len(a), hi + e)]
    g = PEAK / pk
    out = array.array("h", (max(-32768, min(32767, int(x * g))) for x in a))
    out.extend([0] * (-len(out) % FRAME))
    return out

def main():
    enc = os.path.join(ROOT, "build", "callid_enc")
    os.makedirs(os.path.dirname(enc), exist_ok=True)
    c2 = [os.path.join(ROOT, "src", "c2", f) for f in ("codec2_fixed_3200.c", "codec2_hifi_3200_dec.c", "pack.c")]
    subprocess.run(["gcc", "-O2", "-w", "-I" + os.path.join(ROOT, "src"), "-o", enc, os.path.join(ROOT, "tools", "callid_enc.c")] + c2 + ["-lm"], check=True)
    clips = []
    with tempfile.TemporaryDirectory() as tmp:
        for w in WORDS:
            pcm = shape(say(w, tmp))
            bits = subprocess.run([enc, "enc"], input=pcm.tobytes(), capture_output=True, check=True).stdout
            dec = array.array("h"); dec.frombytes(subprocess.run([enc, "dec"], input=bits, capture_output=True, check=True).stdout)
            # a check that the coded word still has the word's loudness over time (not a listening test)
            def env(x): return [math.sqrt(sum(v * v for v in x[i:i + FRAME]) / FRAME) for i in range(0, len(x) - FRAME + 1, FRAME)]
            e1, e2 = env(pcm), env(dec)
            def corr(p, q):
                m1, m2 = sum(p) / len(p), sum(q) / len(q)
                d = math.sqrt(sum((x - m1) ** 2 for x in p) * sum((y - m2) ** 2 for y in q)) or 1
                return sum((x - m1) * (y - m2) for x, y in zip(p, q)) / d
            # (the coder and decoder delay the word by a frame or two: the best of a few shifts)
            r = max(corr(e1[max(0, -k):len(e1) - max(0, k)], e2[max(0, k):len(e2) - max(0, -k)]) for k in range(-2, 3))
            m1, m2 = sum(e1) / len(e1), sum(e2) / len(e2)
            sys.stderr.write("%-9s %3d frames %.2f s  loudness %.2f of the original, envelope correlation %.2f\n" % (w, len(bits) // 8, len(bits) / 400, m2 / m1, r))
            if r < 0.75 or not 0.4 < m2 / m1 < 2.5: sys.exit("clip %s did not code well" % w)
            clips.append(bits)
    off, total = [], 0
    for b in clips: off.append(total); total += len(b) // 8
    off.append(total)
    print("// SPDX-License-Identifier: GPL-3.0-or-later")
    print("// Made by tools/gen_callid.py: do not edit. The call sign ID's 36 clips: A-Z as the ICAO words, then 0-9, Codec 2 3200 bit/s,")
    print("// 8 bytes a 20 ms frame. Flite's kal16 voice, cut, levelled and coded on the PC. callid_off[k]..callid_off[k + 1]: clip k's frames")
    print("#pragma once\n#include <stdint.h>\n#define CALLID_CLIPS 36")
    print("static const char *const callid_word[CALLID_CLIPS] = {" + ", ".join('"%s"' % w for w in WORDS) + "};")
    print("static const uint16_t callid_off[CALLID_CLIPS + 1] = {" + ", ".join(map(str, off)) + "};")
    print("static const uint8_t callid_bits[%d] = {" % (total * 8))
    data = b"".join(clips)
    for i in range(0, len(data), 16): print("\t" + ", ".join("0x%02X" % v for v in data[i:i + 16]) + ",")
    print("};")
    sys.stderr.write("%d frames, %d bytes, %.1f s of speech\n" % (total, total * 8, total * 0.02))
main()
