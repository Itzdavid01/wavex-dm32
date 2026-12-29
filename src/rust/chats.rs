// SPDX-License-Identifier: GPL-3.0-or-later
//! WaveX DM-32: Chats (MESSAGES > Chats) in Rust, the screens. The DMR texts as conversations, iMessage style: one per person or talk group, newest first,
//! with the unread ones bright; "+ New message" picks who; a chat shows its bubbles (yours on the right, with Sending / Sent / Not sent; in a talk group,
//! who wrote each) and the text being typed at the bottom. The texts kept, the keys' work and the sending are the firmware's (chats.inc); this is the
//! screen: the lists (under a title and a hint), a chat's page and the line that says where texts go. chats_app.c is the twin (`make CHATS=c`);
//! tests/chats_app_test.sh draws both and compares the pictures.
#![no_std]

use core::ffi::{c_char, c_int};

const SAFE_W: c_int = 220;
const SAFE_H: c_int = 310;
const IC_CHAT: c_int = 3;

const fn rgb(r: u16, g: u16, b: u16) -> u16 {
    ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3)
}
const WHITE: u16 = rgb(255, 255, 255);
const GREEN: u16 = rgb(48, 209, 88);
const ORANGE: u16 = rgb(255, 159, 10);
const RED: u16 = rgb(255, 69, 58);
const BLUE: u16 = rgb(10, 132, 255);

#[repr(C)]
pub struct Font {
    _private: [u8; 0],
}
/// mod.h's mod_chat_t, field for field
#[repr(C)]
pub struct Chat {
    kind: i32,
    full: i32,
    via_ok: i32,
    n: i32,
    scroll: i32,
    title: [u8; 40],
    hint: [u8; 60],
    name: [u8; 40],
    via: [u8; 80],
    to: [u8; 40],
}
/// mod.h's mod_chat_item_t
#[repr(C)]
pub struct Item {
    mine: i32,
    failed: i32,
    text: *const c_char,
    label: [u8; 56],
}
unsafe extern "C" {
    static gfx_pal: [u16; 9];
    static mod_tiny: *const Font;
    fn mod_app_title(s: *const c_char);
    fn mod_list_draw(title: *const c_char, hint: *const c_char);
    fn mod_empty_card(y: c_int, icon: c_int, col: u16, l1: *const c_char, l2: *const c_char, l3: *const c_char);
    fn mod_text_wrap(s: *const c_char, out: *mut u8) -> c_int;
    fn mod_comp_draw(empty: *const c_char);
    fn mod_chat_get(r: *mut Chat, part: c_int);
    fn mod_chat_item(j: c_int, m: *mut Item);
    fn gfx_fill(x: c_int, y: c_int, w: c_int, h: c_int, c: u16);
    fn gfx_round(x: c_int, y: c_int, w: c_int, h: c_int, r: c_int, c: u16, bg: u16);
    fn gfx_text(f: *const Font, x: c_int, y: c_int, s: *const c_char, fg: u16, bg: u16) -> c_int;
    fn gfx_text_r(f: *const Font, rx: c_int, y: c_int, s: *const c_char, fg: u16, bg: u16) -> c_int;
    fn gfx_text_w(f: *const Font, s: *const c_char) -> c_int;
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
fn cp(a: &[u8]) -> *const c_char {
    a.as_ptr().cast()
}

static mut CHAT: core::mem::MaybeUninit<Chat> = core::mem::MaybeUninit::uninit();
static mut ITEM: core::mem::MaybeUninit<Item> = core::mem::MaybeUninit::uninit();

unsafe fn via(r: &Chat) {
    unsafe {
        gfx_text_box(mod_tiny, 0, 46, SAFE_W, 16, (SAFE_W - gfx_text_w(mod_tiny, cp(&r.via))) / 2, 0, cp(&r.via), if r.via_ok != 0 { pal(5) } else { ORANGE }, pal(0));
    }
}
unsafe fn chat_page(r: &Chat) {
    unsafe {
        if r.full != 0 {
            mod_app_title(cp(&r.name));
        }
        via(r);
        gfx_fill(0, 62, SAFE_W, 192, pal(0));
        if r.n == 0 {
            mod_empty_card(68, IC_CHAT, GREEN, z!("No texts yet"), z!("Type below, OK sends it"), cp(&r.to));
        }
        let m = &mut *(&raw mut ITEM).cast::<Item>();
        let mut y: c_int = 250;
        let mut j = r.n - 1 - r.scroll;
        while j >= 0 && y > 76 {
            mod_chat_item(j, m);
            let mut ln = [[0u8; 52]; 3];
            let lines = mod_text_wrap(m.text, ln.as_mut_ptr().cast::<u8>());
            let mut w: c_int = 0;
            for l in 0..lines as usize {
                let lw = gfx_text_w(mod_tiny, cp(&ln[l]));
                if lw > w {
                    w = lw;
                }
            }
            w += 16;
            let h = lines * 16 + 8;
            if y - 12 - h < 64 {
                break;
            }
            if m.mine != 0 {
                gfx_text_r(mod_tiny, 214, y - 12, cp(&m.label), if m.failed != 0 { RED } else { pal(5) }, pal(0));
            } else {
                gfx_text(mod_tiny, 10, y - 12, cp(&m.label), pal(5), pal(0));
            }
            y -= 14 + h;
            let x = if m.mine != 0 { 214 - w } else { 6 };
            let bub = if m.mine != 0 {
                if m.failed != 0 { RED } else { BLUE }
            } else {
                pal(2)
            };
            gfx_round(x, y, w, h, 10, bub, pal(0));
            for l in 0..lines as usize {
                gfx_text(mod_tiny, x + 8, y + 4 + (l as c_int) * 16, cp(&ln[l]), if m.mine != 0 { WHITE } else { pal(4) }, bub);
            }
            y -= 6;
            j -= 1;
        }
        mod_comp_draw(z!("Type a text"));
        gfx_text_box(mod_tiny, 0, 290, SAFE_W, SAFE_H - 290, (SAFE_W - gfx_text_w(mod_tiny, cp(&r.hint))) / 2, 4, cp(&r.hint), pal(5), pal(0));
    }
}
extern "C" fn chats_draw(part: c_int) {
    unsafe {
        let r = &mut *(&raw mut CHAT).cast::<Chat>();
        mod_chat_get(r, part);
        if r.kind == 0 {
            mod_list_draw(cp(&r.title), cp(&r.hint));
        } else if r.kind == 2 {
            via(r);
        } else {
            chat_page(r);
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
pub static chats_module: Module = Module {
    open: None,
    draw: Some(chats_draw),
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
