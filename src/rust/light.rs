// SPDX-License-Identifier: GPL-3.0-or-later
//! WaveX DM-32: the Flashlight (Tools > Flashlight) as a whole app in Rust, its screen included: the screen all white at full
//! light. Any key ends it: that is ui.c's (it also has to know whether the light came from home). It is light_app.c's twin
//! (`make LIGHT=c`); tests/light_test.sh draws both and compares the pictures. `unsafe` is only at the border with C. A panic is
//! one trap instruction (rust.mk).
#![no_std]

use core::ffi::c_int;

const fn rgb(r: u16, g: u16, b: u16) -> u16 {
    ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3)
}

unsafe extern "C" {
    fn mod_clear(c: u16);
    fn mod_light_full();
}

extern "C" fn draw(_full: c_int) {
    unsafe {
        mod_clear(rgb(255, 255, 255));
        mod_light_full();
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
pub static light_module: Module = Module {
    open: None,
    draw: Some(draw),
    key: None,
    back: None,
    action: None,
    tick: None,
    key_raw: None,
    key_first: None,
    ptt: None,
    tx_begin: None,
    tx_end: None,
};
