// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
//! WaveX DM-32: the Call app's screens in Rust. A phone-style private DMR call to another WaveX radio by its DMR ID: a keypad to type the number, Recents,
//! Contacts, a ringing screen on both sides and an in-call screen with a timer. The calls themselves (the ring, answer, decline and end as short DMR texts,
//! the radio's setting up, the timers) are the firmware's (calls.inc); this is the screen: it draws what mod_call_get says, in parts (the page, the call
//! screen, one key, the number, the buttons, the state line, the contacts' rows, Recents). call_app.c is the twin (`make CALL=c`); tests/call_app_test.sh draws
//! both and compares the pictures.
#![no_std]

use core::ffi::{c_char, c_int};

const SAFE_W: c_int = 220;
const SAFE_H: c_int = 310;
const CARD_X: c_int = 4;
const CARD_W: c_int = 212;
const CL_OUT: i32 = 1;
const CL_IN: i32 = 2;
const CL_TALK: i32 = 3;
const CL_END: i32 = 4;

const fn rgb(r: u16, g: u16, b: u16) -> u16 {
    ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3)
}
const WHITE: u16 = rgb(255, 255, 255);
const GREEN: u16 = rgb(48, 209, 88);
const ORANGE: u16 = rgb(255, 159, 10);
const RED: u16 = rgb(255, 69, 58);
const GRAY: u16 = rgb(142, 142, 147);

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
#[repr(C)]
pub struct CRow {
    a: [u8; 24],
    b: [u8; 12],
}
#[repr(C)]
pub struct RRow {
    a: [u8; 48],
    b: [u8; 40],
    kind: i32,
}
/// mod.h's mod_call_t, field for field
#[repr(C)]
pub struct Call {
    part: i32,
    arg: i32,
    state: i32,
    tab: i32,
    hl: i32,
    mute: i32,
    hf: i32,
    tx: i32,
    rx: i32,
    rings: i32,
    secure: i32,
    has_id: i32,
    nrec: i32,
    nct: i32,
    top: i32,
    num: u32,
    secs: u32,
    why: [u8; 24],
    numtxt: [u8; 12],
    sub: [u8; 80],
    head: [u8; 96],
    big: [u8; 24],
    crow: [CRow; 4],
    rrow: [RRow; 4],
}
unsafe extern "C" {
    static gfx_pal: [u16; 9];
    static mod_tiny: *const Font;
    static mod_small: *const Font;
    static mod_med: *const Font;
    static mod_big: *const Font;
    static mod_freq: *const Font;
    fn mod_app_title(s: *const c_char);
    fn mod_status_bar();
    fn mod_circle(x: c_int, y: c_int, d: c_int, c: u16);
    fn mod_icon_phone(x: c_int, y: c_int, fg: u16, bg: u16);
    fn mod_icon_contacts(x: c_int, y: c_int, fg: u16, bg: u16);
    fn mod_menu_line(row: *mut u16, line: c_int, height: c_int, first: c_int, last: c_int, selected: c_int);
    fn mod_put_s(p: *mut u8, s: *const c_char) -> *mut u8;
    fn mod_put_u(p: *mut u8, v: u32, digits: c_int, pad: c_char) -> *mut u8;
    fn mod_text_fit(f: *const Font, x: c_int, y: c_int, s: *const c_char, fg: u16, bg: u16, right: c_int) -> c_int;
    fn mod_call_get(r: *mut Call, part: c_int);
    fn gfx_fill(x: c_int, y: c_int, w: c_int, h: c_int, c: u16);
    fn gfx_round(x: c_int, y: c_int, w: c_int, h: c_int, r: c_int, c: u16, bg: u16);
    fn gfx_text(f: *const Font, x: c_int, y: c_int, s: *const c_char, fg: u16, bg: u16) -> c_int;
    fn gfx_text_w(f: *const Font, s: *const c_char) -> c_int;
    fn gfx_text_c(f: *const Font, cx: c_int, y: c_int, s: *const c_char, fg: u16, bg: u16) -> c_int;
    fn gfx_text_box(f: *const Font, x: c_int, y: c_int, w: c_int, h: c_int, tx: c_int, ty: c_int, s: *const c_char, fg: u16, bg: u16);
    fn gfx_text_row(row: *mut u16, x: c_int, y: c_int, w: c_int, it: *const Item, n: c_int);
    fn gfx_row(x: c_int, y: c_int, px: *const u16, w: c_int);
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
const SP: c_char = b' ' as c_char;
const BAR_X: [c_int; 4] = [30, 82, 138, 190];
const B_OK: usize = 0;
const B_P1: usize = 1;
const B_P2: usize = 2;
const B_BACK: usize = 3;
const KP_X: [c_int; 3] = [SAFE_W / 2 - 62, SAFE_W / 2, SAFE_W / 2 + 62];
const KP_CH: [u8; 12] = *b"123456789*0#";

static mut CALL: core::mem::MaybeUninit<Call> = core::mem::MaybeUninit::uninit();

unsafe fn bar_round(i: usize, c: u16) {
    unsafe {
        mod_circle(BAR_X[i], 271, 40, c);
        mod_icon_phone(BAR_X[i] - 15, 256, WHITE, c);
    }
}
unsafe fn bar_pill(i: usize, label: *const c_char, on: bool) {
    unsafe {
        let c = if on { pal(4) } else { pal(2) };
        gfx_round(BAR_X[i] - 25, 257, 50, 28, 14, c, pal(0));
        gfx_text_c(mod_tiny, BAR_X[i], 263, label, if on { pal(0) } else { pal(4) }, c);
    }
}
unsafe fn bar_keys(mask: i32) {
    unsafe {
        let kn = [z!("OK"), z!("P1"), z!("P2"), z!("Back")];
        gfx_fill(0, 296, SAFE_W, 14, pal(0));
        for i in 0..4usize {
            if mask & (1 << i) != 0 {
                gfx_text_c(mod_tiny, BAR_X[i], 297, kn[i], pal(3), pal(0));
            }
        }
    }
}
unsafe fn bar_clear() {
    unsafe { gfx_fill(0, 249, SAFE_W, SAFE_H - 249, pal(0)) }
}
unsafe fn line_c(f: *const Font, py: c_int, ph: c_int, ty: c_int, t: *const c_char, fg: u16) {
    unsafe { gfx_text_box(f, 0, py, SAFE_W, ph, (SAFE_W - gfx_text_w(f, t)) / 2, ty - py, t, fg, pal(0)) }
}
unsafe fn kp_button(r: &Call, i: usize) {
    unsafe {
        let cx = KP_X[i % 3];
        let cy: c_int = 113 + ((i / 3) as c_int) * 39;
        let c = if i as i32 == r.hl { pal(5) } else { pal(2) };
        let t = [KP_CH[i], 0u8];
        mod_circle(cx, cy, 36, c);
        gfx_text_c(mod_med, cx, cy - 12, cp(&t), pal(4), c);
    }
}
unsafe fn number(r: &Call) {
    unsafe {
        gfx_fill(0, 30, SAFE_W, 64, pal(0));
        if r.num != 0 {
            if gfx_text_w(mod_freq, cp(&r.numtxt)) <= SAFE_W - 8 {
                gfx_text_c(mod_freq, SAFE_W / 2, 32, cp(&r.numtxt), pal(4), pal(0));
            } else {
                gfx_text_c(mod_big, SAFE_W / 2, 40, cp(&r.numtxt), pal(4), pal(0));
            }
            gfx_text_c(mod_tiny, SAFE_W / 2, 77, cp(&r.sub), pal(5), pal(0));
        } else {
            gfx_text_c(mod_med, SAFE_W / 2, 44, z!("Enter a DMR ID"), pal(3), pal(0));
            gfx_text_c(mod_tiny, SAFE_W / 2, 77, cp(&r.sub), if r.has_id != 0 { pal(5) } else { ORANGE }, pal(0));
        }
    }
}
unsafe fn number_pills(r: &Call) {
    unsafe {
        let on = r.num != 0;
        bar_pill(B_P1, if on { z!("Group") } else { z!("Recent") }, false);
        bar_pill(B_P2, if on { z!("Private") } else { z!("Redial") }, false);
        bar_pill(B_BACK, if on { z!("Delete") } else { z!("Exit") }, false);
    }
}
unsafe fn dial_draw(r: &Call) {
    unsafe {
        gfx_fill(0, 22, SAFE_W, SAFE_H - 22, pal(0));
        mod_status_bar();
        number(r);
        for i in 0..12usize {
            kp_button(r, i);
        }
        bar_clear();
        bar_round(B_OK, GREEN);
        number_pills(r);
        bar_keys(15);
    }
}
unsafe fn ct_rows(r: &Call) {
    unsafe {
        let mut t = [0u8; 24];
        let n = r.nct;
        let rows = if n - r.top < 4 { n - r.top } else { 4 };
        for k in 0..rows {
            let i = r.top + k;
            let y: c_int = 52 + k * 44;
            let sel = i == r.hl;
            let last = k + 1 >= rows;
            let it = [
                Item { f: mod_med, x: 14, y: (y + 4) as i16, fg: sel_tx(pal(4), sel), s: cp(&r.crow[k as usize].a) },
                Item { f: mod_tiny, x: 14, y: (y + 27) as i16, fg: sel_tx(pal(5), sel), s: cp(&r.crow[k as usize].b) },
            ];
            let mut row = [0u16; 208];
            for line in 0..44 {
                mod_menu_line(row.as_mut_ptr(), line, 44, (k == 0) as c_int, last as c_int, sel as c_int);
                gfx_text_row(row.as_mut_ptr(), 6, y + line, 208, it.as_ptr(), 2);
                if line == 43 && !sel && !last && i + 1 != r.hl {
                    for px in 16..206usize {
                        row[px - 6] = pal(3);
                    }
                }
                gfx_row(6, y + line, row.as_ptr(), 208);
            }
        }
        if n > 4 {
            let p = mod_put_u(t.as_mut_ptr(), (r.hl + 1) as u32, 1, SP);
            *p = b'/';
            mod_put_u(p.add(1), n as u32, 1, SP);
            line_c(mod_tiny, 228, 18, 232, cp(&t), pal(5));
        }
    }
}
unsafe fn contacts_draw(r: &Call) {
    unsafe {
        let n = r.nct;
        mod_app_title(z!("Contacts"));
        if n == 0 {
            gfx_text_c(mod_small, SAFE_W / 2, 130, z!("No private contacts"), pal(5), pal(0));
            gfx_text_c(mod_tiny, SAFE_W / 2, 152, z!("Add them in the Contacts app"), pal(5), pal(0));
        } else {
            ct_rows(r);
        }
        bar_clear();
        if n != 0 {
            bar_round(B_OK, GREEN);
        }
        bar_pill(B_P1, z!("Keypad"), false);
        bar_pill(B_BACK, z!("Exit"), false);
        bar_keys(if n != 0 { 1 | 2 | 8 } else { 2 | 8 });
    }
}
unsafe fn recents_draw(r: &Call) {
    unsafe {
        mod_app_title(z!("Recents"));
        gfx_fill(0, 50, SAFE_W, SAFE_H - 50, pal(0));
        if r.nrec == 0 {
            gfx_text_c(mod_small, SAFE_W / 2, 140, z!("No calls yet"), pal(5), pal(0));
        } else {
            let n = if r.nrec < 4 { r.nrec } else { 4 };
            gfx_round(CARD_X, 52, CARD_W, n * 44, 14, pal(1), pal(0));
            for k in 0..n {
                let y: c_int = 52 + k * 44;
                let sel = k == r.hl;
                let bg = if sel { pal(6) } else { pal(1) };
                if sel {
                    gfx_round(CARD_X + 2, y + 2, CARD_W - 4, 40, 12, pal(6), pal(1));
                }
                let rr = &r.rrow[k as usize];
                gfx_text(mod_med, 14, y + 4, cp(&rr.a), sel_tx(if rr.kind == 2 { RED } else { pal(4) }, sel), bg);
                gfx_text(mod_tiny, 14, y + 27, cp(&rr.b), sel_tx(pal(5), sel), bg);
                if k + 1 < n && k != r.hl && k + 1 != r.hl {
                    gfx_fill(14, y + 43, CARD_W - 20, 1, pal(3));
                }
            }
        }
        bar_clear();
        if r.nrec != 0 {
            bar_round(B_OK, GREEN);
        }
        bar_pill(B_P1, z!("Contacts"), false);
        bar_pill(B_BACK, z!("Exit"), false);
        bar_keys(if r.nrec != 0 { 1 | 2 | 8 } else { 2 | 8 });
    }
}
unsafe fn status(r: &Call) {
    unsafe {
        let mut t = [0u8; 80];
        gfx_fill(0, 148, SAFE_W, 42, pal(0));
        if r.state == CL_TALK {
            let mut p = mod_put_u(t.as_mut_ptr(), r.secs / 60, 2, b'0' as c_char);
            *p = b':';
            p = mod_put_u(p.add(1), r.secs % 60, 2, b'0' as c_char);
            if r.tx != 0 {
                mod_put_s(p, z!("   Talking"));
            } else if r.rx != 0 {
                mod_put_s(p, z!("   Listening"));
            }
        } else if r.state == CL_OUT {
            mod_put_s(t.as_mut_ptr(), if r.rings != 0 { z!("No answer yet...") } else { z!("Calling...") });
        } else if r.state == CL_IN {
            mod_put_s(t.as_mut_ptr(), z!("WaveX call"));
        } else {
            mod_put_s(t.as_mut_ptr(), cp(&r.why));
        }
        gfx_text_c(mod_small, SAFE_W / 2, 150, cp(&t), if r.state == CL_TALK && r.tx != 0 { RED } else { pal(5) }, pal(0));
        if r.state == CL_END {
            if r.why.starts_with(b"No answer\0") {
                gfx_text_c(mod_tiny, SAFE_W / 2, 172, z!("Their radio needs WaveX too"), pal(5), pal(0));
            }
            return;
        }
        let s = if r.secure == 2 { z!("Encrypted") } else if r.secure != 0 { z!("Not encrypted") } else { z!("DMR is off") };
        gfx_text_c(mod_tiny, SAFE_W / 2, 172, s, if r.secure == 2 { GREEN } else { pal(5) }, pal(0));
    }
}
unsafe fn bar(r: &Call) {
    unsafe {
        bar_clear();
        gfx_fill(0, 226, SAFE_W, 28, pal(0));
        if r.state == CL_IN {
            bar_round(B_OK, GREEN);
            bar_round(B_BACK, RED);
            gfx_text_c(mod_tiny, BAR_X[B_OK], 297, z!("Accept"), GREEN, pal(0));
            gfx_text_c(mod_tiny, BAR_X[B_BACK], 297, z!("Decline"), RED, pal(0));
            return;
        }
        if r.state == CL_END {
            return;
        }
        bar_round(B_OK, RED);
        bar_pill(B_P1, if r.mute != 0 { z!("Muted") } else { z!("Mute") }, r.mute != 0);
        if r.state == CL_TALK {
            bar_pill(B_P2, if r.tx != 0 { z!("On air") } else { z!("Talk") }, r.tx != 0);
        }
        bar_pill(B_BACK, z!("End"), false);
        bar_keys(if r.state == CL_TALK { 15 } else { 1 | 2 | 8 });
        if r.state == CL_TALK {
            let s = if r.tx != 0 {
                if r.hf != 0 { z!("Talking hands-free: P2 to listen") } else { z!("Let go of PTT to listen") }
            } else {
                z!("Hold PTT, or P2 to talk hands-free")
            };
            gfx_text_c(mod_tiny, SAFE_W / 2, 230, s, pal(5), pal(0));
        }
    }
}
unsafe fn call_screen(r: &Call) {
    unsafe {
        gfx_fill(0, 22, SAFE_W, SAFE_H - 22, pal(0));
        mod_status_bar();
        if gfx_text_w(mod_small, cp(&r.head)) <= SAFE_W - 12 {
            gfx_text_c(mod_small, SAFE_W / 2, 24, cp(&r.head), pal(5), pal(0));
        } else {
            mod_text_fit(mod_small, 6, 24, cp(&r.head), pal(5), pal(0), SAFE_W - 6);
        }
        mod_circle(SAFE_W / 2, 80, 64, GRAY);
        mod_icon_contacts(SAFE_W / 2 - 15, 65, WHITE, GRAY);
        gfx_text_c(mod_big, SAFE_W / 2, 116, cp(&r.big), pal(4), pal(0));
        status(r);
        bar(r);
    }
}
extern "C" fn call_draw(part: c_int) {
    unsafe {
        let r = &mut *(&raw mut CALL).cast::<Call>();
        mod_call_get(r, part);
        match part {
            2 => call_screen(r),
            3 => kp_button(r, r.arg as usize),
            4 => {
                number(r);
                number_pills(r);
            }
            5 => bar(r),
            6 => status(r),
            7 => ct_rows(r),
            8 => recents_draw(r),
            _ => {
                if r.state == CL_TALK || r.state == CL_OUT || r.state == CL_IN || r.state == CL_END {
                    call_screen(r);
                } else if r.tab == 2 {
                    contacts_draw(r);
                } else if r.tab != 0 {
                    recents_draw(r);
                } else {
                    dial_draw(r);
                }
            }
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
pub static call_module: Module = Module {
    open: None,
    draw: Some(call_draw),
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
