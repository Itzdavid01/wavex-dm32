// SPDX-License-Identifier: GPL-3.0-or-later
//! WaveX DM-32: Find (Apps > Tools > Find channel) as a whole app in Rust: type part of a name (letters on 2-9), every zone is searched,
//! OK listens. The search itself stays in C (mod_find_*); this is the screen and the keys. find_app.c is its twin (`make FIND=c`);
//! tests/find_app_test.sh draws both and compares the pictures.
#![no_std]

use core::ffi::{c_char, c_int};

const SAFE_W: c_int = 220;
const CARD_X: c_int = 4;
const CARD_W: c_int = 212;
const LIST_Y: c_int = 52;
const K_0: c_int = 1;
const K_9: c_int = 10;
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
    fn mod_title(s: *const c_char);
    fn mod_fit_line(small: c_int, s: *mut c_char, w: c_int) -> c_int;
    fn mod_list_h() -> c_int;
    fn mod_list_sel() -> c_int;
    fn mod_list_top() -> c_int;
    fn mod_list_set_sel(i: c_int);
    fn mod_list_set_top(t: c_int);
    fn mod_find_open();
    fn mod_find_query() -> *const c_char;
    fn mod_find_n() -> c_int;
    fn mod_find_row(i: c_int, a: *mut c_char, b: *mut c_char);
    fn mod_find_type(k: c_int);
    fn mod_find_listen(i: c_int);
    fn mod_find_back() -> c_int;
    fn gfx_round(x: c_int, y: c_int, w: c_int, h: c_int, r: c_int, c: u16, bg: u16);
    fn gfx_fill(x: c_int, y: c_int, w: c_int, h: c_int, c: u16);
    fn gfx_text(f: *const Font, x: c_int, y: c_int, s: *const c_char, fg: u16, bg: u16) -> c_int;
    fn gfx_text_r(f: *const Font, x: c_int, y: c_int, s: *const c_char, fg: u16, bg: u16) -> c_int;
    fn gfx_text_c(f: *const Font, cx: c_int, y: c_int, s: *const c_char, fg: u16, bg: u16) -> c_int;
    fn gfx_text_w(f: *const Font, s: *const c_char) -> c_int;
}
macro_rules! z {
    ($s:expr) => {
        concat!($s, "\0").as_ptr().cast::<c_char>()
    };
}
fn pal(i: usize) -> u16 {
    unsafe { gfx_pal[i] }
}
extern "C" fn open() {
    unsafe { mod_find_open() }
}
unsafe fn draw_all() {
    unsafe {
        mod_title(z!("Find"));
        gfx_round(CARD_X, LIST_Y - 6, CARD_W, 30, 10, pal(1), pal(0));
        gfx_fill(16, LIST_Y, 190, 18, pal(1));
        let q = mod_find_query();
        let has = *q != 0;
        gfx_text(mod_small, 16, LIST_Y, if has { q } else { z!("Type a name: keys 2-9") }, if has { pal(4) } else { pal(5) }, pal(1));
        gfx_fill(0, LIST_Y + 30, SAFE_W, mod_list_h(), pal(0));
        let n = mod_find_n();
        let top = mod_list_top();
        let sel = mod_list_sel();
        let rows = if n - top < 4 { n - top } else { 4 };
        let mut r = 0;
        while r < rows {
            let i = top + r;
            let y = LIST_Y + 32 + r * 40;
            let s = i == sel;
            let mut a = [0u8; 64];
            let mut b = [0u8; 64];
            mod_find_row(i, a.as_mut_ptr().cast(), b.as_mut_ptr().cast());
            mod_fit_line(1, a.as_mut_ptr().cast(), 204 - gfx_text_w(mod_small, b.as_ptr().cast()) - 8 - 16);
            let bg = if s { pal(6) } else { pal(1) };
            gfx_round(6, y, 208, 38, 10, bg, pal(0));
            gfx_text(mod_small, 16, y + 10, a.as_ptr().cast(), if s { pal(7) } else { pal(4) }, bg);
            gfx_text_r(mod_small, 204, y + 10, b.as_ptr().cast(), if s { pal(7) } else { pal(5) }, bg);
            r += 1;
        }
        if has && n == 0 {
            gfx_text_c(mod_small, SAFE_W / 2, LIST_Y + 60, z!("Nothing found"), pal(5), pal(0));
        }
        gfx_text_c(mod_tiny, SAFE_W / 2, 276, z!("OK: listen   Up Dn: pick   Back: delete"), pal(5), pal(0));
    }
}
extern "C" fn draw(_full: c_int) {
    unsafe { draw_all() }
}
extern "C" fn key(k: c_int) {
    unsafe {
        if k >= K_0 && k <= K_9 {
            mod_find_type(k);
            draw_all();
            return;
        }
        let n = mod_find_n();
        if k == K_OK && n != 0 {
            mod_find_listen(mod_list_sel());
            return;
        }
        if (k == K_UP || k == K_DOWN) && n != 0 {
            let mut i = mod_list_sel() + if k == K_DOWN { 1 } else { n - 1 };
            if i >= n {
                i -= n;
            }
            let mut top = mod_list_top();
            mod_list_set_sel(i);
            if i < top {
                top = i;
            }
            if i >= top + 4 {
                top = i - 3;
            }
            mod_list_set_top(top);
            draw_all();
        }
    }
}
extern "C" fn back() -> c_int {
    unsafe {
        if mod_find_back() == 0 {
            return 0;
        }
        draw_all();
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
pub static find_module: Module = Module {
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
