#!/bin/sh
# tools/codeplug.html's codec builds a channel-area image; chans.c (the firmware's reader) must read it back the same.
# Needs node; skipped without it. Run from the repo root.
command -v node >/dev/null 2>&1 || { echo "skip: codeplug codec test (no node)"; exit 0; }
mkdir -p build
node tests/codeplug_test.mjs build/codeplug_test.bin || exit 1
gcc -O1 -w -Isrc -o build/codeplug_check tests/codeplug_check.c src/chans.c src/mini.c || exit 1
./build/codeplug_check build/codeplug_test.bin > build/codeplug_check.out
cat > build/codeplug_check.want <<'WANT'
zones 2
zone Local 3
  Repeater 146940000 146340000 d0 nac 000 tg 0 cc 1 ts 1
  P25 Metro 440100000 440100000 d3 nac 2A5 tg 100 cc 1 ts 1
  P25 plain 440200000 440200000 d3 nac 000 tg 0 cc 1 ts 1
zone Digital 2
  DMR TG91 438000000 438000000 d1 nac 000 tg 91 cc 2 ts 2
  YSF 439000000 439000000 d6 nac 000 tg 21 cc 1 ts 1
WANT
diff build/codeplug_check.want build/codeplug_check.out || { echo "FAIL: chans.c reads the editor's image differently"; exit 1; }
echo "ok: chans.c reads the editor's image (names, frequencies, mode, NAC, talk group, CC, TS)"
