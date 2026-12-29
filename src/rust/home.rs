// SPDX-License-Identifier: GPL-3.0-or-later
//! WaveX DM-32: the classic home screen's parts in Rust: the name line, the frequency, the row of pills, the S-meter, the line under it and the zone card.
//! ui.c decides what they say (the strings, the colours, which state is shown: it fills a `Home`); this lays them out and paints them, each one in place and
//! never cleared first (issue #74). home_app.c is the twin (`make HOMESCR=c`); tests/home_app_test.sh draws both and compares the pictures.
#![no_std]

use core::ffi::{c_char, c_int};

const NAME_Y: c_int = 36;
const FREQ_Y: c_int = 58;
const CHIP_Y: c_int = 114;
const METER_Y: c_int = 150;
const INFO_Y: c_int = 170;
const B_Y: c_int = 202;
const G_Y: c_int = 274;
const CARD_X: c_int = 4;
const CARD_W: c_int = 212;
const ICON_SMALL: c_int = 20;

const fn rgb(r: u16, g: u16, b: u16) -> u16 {
    ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3)
}
macro_rules! z {
    ($s:expr) => {
        concat!($s, "\0").as_ptr().cast::<c_char>()
    };
}
/// the S-meter's fifteen segments, blue through green and yellow to red
const S_COL: [u16; 15] = [
    rgb(0x4F, 0xC3, 0xE0),
    rgb(0x52, 0xD4, 0xC0),
    rgb(0x5B, 0xDF, 0xA0),
    rgb(0x72, 0xE6, 0x88),
    rgb(0x96, 0xEA, 0x74),
    rgb(0xD4, 0xE6, 0x50),
    rgb(0xF2, 0xDE, 0x3E),
    rgb(0xFF, 0xCF, 0x33),
    rgb(0xFF, 0x9A, 0x2E),
    rgb(0xFF, 0x5A, 0x3C),
    rgb(0xFF, 0x46, 0x36),
    rgb(0xFF, 0x3A, 0x33),
    rgb(0xFF, 0x30, 0x30),
    rgb(0xFF, 0x2A, 0x2A),
    rgb(0xFF, 0x24, 0x24),
];

