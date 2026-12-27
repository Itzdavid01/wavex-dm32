// SPDX-License-Identifier: GPL-3.0-or-later
//! WaveX DM-32: the Signals page (what the FM decoders heard: DTMF, MDC-1200, Morse) as a whole app in Rust, its screen included.
//! The * key (clear) is ui.c's. It is signals_app.c's twin (`make SIGNALS=c`); tests/signals_test.sh draws both and compares the
//! pictures. No range slices in this file (they pull in core's panic functions, which the build leaves out). `unsafe` is only at
//! the border with C. A panic is one trap instruction (rust.mk).
#![no_std]

use core::ffi::{c_char, c_int};

const CARD_X: c_int = 4;
const CARD_W: c_int = 212;
const SAFE_W: c_int = 220;

#[repr(C)]
pub struct Heard {
    dtmf: [u8; 24],
    mdc_unit: u16,
    mdc_op: u8,
    mdc_arg: u8,
    mdc_count: u32,
    cw: [u8; 40],
    cw_wpm: u16,
    decode_on: c_int,
}

mod sys {
    use super::*;
    #[repr(C)]
    pub struct Font {
        _private: [u8; 0],
    }
    unsafe extern "C" {
        pub static gfx_pal: [u16; 9];
        pub static mod_tiny: *const Font;
        pub static mod_small: *const Font;
        pub static mod_med: *const Font;
        pub fn mod_title(s: *const c_char);
        pub fn mod_app_open(m: *const super::Module) -> c_int;
        pub fn mod_heard(h: *mut Heard);
        pub fn mod_heard_seq() -> u32;
        pub fn mod_put_s(p: *mut c_char, s: *const c_char) -> *mut c_char;
        pub fn mod_put_u(p: *mut c_char, v: u32, digits: c_int, pad: c_char) -> *mut c_char;
        pub fn gfx_round(x: c_int, y: c_int, w: c_int, h: c_int, r: c_int, c: u16, bg: u16);
        pub fn gfx_text(f: *const Font, x: c_int, y: c_int, s: *const c_char, fg: u16, bg: u16) -> c_int;
        pub fn gfx_text_c(f: *const Font, cx: c_int, y: c_int, s: *const c_char, fg: u16, bg: u16) -> c_int;
    }
}
use sys::*;

const CYAN: u16 = rgb(46, 183, 255);
const fn rgb(r: u16, g: u16, b: u16) -> u16 {
    ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3)
}
macro_rules! z {
    ($s:expr) => {
        concat!($s, "\0").as_ptr().cast::<c_char>()
    };
}

fn len(s: &[u8]) -> usize {
    let mut n = 0;
    while n < s.len() && s[n] != 0 {
        n += 1;
    }
    n
}

static mut SEEN: u32 = 0;

fn page(full: bool) {
    let pal = unsafe { gfx_pal };
    let (bg, card, text, dim) = (pal[0], pal[1], pal[4], pal[5]);
    let mut h = Heard { dtmf: [0; 24], mdc_unit: 0, mdc_op: 0, mdc_arg: 0, mdc_count: 0, cw: [0; 40], cw_wpm: 0, decode_on: 0 };
    let mut t = [0u8; 80];
    let tp: *mut c_char = t.as_mut_ptr().cast();
    unsafe {
        mod_heard(&mut h);
        if full {
            mod_title(z!("Signals"));
            let s = if h.decode_on != 0 { z!("*: clear   decoding on FM") } else { z!("Turn on Settings > FM > Decoders") };
            gfx_text_c(mod_tiny, SAFE_W / 2, 280, s, dim, bg);
        }
        gfx_round(CARD_X, 52, CARD_W, 64, 14, card, bg);
        gfx_text(mod_tiny, 14, 56, z!("DTMF"), dim, card);
        let d: *const c_char = if h.dtmf[0] != 0 { h.dtmf.as_ptr().cast() } else { z!("-") };
        gfx_text(mod_med, 14, 72, d, text, card);
        gfx_round(CARD_X, 122, CARD_W, 64, 14, card, bg);
        gfx_text(mod_tiny, 14, 126, z!("MDC-1200"), dim, card);
        if h.mdc_count != 0 {
            let hx = b"0123456789ABCDEF";
            let mut p = mod_put_s(tp, z!("ID ")).cast::<u8>();
            let mut i: c_int = 12;
            while i >= 0 {
                *p = hx[((h.mdc_unit >> i) & 15) as usize];
                p = p.add(1);
                i -= 4;
            }
            let w = if h.mdc_op == 0x01 {
                if h.mdc_arg & 0x80 != 0 { z!("  PTT start") } else { z!("  PTT end") }
            } else {
                z!("  other")
            };
            let p = mod_put_s(p.cast(), w);
            *p = 0;
        } else {
            mod_put_s(tp, z!("-"));
        }
        gfx_text(mod_med, 14, 142, tp, CYAN, card);
        gfx_round(CARD_X, 192, CARD_W, 80, 14, card, bg);
        let mut p = mod_put_s(tp, z!("MORSE"));
        if h.cw_wpm != 0 {
            p = mod_put_s(p, z!("  "));
            p = mod_put_u(p, h.cw_wpm as u32, 1, b' ' as c_char);
            mod_put_s(p, z!(" WPM"));
        }
        gfx_text(mod_tiny, 14, 196, tp, dim, card);
        let n = len(&h.cw);
        let start = if n > 36 { n - 36 } else { 0 };
        let sl = n - start;
        let mut l1 = [0u8; 20];
        let mut l2 = [0u8; 20];
        let mut i = 0;
        while i < sl {
            if i < 18 {
                l1[i] = h.cw[start + i];
            } else {
                l2[i - 18] = h.cw[start + i];
            }
            i += 1;
        }
        let a: *const c_char = if l1[0] != 0 { l1.as_ptr().cast() } else { z!("-") };
        gfx_text(mod_small, 14, 214, a, text, card);
        gfx_text(mod_small, 14, 238, l2.as_ptr().cast(), text, card);
    }
}

extern "C" fn draw(full: c_int) {
    page(full != 0);
}
/// redrawn when something new is heard
extern "C" fn tick(_ms: u32) {
    unsafe {
        if mod_app_open(&signals_module) != 0 {
            let q = mod_heard_seq();
            if q != SEEN {
                SEEN = q;
                page(false);
            }
        }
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
pub static signals_module: Module = Module {
    open: None,
    draw: Some(draw),
    key: None,
    back: None,
    action: None,
    tick: Some(tick),
    key_raw: None,
    key_first: None,
    ptt: None,
    tx_begin: None,
    tx_end: None,
};
