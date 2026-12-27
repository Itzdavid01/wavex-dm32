// SPDX-License-Identifier: GPL-3.0-or-later
//! WaveX DM-32: the Network page (Tools > Network) as a whole app in Rust, its screen included: the radio as a tiny IP host on the
//! cable (net.h). OK sets Cable port to Network. It is net_app.c's twin (`make NET=c`); tests/net_test.sh draws both and compares
//! the pictures. No range slices in this file (they pull in core's panic functions, which the build leaves out). `unsafe` is only at
//! the border with C. A panic is one trap instruction (rust.mk).
#![no_std]

use core::ffi::{c_char, c_int};

const CARD_X: c_int = 4;
const CARD_W: c_int = 212;
const SAFE_W: c_int = 220;
const K_OK: c_int = 13; // ui.h's K_OK (tests/net_test.sh compares it)

struct Page {
    seen: u32,
    was: c_int,
}

mod sys {
    use super::*;
    #[repr(C)]
    pub struct Font {
        _private: [u8; 0],
    }
    unsafe extern "C" {
        pub static gfx_pal: [u16; 9];
        pub static mod_tiny: *const Font;
        pub static mod_small: *const Font;
        pub static mod_med: *const Font;
        pub fn mod_title(s: *const c_char);
        pub fn mod_app_open(m: *const super::Module) -> c_int;
        pub fn mod_net_on() -> c_int;
        pub fn mod_net_up() -> c_int;
        pub fn mod_net_hits() -> u32;
        pub fn mod_net_enable();
        pub fn mod_toast_on() -> c_int;
        pub fn ui_toast(s: *const c_char);
        pub fn mod_put_s(p: *mut c_char, s: *const c_char) -> *mut c_char;
        pub fn mod_put_u(p: *mut c_char, v: u32, digits: c_int, pad: c_char) -> *mut c_char;
        pub fn gfx_round(x: c_int, y: c_int, w: c_int, h: c_int, r: c_int, c: u16, bg: u16);
        pub fn gfx_text(f: *const Font, x: c_int, y: c_int, s: *const c_char, fg: u16, bg: u16) -> c_int;
        pub fn gfx_text_c(f: *const Font, cx: c_int, y: c_int, s: *const c_char, fg: u16, bg: u16) -> c_int;
    }
}
use sys::*;

const GREEN: u16 = rgb(48, 209, 88);
const ORANGE: u16 = rgb(255, 159, 10);
const fn rgb(r: u16, g: u16, b: u16) -> u16 {
    ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3)
}
macro_rules! z {
    ($s:expr) => {
        concat!($s, "\0").as_ptr().cast::<c_char>()
    };
}

impl Page {
    const fn new() -> Page {
        Page { seen: 0xFFFF_FFFF, was: -1 }
    }
    fn draw(&mut self, full: bool) {
        let pal = unsafe { gfx_pal };
        let (bg, card, text, dim) = (pal[0], pal[1], pal[4], pal[5]);
        unsafe {
            if full {
                mod_title(z!("Network"));
                gfx_round(CARD_X, 160, CARD_W, 98, 14, card, bg);
                gfx_text(mod_tiny, 14, 166, z!("ON THE COMPUTER"), dim, card);
                gfx_text(mod_tiny, 14, 184, z!("pppd <port> 115200 noauth local"), text, card);
                gfx_text(mod_tiny, 14, 200, z!("Browser: http://10.73.0.1"), text, card);
                gfx_text(mod_tiny, 14, 216, z!("Hamlib: NET rigctl 10.73.0.1:4532"), text, card);
                gfx_text(mod_tiny, 14, 232, z!("Full guide: the WaveX install page"), dim, card);
                gfx_text_c(mod_tiny, SAFE_W / 2, 268, z!("OK: Cable port to Network"), dim, bg);
            }
            let on = mod_net_on() != 0;
            let up = on && mod_net_up() != 0;
            gfx_round(CARD_X, 52, CARD_W, 98, 14, card, bg);
            gfx_text(mod_tiny, 14, 58, z!("LINK"), dim, card);
            let (label, c) = if !on {
                (z!("Cable: not Network"), dim)
            } else if up {
                (z!("Connected"), GREEN)
            } else {
                (z!("Waiting for PC"), ORANGE)
            };
            gfx_text(mod_med, 14, 74, label, c, card);
            let mut t = [0u8; 80];
            let tp: *mut c_char = t.as_mut_ptr().cast();
            let p = mod_put_s(tp, z!("Radio 10.73.0.1   "));
            mod_put_s(p, if up { z!("PC .2") } else { z!("") });
            gfx_text(mod_small, 14, 102, tp, text, card);
            let p = mod_put_s(tp, z!("Requests "));
            mod_put_u(p, mod_net_hits(), 1, b' ' as c_char);
            gfx_text(mod_small, 14, 124, tp, dim, card);
            self.seen = mod_net_hits();
            self.was = up as c_int;
        }
    }
}

struct Cell(core::cell::UnsafeCell<Page>);
// SAFETY: the firmware's one thread (the main loop) is the only caller, and not from an interrupt
unsafe impl Sync for Cell {}
static STATE: Cell = Cell(core::cell::UnsafeCell::new(Page::new()));

fn with<R>(f: impl FnOnce(&mut Page) -> R) -> R {
    // SAFETY: see Cell
    unsafe { f(&mut *STATE.0.get()) }
}

extern "C" fn draw(full: c_int) {
    with(|p| p.draw(full != 0));
}
extern "C" fn key(k: c_int) {
    unsafe {
        if k == K_OK && mod_net_on() == 0 {
            mod_net_enable();
            ui_toast(z!("Cable port: Network"));
            with(|p| p.draw(false));
        }
    }
}
/// redrawn when the requests or the link change
extern "C" fn tick(_ms: u32) {
    unsafe {
        if mod_app_open(&net_module) != 0 && mod_toast_on() == 0 {
            let up = (mod_net_on() != 0 && mod_net_up() != 0) as c_int;
            let (seen, was) = with(|p| (p.seen, p.was));
            if mod_net_hits() != seen || up != was {
                with(|p| p.draw(false));
            }
        }
    }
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
pub static net_module: Module = Module {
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
