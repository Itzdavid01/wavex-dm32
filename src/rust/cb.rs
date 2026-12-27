// SPDX-License-Identifier: GPL-3.0-or-later
//! WaveX DM-32: CB (Apps > CB) as a whole app in Rust: the 40 US channels, receive only (the radio may not transmit there), AM like most CB
//! traffic; # AM / FM. Settings > CB channels: the same 40 in AM or FM, Poland's "zeros" (5 kHz lower), or the UK's 27/81 band in FM
//! (cb_hz, in C). It is cb_app.c's twin (`make CB=c`); tests/cb_test.sh draws both and compares the pictures.
#![no_std]

use core::ffi::{c_char, c_int};

const K_OK: c_int = 13;
const K_HASH: c_int = 12;

unsafe extern "C" {
    fn mod_put_s(p: *mut c_char, s: *const c_char) -> *mut c_char;
    fn mod_put_u(p: *mut c_char, v: u32, digits: c_int, pad: c_char) -> *mut c_char;
    fn mod_list_set(n: c_int, sel: c_int, f: extern "C" fn(c_int, *mut c_char, *mut c_char));
    fn mod_list_draw(title: *const c_char, hint: *const c_char);
    fn mod_list_key(k: c_int) -> c_int;
    fn mod_list_sel() -> c_int;
    fn mod_cb_hz(i: c_int) -> u32;
    fn mod_cb_region() -> c_int;
    fn mod_cb_is_fm() -> c_int;
    fn mod_cb_toggle();
    fn mod_cb_listen(hz: u32);
    fn ui_toast(s: *const c_char);
}
macro_rules! z {
    ($s:expr) => {
        concat!($s, "\0").as_ptr().cast::<c_char>()
    };
}
static mut CB_I: c_int = 18;

extern "C" fn row(i: c_int, a: *mut c_char, b: *mut c_char) {
    unsafe {
        let mut p = mod_put_s(a, z!("CH "));
        p = mod_put_u(p, (i + 1) as u32, 1, b' ' as c_char);
        if mod_cb_region() != 4 {
            if i == 8 {
                mod_put_s(p, z!("  emergency"));
            } else if i == 18 {
                mod_put_s(p, z!("  highway"));
            }
        }
        let hz = mod_cb_hz(i);
        let mut p = mod_put_u(b, hz / 1_000_000, 1, b' ' as c_char);
        *p = b'.' as c_char;
        p = p.add(1);
        p = mod_put_u(p, hz / 1000 % 1000, 3, b'0' as c_char);
        if hz % 1000 != 0 {
            mod_put_u(p, hz % 1000 / 10, 2, b'0' as c_char);
        }
    }
}
extern "C" fn open() {
    unsafe { mod_list_set(40, CB_I, row) }
}
extern "C" fn draw(_full: c_int) {
    unsafe {
        let fm = mod_cb_is_fm() != 0;
        mod_list_draw(
            if fm { z!("CB radio  FM") } else { z!("CB radio  AM") },
            if fm { z!("OK: listen (receive only)  #: AM") } else { z!("OK: listen (receive only)  #: FM") },
        );
    }
}
extern "C" fn key(k: c_int) {
    unsafe {
        mod_list_key(k);
        CB_I = mod_list_sel();
        if k == K_OK {
            mod_cb_listen(mod_cb_hz(CB_I));
            return;
        }
        if k == K_HASH {
            mod_cb_toggle();
            draw(1);
            ui_toast(if mod_cb_is_fm() != 0 { z!("CB in FM") } else { z!("CB in AM") });
        }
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
pub static cb_module: Module = Module {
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
