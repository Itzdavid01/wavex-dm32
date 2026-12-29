// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
//! WaveX DM-32: picture receive, SSTV and SSDV (Images), as whole apps in Rust. SSTV: the picture (sstv.c) is drawn line by line as it comes, 220 x 176
//! below the title; it isn't kept in RAM, so it stays only while the app is open. Digits type another frequency, OK keeps it, # opens the send page.
//! SSDV: pictures sent in FSK by the APRS LoRa+ tracker (UKHAS SSDV packets), each packet decoded straight to the screen, the last image's packets kept
//! in flash. The receivers, the decoders, the keys' work and the send page are the firmware's (mod_sstv_*, mod_ssdv_*); this is the text round the
//! picture. sstv_app.c is the twin (`make SSTV=c`); tests/sstv_app_test.sh draws both and compares the pictures.
#![no_std]

use core::ffi::{c_char, c_int};

const SAFE_W: c_int = 220;
const SAFE_H: c_int = 310;
const SSTV_Y: c_int = 52;
const SSTV_W: c_int = 220;
const SSTV_H: c_int = 176;
const SV_X: c_int = 0;
const SV_Y: c_int = 48;
const SV_W: c_int = SAFE_W;
const SV_H: c_int = 165;

const fn rgb(r: u16, g: u16, b: u16) -> u16 {
    ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3)
}
const GREEN: u16 = rgb(48, 209, 88);
const CYAN: u16 = rgb(46, 183, 255);
const BLACK: u16 = 0;
const ORANGE: u16 = ((255u16 & 0xF8) << 8) | ((159u16 & 0xFC) << 3) | (10u16 >> 3);