#[repr(C)]
pub struct Font {
    _private: [u8; 0],
}
#[repr(C)]
pub struct Item {
    f: *const Font,
    x: i16,
    y: i16,
    fg: u16,
    s: *const c_char,
}
/// mod.h's mod_home_t, field for field
#[repr(C)]
pub struct Home {
    part: i32,
    full: i32,
    big: i32,
    lv: i32,
    tx: i32,
    mic: i32,
    blocked: i32,
    dual: i32,
    c: [u16; 8],
    col: [u16; 4],
    ink: [u16; 5],
    s1: [u8; 80],
    s2: [u8; 48],
    s3: [u8; 8],
    lab: [[u8; 12]; 4],
    sq2: [u8; 12],
    icon: *const u8,
    v: [i32; 10],
    ic: [*const u8; 3],
    nl: i32,
    lf: [i32; 3],
    lc: [u16; 3],
    line: [[u8; 64]; 3],
    pk: i32,
}
unsafe extern "C" {
    static mod_tiny: *const Font;
    static mod_small: *const Font;
    static mod_med: *const Font;
    static mod_freq: *const Font;
    static mod_pill: *const Font;
    fn mod_fit_dots(f: *const Font, s: *mut c_char, w: c_int);
    fn mod_fit_item(it: *mut Item, buf: *mut c_char, f: *const Font, x: c_int, y: c_int, s: *const c_char, fg: u16, right: c_int);
    fn gfx_text_c(f: *const Font, cx: c_int, y: c_int, s: *const c_char, fg: u16, bg: u16) -> c_int;
    fn gfx_text_r(f: *const Font, rx: c_int, y: c_int, s: *const c_char, fg: u16, bg: u16) -> c_int;
    static mod_big: *const Font;
    fn mod_put_u(p: *mut c_char, v: u32, digits: c_int, pad: c_char) -> *mut c_char;
    fn gfx_text(f: *const Font, x: c_int, y: c_int, s: *const c_char, fg: u16, bg: u16) -> c_int;
    fn gfx_round_row(row: *mut u16, w: c_int, r: c_int, i: c_int, c: u16, bg: u16);
    fn gfx_row(x: c_int, y: c_int, px: *const u16, w: c_int);
    fn mod_tiny_num(x: c_int, y: c_int, s: *const c_char, c: u16);
    fn gfx_fill(x: c_int, y: c_int, w: c_int, h: c_int, c: u16);
    fn gfx_round(x: c_int, y: c_int, w: c_int, h: c_int, r: c_int, c: u16, bg: u16);
    fn gfx_icon(x: c_int, y: c_int, mask: *const u8, size: c_int, fg: u16, bg: u16);
    fn gfx_text_w(f: *const Font, s: *const c_char) -> c_int;
    fn gfx_blend(fg: u16, bg: u16, a16: u32) -> u16;
    fn gfx_text_panel(x: c_int, y: c_int, w: c_int, h: c_int, bg: u16, it: *const Item, n: c_int);
    fn gfx_text_round(x: c_int, y: c_int, w: c_int, h: c_int, r: c_int, c: u16, bg: u16, it: *const Item, n: c_int);
}
fn p(b: &[u8]) -> *const c_char {
    b.as_ptr().cast()
}
fn len(b: &[u8]) -> usize {
    b.iter().position(|&c| c == 0).unwrap_or(b.len())
}
/// `src` up to its end mark, into `dst` (at most dst's length less one), the end mark after it
fn copy(dst: &mut [u8], src: &[u8]) {
    let n = len(src);
    let mut i = 0;
    while i < n && i + 1 < dst.len() {
        dst[i] = src[i];
        i += 1;
    }
    dst[i] = 0;
}
fn is(a: &[u8], b: &[u8]) -> bool {
    let mut i = 0;
    while i < b.len() {
        if i >= a.len() || a[i] != b[i] {
            return false;
        }
        i += 1;
    }
    i >= a.len() || a[i] == 0
}
unsafe fn tw(f: *const Font, s: *const c_char) -> c_int {
    unsafe { gfx_text_w(f, s) }
}

