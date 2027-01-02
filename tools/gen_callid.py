#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
# WaveX DM-32: src/callid_clips.h, the 36 spoken clips of the call sign ID (A-Z as the ICAO phonetic words, 0-9 as digits).
#   python3 tools/gen_callid.py > src/callid_clips.h
# Each word is spoken by the Kokoro-82M neural voice "af_sarah" (a woman's voice; Apache-2.0 model and voice pack, run on the PC
# through the kokoro-onnx package, MIT), cut to the word, levelled, and coded with the radio's own Codec 2 3200 bit/s coder
# (the same code as M17: tools/callid_enc.c built from src/c2). 8 bytes a 20 ms frame, so the whole set is about 9 kB of program.
# The audio it made is data, not code: the model, the package and espeak-ng (which the package uses to find the sounds of a
# word, GPL-3.0) run on the PC only; none of them is in the firmware. See tools/callid_voice_NOTICE.txt for the licences.
# Needs (PC only):  pip install kokoro-onnx   and the two files of its "model-files-v1.0" release
#   https://github.com/thewh1teagle/kokoro-onnx/releases/tag/model-files-v1.0  (kokoro-v1.0.onnx, voices-v1.0.bin),
#   found through KOKORO_DIR (default /tmp/kk).  KOKORO_VOICE (default af_sarah) picks another voice; the picked one is written in the header.
# The voice before this one was Flite's "kal16" (a man's, low and robotic): it lost much of its pitch in the radio's two voice
# coders (Codec 2 here, then the air coder). Why this one: tools/callid_voice_NOTICE.txt.
import array, math, os, subprocess, sys, tempfile
VOICE = os.environ.get("KOKORO_VOICE", "af_sarah")
KDIR = os.environ.get("KOKORO_DIR", "/tmp/kk")
SPEED = 1.0
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
WORDS = ["Alpha", "Bravo", "Charlie", "Delta", "Echo", "Foxtrot", "Golf", "Hotel", "India", "Juliet", "Kilo", "Lima", "Mike",
         "November", "Oscar", "Papa", "Quebec", "Romeo", "Sierra", "Tango", "Uniform", "Victor", "Whiskey", "X-ray", "Yankee",
         "Zulu", "Zero", "One", "Two", "Three", "Four", "Five", "Six", "Seven", "Eight", "Niner"]
SPOKEN = {"X-ray": "X-ray"}
FRAME = 160
PEAK = 20000		# the loudest sample of every clip before coding (of 32767)
EDGE = 0.04		# seconds of silence kept each side of the word's sound
GATE = 0.02		# of the peak: below it is silence

_k = None
def say(word, tmp):
    global _k
    if _k is None:
        from kokoro_onnx import Kokoro
        _k = Kokoro(os.path.join(KDIR, "kokoro-v1.0.onnx"), os.path.join(KDIR, "voices-v1.0.bin"))
    text = SPOKEN.get(word, word)
    samples, sr = _k.create(text + ".", voice=VOICE, speed=SPEED, lang="en-gb" if VOICE.startswith("b") else "en-us")
    raw = os.path.join(tmp, "w.raw")
    f32 = array.array("f", [float(x) for x in samples])
    subprocess.run(["ffmpeg", "-hide_banner", "-loglevel", "error", "-y", "-f", "f32le", "-ar", str(sr), "-ac", "1", "-i", "-",
                    "-ar", "8000", "-ac", "1", "-f", "s16le", raw], input=f32.tobytes(), check=True)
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
    print("// 8 bytes a 20 ms frame. Kokoro-82M (Apache-2.0) voice %s, cut, levelled and coded on the PC." % VOICE + " callid_off[k]..callid_off[k + 1]: clip k's frames")
    print("#pragma once\n#include <stdint.h>\n#define CALLID_CLIPS 36")
    print("static const char *const callid_word[CALLID_CLIPS] = {" + ", ".join('"%s"' % w for w in WORDS) + "};")
    print("static const uint16_t callid_off[CALLID_CLIPS + 1] = {" + ", ".join(map(str, off)) + "};")
    print("static const uint8_t callid_bits[%d] = {" % (total * 8))
    data = b"".join(clips)
    for i in range(0, len(data), 16): print("\t" + ", ".join("0x%02X" % v for v in data[i:i + 16]) + ",")
    print("};")
    sys.stderr.write("%d frames, %d bytes, %.1f s of speech\n" % (total, total * 8, total * 0.02))
main()
