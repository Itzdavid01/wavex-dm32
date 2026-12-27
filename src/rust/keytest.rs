// SPDX-License-Identifier: GPL-3.0-or-later
//! WaveX DM-32: the Key test (Tools > Key test) as a whole app in Rust, its screen included: every key is a test key and lights up,
//! green while it is down, blue once it worked. Back three times leaves. It is keytest_app.c's twin (`make KEYTEST=c`);
//! tests/keytest_test.sh draws both and compares the pictures. No range slices in this file (they pull in core's panic functions,
//! which the build leaves out). `unsafe` is only at the border with C. A panic is one trap instruction (rust.mk).
#![no_std]

use core::ffi::{c_char, c_int};

const SAFE_W: c_int = 220;
const K_COUNT: usize = 22; // ui.h's K_COUNT (tests/keytest_test.sh compares it)
const NAMES: [&[u8]; K_COUNT] = [
    b"\0", b"0\0", b"1\0", b"2\0", b"3\0", b"4\0", b"5\0", b"6\0", b"7\0", b"8\0", b"9\0", b"*\0", b"#\0", b"OK\0",
    b"Back\0", b"Up\0", b"Down\0", b"P1\0", b"P2\0", b"SK1\0", b"SK2\0", b"PTT\0",
];

struct Test {
    seen: u32,
    now: c_int,
    backs: c_int,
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
        pub fn mod_open_tools();
        pub fn mod_app_open(m: *const super::Module) -> c_int;
        pub fn gfx_round(x: c_int, y: c_int, w: c_int, h: c_int, r: c_int, c: u16, bg: u16);
        pub fn gfx_text_c(f: *const Font, cx: c_int, y: c_int, s: *const c_char, fg: u16, bg: u16) -> c_int;
    }
}
use sys::*;

const GREEN: u16 = rgb(48, 209, 88);
const BLUE: u16 = rgb(10, 132, 255);
const fn rgb(r: u16, g: u16, b: u16) -> u16 {
    ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3)
}

impl Test {
    const fn new() -> Test {
        Test { seen: 0, now: 0, backs: 0 }
    }
    fn draw(&self) {
        let pal = unsafe { gfx_pal };
        let (bg, card, text, dim) = (pal[0], pal[1], pal[4], pal[5]);
        unsafe {
            mod_title(b"Key test\0".as_ptr().cast());
            let mut k = 1;
            while k < K_COUNT {
                let i = (k - 1) as c_int;
                let (x, y) = (8 + (i % 4) * 52, 54 + (i / 4) * 36);
                let c = if k as c_int == self.now { GREEN } else if (self.seen >> k) & 1 != 0 { BLUE } else { card };
                gfx_round(x, y, 48, 31, 10, c, bg);
                gfx_text_c(mod_small, x + 24, y + 7, NAMES[k].as_ptr().cast(), text, c);
                k += 1;
            }
            gfx_text_c(mod_tiny, SAFE_W / 2, 284, b"Blue: worked   Back 3 times: exit\0".as_ptr().cast(), dim, bg);
        }
    }
}

struct Cell(core::cell::UnsafeCell<Test>);
// SAFETY: the firmware's one thread (the main loop) is the only caller, and not from an interrupt
unsafe impl Sync for Cell {}
static STATE: Cell = Cell(core::cell::UnsafeCell::new(Test::new()));

fn with<R>(f: impl FnOnce(&mut Test) -> R) -> R {
    // SAFETY: see Cell
    unsafe { f(&mut *STATE.0.get()) }
}

extern "C" fn draw(_full: c_int) {
    with(|t| t.draw());
}
/// any key but Back (Back is `back`)
extern "C" fn key(_k: c_int) {
    with(|t| t.backs = 0);
}
extern "C" fn back() -> c_int {
    let leave = with(|t| {
        t.backs += 1;
        if t.backs >= 3 {
            t.backs = 0;
            true
        } else {
            false
        }
    });
    if leave {
        unsafe { mod_open_tools() };
    }
    1
}
/// the key in hand changed (also with the screen dark)
extern "C" fn key_raw(k: c_int) {
    if unsafe { mod_app_open(&keytest_module) } == 0 {
        return;
    }
    with(|t| {
        if k != t.now {
            t.now = k;
            if k > 0 && (k as usize) < 32 {
                t.seen |= 1u32 << k;
            }
            t.draw();
        }
    });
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
pub static keytest_module: Module = Module {
    open: None,
    draw: Some(draw),
    key: Some(key),
    back: Some(back),
    action: None,
    tick: None,
    key_raw: Some(key_raw),
    key_first: None,
    ptt: None,
    tx_begin: None,
    tx_end: None,
};
