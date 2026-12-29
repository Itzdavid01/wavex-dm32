// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
//! WaveX DM-32: MESSAGES and its Inbox as whole apps in Rust. MESSAGES lists Chats, Inbox, APRS messages, Pager and Text (Back from them comes back to
//! it). The Inbox: everything received as text, newest first (inbox.c). New ones bright, read ones dimmed. OK: the message whole; there Up / Down the
//! next one, #: open it where it came from, Back: the list. The lists, the keys' work and the senders' names are the firmware's (mod_msgs_*,
//! mod_inb_*); this is the Inbox's message page (with its word wrap) and the screens' drawing calls. msgs_app.c is the twin (`make MSGS=c`);
//! tests/msgs_app_test.sh draws both and compares the pictures.
#![no_std]

use core::ffi::{c_char, c_int};

const SAFE_W: c_int = 220;
const SAFE_H: c_int = 310;
const CARD_X: c_int = 4;
const CARD_W: c_int = 212;
const IC_MAIL: c_int = 22;

const fn rgb(r: u16, g: u16, b: u16) -> u16 {
    ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3)
}
const CYAN: u16 = rgb(46, 183, 255);
const BLUE: u16 = rgb(10, 132, 255);

#[repr(C)]
pub struct Font {
    _private: [u8; 0],
}
/// mod.h's mod_inb_t, field for field
#[repr(C)]
pub struct Inb {
    view: i32,
    n: i32,
    soft: i32,
    no_app: i32,
    typ: [u8; 16],
    from: [u8; 48],
    when: [u8; 16],
    text: [u8; 56],
    pos: [u8; 24],
    title: [u8; 32],
}
unsafe extern "C" {
    static gfx_pal: [u16; 9];
    static mod_tiny: *const Font;
    static mod_small: *const Font;
    static mod_med: *const Font;
    fn mod_app_title(s: *const c_char);
    fn mod_list_draw(title: *const c_char, hint: *const c_char);
    fn mod_empty_card(y: c_int, icon: c_int, col: u16, l1: *const c_char, l2: *const c_char, l3: *const c_char);
    fn mod_text_fit(f: *const Font, x: c_int, y: c_int, s: *const c_char, fg: u16, bg: u16, right: c_int) -> c_int;
    fn mod_msgs_prep() -> *const c_char;
    fn mod_msgs_key(k: c_int) -> c_int;
    fn mod_inb_get(r: *mut Inb);
    fn mod_inb_key(k: c_int) -> c_int;
    fn mod_inb_back() -> c_int;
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

static mut INB: core::mem::MaybeUninit<Inb> = core::mem::MaybeUninit::uninit();

extern "C" fn msgs_draw(_full: c_int) {
    unsafe { mod_list_draw(z!("Messages"), mod_msgs_prep()) }
}
extern "C" fn msgs_key(k: c_int) {
    unsafe {
        mod_msgs_key(k);
    }
}

/// word wrap for the small font, 188 pixels, up to 4 lines; how many
unsafe fn wrap(s: &[u8], out: &mut [[u8; 56]; 4]) -> usize {
    unsafe {
        let mut len = 0usize;
        while len < s.len() && s[len] != 0 {
            len += 1;
        }
        let mut n = 0usize;
        let mut i = 0usize;
        while i < len && n < 4 {
            while s[i] == b' ' {
                i += 1;
            }
            let mut end = i;
            let mut brk: isize = -1;
            let mut ln = [0u8; 56];
            while end < len && end - i < 54 {
                let mut k = 0usize;
                while k <= end - i {
                    ln[k] = s[i + k];
                    k += 1;
                }
                ln[end - i + 1] = 0;
                if gfx_text_w(mod_small, cp(&ln)) > 188 {
                    break;
                }
                if s[end] == b' ' {
                    brk = end as isize;
                }
                end += 1;
            }
            if end < len && brk > i as isize && n < 3 {
                end = brk as usize;
            }
            let mut k = 0usize;
            while k < end - i {
                out[n][k] = s[i + k];
                k += 1;
            }
            out[n][end - i] = 0;
            n += 1;
            i = end;
        }
        n
    }
}
unsafe fn inbox_draw_all(full: bool) {
    unsafe {
        let r = &mut *(&raw mut INB).cast::<Inb>();
        mod_inb_get(r);
        if r.view >= 0 {
            mod_app_title(cp(&r.typ));
            gfx_fill(0, 50, SAFE_W, 230, pal(0));
            gfx_round(CARD_X, 52, CARD_W, 190, 14, pal(1), pal(0));
            mod_text_fit(mod_med, 16, 62, cp(&r.from), CYAN, pal(1), 146); // (clear of the time on the right)
            gfx_text_r(mod_small, 204, 66, cp(&r.when), pal(5), pal(1));
            let mut ln = [[0u8; 56]; 4];
            let n = wrap(&r.text, &mut ln);
            let mut y: c_int = 100;
            for k in 0..n {
                gfx_text(mod_small, 16, y, cp(&ln[k]), pal(4), pal(1));
                y += 26;
            }
            gfx_text_c(mod_tiny, SAFE_W / 2, 222, cp(&r.pos), pal(5), pal(1));
            gfx_text_c(mod_tiny, SAFE_W / 2, 270, if r.no_app != 0 { z!("#: home   Back: list") } else { z!("#: open in its app   Back: list") }, pal(5), pal(0));
            return;
        }
        if r.n == 0 {
            mod_app_title(z!("Inbox"));
            gfx_fill(0, 50, SAFE_W, 230, pal(0));
            mod_empty_card(52, IC_MAIL, BLUE, z!("No messages yet"), z!("APRS, pager, DMR, WaveX, D-STAR, M17"), core::ptr::null());
            return;
        }
        if full && r.soft == 0 {
            gfx_fill(0, 0, SAFE_W, SAFE_H, pal(0));
        }
        mod_list_draw(cp(&r.title), z!("OK: the whole message")); // each row shows its kind and time
    }
}
extern "C" fn inbox_draw(full: c_int) {
    unsafe { inbox_draw_all(full != 0) }
}
extern "C" fn inbox_key(k: c_int) {
    unsafe {
        if mod_inb_key(k) != 0 {
            inbox_draw_all(true);
        }
    }
}
extern "C" fn inbox_back() -> c_int {
    unsafe {
        if mod_inb_back() == 0 {
            return 0;
        }
        inbox_draw_all(true);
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
pub static msgs_module: Module = Module {
    open: None,
    draw: Some(msgs_draw),
    key: Some(msgs_key),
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
pub static inbox_module: Module = Module {
    open: None,
    draw: Some(inbox_draw),
    key: Some(inbox_key),
    back: Some(inbox_back),
    action: None,
    tick: None,
    key_raw: None,
    key_first: None,
    ptt: None,
    tx_begin: None,
    tx_end: None,
};
