// SPDX-License-Identifier: GPL-3.0-or-later
//! WaveX DM-32: FM radio (Apps > FM, and SK2 anywhere) as a whole app in Rust: broadcast FM with RDS. EA7JRS (Copyright (C) 2026 Manuel - EA7JRS):
//! the programme type, TP / TA, the clock time, traffic and alternative frequencies. The chip, RDS, the presets, the keys' work and the AF
//! switching are the firmware's (mod_fm_*); this is the screen: the frequency and "MHz", the line of signal and programme type, the station's
//! name and text, the presets (two columns of four), the keys under the card. fm_app.c is its twin (`make FM=c`); tests/fm_app_test.sh draws
//! both and compares the pictures. draw(1): the whole screen, draw(0): the card's lines, draw(2): only the RDS lines, draw(3): the whole
//! screen over itself (nothing cleared first, so a toast going away or the presets opening don't blink).
#![no_std]

use core::ffi::{c_char, c_int};

const SAFE_W: c_int = 220;
const SAFE_H: c_int = 310;
const CARD_X: c_int = 4;
const CARD_W: c_int = 212;
const BOX_X: c_int = CARD_X + 6;
const BOX_W: c_int = CARD_W - 12;

const fn rgb(r: u16, g: u16, b: u16) -> u16 {
    ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3)
}
const GREEN: u16 = rgb(48, 209, 88);
const ORANGE: u16 = rgb(255, 159, 10);
const PINK: u16 = rgb(255, 55, 95);
const WHITE: u16 = rgb(255, 255, 255);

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
/// mod.h's mod_fm_t, field for field
#[repr(C)]
pub struct Fm {
    on: i32,
    chip: i32,
    khz: i32,
    n: i32,
    list: i32,
    sel: i32,
    soft: i32,
    ta: i32,
    np: i32,
    wait: i32,
    dig: [u8; 5],
    freq: [u8; 16],
    pre: [[u8; 16]; 8],
    pre_col: [u16; 8],
    status: [u8; 96],
    a: [u8; 80],
    b: [u8; 80],
}
unsafe extern "C" {
    static gfx_pal: [u16; 9];
    static mod_tiny: *const Font;
    static mod_small: *const Font;
    static mod_med: *const Font;
    static mod_freq: *const Font;
    fn mod_app_title(s: *const c_char);
    fn mod_icon_fm(x: c_int, y: c_int, fg: u16, bg: u16);
    fn mod_fit_dots(f: *const Font, s: *mut u8, w: c_int);
    fn mod_fm_get(r: *mut Fm);
    fn mod_fm_key(k: c_int) -> c_int;
    fn mod_fm_back() -> c_int;
    fn gfx_fill(x: c_int, y: c_int, w: c_int, h: c_int, c: u16);
    fn gfx_round(x: c_int, y: c_int, w: c_int, h: c_int, r: c_int, c: u16, bg: u16);
    fn gfx_text_w(f: *const Font, s: *const c_char) -> c_int;
    fn gfx_text_box(f: *const Font, x: c_int, y: c_int, w: c_int, h: c_int, tx: c_int, ty: c_int, s: *const c_char, fg: u16, bg: u16);
    fn gfx_text_panel(x: c_int, y: c_int, w: c_int, h: c_int, bg: u16, it: *const Item, n: c_int);
}
macro_rules! z {
    ($s:expr) => {
        concat!($s, "\0").as_ptr().cast::<c_char>()
    };
}
fn pal(i: usize) -> u16 {
    unsafe { gfx_pal[i] }
}
fn cp(a: &[u8]) -> *const c_char {
    a.as_ptr().cast()
}

static mut FM: core::mem::MaybeUninit<Fm> = core::mem::MaybeUninit::uninit();

