// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
//! WaveX DM-32: Tools > VOR as a whole app in Rust. The VOR nearest to you (OurAirports) with distance, bearing and whether it is over the radio
//! horizon; OK tunes one (AM, the air band) with the Morse decoder on; its page compares the ident heard with the one expected, draws the expected
//! one in dots and dashes, and gives the radial you are on and the way to it, worked out from the GPS. # sends the compass there (GO TO). The nearest
//! list, the radials and the keys' work are the firmware's (mod_vor_*); this is the screen. vor_app.c is its twin (`make VOR=c`);
//! tests/vor_app_test.sh draws both and compares the pictures.
#![no_std]

use core::ffi::{c_char, c_int};

const SAFE_W: c_int = 220;
const SAFE_H: c_int = 310;
const CARD_X: c_int = 4;
const CARD_W: c_int = 212;
const LIST_Y: c_int = 52;

const fn rgb(r: u16, g: u16, b: u16) -> u16 {
    ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3)
}
const GREEN: u16 = rgb(48, 209, 88);
const ORANGE: u16 = rgb(255, 159, 10);
const CYAN: u16 = rgb(46, 183, 255);

#[repr(C)]
pub struct Font {
    _private: [u8; 0],
}
/// mod.h's mod_vor_t, field for field
#[repr(C)]
pub struct Vor {
    page: i32,
    have: i32,
    pos: i32,
    rx: i32,
    inband: i32,
    far: i32,
    st_col: i32,
    freq: [u8; 24],
    id: [u8; 8],
    dits: [u8; 48],
    heard: [u8; 16],
    st: [u8; 48],
    l1: [u8; 48],
    l2: [u8; 48],
    l3: [u8; 64],
}
unsafe extern "C" {
    static gfx_pal: [u16; 9];
    static mod_tiny: *const Font;
    static mod_small: *const Font;
    static mod_med: *const Font;
    static mod_big: *const Font;
    fn mod_app_title(s: *const c_char);
    fn mod_list_draw(title: *const c_char, hint: *const c_char);
    fn mod_list_h() -> c_int;
    fn mod_vor_get(r: *mut Vor);
    fn mod_vor_plan(full: c_int) -> c_int;
    fn mod_vor_open();
    fn mod_vor_key(k: c_int) -> c_int;
    fn mod_vor_back() -> c_int;
    fn gfx_fill(x: c_int, y: c_int, w: c_int, h: c_int, c: u16);
    fn gfx_round(x: c_int, y: c_int, w: c_int, h: c_int, r: c_int, c: u16, bg: u16);
    fn gfx_text(f: *const Font, x: c_int, y: c_int, s: *const c_char, fg: u16, bg: u16) -> c_int;
    fn gfx_text_r(f: *const Font, rx: c_int, y: c_int, s: *const c_char, fg: u16, bg: u16) -> c_int;
    fn gfx_text_w(f: *const Font, s: *const c_char) -> c_int;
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
fn cp(a: &[u8]) -> *const c_char {
    a.as_ptr().cast()
}

static mut VOR: core::mem::MaybeUninit<Vor> = core::mem::MaybeUninit::uninit();

unsafe fn list_draw() {
    unsafe {
        let y = LIST_Y + mod_list_h() + 4;
        mod_list_draw(z!("VOR"), z!(""));
        gfx_fill(0, y, SAFE_W, SAFE_H - y, pal(0));
        gfx_text_c(mod_tiny, SAFE_W / 2, y + 4, z!("OK: tune it and read its ident"), pal(5), pal(0));
        gfx_text_c(mod_tiny, SAFE_W / 2, y + 20, z!("( ): beyond the radio horizon"), pal(5), pal(0));
    }
}
unsafe fn page_draw(full: bool) {
    unsafe {
        let r = &mut *(&raw mut VOR).cast::<Vor>();
        mod_vor_get(r);
        if full {
            mod_app_title(if r.have != 0 { cp(&r.id) } else { z!("VOR ident") });
            gfx_round(CARD_X, 52, CARD_W, 196, 14, pal(1), pal(0));
            gfx_fill(0, 250, SAFE_W, 60, pal(0));
            if r.have != 0 {
                gfx_text_c(mod_tiny, SAFE_W / 2, 262, z!("Up Dn: next VOR   #: GO TO"), pal(5), pal(0));
                gfx_text_c(mod_tiny, SAFE_W / 2, 278, z!("Back: the list"), pal(5), pal(0));
            } else {
                gfx_text_c(mod_tiny, SAFE_W / 2, 262, z!("Tune 108.00-117.95 MHz on home"), pal(5), pal(0));
                gfx_text_c(mod_tiny, SAFE_W / 2, 278, z!("No position: no list, no ident to expect"), pal(5), pal(0));
            }
        }
        gfx_fill(12, 56, 198, 188, pal(1));
        gfx_text(mod_med, 16, 58, cp(&r.freq), if r.inband != 0 { pal(4) } else { ORANGE }, pal(1));
        if r.inband != 0 {
            if r.rx != 0 {
                gfx_text_r(mod_small, 204, 62, z!("Signal"), GREEN, pal(1));
            } else {
                gfx_text_r(mod_small, 204, 62, z!("No signal"), pal(5), pal(1));
            }
        } else {
            gfx_text(mod_small, 16, 82, z!("Not a VOR frequency"), ORANGE, pal(1));
        }
        if r.have != 0 {
            gfx_text(mod_small, 16, 82, cp(&r.id), ORANGE, pal(1));
            let mut x: c_int = 16 + gfx_text_w(mod_small, cp(&r.id)) + 10;
            let mut i = 0usize;
            while r.dits[i] != 0 {
                let m = r.dits[i];
                i += 1;
                if m == b' ' {
                    x += 8;
                    continue;
                }
                let w: c_int = if m == b'-' { 9 } else { 3 };
                gfx_fill(x, 89, w, 3, ORANGE);
                x += w + 3;
            }
        }
        gfx_text(mod_tiny, 16, 102, z!("HEARD"), pal(5), pal(1));
        gfx_text(mod_big, 16, 116, cp(&r.heard), CYAN, pal(1));
        if r.have != 0 {
            let c = if r.st_col == 1 { GREEN } else if r.st_col == 2 { ORANGE } else { pal(5) };
            gfx_text(mod_small, 16, 150, cp(&r.st), c, pal(1));
        }
        if r.have != 0 && r.pos != 0 {
            gfx_text(mod_small, 16, 174, cp(&r.l1), pal(4), pal(1));
            gfx_text(mod_tiny, 16, 196, cp(&r.l2), pal(5), pal(1));
            gfx_text(mod_tiny, 16, 214, cp(&r.l3), if r.far != 0 { ORANGE } else { pal(5) }, pal(1));
        }
    }
}
extern "C" fn open() {
    unsafe { mod_vor_open() }
}
extern "C" fn draw(full: c_int) {
    unsafe {
        match mod_vor_plan(full) {
            1 => list_draw(),
            2 => page_draw(true),
            3 => page_draw(false),
            _ => {}
        }
    }
}
extern "C" fn key(k: c_int) {
    unsafe {
        if mod_vor_key(k) == 2 {
            page_draw(true);
        }
    }
}
extern "C" fn back() -> c_int {
    unsafe {
        if mod_vor_back() == 0 {
            return 0;
        }
        list_draw();
        1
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
pub static vor_module: Module = Module {
    open: Some(open),
    draw: Some(draw),
    key: Some(key),
    back: Some(back),
    action: None,
    tick: None,
    key_raw: None,
    key_first: None,
    ptt: None,
    tx_begin: None,
    tx_end: None,
};