unsafe fn name(m: &Home) {
    unsafe {
        let mut t = [0u8; 80];
        copy(&mut t, &m.s1);
        let mut f = mod_med;
        let mut dy = 0;
        if tw(f, p(&t)) > 178 {
            f = mod_small;
            dy = 3;
            mod_fit_dots(f, t.as_mut_ptr().cast(), 178);
        }
        let (tn, sh) = (&m.s2, &m.s3);
        let twd = if tn[0] != 0 { tw(mod_small, p(tn)) } else { 0 };
        let sw = if sh[0] != 0 { tw(mod_med, p(sh)) + 6 } else { 0 };
        let it = [
            Item { f, x: 14, y: (NAME_Y + dy) as i16, fg: m.c[0], s: p(&t) },
            Item { f: mod_small, x: (186 - twd) as i16, y: (NAME_Y + 4) as i16, fg: m.c[3], s: p(tn) },
            Item { f: mod_med, x: (186 - twd - sw) as i16, y: NAME_Y as i16, fg: m.c[1], s: p(sh) },
        ];
        let room = f == mod_med && 14 + tw(f, p(&t)) + 8 <= 186 - twd - sw;
        let n = if room {
            if sh[0] != 0 {
                3
            } else if tn[0] != 0 {
                2
            } else {
                1
            }
        } else {
            1
        };
        gfx_text_panel(14, NAME_Y, 180, 22, m.c[4], it.as_ptr(), n);
        gfx_round(194, NAME_Y + 5, 12, 12, 6, m.c[2], m.c[4]);
    }
}
unsafe fn freq(m: &Home) {
    unsafe {
        if m.big != 0 {
            let x = 44 + tw(mod_freq, p(&m.s1));
            let it = [
                Item { f: mod_small, x: 12, y: (FREQ_Y + 18) as i16, fg: m.c[2], s: z!("CH") },
                Item { f: mod_freq, x: 44, y: FREQ_Y as i16, fg: m.c[1], s: p(&m.s1) },
                Item { f: mod_tiny, x: (x + 8) as i16, y: (FREQ_Y + 21) as i16, fg: m.c[2], s: z!("OK: go  *: MHz") },
            ];
            gfx_text_panel(10, FREQ_Y, 206, 46, m.c[3], it.as_ptr(), 3);
            return;
        }
        let has_sub = m.s2[0] != 0;
        let x = 12 + tw(mod_freq, p(&m.s1));
        let it = [
            Item { f: mod_freq, x: 12, y: FREQ_Y as i16, fg: m.c[0], s: p(&m.s1) },
            if has_sub {
                Item { f: mod_small, x: (x + 2) as i16, y: (FREQ_Y + 18) as i16, fg: m.c[0], s: p(&m.s2) }
            } else {
                Item { f: mod_small, x: (x + 5) as i16, y: (FREQ_Y + 18) as i16, fg: m.c[2], s: z!("MHz") }
            },
        ];
        let sw = if has_sub { tw(mod_small, p(&m.s2)) } else { tw(mod_small, z!("MHz")) };
        gfx_text_panel(10, FREQ_Y, 206, 46, m.c[3], it.as_ptr(), if x + 5 + sw <= 214 { 2 } else { 1 });
    }
}
unsafe fn pill_w(f: *const Font, s: *const c_char, pad: c_int) -> c_int {
    unsafe {
        let w = tw(f, s) + 2 * pad;
        if w < 28 { 28 } else { w }
    }
}
unsafe fn pill_at(bg: u16, x: c_int, s: *const c_char, c: u16, ink: u16, f: *const Font, pad: c_int) -> c_int {
    unsafe {
        let w = pill_w(f, s, pad);
        let it = Item { f, x: (x + (w - tw(f, s)) / 2) as i16, y: (CHIP_Y + if f == mod_pill { 4 } else { 5 }) as i16, fg: ink, s };
        gfx_text_round(x, CHIP_Y, w, 28, 14, c, bg, &it, 1);
        x + w
    }
}
unsafe fn pills(m: &Home) {
    unsafe {
        // small, mode_small, pad, gap, brief
        const LAY: [(bool, bool, c_int, c_int, bool); 6] =
            [(false, false, 8, 5, false), (false, false, 6, 4, false), (false, true, 6, 4, false), (true, true, 5, 4, false), (true, true, 4, 3, false), (true, true, 4, 3, true)];
        const RIGHT: c_int = 210;
        let brief3: *const c_char = if is(&m.lab[3], b"NXDN96") {
            z!("NX96")
        } else if is(&m.lab[3], b"D-STAR") {
            z!("DSTAR")
        } else {
            p(&m.lab[3])
        };
        let mut t = [p(&m.lab[0]), p(&m.lab[1]), p(&m.lab[2]), p(&m.lab[3])];
        let mut k = 0;
        while k < 6 {
            let l = LAY[k];
            t = [p(&m.lab[0]), p(&m.lab[1]), if l.4 { p(&m.sq2) } else { p(&m.lab[2]) }, if l.4 { brief3 } else { p(&m.lab[3]) }];
            let mut x = 12;
            for i in 0..4 {
                x += pill_w(if l.0 || (i == 3 && l.1) { mod_small } else { mod_pill }, t[i], l.2) + if i < 3 { l.3 } else { 0 };
            }
            if x <= RIGHT {
                break;
            }
            k += 1;
        }
        if k == 6 {
            k = 5;
        }
        let l = LAY[k];
        let card = m.c[5];
        let mut x = 12;
        gfx_fill(10, CHIP_Y, 2, 28, card);
        for i in 0..4 {
            x = pill_at(card, x, t[i], m.col[i], m.ink[i], if l.0 || (i == 3 && l.1) { mod_small } else { mod_pill }, l.2);
            gfx_fill(x, CHIP_Y, l.3, 28, card);
            x += l.3;
        }
        let fd = if l.0 { mod_small } else { mod_pill };
        if m.dual != 0 && x + pill_w(fd, z!("DW"), l.2) <= RIGHT {
            x = pill_at(card, x, z!("DW"), m.c[4], m.ink[4], fd, l.2);
        }
        if x < 214 {
            gfx_fill(x, CHIP_Y, 214 - x, 28, card);
        }
    }
}
fn s_seg_x(i: c_int) -> c_int {
    13 + i * 12 + if i >= 9 { 10 } else { 0 }
}
unsafe fn meter(m: &Home) {
    unsafe {
        let card = m.c[2];
        if m.full != 0 {
            gfx_fill(10, METER_Y - 2, 204, 21, card);
        }
        for i in 0..15 {
            let mut c = if m.tx != 0 {
                if m.mic != 0 { S_COL[i as usize] } else { m.c[0] }
            } else if m.blocked != 0 {
                m.c[1]
            } else {
                S_COL[i as usize]
            };
            if i >= m.lv && i != m.pk - 1 {
                c = gfx_blend(c, card, 2);
            }
            let h = if i < 9 { 9 } else { 12 };
            gfx_round(s_seg_x(i), METER_Y + 10 - h, 10, h, 2, c, card);
        }
        if m.full == 0 {
            return;
        }
        gfx_fill(s_seg_x(9) - 6, METER_Y - 2, 2, 12, m.c[3]);
        let lab = [z!("1"), z!("3"), z!("5"), z!("7"), z!("9"), z!("+20"), z!("+40"), z!("+60")];
        for i in 0..8usize {
            mod_tiny_num(s_seg_x(2 * i as c_int) + if i < 5 { 3 } else { -1 }, METER_Y + 13, lab[i], if i == 4 { S_COL[8] } else { m.c[1] });
        }
    }
}
unsafe fn info(m: &Home) {
    unsafe {
        let it = [Item { f: mod_small, x: 14, y: INFO_Y as i16, fg: m.c[0], s: p(&m.s1) }, Item { f: mod_small, x: (206 - tw(mod_small, p(&m.s2))) as i16, y: INFO_Y as i16, fg: m.c[1], s: p(&m.s2) }];
        gfx_text_panel(10, INFO_Y, 204, 18, m.c[2], it.as_ptr(), 2);
    }
}
unsafe fn zone(m: &Home) {
    unsafe {
        let mut zn = [0u8; 24];
        copy(&mut zn, &m.s1);
        if m.full != 0 {
            gfx_round(CARD_X, G_Y, CARD_W, 32, 12, m.c[3], m.c[4]);
        }
        gfx_icon(14, G_Y + 6, m.icon, ICON_SMALL, m.c[0], m.c[3]);
        let room = 206 - tw(mod_small, p(&m.s2)) - 40 - 8;
        let mut l = len(&zn);
        while l > 0 && tw(mod_small, p(&zn)) > room {
            l -= 1;
            zn[l] = 0;
        }
        let it = [Item { f: mod_small, x: 40, y: (G_Y + 7) as i16, fg: m.c[1], s: p(&zn) }, Item { f: mod_small, x: (206 - tw(mod_small, p(&m.s2))) as i16, y: (G_Y + 7) as i16, fg: m.c[2], s: p(&m.s2) }];
        gfx_text_panel(36, G_Y + 7, 171, 19, m.c[3], it.as_ptr(), 2);
    }
}
unsafe fn side(m: &Home) {
    unsafe {
        const YS: [c_int; 3] = [6, 24, 46];
        let mut it = [Item { f: mod_small, x: 0, y: 0, fg: 0, s: z!("") }, Item { f: mod_small, x: 0, y: 0, fg: 0, s: z!("") }, Item { f: mod_small, x: 0, y: 0, fg: 0, s: z!("") }];
        let mut bf = [[0u8; 64]; 3];
        if m.full != 0 {
            gfx_round(CARD_X, B_Y, CARD_W, 66, 14, m.c[3], m.c[4]);
        }
        for i in 0..m.nl as usize {
            mod_fit_item(&mut it[i], bf[i].as_mut_ptr().cast(), if m.lf[i] != 0 { mod_med } else { mod_small }, 14, B_Y + YS[i], p(&m.line[i]), m.lc[i], 206);
        }
        gfx_text_panel(13, B_Y + 5, 194, 60, m.c[3], it.as_ptr(), m.nl);
    }
}
const BAT_W: c_int = 30;
const BAT_H: c_int = 15;
/// 5 x 7 digits for the percentage inside the battery, a row each, bit 4 the left pixel
const BAT_DIGIT: [[u8; 7]; 10] = [
    [14, 17, 17, 17, 17, 17, 14],
    [4, 12, 4, 4, 4, 4, 14],
    [14, 17, 1, 2, 4, 8, 31],
    [30, 1, 1, 14, 1, 1, 30],
    [2, 6, 10, 18, 31, 2, 2],
    [31, 16, 30, 1, 1, 17, 14],
    [6, 8, 16, 30, 17, 17, 14],
    [31, 1, 2, 4, 8, 8, 8],
    [14, 17, 17, 14, 17, 17, 14],
    [14, 17, 17, 15, 1, 2, 12],
];
fn min(a: c_int, b: c_int) -> c_int {
    if a < b { a } else { b }
}
unsafe fn status(m: &Home) {
    unsafe {
        let (txt, red, orange, green, purple, dim, bg, sep) = (m.c[0], m.c[1], m.c[2], m.c[3], m.c[4], m.c[5], m.c[6], m.c[7]);
        let mut it = [Item { f: mod_med, x: 10, y: 0, fg: txt, s: p(&m.s1) }, Item { f: mod_tiny, x: 0, y: 0, fg: 0, s: z!("") }, Item { f: mod_tiny, x: 0, y: 0, fg: 0, s: z!("") }, Item { f: mod_tiny, x: 0, y: 0, fg: 0, s: z!("") }];
        let mut n = 1usize;
        let mut x: c_int = 74;
        if m.v[0] != 0 {
            it[n] = Item { f: mod_tiny, x: x as i16, y: 4, fg: red, s: z!("NO TX") };
            n += 1;
            x += tw(mod_tiny, z!("NO TX")) + 5;
        }
        if m.v[1] != 0 {
            it[n] = Item { f: mod_tiny, x: x as i16, y: 4, fg: if m.v[1] == 2 { red } else { green }, s: z!("VOX") };
            n += 1;
            x += tw(mod_tiny, z!("VOX")) + 5;
        }
        let (unread, missed) = (m.v[3], m.v[4]);
        if (unread != 0 || missed != 0) && x == 74 {
            let cx = 10 + tw(mod_med, p(&m.s1)) + 6;
            if cx < x {
                x = cx;
            }
        }
        if m.v[2] != 0 {
            let l = if x > 74 || unread != 0 || missed != 0 { z!("LOCK") } else { z!("LOCKED") };
            it[n] = Item { f: mod_tiny, x: x as i16, y: 4, fg: orange, s: l };
            n += 1;
            x += tw(mod_tiny, l) + 4;
        }
        gfx_text_panel(0, 0, 134, 22, bg, it.as_ptr(), n as c_int);
        for k in 0..2 {
            let c = if k == 1 { unread } else { missed };
            if c == 0 {
                continue;
            }
            let mut d = [0u8; 4];
            *mod_put_u(d.as_mut_ptr().cast(), c as u32, 1, b' ' as c_char) = 0;
            let w = ICON_SMALL + tw(mod_tiny, p(&d));
            if x + w > 134 {
                break;
            }
            let col = if k == 1 { purple } else { orange };
            gfx_icon(x, 1, m.ic[k], ICON_SMALL, col, bg);
            gfx_text(mod_tiny, x + ICON_SMALL, 5, p(&d), col, bg);
            x += w + 4;
        }
        let (gps_on, bx, by, bw) = (m.v[5] != 0, 184 - 134, 4, BAT_W - 6);
        let pct = if m.v[8] > 100 { 100 } else { m.v[8] };
        let mut pd = [0u8; 4];
        let pq = mod_put_u(pd.as_mut_ptr().cast(), pct as u32, 1, b' ' as c_char);
        *pq = 0;
        let pn = pq.offset_from(pd.as_ptr().cast::<c_char>()) as c_int;
        let px0 = bx + (BAT_W - (pn * 6 - 1)) / 2;
        let mut w = pct * bw / 100;
        if w < 3 {
            w = 3;
        }
        let pin = if m.v[6] != 0 { green } else { dim };
        let lev = if m.v[8] > 20 { txt } else { red };
        let fillc = gfx_blend(lev, bg, 7);
        for y in 0..22 {
            let mut row = [bg; 86];
            let mut tmp = [0u16; 32];
            if gps_on && y >= 3 && y < 3 + ICON_SMALL {
                let q = m.ic[2].add(((y - 3) * ((ICON_SMALL + 1) / 2)) as usize);
                for k in 0..ICON_SMALL as usize {
                    let v = *q.add(k / 2);
                    row[k] = gfx_blend(pin, bg, if k & 1 != 0 { (v & 15) as u32 } else { (v >> 4) as u32 });
                }
            }
            for i in 0..4 {
                let top = 15 - i * 3;
                let hh = 4 + i * 3;
                if y < top || y >= top + hh {
                    continue;
                }
                let e = min(y - top, hh - 1 - (y - top));
                gfx_round_row(tmp.as_mut_ptr(), 4, 1, min(e, 1), if m.v[7] > i * 3 { txt } else { sep }, bg);
                for k in 0..4 {
                    row[(22 + i * 6) as usize + k] = tmp[k];
                }
            }
            if y >= by && y < by + BAT_H {
                let e = min(y - by, by + BAT_H - 1 - y);
                gfx_round_row(tmp.as_mut_ptr(), BAT_W, 4, e, dim, bg);
                for k in 0..BAT_W as usize {
                    row[bx as usize + k] = tmp[k];
                }
                if y >= by + 1 && y < by + BAT_H - 1 {
                    let ei = min(y - by - 1, by + BAT_H - 2 - y);
                    gfx_round_row(tmp.as_mut_ptr(), BAT_W - 2, 3, ei, bg, dim);
                    for k in 0..(BAT_W - 2) as usize {
                        row[bx as usize + 1 + k] = tmp[k];
                    }
                }
                if m.v[9] != 0 && y >= by + 3 && y < by + BAT_H - 3 {
                    let el = min(y - by - 3, by + BAT_H - 4 - y);
                    gfx_round_row(tmp.as_mut_ptr(), w, 2, el, fillc, bg);
                    for k in 0..w as usize {
                        row[bx as usize + 3 + k] = tmp[k];
                    }
                    let ty = y - (by + 4);
                    if ty >= 0 && ty < 7 {
                        for d in 0..pn {
                            let bits = BAT_DIGIT[(pd[d as usize] - b'0') as usize][ty as usize];
                            for c in 0..5 {
                                if (bits >> (4 - c)) & 1 != 0 {
                                    row[(px0 + d * 6 + c) as usize] = txt;
                                }
                            }
                        }
                    }
                }
                if y >= by + 5 && y < by + 10 {
                    row[(bx + BAT_W) as usize] = dim;
                    row[(bx + BAT_W + 1) as usize] = dim;
                }
            }
            gfx_row(134, y, row.as_ptr(), 86);
        }
    }
}
/// a message over the bottom of the screen (on the home screen, the zone card's place): one line, or two when it is long (split at a space, or at a line break
/// it carries), the tiny type then; returns how long it stays in ms
unsafe fn toast(m: &Home) -> c_int {
    unsafe {
        let mut l1 = [0u8; 80];
        let mut l2 = [0u8; 80];
        copy(&mut l1, &m.s1);
        let (c, fg, bg) = (m.c[0], m.c[1], m.c[2]);
        let home = m.v[0] != 0;
        let room = if home { 196 } else { 220 - 24 };
        let mut f = if tw(mod_med, p(&l1)) <= room { mod_med } else { mod_small };
        let n = len(&l1);
        let mut nl = n;
        let mut i = 0;
        while i < n {
            if l1[i] == b'\n' {
                nl = i;
                break;
            }
            i += 1;
        }
        if nl < n {
            let mut j = 0;
            while nl + 1 + j < n {
                l2[j] = l1[nl + 1 + j];
                j += 1;
            }
            l2[j] = 0;
            l1[nl] = 0;
            f = mod_tiny;
        } else if tw(f, p(&l1)) > room {
            let nn = n as c_int;
            let (mut best, mut bd) = (-1 as c_int, 999 as c_int);
            let mut i = 1;
            while i < nn - 1 {
                if l1[i as usize] == b' ' {
                    let d = if i > nn / 2 { i - nn / 2 } else { nn / 2 - i };
                    if d < bd {
                        bd = d;
                        best = i;
                    }
                }
                i += 1;
            }
            f = mod_tiny;
            if best > 0 && tw(f, p(&l1)) > room {
                let mut j = 0;
                while (best as usize + 1 + j) < n {
                    l2[j] = l1[best as usize + 1 + j];
                    j += 1;
                }
                l2[j] = 0;
                l1[best as usize] = 0;
            }
        }
        let two = l2[0] != 0;
        let ms = if two { 2500 } else { 1500 };
        if home {
            gfx_round(4, 274, 212, 32, 12, c, bg);
            if two {
                gfx_text_c(f, 110, 275, p(&l1), fg, c);
                gfx_text_c(f, 110, 290, p(&l2), fg, c);
            } else {
                gfx_text_c(f, 110, if f == mod_med { 278 } else if f == mod_small { 280 } else { 283 }, p(&l1), fg, c);
            }
            return ms;
        }
        let w1 = tw(f, p(&l1));
        let w2 = if two { tw(f, p(&l2)) } else { 0 };
        let mut w = (if w1 > w2 { w1 } else { w2 }) + if f == mod_med { 28 } else { 24 };
        if w > 220 {
            w = 220;
        }
        if two {
            gfx_round(110 - w / 2, 275, w, 33, 14, c, bg);
            gfx_text_c(f, 110, 276, p(&l1), fg, c);
            gfx_text_c(f, 110, 291, p(&l2), fg, c);
            return ms;
        }
        gfx_round(110 - w / 2, 277, w, 30, 15, c, bg);
        gfx_text_c(f, 110, if f == mod_med { 280 } else if f == mod_small { 283 } else { 285 }, p(&l1), fg, c);
        ms
    }
}
/// the text cut at the end, letter by letter, until it fits w (no dots)
unsafe fn hk_fit(s: &mut [u8], f: *const Font, w: c_int) {
    unsafe {
        let mut l = len(s);
        while l > 0 && tw(f, p(s)) > w {
            l -= 1;
            s[l] = 0;
        }
    }
}
unsafe fn hk_seg(x: c_int, y: c_int, w: c_int, h: c_int, t: c_int, on: u8, c: u16, ghost: u16) {
    unsafe {
        let hh = h / 2;
        let sv = hh - t - t / 2;
        let s: [[c_int; 4]; 7] = [
            [x + t + 1, y, w - 2 * t - 2, t],
            [x + w - t, y + t + 1, t, sv - 2],
            [x + w - t, y + hh + t / 2 + 2, t, sv - 2],
            [x + t + 1, y + h - t, w - 2 * t - 2, t],
            [x, y + hh + t / 2 + 2, t, sv - 2],
            [x, y + t + 1, t, sv - 2],
            [x + t + 1, y + hh - t / 2, w - 2 * t - 2, t],
        ];
        for i in 0..7 {
            gfx_fill(s[i][0], s[i][1], s[i][2], s[i][3], if (on >> i) & 1 != 0 { c } else { ghost });
        }
    }
}
/// six seven-segment digits and the point after the third; the unlit segments faint
unsafe fn hk_freq7(m: &Home) {
    unsafe {
        const DG: [u8; 10] = [0x3F, 0x06, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 0x07, 0x7F, 0x6F];
        let (cx, y, dw, dh) = (m.v[0], m.v[1], m.v[2], m.v[3]);
        let t = if dw / 5 > 3 { dw / 5 } else { 3 };
        let (gap, dot) = (dw / 4, t + 4);
        let mut x = cx - (6 * dw + 5 * gap + dot) / 2;
        for i in 0..6usize {
            let d = m.s1[i];
            let on = if d == b'-' {
                0x40
            } else if d == b' ' {
                0
            } else {
                DG[((d - b'0') % 10) as usize]
            };
            hk_seg(x, y, dw, dh, t, on, m.c[0], m.c[1]);
            x += dw + gap;
            if i == 2 {
                gfx_fill(x - gap / 2 - t / 2, y + dh - t, t, t, m.c[0]);
                x += dot;
            }
        }
    }
}
/// a small label in a rounded box, plain or outlined; returns its width
unsafe fn hk_chip(m: &Home) -> c_int {
    unsafe {
        let (x, y, h, th) = (m.v[0], m.v[1], m.v[2], m.v[8]);
        let w = tw(mod_tiny, p(&m.s1)) + 10;
        if m.v[3] != 0 {
            gfx_round(x, y, w, h, 5, m.c[1], m.c[2]);
            gfx_round(x + 1, y + 1, w - 2, h - 2, 4, m.c[2], m.c[1]);
            gfx_text(mod_tiny, x + 5, y + (h - th) / 2, p(&m.s1), m.c[0], m.c[2]);
        } else {
            gfx_round(x, y, w, h, 5, m.c[1], m.c[2]);
            gfx_text(mod_tiny, x + 5, y + (h - th) / 2, p(&m.s1), m.c[0], m.c[1]);
        }
        w
    }
}
unsafe fn hk_tile(m: &Home) {
    unsafe {
        let (x, y, w, h) = (m.v[0], m.v[1], m.v[2], m.v[3]);
        let mut fit = [0u8; 32];
        gfx_round(x, y, w, h, 6, m.c[1], m.c[4]);
        gfx_round(x + 1, y + 1, w - 2, h - 2, 5, m.c[2], m.c[1]);
        copy(&mut fit, &m.s1);
        hk_fit(&mut fit, mod_tiny, w - 8);
        gfx_text(mod_tiny, x + 6, y + 2, p(&fit), m.c[3], m.c[2]);
        let f = if tw(mod_small, p(&m.s2)) <= w - 10 { mod_small } else { mod_tiny };
        let fh = if f == mod_small { m.v[9] } else { m.v[8] };
        copy(&mut fit, &m.s2);
        hk_fit(&mut fit, f, w - 10);
        gfx_text(f, x + 6, y + h - fh - 1, p(&fit), m.c[0], m.c[2]);
    }
}
unsafe fn hk_call(m: &Home) {
    unsafe {
        let mut t = [0u8; 80];
        let (y, h) = (m.v[0], m.v[1]);
        let (green, panel) = (m.c[0], m.c[1]);
        gfx_round(2, y, 216, h, 10, green, m.c[5]);
        gfx_round(4, y + 2, 212, h - 4, 8, panel, green);
        gfx_text(mod_tiny, 12, y + 6, p(&m.s1), green, panel);
        gfx_text_r(mod_tiny, 208, y + 6, p(&m.s2), m.c[4], panel);
        copy(&mut t, &m.line[0]);
        hk_fit(&mut t, mod_small, 196);
        gfx_text(mod_small, 12, y + 24, p(&t), m.c[2], panel);
        let mut wf = if m.v[2] != 0 { mod_med } else { mod_big };
        copy(&mut t, &m.line[1]);
        if tw(wf, p(&t)) > 196 {
            wf = mod_med;
        }
        hk_fit(&mut t, wf, 196);
        gfx_text(wf, 12, y + 46, p(&t), m.c[3], panel);
        if m.line[2][0] != 0 {
            copy(&mut t, &m.line[2]);
            hk_fit(&mut t, mod_small, 196);
            gfx_text(mod_small, 12, y + h - 25, p(&t), m.c[4], panel);
        }
    }
}
#[unsafe(no_mangle)]
pub extern "C" fn homescr_draw(m: &Home) -> c_int {
    unsafe {
        match m.part {
            1 => name(m),
            2 => freq(m),
            3 => pills(m),
            4 => meter(m),
            5 => info(m),
            6 => zone(m),
            7 => side(m),
            8 => status(m),
            9 => return toast(m),
            10 => hk_freq7(m),
            11 => return hk_chip(m),
            12 => hk_tile(m),
            13 => hk_call(m),
            _ => {}
        }
        0
    }
}