#[repr(C)]
pub struct Font {
    _private: [u8; 0],
}
/// mod.h's mod_sstv_t, field for field
#[repr(C)]
pub struct Sstv {
    sx: i32,
    typing: i32,
    busy: i32,
    status: [u8; 80],
    line2: [u8; 80],
}
/// mod.h's mod_ssdv_t, field for field
#[repr(C)]
pub struct Ssdv {
    on: i32,
    done: i32,
    l1: [u8; 64],
    l2: [u8; 64],
    l3: [u8; 64],
}
unsafe extern "C" {
    static gfx_pal: [u16; 9];
    static mod_tiny: *const Font;
    static mod_small: *const Font;
    static mod_med: *const Font;
    static mod_big: *const Font;
    fn mod_app_title(s: *const c_char);
    fn mod_status_bar();
    fn gfx_text(f: *const Font, x: c_int, y: c_int, s: *const c_char, fg: u16, bg: u16) -> c_int;
    fn gfx_text_w(f: *const Font, s: *const c_char) -> c_int;
    fn gfx_text_r(f: *const Font, rx: c_int, y: c_int, s: *const c_char, fg: u16, bg: u16) -> c_int;
    fn mod_text_fit(f: *const Font, x: c_int, y: c_int, s: *const c_char, fg: u16, bg: u16, right: c_int) -> c_int;
    fn mod_sstv_get(r: *mut Sstv);
    fn mod_sstv_fresh() -> c_int;
    fn mod_sx_get(r: *mut Sx, full: c_int);
    fn mod_sx_preview();
    fn mod_sstv_open();
    fn mod_ssdv_get(r: *mut Ssdv);
    fn mod_ssdv_replay() -> c_int;
    fn mod_ssdv_start();
    fn mod_ssdv_key(k: c_int) -> c_int;
    fn gfx_fill(x: c_int, y: c_int, w: c_int, h: c_int, c: u16);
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

static mut SSTV: core::mem::MaybeUninit<Sstv> = core::mem::MaybeUninit::uninit();
static mut SSDV: core::mem::MaybeUninit<Ssdv> = core::mem::MaybeUninit::uninit();

/// below the picture: the mode and progress, the frequency or the typing
unsafe fn sstv_status(r: &Sstv) {
    unsafe {
        if r.sx != 0 {
            return; // (1.5: the send page has that place)
        }
        gfx_fill(0, SSTV_Y + SSTV_H, SAFE_W, 277 - SSTV_Y - SSTV_H, pal(0));
        if r.typing != 0 {
            gfx_text_c(mod_med, SAFE_W / 2, 236, cp(&r.status), pal(4), pal(0));
            gfx_text_c(mod_tiny, SAFE_W / 2, 262, z!("*: point  OK: keep  Back: erase"), pal(5), pal(0));
            return;
        }
        gfx_text_c(mod_small, SAFE_W / 2, 236, cp(&r.status), if r.busy != 0 { GREEN } else { pal(4) }, pal(0));
        gfx_text_c(mod_tiny, SAFE_W / 2, 262, cp(&r.line2), pal(5), pal(0));
    }
}
/// mod.h's mod_sx_t: the send page (sstvtx.inc keeps the sending itself)
#[repr(C)]
pub struct Sx {
    redo: i32,
    orange: i32,
    name: [u8; 24],
    secs: [u8; 16],
    pic: [u8; 24],
    call: [u8; 10],
    msg: [u8; 48],
}
static mut SX: core::mem::MaybeUninit<Sx> = core::mem::MaybeUninit::uninit();
unsafe fn send_draw(full: bool) {
    unsafe {
        let s = &mut *(&raw mut SX).cast::<Sx>();
        mod_sx_get(s, full as c_int);
        if s.redo != 0 {
            mod_app_title(z!("SSTV send"));
            mod_sx_preview();
        } else {
            gfx_fill(0, 0, SAFE_W, SSTV_Y, pal(0));
            mod_status_bar();
            gfx_text_c(mod_big, SAFE_W / 2, 19, z!("SSTV send"), pal(4), pal(0));
        }
        gfx_fill(0, SSTV_Y + SSTV_H, SAFE_W, SAFE_H - SSTV_Y - SSTV_H, pal(0));
        gfx_text(mod_small, 8, 231, cp(&s.name), pal(4), pal(0));
        gfx_text_r(mod_small, SAFE_W - 8, 231, cp(&s.secs), pal(5), pal(0));
        let x = gfx_text(mod_small, 8, 250, cp(&s.pic), pal(4), pal(0));
        if x + 8 + gfx_text_w(mod_small, cp(&s.call)) <= SAFE_W - 8 {
            gfx_text_r(mod_small, SAFE_W - 8, 250, cp(&s.call), pal(5), pal(0));
        }
        mod_text_fit(mod_tiny, 8, 271, cp(&s.msg), if s.orange != 0 { ORANGE } else { pal(4) }, pal(0), SAFE_W - 8);
        gfx_text_c(mod_tiny, SAFE_W / 2, 289, z!("Up Dn: mode  *: picture  OK #: send"), pal(5), pal(0));
    }
}
extern "C" fn sstv_draw(full: c_int) {
    unsafe {
        if full == 3 || full == 4 {
            send_draw(full == 3);
            return;
        }
        let r = &mut *(&raw mut SSTV).cast::<Sstv>();
        mod_sstv_get(r);
        if full == 2 {
            sstv_status(r);
            return;
        }
        if r.sx != 0 {
            send_draw(false); // 1.5
            return;
        }
        if mod_sstv_fresh() != 0 {
            // on opening: the whole page (the picture area too)
            mod_app_title(z!("SSTV"));
            gfx_fill(0, SSTV_Y, SSTV_W, SSTV_H, BLACK);
            gfx_text_c(mod_small, SAFE_W / 2, SSTV_Y + 70, z!("The picture shows here"), pal(5), BLACK);
            gfx_text_c(mod_tiny, SAFE_W / 2, SSTV_Y + 96, z!("Martin, Scottie, PD, Robot, SC2, B&W"), pal(5), BLACK);
        } else {
            // later (a toast gone): all but the picture
            gfx_fill(0, 0, SAFE_W, SSTV_Y, pal(0));
            mod_status_bar();
            gfx_text_c(mod_big, SAFE_W / 2, 19, z!("SSTV"), pal(4), pal(0));
            gfx_fill(0, 277, SAFE_W, SAFE_H - 277, pal(0));
        }
        gfx_text_c(mod_tiny, SAFE_W / 2, 282, z!("#: send a picture"), pal(5), pal(0)); // 1.5
        sstv_status(r);
    }
}
extern "C" fn sstv_open() {
    unsafe { mod_sstv_open() }
}

unsafe fn sv_info() {
    unsafe {
        let r = &mut *(&raw mut SSDV).cast::<Ssdv>();
        mod_ssdv_get(r);
        gfx_fill(0, SV_Y + SV_H + 2, SAFE_W, 320 - (SV_Y + SV_H + 2), pal(0));
        if r.on != 0 {
            gfx_text_c(mod_small, SAFE_W / 2, SV_Y + SV_H + 6, cp(&r.l1), pal(4), pal(0));
            gfx_text_c(mod_tiny, SAFE_W / 2, SV_Y + SV_H + 28, cp(&r.l2), if r.done != 0 { GREEN } else { pal(5) }, pal(0));
        } else {
            gfx_text_c(mod_small, SAFE_W / 2, SV_Y + SV_H + 6, z!("Listening for SSDV pictures"), pal(5), pal(0));
        }
        gfx_text_c(mod_tiny, SAFE_W / 2, 262, cp(&r.l3), CYAN, pal(0));
        gfx_text_c(mod_tiny, SAFE_W / 2, 280, z!("P1 P2: frequency   *: 4800 / 2400 Bd"), pal(5), pal(0));
        gfx_text_c(mod_tiny, SAFE_W / 2, 296, z!("0: clear the picture"), pal(5), pal(0));
    }
}
unsafe fn sv_whole() {
    unsafe {
        mod_app_title(z!("SSDV"));
        gfx_fill(SV_X, SV_Y, SV_W, SV_H, pal(1));
        if mod_ssdv_replay() == 0 {
            gfx_text_c(mod_small, SV_X + SV_W / 2, SV_Y + SV_H / 2 - 8, z!("No picture yet"), pal(5), pal(1));
        }
        sv_info();
    }
}
extern "C" fn ssdv_draw(full: c_int) {
    unsafe {
        if full == 2 {
            sv_info();
            return;
        }
        mod_ssdv_start();
        sv_whole();
    }
}
extern "C" fn ssdv_key(k: c_int) {
    unsafe {
        let r = mod_ssdv_key(k);
        if r == 1 {
            sv_info();
        } else if r == 2 {
            sv_whole();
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
pub static sstv_module: Module = Module {
    open: Some(sstv_open),
    draw: Some(sstv_draw),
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
#[unsafe(no_mangle)]
pub static ssdv_module: Module = Module {
    open: None,
    draw: Some(ssdv_draw),
    key: Some(ssdv_key),
    back: None,
    action: None,
    tick: None,
    key_raw: None,
    key_first: None,
    ptt: None,
    tx_begin: None,
    tx_end: None,
};
