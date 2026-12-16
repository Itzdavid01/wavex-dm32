// host test: tools/codeplug.html's codec (the part between the codec markers) builds channel-area images that
// chans.c reads the same way (tests/codeplug_check.c), and reads back what chans.c wrote.
// usage: node tests/codeplug_test.mjs <out.bin>   (writes the image for the C check, prints the expected lines)
import { readFileSync, writeFileSync } from "node:fs";
const html = readFileSync(new URL("../tools/codeplug.html", import.meta.url), "utf8");
const code = html.split("// ==codec-begin")[1].split("\n").slice(1).join("\n").split("// ==codec-end")[0];
const m = new Function(code + "; return { parseStockCodeplug, parseImage, buildImage, newChannel, nacVal, nacTxt, toneVal, toneTxt, encodeRec, decodeRec, NSECT, SECT };")();
const fail = s => { console.log("FAIL: " + s); process.exit(1); };
const ch = (name, rx, o = {}) => Object.assign(m.newChannel(), { name, rx, tx: rx }, o);
const zones = [
  { name: "Local", flags: 1, entry: null, ch: [ch("Repeater", 146940000, { tx: 146340000, rxt: 1000, txt: 1000 }), ch("P25 Metro", 440100000, { digital: 3, nac: 0x2A5, tg: 100 }), ch("P25 plain", 440200000, { digital: 3 })] },
  { name: "Digital", flags: 0, entry: null, ch: [ch("DMR TG91", 438000000, { digital: 1, tg: 91, cc: 2, ts: 2 }), ch("YSF", 439000000, { digital: 6, tg: 21 })] },
];
const base = new Uint8Array(m.NSECT * m.SECT).fill(0xFF);
const img = m.buildImage(zones, base);
writeFileSync(process.argv[2] || "codeplug.bin", img);
// JS round trip
const back = m.parseImage(img);
if (back.length !== 2 || back[0].ch.length !== 3 || back[1].ch.length !== 2) fail("zone shape");
if (back[0].ch[1].nac !== 0x2A5 || back[0].ch[2].nac !== 0 || back[0].ch[0].tx !== 146340000) fail("fields");
if (back[0].flags !== 1) fail("zone flags");
// an edit keeps record numbers: only the sector(s) holding the record change
const keep = back[0].ch[1].rec; back[0].ch[1].nac = 0x293;
const img2 = m.buildImage(back, img);
const diff = []; for (let s = 0; s < m.NSECT; s++) if (img2.subarray(s * 4096, s * 4096 + 4096).some((v, i) => v !== img[s * 4096 + i])) diff.push(s);
if (back[0].ch[1].rec !== keep || diff.length < 1 || diff.length > 2 || diff[0] === 0 && diff.length === 1) { if (diff.join() !== "3") fail("an edit changed sectors " + diff); }
// parsing validators
if (m.nacVal("2a5") !== 0x2A5 || m.nacVal("") !== 0 || m.nacTxt(0x1F) !== "01F") fail("nac text");
try { m.nacVal("1G"); fail("bad nac accepted"); } catch (e) { if (String(e).startsWith("FAIL")) throw e; }
try { m.buildImage([{ name: "x", flags: 0, entry: null, ch: [m.newChannel()] }], base); fail("channel with no rx saved"); } catch (e) { if (String(e).includes("FAIL")) throw e; }
// a P25 channel's talk group is 1-65535, 0 none: above that no image is made (so nothing to write or save), and nothing is lowered
const one = (digital, tg) => m.parseImage(m.buildImage([{ name: "x", flags: 0, entry: null, ch: [ch("Metro", 440100000, { digital, tg })] }], base))[0].ch[0].tg;
for (const tg of [65536, 3100000]) { let why = ""; try { one(3, tg); } catch (e) { why = String(e.message); } if (!why.includes("Talk group 1-65535") || !why.includes("Metro")) fail("P25 talk group " + tg + ": " + (why || "accepted")); }
if (one(3, 65535) !== 65535 || one(3, 0) !== 0) fail("P25 talk groups 65535 and 0");
if (one(1, 3100000) !== 3100000 || one(1, 16777215) !== 16777215 || one(2, 65536) !== 65536) fail("the other modes' talk groups");
if (process.argv[3]) {	// a real data-memory backup: the zones must match what the firmware's reader makes of it
  const z = m.parseStockCodeplug(new Uint8Array(readFileSync(process.argv[3])));
  console.log("stock codeplug:", z.length, "zones,", z.reduce((a, x) => a + x.ch.length, 0), "channels:", z.map(x => x.name + "=" + x.ch.length).join(" "));
  const im = m.buildImage(z, base), rb = m.parseImage(im);
  if (rb.length !== z.length || rb.some((x, i) => x.ch.length !== z[i].ch.length)) fail("stock codeplug did not survive the image");
}
console.log("ok: codeplug codec round trip (" + diff.join(",") + " changed by a NAC edit)");
