// SPDX-License-Identifier: GPL-3.0-or-later
//! WaveX DM-32: GPS track (Apps > Tools > GPS track) as a whole app in Rust: OK starts and stops the log, * twice clears it. The log itself
//! (track.c, the setting) stays in C (mod_track_*). It is trackapp_app.c's twin (`make TRACKAPP=c`);
//! tests/trackapp_app_test.sh draws both and compares the pictures.
#![no_std]

use core::ffi::{c_char, c_int};

const SAFE_W: c_int = 220;
const CARD_X: c_int = 4;
const CARD_W: c_int = 212;
const fn rgb(r: u8, g: u8, b: u8) -> u16 {
    ((r as u16 & 0xF8) << 8) | ((g as u16 & 0xFC) << 3) | (b as u16 >> 3)
}
const GREEN: u16 = rgb(48, 209, 88);
const ORANGE: u16 = rgb(255, 159, 10);
const K_OK: c_int = 13;
const K_STAR: c_int = 11;

#[repr(C)]
pub struct Font {
    _private: [u8; 0],
}
unsafe extern "C" {
    static gfx_pal: [u16; 9];
    static mod_tiny: *const Font;
    static mod_small: *const Font;
    static mod_med: *const Font;
    fn mod_title(s: *const c_char);
    fn mod_put_s(p: *mut c_char, s: *const c_char) -> *mut c_char;
    fn mod_put_u(p: *mut c_char, v: u32, digits: c_int, pad: c_char) -> *mut c_char;
    fn mod_track_every() -> u32;
    fn mod_track_points() -> u32;
    fn mod_track_here() -> c_int;
    fn mod_track_toggle();
    fn mod_track_clear() -> c_int;
    fn mod_track_fix() -> c_int;
    fn mod_toast_on() -> c_int;
    fn gfx_round(x: c_int, y: c_int, w: c_int, h: c_int, r: c_int, c: u16, bg: u16);
    fn gfx_text(f: *const Font, x: c_int, y: c_int, s: *const c_char, fg: u16, bg: u16) -> c_int;
    fn gfx_text_c(f: *const Font, cx: c_int, y: c_int, s: *const c_char, fg: u16, bg: u16) -> c_int;
}
macro_rules! z {
    ($s:expr) => {
        concat!($s, "\0").as_ptr().cast::<c_char>()
    };
}
fn pal(i: usize) -> u16 {
    unsafe { gfx_pal[i] }
}
static mut TK_T: u32 = 0;
static mut TK_N: u32 = 0;

unsafe fn draw_all() {
    unsafe {
        let mut t = [0u8; 80];
        let tp = t.as_mut_ptr().cast::<c_char>();
        mod_title(z!("GPS track"));
        gfx_round(CARD_X, 56, CARD_W, 150, 14, pal(1), pal(0));
        let ev = mod_track_every();
        let mut p = mod_put_s(tp, if ev != 0 { z!("Logging every ") } else { z!("Not logging") });
        if ev != 0 {
            if ev >= 60 {
                p = mod_put_u(p, ev / 60, 1, b' ' as c_char);
                mod_put_s(p, z!(" min"));
            } else {
                p = mod_put_u(p, ev, 1, b' ' as c_char);
                mod_put_s(p, z!(" s"));
            }
        }
        gfx_text(mod_small, 16, 66, tp, if ev != 0 { GREEN } else { pal(5) }, pal(1));
        p = mod_put_u(tp, mod_track_points(), 1, b' ' as c_char);
        mod_put_s(p, z!(" points saved"));
        gfx_text(mod_med, 16, 96, tp, pal(4), pal(1));
        let fix = mod_track_fix() != 0;
        gfx_text(mod_small, 16, 130, if fix { z!("GPS: fix") } else { z!("GPS: no fix yet") }, if fix { GREEN } else { ORANGE }, pal(1));
        gfx_text(mod_tiny, 16, 160, z!("GPX file: on the cable, at"), pal(5), pal(1));
        gfx_text(mod_tiny, 16, 178, z!("wavexradio.com/dm32 > Track"), pal(5), pal(1));
        gfx_text_c(mod_tiny, SAFE_W / 2, 262, z!("OK: start / stop   * twice: clear"), pal(5), pal(0));
        gfx_text_c(mod_tiny, SAFE_W / 2, 278, z!("Settings > Scan & more: how often"), pal(5), pal(0));
    }
}
extern "C" fn draw(_full: c_int) {
    unsafe { draw_all() }
}
extern "C" fn key(k: c_int) {
    unsafe {
        if k == K_OK {
            mod_track_toggle();
            draw_all();
        } else if k == K_STAR && mod_track_clear() != 0 {
            draw_all();
        }
    }
}
extern "C" fn tick(ms: u32) {
    unsafe {
        if mod_track_here() == 0 || mod_toast_on() != 0 {
            return;
        }
        let t = *(&raw const TK_T) + ms;
        *(&raw mut TK_T) = t;
        if t < 1000 {
            return;
        }
        *(&raw mut TK_T) = 0;
        let n = mod_track_points();
        if n != *(&raw const TK_N) {
            *(&raw mut TK_N) = n;
            draw_all();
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
pub static trackapp_module: Module = Module {
    open: None,
    draw: Some(draw),
    key: Some(key),
    back: None,
    action: None,
    tick: Some(tick),
    key_raw: None,
    key_first: None,
    ptt: None,
    tx_begin: None,
    tx_end: None,
};
