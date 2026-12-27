// SPDX-License-Identifier: GPL-3.0-or-later
//! WaveX DM-32: Repeaters (Apps > Repeaters) as a whole app in Rust: nearest first (GPS), OK listens with the offset and tone set.
//! It is repeaters_app.c's twin (`make REPEATERS=c`); tests/repeaters_test.sh draws both and compares the pictures.
#![no_std]

use core::ffi::{c_char, c_int};

const SAFE_W: c_int = 220;
const CARD_X: c_int = 4;
const CARD_W: c_int = 212;
const K_OK: c_int = 13;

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
    static mod_med: *const Font;
    fn mod_rpt_open();
    fn mod_rpt_detail(i: c_int, t: *mut c_char) -> c_int;
    fn mod_rpt_listen(i: c_int);
    fn mod_list_draw(title: *const c_char, hint: *const c_char);
    fn mod_list_key(k: c_int) -> c_int;
    fn mod_list_sel() -> c_int;
    fn mod_list_n() -> c_int;
    fn gfx_round(x: c_int, y: c_int, w: c_int, h: c_int, r: c_int, c: u16, bg: u16);
    fn gfx_text_c(f: *const Font, cx: c_int, y: c_int, s: *const c_char, fg: u16, bg: u16) -> c_int;
    fn gfx_text_w(f: *const Font, s: *const c_char) -> c_int;
    fn gfx_text_panel(x: c_int, y: c_int, w: c_int, h: c_int, bg: u16, it: *const Item, n: c_int);
}
const CYAN: u16 = ((46u16 & 0xF8) << 8) | ((183u16 & 0xFC) << 3) | (255u16 >> 3);
macro_rules! z {
    ($s:expr) => {
        concat!($s, "\0").as_ptr().cast::<c_char>()
    };
}
fn pal(i: usize) -> u16 {
    unsafe { gfx_pal[i] }
}

extern "C" fn open() {
    unsafe { mod_rpt_open() }
}
unsafe fn draw_part(full: bool) {
    unsafe {
        if full {
            mod_list_draw(z!("Repeaters"), z!(""));
        }
        let n = mod_list_n();
        if n == 0 {
            gfx_round(CARD_X, 60, CARD_W, 120, 14, pal(1), pal(0));
            gfx_text_c(mod_med, SAFE_W / 2, 78, z!("No repeaters yet"), pal(4), pal(1));
            gfx_text_c(mod_tiny, SAFE_W / 2, 110, z!("Load the ones for your area"), pal(5), pal(1));
            gfx_text_c(mod_tiny, SAFE_W / 2, 126, z!("from wavexradio.com/dm32"), CYAN, pal(1));
            gfx_text_c(mod_tiny, SAFE_W / 2, 142, z!("(My radio > Repeaters)"), pal(5), pal(1));
        } else {
            let mut t = [0 as c_char; 80];
            let h = mod_rpt_detail(mod_list_sel(), t.as_mut_ptr());
            let hint = if h == 0 {
                z!("Nearest first   OK: listen and talk")
            } else if h == 1 {
                z!("From your last GPS position")
            } else {
                z!("No position yet: listed by area")
            };
            let items = [
                Item { f: mod_tiny, x: (SAFE_W / 2 - gfx_text_w(mod_tiny, t.as_ptr()) / 2) as i16, y: 276, fg: CYAN, s: t.as_ptr() },
                Item { f: mod_tiny, x: (SAFE_W / 2 - gfx_text_w(mod_tiny, hint) / 2) as i16, y: 292, fg: pal(5), s: hint },
            ];
            gfx_text_panel(0, 276, SAFE_W, 34, pal(0), items.as_ptr(), 2);
        }
    }
}
extern "C" fn draw(full: c_int) {
    unsafe { draw_part(full != 0) }
}
extern "C" fn key(k: c_int) {
    unsafe {
        if k == K_OK && mod_list_n() != 0 {
            mod_rpt_listen(mod_list_sel());
            return;
        }
        if mod_list_key(k) != 0 {
            draw_part(false);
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
pub static repeaters_module: Module = Module {
    open: Some(open),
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
