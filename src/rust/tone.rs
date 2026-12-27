// SPDX-License-Identifier: GPL-3.0-or-later
//! WaveX DM-32: Tone (Apps > Tools > Tone) as a whole app in Rust: which CTCSS tone or DCS code the other station sends; OK keeps it, * again,
//! # reads DCS the other way up. The detector (tonefind.c) stays in C; this is the screen, the signal bar and the look every 250 ms.
//! It is tone_app.c's twin (`make TONE=c`); tests/tone_app_test.sh draws both and compares the pictures.
#![no_std]

use core::ffi::{c_char, c_int};

const SAFE_W: c_int = 220;
const CARD_X: c_int = 4;
const CARD_W: c_int = 212;
const K_STAR: c_int = 11;
const K_HASH: c_int = 12;
const K_OK: c_int = 13;

#[repr(C)]
pub struct Font {
    _private: [u8; 0],
}
unsafe extern "C" {
    static gfx_pal: [u16; 9];
    static mod_tiny: *const Font;
    static mod_small: *const Font;
    static mod_big: *const Font;
    fn mod_title(s: *const c_char);
    fn mod_put_s(p: *mut c_char, s: *const c_char) -> *mut c_char;
    fn mod_put_freq(p: *mut c_char, hz: u32, decimals: c_int) -> *mut c_char;
    fn mod_put_fix(p: *mut c_char, v: i32, decimals: c_int) -> *mut c_char;
    fn mod_hz() -> u32;
    fn mod_level() -> c_int;
    fn mod_tone_start();
    fn mod_tone_found(t: *mut c_char, windows: *mut c_int) -> c_int;
    fn mod_tone_here() -> c_int;
    fn mod_tone_ok();
    fn mod_tone_again();
    fn mod_tone_swap();
    fn gfx_round(x: c_int, y: c_int, w: c_int, h: c_int, r: c_int, c: u16, bg: u16);
    fn gfx_fill(x: c_int, y: c_int, w: c_int, h: c_int, c: u16);
    fn gfx_text_c(f: *const Font, cx: c_int, y: c_int, s: *const c_char, fg: u16, bg: u16) -> c_int;
}
const fn rgb(r: u16, g: u16, b: u16) -> u16 {
    ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3)
}
const GREEN: u16 = rgb(48, 209, 88);
const ORANGE: u16 = rgb(255, 159, 10);
const CYAN: u16 = rgb(46, 183, 255);
macro_rules! z {
    ($s:expr) => {
        concat!($s, "\0").as_ptr().cast::<c_char>()
    };
}
fn pal(i: usize) -> u16 {
    unsafe { gfx_pal[i] }
}
static mut TS_MS: c_int = 0;
static mut TS_DBM: c_int = -160;
static mut SHOWN: u8 = 0;
static mut SHOWN_W: u16 = 0;

unsafe fn draw_part(full: bool) {
    unsafe {
        let mut t = [0 as c_char; 80];
        let dbm = *(&raw const TS_DBM);
        if full {
            mod_title(z!("Tone"));
            gfx_round(CARD_X, 52, CARD_W, 150, 14, pal(1), pal(0));
            gfx_text_c(mod_tiny, SAFE_W / 2, 222, z!("OK: keep (receive and transmit)"), pal(5), pal(0));
            gfx_text_c(mod_tiny, SAFE_W / 2, 238, z!("Back: leave it   *: again"), pal(5), pal(0));
            gfx_text_c(mod_tiny, SAFE_W / 2, 254, z!("#: DCS the other way up"), pal(5), pal(0));
            gfx_text_c(mod_tiny, SAFE_W / 2, 286, z!("Nothing is heard while it listens"), pal(5), pal(0));
        }
        gfx_fill(12, 56, 198, 142, pal(1));
        let p = mod_put_freq(t.as_mut_ptr(), mod_hz(), 4);
        mod_put_s(p, z!(" MHz"));
        gfx_text_c(mod_small, SAFE_W / 2, 60, t.as_ptr(), pal(5), pal(1));
        let mut windows: c_int = 0;
        let kind = mod_tone_found(t.as_mut_ptr(), &mut windows);
        if kind == 1 {
            gfx_text_c(mod_small, SAFE_W / 2, 92, z!("CTCSS found"), GREEN, pal(1));
            gfx_text_c(mod_big, SAFE_W / 2, 116, t.as_ptr(), pal(4), pal(1));
        } else if kind == 2 {
            gfx_text_c(mod_small, SAFE_W / 2, 92, z!("DCS found"), GREEN, pal(1));
            gfx_text_c(mod_big, SAFE_W / 2, 116, t.as_ptr(), pal(4), pal(1));
        } else if dbm < -112 {
            gfx_text_c(mod_small, SAFE_W / 2, 110, z!("Waiting for a signal"), pal(5), pal(1));
        } else {
            gfx_text_c(mod_small, SAFE_W / 2, 92, z!("Listening"), ORANGE, pal(1));
            gfx_text_c(mod_small, SAFE_W / 2, 120, if windows >= 3 { z!("No tone or code so far") } else { z!("Have them talk") }, pal(5), pal(1));
        }
        // the signal, as a bar from -125 to -65 dBm
        let mut w = (dbm + 125) * 3;
        if w < 0 {
            w = 0;
        }
        if w > 180 {
            w = 180;
        }
        gfx_fill(20, 168, 180, 5, pal(2));
        gfx_fill(20, 168, w, 5, if kind != 0 { GREEN } else { CYAN });
        let p = mod_put_fix(t.as_mut_ptr(), dbm, 0);
        mod_put_s(p, z!(" dBm"));
        gfx_text_c(mod_tiny, SAFE_W / 2, 178, t.as_ptr(), pal(5), pal(1));
    }
}
extern "C" fn open() {
    unsafe {
        mod_tone_start();
        *(&raw mut TS_MS) = 0;
        *(&raw mut TS_DBM) = -160;
    }
}
extern "C" fn draw(_full: c_int) {
    unsafe { draw_part(_full != 0) }
}
extern "C" fn tick(ms: u32) {
    unsafe {
        if mod_tone_here() == 0 {
            return;
        }
        let acc = *(&raw const TS_MS) + ms as c_int;
        *(&raw mut TS_MS) = acc;
        if acc < 250 {
            return;
        }
        *(&raw mut TS_MS) = 0;
        let mut t = [0 as c_char; 16];
        let mut w: c_int = 0;
        let d = mod_level();
        let kind = mod_tone_found(t.as_mut_ptr(), &mut w);
        if d != *(&raw const TS_DBM) || kind as u8 != *(&raw const SHOWN) || w as u16 != *(&raw const SHOWN_W) {
            *(&raw mut TS_DBM) = d;
            *(&raw mut SHOWN) = kind as u8;
            *(&raw mut SHOWN_W) = w as u16;
            draw_part(false);
        }
    }
}
extern "C" fn key(k: c_int) {
    unsafe {
        if k == K_OK {
            mod_tone_ok();
            return;
        }
        if k == K_STAR {
            mod_tone_again();
        } else if k == K_HASH {
            mod_tone_swap();
        } else {
            return;
        }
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
pub static tone_module: Module = Module {
    open: Some(open),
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
