// SPDX-License-Identifier: GPL-3.0-or-later
//! WaveX DM-32: Scan (Apps > Scan) as a whole app in Rust, its screen included: the zone or the VFO band being scanned, what it is on,
//! OK starts and stops, Up and Down go to the next. It is scan_app.c's twin (`make SCAN=c`); tests/scan_app_test.sh draws both and compares
//! the pictures. `unsafe` is only at the border with C. A panic is one trap instruction (rust.mk).
#![no_std]

use core::ffi::{c_char, c_int};

const SAFE_W: c_int = 220;
const CARD_X: c_int = 4;
const CARD_W: c_int = 212;
const K_OK: c_int = 13;
const K_UP: c_int = 15;
const K_DOWN: c_int = 16;

#[repr(C)]
pub struct Font {
    _private: [u8; 0],
}
unsafe extern "C" {
    static gfx_pal: [u16; 9];
    static mod_tiny: *const Font;
    static mod_small: *const Font;
    static mod_med: *const Font;
    static mod_big: *const Font;
    fn mod_title(s: *const c_char);
    fn mod_put_s(p: *mut c_char, s: *const c_char) -> *mut c_char;
    fn mod_put_freq(p: *mut c_char, hz: u32, decimals: c_int) -> *mut c_char;
    fn mod_scan_info(line: *mut c_char, name: *mut c_char, hz: *mut u32, rx: *mut c_int, scanning: *mut c_int);
    fn mod_scan_key(k: c_int);
    fn mod_icon_scan(x: c_int, y: c_int, fg: u16, bg: u16);
    fn gfx_round(x: c_int, y: c_int, w: c_int, h: c_int, r: c_int, c: u16, bg: u16);
    fn gfx_text(f: *const Font, x: c_int, y: c_int, s: *const c_char, fg: u16, bg: u16) -> c_int;
    fn gfx_text_c(f: *const Font, cx: c_int, y: c_int, s: *const c_char, fg: u16, bg: u16) -> c_int;
}
const fn rgb(r: u16, g: u16, b: u16) -> u16 {
    ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3)
}
const RED: u16 = rgb(255, 69, 58);
const WHITE: u16 = rgb(255, 255, 255);
const GREEN: u16 = rgb(48, 209, 88);
const ORANGE: u16 = rgb(255, 159, 10);
macro_rules! z {
    ($s:expr) => {
        concat!($s, "\0").as_ptr().cast::<c_char>()
    };
}
fn pal(i: usize) -> u16 {
    unsafe { gfx_pal[i] }
}

unsafe fn draw_part(full: bool) {
    unsafe {
        let mut t = [0 as c_char; 80];
        let mut line = [0 as c_char; 40];
        let mut name = [0 as c_char; 24];
        let (mut hz, mut rx, mut scanning) = (0u32, 0 as c_int, 0 as c_int);
        mod_scan_info(line.as_mut_ptr(), name.as_mut_ptr(), &mut hz, &mut rx, &mut scanning);
        if full {
            mod_title(z!("Scan"));
            gfx_round(83, 58, 54, 54, 14, RED, pal(0));
            mod_icon_scan(95, 70, WHITE, RED);
            gfx_text_c(mod_tiny, SAFE_W / 2, 270, z!("OK: start / stop   Up Dn: next"), pal(5), pal(0));
            gfx_text_c(mod_tiny, SAFE_W / 2, 286, z!("Home: # scan, * skips a channel"), pal(5), pal(0));
        }
        gfx_round(CARD_X, 124, CARD_W, 130, 14, pal(1), pal(0));
        gfx_text(mod_small, 16, 132, line.as_ptr(), pal(5), pal(1));
        gfx_text(mod_med, 16, 156, name.as_ptr(), pal(4), pal(1));
        mod_put_freq(t.as_mut_ptr(), hz, 4);
        gfx_text(mod_big, 16, 182, t.as_ptr(), if rx != 0 { GREEN } else { pal(4) }, pal(1));
        let s = if scanning != 0 {
            if rx != 0 { z!("Stopped on a signal") } else { z!("Scanning...") }
        } else {
            z!("Not scanning")
        };
        mod_put_s(t.as_mut_ptr(), s);
        gfx_text(mod_small, 16, 222, t.as_ptr(), if scanning != 0 { if rx != 0 { GREEN } else { ORANGE } } else { pal(5) }, pal(1));
    }
}
extern "C" fn draw(full: c_int) {
    unsafe { draw_part(full != 0) }
}
extern "C" fn key(k: c_int) {
    unsafe {
        let _ = (K_OK, K_UP, K_DOWN);
        mod_scan_key(k);
        draw_part(false);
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
pub static scan_module: Module = Module {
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
