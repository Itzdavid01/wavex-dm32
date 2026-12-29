// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
//! WaveX DM-32: Reflectors (Tools) in Rust, the screens: talking through a hotspot or a repeater with Pi-Star / MMDVMHost and G4KLX's gateways. The rows, the
//! keys' work, what goes on the air and the gateways' replies are the firmware's (gw.inc); this is the screen: the list (the rows of the mode in use, or the
//! reflectors to pick from), the cards (the module, the letters, a number) and the message when there is nothing to pick. gw_app.c is the twin (`make GW=c`);
//! tests/gw_app_test.sh draws both and compares the pictures.
#![no_std]

use core::ffi::{c_char, c_int};

const SAFE_W: c_int = 220;
const CARD_X: c_int = 4;
const CARD_W: c_int = 212;
const IC_REPEAT: c_int = 13;

const fn rgb(r: u16, g: u16, b: u16) -> u16 {
    ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3)
}
const BLUE: u16 = rgb(10, 132, 255);

#[repr(C)]
pub struct Font {
    _private: [u8; 0],
}
/// mod.h's mod_gw_t, field for field
#[repr(C)]
pub struct Gw {
    kind: i32,
    title: [u8; 40],
    hint: [u8; 56],
    app: [u8; 24],
    label: [u8; 32],
    big: [u8; 40],
    l1: [u8; 40],
    l2: [u8; 40],
}
unsafe extern "C" {
    static gfx_pal: [u16; 9];
    static mod_tiny: *const Font;
    static mod_med: *const Font;
    static mod_big: *const Font;
    fn mod_app_title(s: *const c_char);
    fn mod_list_draw(title: *const c_char, hint: *const c_char);
    fn mod_empty_card(y: c_int, icon: c_int, col: u16, l1: *const c_char, l2: *const c_char, l3: *const c_char);
    fn mod_gw_get(r: *mut Gw);
    fn gfx_round(x: c_int, y: c_int, w: c_int, h: c_int, r: c_int, c: u16, bg: u16);
    fn gfx_text(f: *const Font, x: c_int, y: c_int, s: *const c_char, fg: u16, bg: u16) -> c_int;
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

static mut GW: core::mem::MaybeUninit<Gw> = core::mem::MaybeUninit::uninit();

unsafe fn gw_card(r: &Gw) {
    unsafe {
        gfx_round(CARD_X, 70, CARD_W, 96, 14, pal(1), pal(0));
        gfx_text(mod_tiny, 14, 76, cp(&r.label), pal(5), pal(1));
        let f = if gfx_text_w(mod_big, cp(&r.big)) <= CARD_W - 16 { mod_big } else { mod_med };
        gfx_text_c(f, SAFE_W / 2, 104, cp(&r.big), pal(4), pal(1));
        gfx_text_c(mod_tiny, SAFE_W / 2, 262, cp(&r.l1), pal(5), pal(0));
        gfx_text_c(mod_tiny, SAFE_W / 2, 278, cp(&r.l2), pal(5), pal(0));
    }
}
extern "C" fn gw_draw(_full: c_int) {
    unsafe {
        let r = &mut *(&raw mut GW).cast::<Gw>();
        mod_gw_get(r);
        if r.kind == 0 {
            mod_list_draw(cp(&r.title), cp(&r.hint));
            return;
        }
        mod_app_title(cp(&r.app));
        if r.kind == 2 {
            mod_empty_card(52, IC_REPEAT, BLUE, z!("Pick a digital channel"), z!("D-STAR, M17, YSF, P25,"), z!("NXDN or DMR"));
            return;
        }
        gw_card(r);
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
pub static gw_module: Module = Module {
    open: None,
    draw: Some(gw_draw),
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
