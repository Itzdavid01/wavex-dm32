// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
//! WaveX DM-32: Morse (Tools > Morse) and its second page, the CW beacon, as a whole app in Rust. Page 1: type a message; OK plays it here (practice), #
//! sends it on the air (FM, a 700 Hz tone); * a practice group. Page 2 (Down): the CW beacon, the fox for hunts and ARTS (cwb.inc). The texts, the keys'
//! work, the keying and the timers are the firmware's (mod_mo_get, mod_morse_key); this is the screen. morse_app.c is the twin (`make MORSE=c`);
//! tests/morse_app_test.sh draws both and compares the pictures.
#![no_std]

use core::ffi::{c_char, c_int};

const SAFE_W: c_int = 220;
const CARD_X: c_int = 4;
const CARD_W: c_int = 212;

const fn rgb(r: u16, g: u16, b: u16) -> u16 {
    ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3)
}
const GREEN: u16 = rgb(48, 209, 88);
const ORANGE: u16 = rgb(255, 159, 10);
const YELLOW: u16 = rgb(255, 214, 10);

#[repr(C)]
pub struct Font {
    _private: [u8; 0],
}
/// mod.h's mod_mo_t, field for field
#[repr(C)]
pub struct Mo {
    page: i32,
    wpm: i32,
    n: i32,
    show: i32,
    row: i32,
    mode: i32,
    fox: i32,
    arts: i32,
    arts_in: i32,
    arts_dcs: i32,
    note_on: i32,
    txt: [u8; 33],
    quiz: [u8; 8],
    code: [u8; 8],
    val: [[u8; 24]; 5],
    msg: [u8; 72],
    dcs: [u8; 40],
    status: [u8; 40],
    note: [u8; 40],
}
unsafe extern "C" {
    static gfx_pal: [u16; 9];
    static mod_tiny: *const Font;
    static mod_small: *const Font;
    static mod_med: *const Font;
    static mod_big: *const Font;
    fn mod_app_title(s: *const c_char);
    fn mod_put_s(p: *mut u8, s: *const c_char) -> *mut u8;
    fn mod_put_u(p: *mut u8, v: u32, digits: c_int, pad: c_char) -> *mut u8;
    fn mod_text_fit(f: *const Font, x: c_int, y: c_int, s: *const c_char, fg: u16, bg: u16, right: c_int) -> c_int;
    fn mod_mo_get(r: *mut Mo);
    fn mod_morse_key(k: c_int);
    fn gfx_fill(x: c_int, y: c_int, w: c_int, h: c_int, c: u16);
    fn gfx_round(x: c_int, y: c_int, w: c_int, h: c_int, r: c_int, c: u16, bg: u16);
    fn gfx_text(f: *const Font, x: c_int, y: c_int, s: *const c_char, fg: u16, bg: u16) -> c_int;
    fn gfx_text_r(f: *const Font, rx: c_int, y: c_int, s: *const c_char, fg: u16, bg: u16) -> c_int;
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
/// text on a row: its own colour on the selected bar when the theme has one (gfx.h's SEL_TX)
fn sel_tx(c: u16, sel: bool) -> u16 {
    if sel && pal(7) != pal(4) { pal(7) } else { c }
}
fn cp(a: &[u8]) -> *const c_char {
    a.as_ptr().cast()
}
fn strlen(a: &[u8]) -> usize {
    let mut n = 0usize;
    while n < a.len() && a[n] != 0 {
        n += 1;
    }
    n
}

static mut MO: core::mem::MaybeUninit<Mo> = core::mem::MaybeUninit::uninit();

unsafe fn page1(r: &Mo, full: bool) {
    unsafe {
        let mut t = [0u8; 40];
        if full {
            mod_app_title(z!("Morse"));
            gfx_text_c(mod_tiny, SAFE_W / 2, 286, z!("*: practice   Down: beacon and fox"), pal(5), pal(0));
            gfx_text_c(mod_tiny, SAFE_W / 2, 254, z!("OK: play here   #: send on air"), pal(5), pal(0));
            gfx_text_c(mod_tiny, SAFE_W / 2, 270, z!("P1 P2: speed   Back: delete"), pal(5), pal(0));
        }
        gfx_round(CARD_X, 52, CARD_W, 190, 14, pal(1), pal(0));
        let p = mod_put_u(t.as_mut_ptr(), r.wpm as u32, 1, b' ' as c_char);
        mod_put_s(p, z!(" words a minute"));
        gfx_text_c(mod_small, SAFE_W / 2, 60, cp(&t), pal(5), pal(1));
        if r.n != 0 {
            mod_text_fit(mod_med, 16, 92, cp(&r.txt), pal(4), pal(1), 206);
        } else {
            mod_text_fit(mod_med, 16, 92, z!("Type a message"), pal(5), pal(1), 206);
        }
        if r.code[0] != 0 {
            gfx_text_c(mod_big, SAFE_W / 2, 130, cp(&r.code), YELLOW, pal(1));
        }
        if r.quiz[0] != 0 {
            if r.show != 0 {
                gfx_text_c(mod_med, SAFE_W / 2, 196, cp(&r.quiz), GREEN, pal(1));
            } else {
                gfx_text_c(mod_med, SAFE_W / 2, 196, z!("? ? ? ? ?"), pal(5), pal(1));
            }
        }
    }
}
unsafe fn page2(r: &Mo, full: bool) {
    unsafe {
        let lab = [z!("Mode"), z!("Every"), z!("Text"), z!("Speed"), z!("Dashes")];
        if full {
            mod_app_title(z!("CW beacon"));
            gfx_round(CARD_X, 52, CARD_W, 104, 14, pal(1), pal(0));
            gfx_round(CARD_X, 162, CARD_W, 84, 14, pal(1), pal(0));
            gfx_text_c(mod_tiny, SAFE_W / 2, 254, z!("Up Dn: row   OK P1 P2: change"), pal(5), pal(0));
            gfx_text_c(mod_tiny, SAFE_W / 2, 270, z!("#: send now   any key stops it"), pal(5), pal(0));
        }
        for i in 0..5usize {
            let y: c_int = 56 + (i as c_int) * 19;
            let sel = i as i32 == r.row;
            let bg = if sel { if pal(7) != pal(4) { pal(6) } else { pal(2) } } else { pal(1) };
            gfx_fill(12, y, 198, 19, bg);
            gfx_text(mod_small, 16, y, if i == 1 && r.fox != 0 { z!("Fox") } else { lab[i] }, sel_tx(pal(5), sel), bg);
            gfx_text_r(mod_small, 204, y, cp(&r.val[i]), sel_tx(if i == 0 && r.mode != 0 { GREEN } else { pal(4) }, sel), bg);
        }
        gfx_fill(12, 166, 198, 76, pal(1));
        if r.arts != 0 {
            gfx_text(mod_med, 16, 170, if r.arts_in != 0 { z!("IN RANGE") } else { z!("OUT OF RANGE") }, if r.arts_in != 0 { GREEN } else { ORANGE }, pal(1));
            if r.arts_dcs != 0 {
                gfx_text(mod_small, 16, 204, cp(&r.dcs), pal(4), pal(1));
            } else {
                gfx_text(mod_small, 16, 204, z!("Set a DCS code first"), ORANGE, pal(1));
            }
            if r.note[0] != 0 && r.arts_dcs != 0 {
                gfx_text(mod_tiny, 16, 226, cp(&r.note), ORANGE, pal(1));
            }
            return;
        }
        // on two lines, broken at a space
        let mut t = [0u8; 72];
        let n = strlen(&r.msg);
        let mut k = 0usize;
        while k <= n {
            t[k] = r.msg[k];
            k += 1;
        }
        let mut cut = n;
        if n > 21 {
            cut = 21;
            while cut > 8 && t[cut] != b' ' {
                cut -= 1;
            }
        }
        let c = t[cut];
        t[cut] = 0;
        gfx_text(mod_small, 16, 168, cp(&t), YELLOW, pal(1));
        t[cut] = c;
        if cut < n {
            let off = cut + if c == b' ' { 1 } else { 0 };
            mod_text_fit(mod_small, 16, 186, t.as_ptr().add(off).cast::<c_char>(), YELLOW, pal(1), 206);
        }
        gfx_text(mod_small, 16, 208, cp(&r.status), if r.mode != 0 { pal(4) } else { pal(5) }, pal(1));
        if r.note[0] != 0 && r.mode != 0 {
            gfx_text(mod_tiny, 16, 228, cp(&r.note), pal(5), pal(1));
        }
    }
}
extern "C" fn morse_draw(full: c_int) {
    unsafe {
        let r = &mut *(&raw mut MO).cast::<Mo>();
        mod_mo_get(r);
        if r.page != 0 {
            page2(r, full != 0);
        } else {
            page1(r, full != 0);
        }
    }
}
extern "C" fn morse_key(k: c_int) {
    unsafe { mod_morse_key(k) }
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
pub static morse_module: Module = Module {
    open: None,
    draw: Some(morse_draw),
    key: Some(morse_key),
    back: None,
    action: None,
    tick: None,
    key_raw: None,
    key_first: None,
    ptt: None,
    tx_begin: None,
    tx_end: None,
};
