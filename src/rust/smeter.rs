// SPDX-License-Identifier: GPL-3.0-or-later
//! WaveX DM-32: the S-meter (Tools > S-meter) as a whole app in Rust, its screen included: an analog needle, S1 to S9+40, with a
//! peak marker. OK: peak again. #: antenna check (this antenna against antenna A, the same signal, swap antennas). It is
//! smeter_app.c's twin (`make SMETER=c`); tests/smeter_test.sh draws both and compares the pictures. It reads the signal and draws
//! only through mod.h's services, and keeps its own peak, needle and antenna A level. `unsafe` is only in the last part, the border
//! with C. No range slices in this file (they pull in core's panic functions, which the build leaves out). A panic is one trap
//! instruction (rust.mk).
#![no_std]

use core::ffi::{c_char, c_int};

const CARD_X: c_int = 4;
const CARD_W: c_int = 212;
const SAFE_W: c_int = 220;
const K_HASH: c_int = 12; // ui.h's K_* (tests/smeter_test.sh compares them)
const K_OK: c_int = 13;
const SM_CX: c_int = SAFE_W / 2;
const SM_CY: c_int = 210;
const SM_R: c_int = 92;
const NONE: c_int = -999;

/// -141..-41 dBm over the arc (0-1000)
fn angle(dbm: c_int) -> c_int {
    let a = (dbm + 141) * 1000 / 100;
    if a < 0 {
        0
    } else if a > 1000 {
        1000
    } else {
        a
    }
}

struct Meter {
    ang: c_int,
    peak: c_int,
    antenna_a: c_int,
    ms: u32,
}

/// "-93" / "+4" / "12": a number with its sign into a buffer, the new end back
fn put_int(buf: &mut [u8], mut at: usize, v: c_int, plus: bool) -> usize {
    if v < 0 {
        buf[at] = b'-';
        at += 1;
    } else if plus {
        buf[at] = b'+';
        at += 1;
    }
    let mut m = v.unsigned_abs();
    let mut d = [0u8; 10];
    let mut n = 0;
    loop {
        d[n] = b'0' + (m % 10) as u8;
        n += 1;
        m /= 10;
        if m == 0 {
            break;
        }
    }
    while n > 0 {
        n -= 1;
        buf[at] = d[n];
        at += 1;
    }
    at
}

fn put_s(buf: &mut [u8], mut at: usize, s: &[u8]) -> usize {
    let mut i = 0;
    while i < s.len() {
        buf[at] = s[i];
        at += 1;
        i += 1;
    }
    at
}

mod sys {
    use super::*;
    #[repr(C)]
    pub struct Font {
        _private: [u8; 0],
    }
    unsafe extern "C" {
        pub static gfx_pal: [u16; 9];
        pub static mod_small: *const Font;
        pub static mod_tiny: *const Font;
        pub fn mod_title(s: *const c_char);
        pub fn mod_dbm() -> c_int;
        pub fn mod_arc(cx: c_int, cy: c_int, a: c_int, r: c_int, x: *mut c_int, y: *mut c_int);
        pub fn mod_line(x0: c_int, y0: c_int, x1: c_int, y1: c_int, w: c_int, c: u16);
        pub fn mod_app_open(m: *const super::Module) -> c_int;
        pub fn ui_toast(s: *const c_char);
        pub fn gfx_fill(x: c_int, y: c_int, w: c_int, h: c_int, c: u16);
        pub fn gfx_round(x: c_int, y: c_int, w: c_int, h: c_int, r: c_int, c: u16, bg: u16);
        pub fn gfx_text_c(f: *const Font, cx: c_int, y: c_int, s: *const c_char, fg: u16, bg: u16) -> c_int;
        pub fn gfx_text_w(f: *const Font, s: *const c_char) -> c_int;
        pub fn gfx_text_box(f: *const Font, x: c_int, y: c_int, w: c_int, h: c_int, tx: c_int, ty: c_int, s: *const c_char, fg: u16, bg: u16);
    }
}
use sys::*;

const RED: u16 = rgb(255, 69, 58);
const GREEN: u16 = rgb(48, 209, 88);
const ORANGE: u16 = rgb(255, 159, 10);
const fn rgb(r: u16, g: u16, b: u16) -> u16 {
    ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3)
}

fn xy(a: c_int, r: c_int) -> (c_int, c_int) {
    let (mut x, mut y) = (0, 0);
    unsafe { mod_arc(SM_CX, SM_CY, a, r, &mut x, &mut y) };
    (x, y)
}

/// the dots of the arc, red from the middle on (a > 480)
fn arc(dim: u16) {
    let mut a = 0;
    while a <= 1000 {
        let (x, y) = xy(a, SM_R);
        unsafe { gfx_fill(x, y, 2, 2, if a > 480 { RED } else { dim }) };
        a += 10;
    }
}

const LABELS: [&[u8]; 7] = [b"1\0", b"3\0", b"5\0", b"7\0", b"9\0", b"+20\0", b"+40\0"];
const DB: [c_int; 7] = [-141, -129, -117, -105, -93, -73, -53];

