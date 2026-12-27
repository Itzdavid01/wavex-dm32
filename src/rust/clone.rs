// SPDX-License-Identifier: GPL-3.0-or-later
//! WaveX DM-32: Clone to radio (Tools > Clone to radio) as a whole app in Rust, its screen included: this radio's settings and
//! channels to another WaveX DM-32 over a radio-to-radio cable. OK sends. It is clone_app.c's twin (`make CLONE=c`);
//! tests/clone_test.sh draws both and compares the pictures. `unsafe` is only at the border with C. A panic is one trap
//! instruction (rust.mk).
#![no_std]

use core::ffi::{c_char, c_int};

const SAFE_W: c_int = 220;
const K_OK: c_int = 13; // ui.h's K_OK (tests/clone_test.sh compares it)
const IC_DUAL: c_int = 18; // icons.h's

mod sys {
    use super::*;
    #[repr(C)]
    pub struct Font {
        _private: [u8; 0],
    }
    unsafe extern "C" {
        pub static gfx_pal: [u16; 9];
        pub static mod_tiny: *const Font;
        pub fn mod_title(s: *const c_char);
        pub fn mod_empty_card(y: c_int, icon: c_int, col: u16, l1: *const c_char, l2: *const c_char, l3: *const c_char);
        pub fn mod_version() -> *const c_char;
        pub fn mod_clone() -> *const c_char;
        pub fn ui_toast(s: *const c_char);
        pub fn mod_put_s(p: *mut c_char, s: *const c_char) -> *mut c_char;
        pub fn gfx_text_c(f: *const Font, cx: c_int, y: c_int, s: *const c_char, fg: u16, bg: u16) -> c_int;
    }
}
use sys::*;

const TEAL: u16 = rgb(64, 200, 224);
const fn rgb(r: u16, g: u16, b: u16) -> u16 {
    ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3)
}
macro_rules! z {
    ($s:expr) => {
        concat!($s, "\0").as_ptr().cast::<c_char>()
    };
}

extern "C" fn draw(_full: c_int) {
    let pal = unsafe { gfx_pal };
    let (bg, dim) = (pal[0], pal[5]);
    let mut t = [0u8; 60];
    let tp: *mut c_char = t.as_mut_ptr().cast();
    unsafe {
        mod_title(z!("Clone to radio"));
        mod_empty_card(52, IC_DUAL, TEAL, z!("Copy to another DM-32"), z!("Settings and channels go over"), z!("a radio-to-radio clone cable"));
        let p = mod_put_s(tp, z!("Other radio: WaveX "));
        mod_put_s(p, mod_version());
        gfx_text_c(mod_tiny, SAFE_W / 2, 220, tp, dim, bg);
        gfx_text_c(mod_tiny, SAFE_W / 2, 236, z!("turned on, Cable = PC link"), dim, bg);
        gfx_text_c(mod_tiny, SAFE_W / 2, 252, z!("It keeps its own IDs, keys, PIN"), dim, bg);
        gfx_text_c(mod_tiny, SAFE_W / 2, 276, z!("OK: send   Back: leave"), dim, bg);
    }
}
extern "C" fn key(k: c_int) {
    if k != K_OK {
        return;
    }
    unsafe {
        ui_toast(z!("Sending..."));
        let why = mod_clone();
        ui_toast(if *why != 0 { why } else { z!("Copied, other radio restarts") });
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
pub static clone_module: Module = Module {
    open: None,
    draw: Some(draw),
    key: Some(key),
    back: None,
    action: None,
    tick: None,
    key_raw: None,
    key_first: None,
    ptt: None,
    tx_begin: None,
    tx_end: None,
};