unsafe fn rds_draw(r: &Fm) {
    unsafe {
        let mut a = r.a;
        let mut b = r.b;
        let mut f1 = mod_med;
        let mut y1: c_int = 1;
        let mut c1 = pal(4);
        if a[0] != 0 && r.wait == 0 {
            if gfx_text_w(mod_med, cp(&a)) > BOX_W {
                f1 = mod_small;
                y1 = 4;
                mod_fit_dots(f1, a.as_mut_ptr(), BOX_W);
            }
        } else if r.wait != 0 {
            f1 = mod_tiny;
            y1 = 6;
            c1 = pal(3);
            mod_fit_dots(f1, a.as_mut_ptr(), BOX_W);
        }
        mod_fit_dots(mod_tiny, b.as_mut_ptr(), BOX_W);
        gfx_text_box(f1, BOX_X, 196, BOX_W, 24, (BOX_W - gfx_text_w(f1, cp(&a))) / 2, y1, cp(&a), c1, pal(1));
        gfx_text_box(mod_tiny, BOX_X, 220, BOX_W, 20, (BOX_W - gfx_text_w(mod_tiny, cp(&b))) / 2, 4, cp(&b), pal(5), pal(1));
    }
}
unsafe fn draw_all(mut full: c_int) {
    unsafe {
        let r = &mut *(&raw mut FM).cast::<Fm>();
        mod_fm_get(r);
        if full == 2 {
            rds_draw(r);
            return;
        }
        let soft = r.soft != 0 || full == 3;
        if full == 3 {
            full = 1;
        }
        if full != 0 {
            if !soft {
                mod_app_title(z!("FM radio"));
                gfx_round(83, 58, 54, 54, 14, PINK, pal(0));
                mod_icon_fm(95, 70, WHITE, PINK);
            }
            let k0 = if r.list != 0 { z!("Up Dn: pick   OK or 1-9: tune") } else { z!("Up Dn: seek   P1 P2: 0.1 MHz") };
            let k1 = if r.list != 0 { z!("*: delete   Back: close") } else { z!("0-9: type 1011 or 999   OK: on / off") };
            let k2 = if r.list != 0 { z!("") } else { z!("#: save   *: presets   SK2: stop") };
            let ks = [k0, k1, k2];
            let mut y: c_int = 252;
            for s in ks {
                gfx_text_box(mod_tiny, 0, y, SAFE_W, 16, (SAFE_W - gfx_text_w(mod_tiny, s)) / 2, 2, s, pal(5), pal(0));
                y += 16;
            }
            gfx_fill(0, 300, SAFE_W, SAFE_H - 300, pal(0)); // (the toast's place, below them)
        }
        if full != 0 && !soft {
            gfx_round(CARD_X, 120, CARD_W, 124, 14, pal(1), pal(0));
        }
        if r.list != 0 && r.np == 0 {
            let s = z!("No presets: # saves one");
            gfx_text_box(mod_small, BOX_X, 126, BOX_W, 114, (BOX_W - gfx_text_w(mod_small, s)) / 2, 44, s, pal(5), pal(1));
            return;
        }
        if r.list != 0 {
            let mut y: c_int = 126;
            for row in 0..4usize {
                let mut it = [
                    Item { f: mod_small, x: 0, y: 0, fg: 0, s: core::ptr::null() },
                    Item { f: mod_small, x: 0, y: 0, fg: 0, s: core::ptr::null() },
                ];
                let mut ni = 0usize;
                for col in 0..2usize {
                    let i = col * 4 + row;
                    if (i as i32) >= r.np {
                        continue;
                    }
                    it[ni] = Item { f: mod_small, x: (CARD_X + 14 + if col == 1 { 110 } else { 0 }) as i16, y: (y + 3) as i16, fg: r.pre_col[i], s: cp(&r.pre[i]) };
                    ni += 1;
                }
                gfx_text_panel(BOX_X, y, BOX_W, 24, pal(1), it.as_ptr(), ni as c_int);
                y += 24;
            }
            gfx_text_box(mod_tiny, BOX_X, 222, BOX_W, 18, 0, 0, z!(""), pal(5), pal(1));
            return;
        }
        if r.chip == 0 {
            let s1 = z!("The FM chip didn't answer");
            let s2 = z!("Tools > Radio check shows the details");
            let it = [
                Item { f: mod_small, x: (SAFE_W / 2 - gfx_text_w(mod_small, s1) / 2) as i16, y: 150, fg: ORANGE, s: s1 },
                Item { f: mod_tiny, x: (SAFE_W / 2 - gfx_text_w(mod_tiny, s2) / 2) as i16, y: 176, fg: pal(5), s: s2 },
            ];
            gfx_text_panel(BOX_X, 126, BOX_W, 114, pal(1), it.as_ptr(), 2);
            return;
        }
        let w = gfx_text_w(mod_freq, cp(&r.freq));
        let x0 = (SAFE_W - w - 40) / 2;
        let fc = if r.n != 0 { ORANGE } else if r.on != 0 { pal(4) } else { pal(5) };
        let it = [
            Item { f: mod_freq, x: x0 as i16, y: 130, fg: fc, s: cp(&r.freq) },
            Item { f: mod_small, x: (x0 + w + 6) as i16, y: 148, fg: pal(5), s: z!("MHz") },
        ];
        gfx_text_panel(BOX_X, 126, BOX_W, 48, pal(1), it.as_ptr(), 2);
        let mut t = r.status;
        let fs = if gfx_text_w(mod_small, cp(&t)) <= BOX_W { mod_small } else { mod_tiny };
        let lc = if r.on != 0 {
            if r.ta != 0 { ORANGE } else { GREEN }
        } else {
            pal(5)
        };
        mod_fit_dots(fs, t.as_mut_ptr(), BOX_W);
        gfx_text_box(fs, BOX_X, 174, BOX_W, 22, (BOX_W - gfx_text_w(fs, cp(&t))) / 2, if fs == mod_small { 2 } else { 5 }, cp(&t), lc, pal(1));
        rds_draw(r);
    }
}
extern "C" fn draw(full: c_int) {
    unsafe { draw_all(full) }
}
extern "C" fn key(k: c_int) {
    unsafe {
        let r = mod_fm_key(k);
        if r == 1 {
            draw_all(0);
        } else if r == 2 {
            draw_all(3);
        }
    }
}
extern "C" fn back() -> c_int {
    unsafe {
        let r = mod_fm_back();
        if r == 0 {
            return 0;
        }
        draw_all(if r == 2 { 3 } else { 0 });
        1
    }
}
/// mod.h's module_t, field for field
#[repr(C)]
pub struct Module {
    open: Option<extern "C" fn()>,
    draw: Option<extern "C" fn(c_int)>,
    key: Option<extern "C" fn(c_int)>,
    back: Option<extern "C" fn() -> c_int>,
    action: Option<extern "C" fn()>,
    tick: Option<extern "C" fn(u32)>,
    key_raw: Option<extern "C" fn(c_int)>,
    key_first: Option<extern "C" fn() -> c_int>,
    ptt: Option<extern "C" fn(c_int) -> c_int>,
    tx_begin: Option<extern "C" fn()>,
    tx_end: Option<extern "C" fn() -> c_int>,
}
// SAFETY: it holds function addresses and nothing else
unsafe impl Sync for Module {}
#[unsafe(no_mangle)]
pub static fm_module: Module = Module {
    open: None,
    draw: Some(draw),
    key: Some(key),
    back: Some(back),
    action: None,
    tick: None,
    key_raw: None,
    key_first: None,
    ptt: None,
    tx_begin: None,
    tx_end: None,
};