fn scale(pal: &[u16; 9]) {
    let (bg, card, text, dim) = (pal[0], pal[1], pal[4], pal[5]);
    unsafe {
        gfx_round(CARD_X, 50, CARD_W, 196, 14, card, bg);
        arc(dim);
        let mut i = 0;
        while i < 7 {
            let a = angle(DB[i]);
            let c = if i > 4 { RED } else { text };
            let (x0, y0) = xy(a, SM_R);
            let (x1, y1) = xy(a, SM_R - 8);
            mod_line(x0, y0, x1, y1, 2, c);
            let (x0, y0) = xy(a, SM_R + 12);
            gfx_text_c(mod_tiny, x0, y0 - 7, LABELS[i].as_ptr().cast(), c, card);
            i += 1;
        }
        gfx_text_c(mod_tiny, SM_CX, 62, b"S\0".as_ptr().cast(), dim, card);
    }
}

impl Meter {
    const fn new() -> Meter {
        Meter { ang: 0, peak: NONE, antenna_a: NONE, ms: 0 }
    }

    fn draw(&mut self, full: bool) {
        let pal = unsafe { gfx_pal };
        let (bg, card, text, dim) = (pal[0], pal[1], pal[4], pal[5]);
        let d = unsafe { mod_dbm() };
        unsafe {
            if full {
                mod_title(b"S-meter\0".as_ptr().cast());
                scale(&pal);
                self.ang = -1;
                self.peak = NONE;
                gfx_text_c(mod_tiny, SAFE_W / 2, 278, b"OK: peak    #: antenna check\0".as_ptr().cast(), dim, bg);
            }
            let a = angle(d);
            if d > self.peak {
                self.peak = d;
            }
            if a != self.ang {
                // the needle from outside the hub, so the hub isn't painted over and back (issue #74)
                if self.ang >= 0 {
                    let (x, y) = xy(self.ang, SM_R - 12);
                    let (xs, ys) = xy(self.ang, 9);
                    mod_line(xs, ys, x, y, 3, card);
                }
                arc(dim);
                let (x, y) = xy(a, SM_R - 12);
                let (xs, ys) = xy(a, 9);
                mod_line(xs, ys, x, y, 3, ORANGE);
                if self.ang < 0 {
                    gfx_round(SM_CX - 6, SM_CY - 6, 12, 12, 6, text, card);
                }
                self.ang = a;
            }
            // the figures, each painted once
            let mut t = [0u8; 80];
            let mut n = put_int(&mut t, 0, d, false);
            n = put_s(&mut t, n, b" dBm   peak ");
            n = put_int(&mut t, n, self.peak, false);
            t[n] = 0;
            let tp: *const c_char = t.as_ptr().cast();
            gfx_text_box(mod_small, CARD_X + 8, 222, CARD_W - 16, 20, SAFE_W / 2 - gfx_text_w(mod_small, tp) / 2 - (CARD_X + 8), 0, tp, text, card);
            let mut n = 0;
            let on = self.antenna_a > NONE;
            if on {
                let df = d - self.antenna_a;
                n = put_s(&mut t, 0, b"vs antenna A: ");
                n = put_int(&mut t, n, df, true);
                n = put_s(&mut t, n, b" dB");
            }
            t[n] = 0;
            gfx_text_box(mod_small, 0, 252, SAFE_W, 20, (SAFE_W - gfx_text_w(mod_small, tp)) / 2, 0, tp, if on && d - self.antenna_a >= 0 { GREEN } else { ORANGE }, bg);
        }
    }

    fn key(&mut self, k: c_int) {
        if k == K_OK {
            self.peak = NONE;
            self.draw(false);
        }
        if k == K_HASH {
            unsafe {
                if self.antenna_a > NONE {
                    self.antenna_a = NONE;
                    ui_toast(b"Antenna check off\0".as_ptr().cast());
                } else {
                    self.antenna_a = mod_dbm();
                    ui_toast(b"Antenna A saved: swap\0".as_ptr().cast());
                }
            }
            self.draw(false);
        }
    }
}

struct Cell(core::cell::UnsafeCell<Meter>);
// SAFETY: the firmware's one thread (the main loop) is the only caller, and not from an interrupt
unsafe impl Sync for Cell {}
static STATE: Cell = Cell(core::cell::UnsafeCell::new(Meter::new()));

fn with<R>(f: impl FnOnce(&mut Meter) -> R) -> R {
    // SAFETY: see Cell
    unsafe { f(&mut *STATE.0.get()) }
}

extern "C" fn draw(full: c_int) {
    with(|m| m.draw(full != 0));
}
extern "C" fn key(k: c_int) {
    with(|m| m.key(k));
}
/// ten times a second while it is open
extern "C" fn tick(ms: u32) {
    if unsafe { mod_app_open(&smeter_module) } != 0 {
        with(|m| {
            m.ms += ms;
            if m.ms >= 100 {
                m.ms = 0;
                m.draw(false);
            }
        });
    }
}

/// mod.h's module_t, field for field: open, draw, key, back, action, tick, key_raw, key_first, ptt, tx_begin, tx_end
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
pub static smeter_module: Module = Module {
    open: None,
    draw: Some(draw),
    key: Some(key),
    back: None,
    action: None,
    tick: Some(tick),
    key_raw: None,
    key_first: None,
    ptt: None,
    tx_begin: None,
    tx_end: None,
};
