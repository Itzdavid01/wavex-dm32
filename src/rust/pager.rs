// SPDX-License-Identifier: GPL-3.0-or-later
//! WaveX DM-32: Pager (Apps > Pager, receive only) as a whole app in Rust: POCSAG and FLEX pages on a pager frequency. 1.2: DAPNET's 439.9875
//! (amateur paging) and the frequency you were on; FLEX (1600 bps) is decoded on all of them: 169.650 is the Dutch P2000. The list of pages, the
//! tuning, the capcode filter and the receiver are the firmware's (mod_pg_*); this is the screen: the list with its two lines (the channel and the
//! filter), and one page read in full. pager_app.c is its twin (`make PAGER=c`); tests/pager_app_test.sh draws both and compares the pictures.
#![no_std]

use core::ffi::{c_char, c_int};

const SAFE_W: c_int = 220;
const CARD_X: c_int = 4;
const CARD_W: c_int = 212;

const fn rgb(r: u16, g: u16, b: u16) -> u16 {
    ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3)
}
const ORANGE: u16 = rgb(255, 159, 10);
const CYAN: u16 = rgb(46, 183, 255);

#[repr(C)]
pub struct Font {
    _private: [u8; 0],
}
#[repr(C)]
pub struct Pg {
    view: i32,
    npages: i32,
    ric: i32,
    numeric: i32,
    baud: i32,
    ric_flex: i32,
    text: [u8; 241],
    line1: [u8; 80],
    line2: [u8; 80],
    line2_orange: i32,
}
unsafe extern "C" {
    static gfx_pal: [u16; 9];
    static mod_tiny: *const Font;
    static mod_small: *const Font;
    static mod_med: *const Font;
    fn mod_title(s: *const c_char);
    fn mod_put_s(p: *mut u8, s: *const c_char) -> *mut u8;
    fn mod_put_u(p: *mut u8, v: u32, digits: c_int, pad: c_char) -> *mut u8;
    fn mod_list_draw(title: *const c_char, hint: *const c_char);
    fn mod_pg_get(r: *mut Pg);
    fn mod_pg_open();
    fn mod_pg_empty();
    fn mod_pg_key(k: c_int) -> c_int;
    fn mod_pg_back() -> c_int;
    fn gfx_round(x: c_int, y: c_int, w: c_int, h: c_int, r: c_int, c: u16, bg: u16);
    fn gfx_text(f: *const Font, x: c_int, y: c_int, s: *const c_char, fg: u16, bg: u16) -> c_int;
    fn gfx_text_w(f: *const Font, s: *const c_char) -> c_int;
    fn gfx_text_c(f: *const Font, cx: c_int, y: c_int, s: *const c_char, fg: u16, bg: u16) -> c_int;
    fn gfx_text_box(f: *const Font, x: c_int, y: c_int, w: c_int, h: c_int, tx: c_int, ty: c_int, s: *const c_char, fg: u16, bg: u16);
}
macro_rules! z {
    ($s:expr) => {
        concat!($s, "\0").as_ptr().cast::<c_char>()
    };
}
fn pal(i: usize) -> u16 {
    unsafe { gfx_pal[i] }
}
const SP: c_char = b' ' as c_char;

unsafe fn line_c(f: *const Font, py: c_int, ph: c_int, ty: c_int, t: *const c_char, fg: u16) {
    unsafe { gfx_text_box(f, 0, py, SAFE_W, ph, (SAFE_W - gfx_text_w(f, t)) / 2, ty - py, t, fg, pal(0)) }
}
unsafe fn lines(r: &Pg) {
    unsafe {
        line_c(mod_tiny, 272, 16, 274, r.line1.as_ptr().cast(), CYAN);
        line_c(mod_tiny, 288, 22, 290, r.line2.as_ptr().cast(), if r.line2_orange != 0 { ORANGE } else { pal(5) });
    }
}
unsafe fn draw_all() {
    unsafe {
        let mut r: Pg = core::mem::zeroed();
        mod_pg_get(&raw mut r);
        if r.view >= 0 {
            let mut tb = [0u8; 96];
            let t = tb.as_mut_ptr();
            let tc = t.cast::<c_char>();
            mod_title(z!("Page"));
            gfx_round(CARD_X, 52, CARD_W, 224, 14, pal(1), pal(0));
            let mut p = mod_put_s(t, z!("RIC "));
            p = mod_put_u(p, r.ric as u32, 1, SP);
            p = mod_put_s(p, if r.numeric != 0 { z!("  numeric  ") } else { z!("  text  ") });
            p = mod_put_u(p, r.baud as u32 * 100 + if r.baud == 5 { 12 } else { 0 }, 1, SP);
            mod_put_s(p, z!(" bd"));
            gfx_text(mod_small, 14, 60, tc, pal(5), pal(1));
            let mut n = 0usize;
            while r.text[n] != 0 {
                n += 1;
            }
            let pitch: c_int = if n <= 40 { 30 } else if n <= 100 { 21 } else { 17 };
            let f = if n <= 40 { mod_med } else if n <= 100 { mod_small } else { mod_tiny };
            let mut s = 0usize;
            let mut y: c_int = 90;
            while r.text[s] != 0 && y + pitch <= 274 {
                let mut k = 0usize;
                let mut sp = 0usize;
                while r.text[s + k] != 0 && k < 46 {
                    t.add(k).write(r.text[s + k]);
                    t.add(k + 1).write(0);
                    if gfx_text_w(f, tc) > CARD_W - 20 {
                        break;
                    }
                    if r.text[s + k] == b' ' {
                        sp = k;
                    }
                    k += 1;
                }
                if r.text[s + k] != 0 && r.text[s + k] != b' ' && sp != 0 {
                    k = sp;
                }
                if k == 0 {
                    k = 1;
                }
                t.add(k).write(0);
                gfx_text(f, 14, y, tc, pal(4), pal(1));
                s += k;
                while r.text[s] == b' ' {
                    s += 1;
                }
                y += pitch;
            }
            gfx_text_c(mod_tiny, SAFE_W / 2, 288, z!("Back: the list"), pal(5), pal(0));
            return;
        }
        mod_list_draw(z!("Pager  (receive only)"), z!(""));
        if r.npages == 0 {
            mod_pg_empty();
        }
        lines(&r);
    }
}
extern "C" fn open() {
    unsafe { mod_pg_open() }
}
extern "C" fn draw(_full: c_int) {
    unsafe { draw_all() }
}
extern "C" fn key(k: c_int) {
    unsafe {
        let r = mod_pg_key(k);
        if r == 2 {
            draw_all();
        } else if r == 1 {
            let mut g: Pg = core::mem::zeroed();
            mod_pg_get(&raw mut g);
            lines(&g);
        }
    }
}
extern "C" fn back() -> c_int {
    unsafe {
        if mod_pg_back() == 0 {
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
pub static pager_module: Module = Module {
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
