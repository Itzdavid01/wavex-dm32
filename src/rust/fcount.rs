// SPDX-License-Identifier: GPL-3.0-or-later
//! WaveX DM-32: the Freq counter (Tools > Freq counter, experimental) as a whole app in Rust, its screen included: the receiver
//! chip's own counter finds a strong nearby transmitter; OK tunes to it. It is fcount_app.c's twin (`make FCOUNT=c`);
//! tests/fcount_test.sh draws both and compares the pictures. No range slices in this file (they pull in core's panic functions,
//! which the build leaves out). `unsafe` is only at the border with C. A panic is one trap instruction (rust.mk).
#![no_std]

use core::ffi::{c_char, c_int};

const CARD_X: c_int = 4;
const CARD_W: c_int = 212;
const SAFE_W: c_int = 220;
const K_OK: c_int = 13; // ui.h's K_OK (tests/fcount_test.sh compares it)

struct Counter {
    last: u32,
    same: u32,
    ms: u32,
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
        pub static mod_big: *const Font;
        pub fn mod_title(s: *const c_char);
        pub fn mod_open_tools();
        pub fn mod_counter(on: c_int);
        pub fn mod_counter_read(r0d: *mut u32, r0e: *mut u32) -> c_int;
        pub fn mod_put_freq(p: *mut c_char, hz: u32, decimals: c_int) -> *mut c_char;
        pub fn mod_put_s(p: *mut c_char, s: *const c_char) -> *mut c_char;
        pub fn mod_tune_home(hz: u32);
        pub fn mod_app_open(m: *const super::Module) -> c_int;
        pub fn gfx_round(x: c_int, y: c_int, w: c_int, h: c_int, r: c_int, c: u16, bg: u16);
        pub fn gfx_text_c(f: *const Font, cx: c_int, y: c_int, s: *const c_char, fg: u16, bg: u16) -> c_int;
        pub fn gfx_text_w(f: *const Font, s: *const c_char) -> c_int;
        pub fn gfx_text_box(f: *const Font, x: c_int, y: c_int, w: c_int, h: c_int, tx: c_int, ty: c_int, s: *const c_char, fg: u16, bg: u16);
    }
}
use sys::*;

const GREEN: u16 = rgb(48, 209, 88);
const fn rgb(r: u16, g: u16, b: u16) -> u16 {
    ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3)
}
const HEX: &[u8; 16] = b"0123456789ABCDEF";

/// "0D 1A2B  0E 3C4D": the two raw registers as four hex digits each
fn put_regs(t: &mut [u8; 80], r0d: u32, r0e: u32) {
    let mut n = 0;
    for &c in b"0D " {
        t[n] = c;
        n += 1;
    }
    let mut i: i32 = 12;
    while i >= 0 {
        t[n] = HEX[((r0d >> i) & 15) as usize];
        n += 1;
        i -= 4;
    }
    for &c in b"  0E " {
        t[n] = c;
        n += 1;
    }
    i = 12;
    while i >= 0 {
        t[n] = HEX[((r0e >> i) & 15) as usize];
        n += 1;
        i -= 4;
    }
    t[n] = 0;
}

impl Counter {
    const fn new() -> Counter {
        Counter { last: 0, same: 0, ms: 0 }
    }
    fn draw(&mut self, full: bool) {
        let pal = unsafe { gfx_pal };
        let (bg, card, dim) = (pal[0], pal[1], pal[5]);
        unsafe {
            if full {
                mod_title(b"Freq counter\0".as_ptr().cast());
                gfx_text_c(mod_tiny, SAFE_W / 2, 262, b"Key up a radio close to this one\0".as_ptr().cast(), dim, bg);
                gfx_text_c(mod_tiny, SAFE_W / 2, 278, b"Experimental: OK tunes to it\0".as_ptr().cast(), dim, bg);
                gfx_round(CARD_X, 70, CARD_W, 120, 14, card, bg);
            }
            let (mut r0d, mut r0e) = (0u32, 0u32);
            let v = mod_counter_read(&mut r0d, &mut r0e);
            if v > 0 && v as u32 == self.last {
                self.same += 1;
            } else {
                self.same = 0;
            }
            if v > 0 {
                self.last = v as u32;
            }
            let mut t = [0u8; 80];
            let tp: *mut c_char = t.as_mut_ptr().cast();
            if self.last != 0 {
                let p = mod_put_freq(tp, self.last * 10, 4);
                mod_put_s(p, b" MHz\0".as_ptr().cast());
            } else {
                mod_put_s(tp, b"Listening...\0".as_ptr().cast());
            }
            gfx_text_box(mod_big, CARD_X + 6, 96, CARD_W - 12, 40, (CARD_W - 12 - gfx_text_w(mod_big, tp)) / 2, 4, tp, if self.same >= 2 { GREEN } else { dim }, card);
            put_regs(&mut t, r0d, r0e);
            gfx_text_box(mod_tiny, CARD_X + 6, 156, CARD_W - 12, 20, (CARD_W - 12 - gfx_text_w(mod_tiny, tp)) / 2, 4, tp, dim, card);
        }
    }
}

struct Cell(core::cell::UnsafeCell<Counter>);
// SAFETY: the firmware's one thread (the main loop) is the only caller, and not from an interrupt
unsafe impl Sync for Cell {}
static STATE: Cell = Cell(core::cell::UnsafeCell::new(Counter::new()));

fn with<R>(f: impl FnOnce(&mut Counter) -> R) -> R {
    // SAFETY: see Cell
    unsafe { f(&mut *STATE.0.get()) }
}

extern "C" fn open() {
    with(|c| {
        c.last = 0;
        c.same = 0;
    });
    unsafe { mod_counter(1) };
}
extern "C" fn draw(full: c_int) {
    with(|c| c.draw(full != 0));
}
extern "C" fn key(k: c_int) {
    let last = with(|c| c.last);
    if k == K_OK && last != 0 {
        unsafe { mod_tune_home(last * 10) };
    }
}
extern "C" fn back() -> c_int {
    unsafe {
        mod_counter(0);
        mod_open_tools();
    }
    1
}
/// four times a second while it is open
extern "C" fn tick(ms: u32) {
    if unsafe { mod_app_open(&fcount_module) } != 0 {
        with(|c| {
            c.ms += ms;
            if c.ms >= 250 {
                c.ms = 0;
                c.draw(false);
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
pub static fcount_module: Module = Module {
    open: Some(open),
    draw: Some(draw),
    key: Some(key),
    back: Some(back),
    action: None,
    tick: Some(tick),
    key_raw: None,
    key_first: None,
    ptt: None,
    tx_begin: None,
    tx_end: None,
};
