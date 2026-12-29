// SPDX-License-Identifier: GPL-3.0-or-later
//! WaveX DM-32: WIRES-X (Digital > WIRES-X) as a whole app in Rust: search the node, connect to a room by its 5-digit ID, disconnect (YSF channel; the node
//! answers). EA7JRS (Copyright (C) 2026 Manuel - EA7JRS): and the node's rooms (P1: all, P2: the FCS ones), 20 at a time, to pick one and connect; three digits and #
//! link an FCS room by DTMF (A290: FCS00290), for YSFGateway. The node's page is this screen; the digits, the room list (it shares the band scope's waterfall) and what
//! the keys send are the firmware's (mod_wx_*). wiresx_app.c is its twin (`make WIRESX=c`); tests/wiresx_app_test.sh draws both and compares the pictures.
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
const CYAN: u16 = rgb(46, 183, 255);

#[repr(C)]
pub struct Font {
    _private: [u8; 0],
}
#[repr(C)]
pub struct Wx {
    view: i32,
    n: i32,
    rv_mode: i32,
    seq: i32,
    node_id: i32,
    status: i32,
    room: i32,
    room_in: u32,
    node: [u8; 12],
    name: [u8; 18],
}
unsafe extern "C" {
    static gfx_pal: [u16; 9];
    static mod_tiny: *const Font;
    static mod_small: *const Font;
    static mod_med: *const Font;
    static mod_big: *const Font;
    fn mod_title(s: *const c_char);
    fn mod_put_s(p: *mut u8, s: *const c_char) -> *mut u8;
    fn mod_put_u(p: *mut u8, v: u32, digits: c_int, pad: c_char) -> *mut u8;
    fn mod_text_fit(f: *const Font, x: c_int, y: c_int, s: *const c_char, fg: u16, bg: u16, right: c_int) -> c_int;
    fn mod_wx_get(r: *mut Wx);
    fn mod_wx_open();
    fn mod_wx_list_draw();
    fn mod_wx_find_draw();
    fn mod_wx_seen();
    fn mod_wx_key(k: c_int) -> c_int;
    fn mod_wx_back() -> c_int;
    fn mod_wx_tick(ms: c_int) -> c_int;
    fn gfx_round(x: c_int, y: c_int, w: c_int, h: c_int, r: c_int, c: u16, bg: u16);
    fn gfx_text(f: *const Font, x: c_int, y: c_int, s: *const c_char, fg: u16, bg: u16) -> c_int;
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
const SP: c_char = b' ' as c_char;
const ZERO: c_char = b'0' as c_char;

unsafe fn draw_all(full: bool) {
    unsafe {
        let mut r: Wx = core::mem::zeroed();
        mod_wx_get(&raw mut r);
        if r.view == 2 {
            mod_wx_find_draw();
            return;
        }
        if r.view != 0 {
            mod_wx_list_draw();
            mod_wx_seen();
            return;
        }
        let mut tb = [0u8; 80];
        let t = tb.as_mut_ptr();
        let tc = t.cast::<c_char>();
        if full {
            mod_title(z!("WIRES-X"));
            gfx_text_c(mod_tiny, SAFE_W / 2, 262, z!("OK: node   0-9 #: connect   *: off"), pal(5), pal(0));
            gfx_text_c(mod_tiny, SAFE_W / 2, 278, z!("P1: all   P2: FCS   Up: find by name"), pal(5), pal(0));
        }
        gfx_round(CARD_X, 52, CARD_W, 110, 14, pal(1), pal(0));
        gfx_text(mod_tiny, 14, 58, z!("NODE"), pal(5), pal(1));
        if r.seq == 0 {
            gfx_text(mod_small, 14, 76, if r.rv_mode == 6 { z!("Not asked yet: OK asks it") } else { z!("Switch to YSF first") }, pal(5), pal(1));
        } else {
            let mut p = mod_put_u(t, r.node_id as u32, 5, ZERO);
            p = mod_put_s(p, z!("  "));
            mod_put_s(p, r.node.as_ptr().cast());
            mod_text_fit(mod_med, 14, 74, tc, pal(4), pal(1), SAFE_W - 10);
            let st: [*const c_char; 4] = [z!("Offline"), z!("Busy"), z!("Not linked"), z!("Linked")];
            gfx_text(mod_small, 14, 102, st[(r.status & 3) as usize], if r.status == 3 { GREEN } else if r.status == 2 { pal(5) } else { ORANGE }, pal(1));
            if r.status == 3 {
                p = mod_put_s(t, z!("Room "));
                p = mod_put_u(p, r.room as u32, 5, ZERO);
                p = mod_put_s(p, z!("  "));
                mod_put_s(p, r.name.as_ptr().cast());
                mod_text_fit(mod_small, 14, 126, tc, CYAN, pal(1), SAFE_W - 10);
            }
        }
        gfx_round(CARD_X, 172, CARD_W, 82, 14, pal(1), pal(0));
        gfx_text(mod_tiny, 14, 178, z!("CONNECT TO ROOM"), pal(5), pal(1));
        if r.n != 0 {
            let mut p = mod_put_u(t, r.room_in, r.n, ZERO);
            let mut i = r.n;
            while i < 5 {
                p.write(b'-');
                p = p.add(1);
                i += 1;
            }
            p.write(0);
        } else {
            mod_put_s(t, z!("-----"));
        }
        gfx_text_c(mod_big, SAFE_W / 2, 196, tc, if r.n != 0 { pal(4) } else { pal(3) }, pal(1));
        if r.n == 3 {
            let mut p = mod_put_s(t, z!("#: FCS00"));
            p = mod_put_u(p, r.room_in, 3, ZERO);
            mod_put_s(p, z!(" by DTMF"));
        } else if r.n == 5 {
            mod_put_s(t, z!("#: this room ID"));
        } else {
            mod_put_s(t, z!("5 digits: a room   3: an FCS room"));
        }
        gfx_text_c(mod_tiny, SAFE_W / 2, 234, tc, if r.n == 3 || r.n == 5 { CYAN } else { pal(5) }, pal(1));
        mod_wx_seen();
        let _ = SP;
    }
}
unsafe fn apply(r: c_int) {
    unsafe {
        if r == 3 {
            mod_wx_list_draw();
        } else if r != 0 {
            draw_all(r == 2);
        }
    }
}
extern "C" fn open() {
    unsafe { mod_wx_open() }
}
extern "C" fn draw(full: c_int) {
    unsafe { draw_all(full != 0) }
}
extern "C" fn key(k: c_int) {
    unsafe { apply(mod_wx_key(k)) }
}
extern "C" fn back() -> c_int {
    unsafe {
        let r = mod_wx_back();
        if r == 0 {
            return 0;
        }
        apply(r);
        1
    }
}
extern "C" fn tick(ms: u32) {
    unsafe { apply(mod_wx_tick(ms as c_int)) }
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
pub static wiresx_module: Module = Module {
    open: Some(open),
    draw: Some(draw),
    key: Some(key),
    back: Some(back),
    action: None,
    tick: Some(tick),
    key_raw: None,
    key_first: None,
    ptt: None,
    tx_begin: None,
    tx_end: None,
};
