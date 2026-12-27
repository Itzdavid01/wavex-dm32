// SPDX-License-Identifier: GPL-3.0-or-later
//! WaveX DM-32: the sleep timer (Settings > Sleep timer) as a module in Rust: the radio turns itself off after the time set; main.c
//! asks `ui_sleep_due()`, the settings call `sleep_set()`. It is sleep_app.c's twin (`make SLEEP=c`); tests/sleep_test.sh runs both
//! and compares the pictures. `unsafe` is only at the border with C. A panic is one trap instruction (rust.mk).
#![no_std]

use core::ffi::{c_char, c_int};

unsafe extern "C" {
    fn mod_restoring() -> c_int;
    fn ui_toast(s: *const c_char);
}
macro_rules! z {
    ($s:expr) => {
        concat!($s, "\0").as_ptr().cast::<c_char>()
    };
}

static mut LEFT_MS: u32 = 0;

/// the setting changed: off, 15, 30, 60 or 120 minutes
#[unsafe(no_mangle)]
pub extern "C" fn sleep_set(v: c_int) {
    const M: [u32; 5] = [0, 15, 30, 60, 120];
    unsafe {
        LEFT_MS = M[(v as u32 % 5) as usize] * 60000;
        if v != 0 && mod_restoring() == 0 {
            ui_toast(z!("Sleep timer on"));
        }
    }
}
extern "C" fn tick(ms: u32) {
    unsafe {
        if LEFT_MS == 0 {
            return;
        }
        let was = LEFT_MS;
        LEFT_MS = if LEFT_MS > ms { LEFT_MS - ms } else { 1 };
        if was > 60000 && LEFT_MS <= 60000 {
            ui_toast(z!("Sleep: off in 1 minute"));
        }
    }
}
#[unsafe(no_mangle)]
pub extern "C" fn ui_sleep_due() -> c_int {
    unsafe { (LEFT_MS == 1) as c_int }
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
pub static sleep_module: Module = Module {
    open: None,
    draw: None,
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
