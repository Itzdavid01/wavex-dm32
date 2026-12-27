// SPDX-License-Identifier: GPL-3.0-or-later
//! WaveX DM-32: Recent (every signal heard, newest first) as a whole app in Rust, its screen included: OK goes to that frequency
//! (or its channel), # calls the DMR ID. The list itself (the rows, the scrolling) is the firmware's: mod_list_*. It is
//! recent_app.c's twin (`make RECENT=c`); tests/recent_test.sh draws both and compares the pictures. No range slices in this file
//! (they pull in core's panic functions, which the build leaves out). `unsafe` is only at the border with C. A panic is one trap
//! instruction (rust.mk).
#![no_std]

use core::ffi::{c_char, c_int};

const K_OK: c_int = 13; // ui.h's K_OK and K_HASH (tests/recent_test.sh compares them)
const K_HASH: c_int = 12;
const IC_RECENT: c_int = 5; // icons.h's

#[repr(C)]
pub struct Recent {
    name: [u8; 13],
    hz: u32,
    src: u32,
    hour: u8,
    minute: u8,
    secs: u16,
}

mod sys {
    use super::*;
    #[repr(C)]
    pub struct Font {
        _private: [u8; 0],
    }
    unsafe extern "C" {
        pub static mod_small: *const Font;
        pub fn mod_recent_n() -> c_int;
        pub fn mod_recent(i: c_int, r: *mut Recent);
        pub fn mod_hours24() -> c_int;
        pub fn mod_list_set(n: c_int, sel: c_int, f: extern "C" fn(c_int, *mut c_char, *mut c_char));
        pub fn mod_list_small(on: c_int);
        pub fn mod_list_draw(title: *const c_char, hint: *const c_char);
        pub fn mod_list_empty(icon: c_int, col: u16, l1: *const c_char, l2: *const c_char);
        pub fn mod_list_key(k: c_int) -> c_int;
        pub fn mod_list_hint(h: *const c_char);
        pub fn mod_list_sel() -> c_int;
        pub fn mod_list_n() -> c_int;
        pub fn mod_goto_hz(hz: u32);
        pub fn mod_call_id(id: u32);
        pub fn mod_put_s(p: *mut c_char, s: *const c_char) -> *mut c_char;
        pub fn mod_put_u(p: *mut c_char, v: u32, digits: c_int, pad: c_char) -> *mut c_char;
        pub fn mod_put_freq(p: *mut c_char, hz: u32, decimals: c_int) -> *mut c_char;
        pub fn gfx_text_w(f: *const Font, s: *const c_char) -> c_int;
    }
}
use sys::*;

const ORANGE: u16 = rgb(255, 159, 10);
const fn rgb(r: u16, g: u16, b: u16) -> u16 {
    ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3)
}
macro_rules! z {
    ($s:expr) => {
        concat!($s, "\0").as_ptr().cast::<c_char>()
    };
}

fn get(i: c_int) -> Recent {
    let mut r = Recent { name: [0; 13], hz: 0, src: 0, hour: 0, minute: 0, secs: 0 };
    unsafe { mod_recent(i, &mut r) };
    r
}

extern "C" fn row(i: c_int, a: *mut c_char, b: *mut c_char) {
    let r = get(i);
    let mut h = r.hour as u32;
    unsafe {
        if mod_hours24() == 0 {
            h = if h % 12 != 0 { h % 12 } else { 12 };
        }
        let mut p = mod_put_u(a, h, 1, b' ' as c_char);
        *p = b':' as c_char;
        p = mod_put_u(p.add(1), r.minute as u32, 2, b'0' as c_char);
        *p = b' ' as c_char;
        p = p.add(1);
        // the name, 12 letters at most
        let mut n = 0;
        while n < 12 && r.name[n] != 0 {
            *p.add(n) = r.name[n] as c_char;
            n += 1;
        }
        *p.add(n) = 0;
        // (as the C: strncpy pads with zeros up to 12, and the end is at 12)
        while n < 12 {
            *p.add(n) = 0;
            n += 1;
        }
        *p.add(12) = 0;
        let pb = mod_put_freq(b, r.hz, 3);
        // how long it was heard, when the name still fits beside it
        let mut d = [0u8; 12];
        let dp: *mut c_char = d.as_mut_ptr().cast();
        let q = mod_put_s(dp, z!(" "));
        let q = mod_put_u(q, r.secs as u32, 1, b' ' as c_char);
        mod_put_s(q, z!("s"));
        if gfx_text_w(mod_small, a) + gfx_text_w(mod_small, b) + gfx_text_w(mod_small, dp) + 10 <= 188 {
            mod_put_s(pb, dp);
        }
    }
}
fn hint() -> *const c_char {
    unsafe {
        if mod_recent_n() == 0 {
            return z!("");
        }
        if get(mod_list_sel()).src != 0 { z!("OK: go there   #: call this ID") } else { z!("OK: go to that frequency") }
    }
}
extern "C" fn open() {
    unsafe {
        mod_list_set(mod_recent_n(), 0, row);
        mod_list_small(1);
    }
}
extern "C" fn draw(_full: c_int) {
    unsafe {
        mod_list_draw(z!("Recent"), hint());
        if mod_recent_n() == 0 {
            mod_list_empty(IC_RECENT, ORANGE, z!("Nothing heard yet"), z!("Signals the radio hears show here"));
        }
    }
}
extern "C" fn key(k: c_int) {
    unsafe {
        if k == K_OK && mod_list_n() != 0 {
            mod_goto_hz(get(mod_list_sel()).hz);
            return;
        }
        if k == K_HASH && mod_list_n() != 0 {
            let r = get(mod_list_sel());
            if r.src != 0 {
                mod_call_id(r.src);
                return;
            }
        }
        if mod_list_key(k) != 0 {
            mod_list_hint(hint());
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
pub static recent_module: Module = Module {
    open: Some(open),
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
