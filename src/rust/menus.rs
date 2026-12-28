// SPDX-License-Identifier: GPL-3.0-or-later
//! WaveX DM-32: the two menu pages as whole apps in Rust: Digital (the DV tile: P25 trunking, Reflectors, WIRES-X, DMR check) and Images
//! (SSTV and SSDV). A list of apps: Up and Down show what the row is, OK or the row's number opens it. Back from an app comes back here
//! on its row (ui.c does that). They are menus_app.c's twins (`make MENUS=c`); tests/menus_app_test.sh draws both and compares the pictures.
#![no_std]

use core::ffi::{c_char, c_int};

const K_1: c_int = 2;
const K_OK: c_int = 13;
const K_UP: c_int = 15;
const K_DOWN: c_int = 16;

unsafe extern "C" {
    fn mod_menu_list(which: c_int, sel: c_int);
    fn mod_menu_what(which: c_int, i: c_int) -> *const c_char;
    fn mod_menu_open(which: c_int, i: c_int);
    fn mod_list_draw(title: *const c_char, hint: *const c_char);
    fn mod_list_hint(h: *const c_char);
    fn mod_list_key(k: c_int) -> c_int;
    fn mod_list_sel() -> c_int;
}
macro_rules! z {
    ($s:expr) => {
        concat!($s, "\0").as_ptr().cast::<c_char>()
    };
}
unsafe fn menu_draw(which: c_int, title: *const c_char) {
    unsafe {
        mod_menu_list(which, -1);
        mod_list_draw(title, mod_menu_what(which, mod_list_sel()));
    }
}
unsafe fn menu_key(which: c_int, n: c_int, k: c_int) {
    unsafe {
        if k == K_UP || k == K_DOWN {
            if mod_list_key(k) != 0 {
                mod_list_hint(mod_menu_what(which, mod_list_sel()));
            }
            return;
        }
        if k == K_OK || (k >= K_1 && k <= K_1 + n - 1) {
            let i = if k == K_OK { mod_list_sel() } else { k - K_1 };
            if i < n {
                mod_menu_open(which, i);
            }
        }
    }
}
extern "C" fn digital_draw(_full: c_int) {
    unsafe { menu_draw(0, z!("Digital")) }
}
extern "C" fn digital_key(k: c_int) {
    unsafe { menu_key(0, 4, k) }
}
extern "C" fn images_draw(_full: c_int) {
    unsafe { menu_draw(1, z!("Images")) }
}
extern "C" fn images_key(k: c_int) {
    unsafe { menu_key(1, 2, k) }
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
pub static digital_module: Module = Module {
    open: None,
    draw: Some(digital_draw),
    key: Some(digital_key),
    back: None,
    action: None,
    tick: None,
    key_raw: None,
    key_first: None,
    ptt: None,
    tx_begin: None,
    tx_end: None,
};
#[unsafe(no_mangle)]
pub static images_module: Module = Module {
    open: None,
    draw: Some(images_draw),
    key: Some(images_key),
    back: None,
    action: None,
    tick: None,
    key_raw: None,
    key_first: None,
    ptt: None,
    tx_begin: None,
    tx_end: None,
};
