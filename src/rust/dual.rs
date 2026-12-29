// SPDX-License-Identifier: GPL-3.0-or-later
//! WaveX DM-32: Dual watch (Apps > Dual) as a whole app in Rust: the side watched is the home screen's other side; OK on / off, Up Down its
//! channel, P1 P2 its zone. It is dual_app.c's twin (`make DUAL=c`); tests/dual_test.sh draws both and compares the pictures.
#![no_std]

use core::ffi::{c_char, c_int};

const SAFE_W: c_int = 220;
const CARD_X: c_int = 4;
const CARD_W: c_int = 212;

#[repr(C)]
pub struct Font {
    _private: [u8; 0],
}
#[repr(C)]
pub struct Item {
    f: *const Font,
    x: i16,
    y: i16,
    fg: u16,
    s: *const c_char,
}
unsafe extern "C" {
    static gfx_pal: [u16; 9];
    static mod_tiny: *const Font;
    static mod_small: *const Font;
    static mod_med: *const Font;
    fn mod_title(s: *const c_char);
    fn mod_dual_lines(t1: *mut c_char, t2: *mut c_char, t3: *mut c_char, b: *mut c_int, on: *mut c_int);
    fn mod_fit_line(small: c_int, s: *mut c_char, w: c_int) -> c_int;
    fn mod_dual_key(k: c_int);
    fn mod_talk_b() -> c_int;
    fn mod_icon_dual(x: c_int, y: c_int, fg: u16, bg: u16);
    fn gfx_round(x: c_int, y: c_int, w: c_int, h: c_int, r: c_int, c: u16, bg: u16);
    fn gfx_text_c(f: *const Font, cx: c_int, y: c_int, s: *const c_char, fg: u16, bg: u16) -> c_int;
    fn gfx_text_w(f: *const Font, s: *const c_char) -> c_int;
    fn gfx_text_panel(x: c_int, y: c_int, w: c_int, h: c_int, bg: u16, it: *const Item, n: c_int);
    fn gfx_text_box(f: *const Font, x: c_int, y: c_int, w: c_int, h: c_int, tx: c_int, ty: c_int, s: *const c_char, fg: u16, bg: u16);
}
const fn rgb(r: u16, g: u16, b: u16) -> u16 {
    ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3)
}
const WHITE: u16 = rgb(255, 255, 255);
const ORANGE: u16 = rgb(255, 159, 10);
const TEAL: u16 = rgb(64, 200, 224);
const GREEN: u16 = rgb(48, 209, 88);
macro_rules! z {
    ($s:expr) => {
        concat!($s, "\0").as_ptr().cast::<c_char>()
    };
}
fn pal(i: usize) -> u16 {
    unsafe { gfx_pal[i] }
}

// the card and the on / off line, each painted whole (no clear first: no blink)
unsafe fn part() {
    unsafe {
        let mut t1 = [0 as c_char; 80];
        let mut t2 = [0 as c_char; 80];
        let mut t3 = [0 as c_char; 80];
        let (mut b, mut on) = (0 as c_int, 0 as c_int);
        mod_dual_lines(t1.as_mut_ptr(), t2.as_mut_ptr(), t3.as_mut_ptr(), &mut b, &mut on);
        let s1 = mod_fit_line(0, t1.as_mut_ptr(), 184);
        let _ = mod_fit_line(1, t2.as_mut_ptr(), 184);
        let s3 = mod_fit_line(0, t3.as_mut_ptr(), 184);
        let it = [
            Item { f: mod_small, x: 16, y: 122, fg: pal(5), s: if b != 0 { z!("SIDE B  (this side)") } else { z!("SIDE A  (this side)") } },
            Item { f: if s1 != 0 { mod_small } else { mod_med }, x: 16, y: if s1 != 0 { 143 } else { 140 }, fg: pal(4), s: t1.as_ptr() },
            Item { f: mod_small, x: 16, y: 174, fg: TEAL, s: t2.as_ptr() },
            Item { f: if s3 != 0 { mod_small } else { mod_med }, x: 16, y: if s3 != 0 { 195 } else { 192 }, fg: pal(4), s: t3.as_ptr() },
        ];
        gfx_text_panel(CARD_X + 6, 120, CARD_W - 12, 116, pal(1), it.as_ptr(), 4);
        let s = if on != 0 { z!("Dual watch ON") } else { z!("Dual watch off") };
        gfx_text_box(mod_med, 0, 240, SAFE_W, 26, (SAFE_W - gfx_text_w(mod_med, s)) / 2, 2, s, if on != 0 { GREEN } else { pal(5) }, pal(0));
        // #: TX B talks direct, dual watch on or off
        let t = mod_talk_b() != 0;
        let s = if t { z!("Talkaround on B: ON") } else { z!("Talkaround on B: off") };
        gfx_text_box(mod_tiny, 0, 266, SAFE_W, 16, (SAFE_W - gfx_text_w(mod_tiny, s)) / 2, 0, s, if t { ORANGE } else { pal(5) }, pal(0));
    }
}
extern "C" fn draw(_full: c_int) {
    unsafe {
        mod_title(z!("Dual watch"));
        gfx_round(83, 54, 54, 54, 14, ORANGE, pal(0));
        mod_icon_dual(95, 66, WHITE, ORANGE);
        gfx_round(CARD_X, 116, CARD_W, 124, 14, pal(1), pal(0));
        gfx_text_c(mod_tiny, SAFE_W / 2, 284, z!("OK: on / off   #: talkaround on B"), pal(5), pal(0));
        gfx_text_c(mod_tiny, SAFE_W / 2, 298, z!("Up Dn: channel  P1 P2: zone  * home: swap"), pal(5), pal(0));
        part();
    }
}
extern "C" fn key(k: c_int) {
    unsafe {
        mod_dual_key(k);
        part(); // (only what changed: the card and on / off)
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
pub static dual_module: Module = Module {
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
