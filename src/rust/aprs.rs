// SPDX-License-Identifier: GPL-3.0-or-later
//! WaveX DM-32: the APRS app's screens in Rust. The firmware (aprs_ui.inc) keeps the state, the keys, the beacons and every string; this draws what it
//! says: your callsign, typing a text, the symbol grid, the group, My beacon, and the list and Setup under their titles. aprs_app.c is the twin
//! (`make APRS=c`); tests/aprs_app_test.sh draws both and compares the pictures.
#![no_std]

use core::ffi::{c_char, c_int};

const SAFE_W: c_int = 220;
const SAFE_H: c_int = 310;
const CARD_X: c_int = 4;
const CARD_W: c_int = 212;
const IC_APRS: c_int = 9;
const IC_CHAT: c_int = 3;
const IC_GPS: c_int = 8;
const MAP_CX: c_int = SAFE_W / 2;
const MAP_CY: c_int = 166;
const MAP_R: c_int = 96;

const fn rgb(r: u16, g: u16, b: u16) -> u16 {
    ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3)
}
const WHITE: u16 = rgb(255, 255, 255);
const GREEN: u16 = rgb(48, 209, 88);
const RED: u16 = rgb(255, 69, 58);
const BLUE: u16 = rgb(10, 132, 255);
const ORANGE: u16 = rgb(255, 159, 10);
const CYAN: u16 = rgb(46, 183, 255);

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
pub struct Bk {
    lab: [u8; 12],
    val: [u8; 64],
    col: u16,
}
#[repr(C)]
pub struct Gr {
    used: i32,
    state: i32,
    call: [u8; 12],
    det: [u8; 48],
}
#[repr(C)]
pub struct Ln {
    lab: [u8; 10],
    val: [u8; 64],
}
/// mod.h's mod_aprs_map_t
#[repr(C)]
pub struct MapSt {
    x: i16,
    y: i16,
    col: u16,
    kind: i8,
    cur: i8,
    sym_t: c_char,
    sym_c: c_char,
    call: [u8; 8],
}
#[repr(C)]
pub struct Map {
    have: i32,
    team: i32,
    n: i32,
    shown: i32,
    ranged: i32,
    symn: i32,
    ring: [[[i16; 2]; 33]; 2],
    lab: [u8; 24],
    sel: [u8; 40],
    st: [MapSt; 16],
}
/// mod.h's mod_aprs_msg_t
#[repr(C)]
pub struct Msg {
    kind: i32,
    red: i32,
    text: *const c_char,
    cap: [u8; 56],
}
/// mod.h's mod_aprs_t, field for field
#[repr(C)]
pub struct Aprs {
    part: i32,
    full: i32,
    sel: i32,
    n: i32,
    ncells: i32,
    symn: i32,
    col: u16,
    a: [u8; 88],
    b: [u8; 88],
    c: [u8; 88],
    bk: [Bk; 9],
    gr: [Gr; 5],
    ln: [Ln; 14],
    sym_t: c_char,
    sym_c: c_char,
    txt: [u8; 32],
}
unsafe extern "C" {
    static gfx_pal: [u16; 9];
    static mod_tiny: *const Font;
    static mod_small: *const Font;
    static mod_big: *const Font;
    fn mod_app_title(s: *const c_char);
    fn mod_aprs_get(r: *mut Aprs, part: c_int);
    fn mod_aprs_msg(i: c_int, m: *mut Msg);
    fn mod_aprs_map_get(r: *mut Map);
    fn mod_icon_aprs_small(x: c_int, y: c_int, fg: u16, bg: u16);
    static mod_med: *const Font;
    fn mod_line(x0: c_int, y0: c_int, x1: c_int, y1: c_int, w: c_int, c: u16);
    fn mod_text_fit(f: *const Font, x: c_int, y: c_int, s: *const c_char, fg: u16, bg: u16, right: c_int) -> c_int;
    fn mod_text_wrap(s: *const c_char, out: *mut u8) -> c_int;
    fn mod_aprs_list(title: *const c_char);
    fn mod_aprs_sym(x: c_int, y: c_int, t: c_char, c: c_char, bg: u16) -> c_int;
    fn mod_aprs_sympair(i: c_int, t: *mut c_char, c: *mut c_char);
    fn mod_empty_card(y: c_int, icon: c_int, col: u16, l1: *const c_char, l2: *const c_char, l3: *const c_char);
    fn mod_circle_bg(x: c_int, y: c_int, d: c_int, c: u16, bg: u16);
    fn gfx_fill(x: c_int, y: c_int, w: c_int, h: c_int, c: u16);
    fn gfx_round(x: c_int, y: c_int, w: c_int, h: c_int, r: c_int, c: u16, bg: u16);
    fn gfx_text(f: *const Font, x: c_int, y: c_int, s: *const c_char, fg: u16, bg: u16) -> c_int;
    fn gfx_text_r(f: *const Font, rx: c_int, y: c_int, s: *const c_char, fg: u16, bg: u16) -> c_int;
    fn gfx_text_c(f: *const Font, cx: c_int, y: c_int, s: *const c_char, fg: u16, bg: u16) -> c_int;
    fn gfx_text_w(f: *const Font, s: *const c_char) -> c_int;
    fn gfx_text_panel(x: c_int, y: c_int, w: c_int, h: c_int, bg: u16, it: *const Item, n: c_int);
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
fn sel_on() -> bool {
    pal(7) != pal(4)
}
fn sel_tx(c: u16, sel: bool) -> u16 {
    if sel && sel_on() { pal(7) } else { c }
}

static mut MAP: core::mem::MaybeUninit<Map> = core::mem::MaybeUninit::uninit();
static mut MSG: core::mem::MaybeUninit<Msg> = core::mem::MaybeUninit::uninit();
static mut SNAP: core::mem::MaybeUninit<Aprs> = core::mem::MaybeUninit::uninit();

unsafe fn callsign(r: &Aprs) {
    unsafe {
        mod_app_title(z!("Your callsign"));
        gfx_round(CARD_X, 70, CARD_W, 60, 14, pal(1), pal(0));
        gfx_text_c(mod_big, SAFE_W / 2, 84, cp(&r.a), pal(4), pal(1));
        gfx_text_c(mod_small, SAFE_W / 2, 150, z!("Keys type letters like a phone:"), pal(5), pal(0));
        gfx_text_c(mod_small, SAFE_W / 2, 172, z!("2 = A B C 2, press again to cycle"), pal(5), pal(0));
        gfx_text_c(mod_small, SAFE_W / 2, 204, z!("Back: delete   P1 P2: SSID"), pal(5), pal(0));
        gfx_text_c(mod_small, SAFE_W / 2, 226, z!("OK: done"), pal(5), pal(0));
    }
}
/// typing a text or a callsign: the card with the end of what is typed, how much, and the keys
unsafe fn typing(r: &Aprs) {
    unsafe {
        mod_app_title(cp(&r.a));
        gfx_fill(0, 50, SAFE_W, 270, pal(0));
        gfx_round(CARD_X, 70, CARD_W, 40, 12, pal(1), pal(0));
        let mut s = cp(&r.b);
        while *s != 0 && gfx_text_w(mod_small, s) > 196 {
            s = s.add(1);
        }
        gfx_text(mod_small, 12, 80, if *s != 0 || r.b[0] != 0 { s } else { z!("(empty)") }, if *s != 0 { pal(4) } else { pal(5) }, pal(1));
        if r.b[0] != 0 {
            gfx_fill(13 + gfx_text_w(mod_small, s), 81, 2, 17, BLUE);
        }
        gfx_text_r(mod_tiny, 212, 116, cp(&r.c), pal(5), pal(0));
        gfx_text_c(mod_tiny, SAFE_W / 2, 150, z!("Keys type letters like a phone:"), pal(5), pal(0));
        gfx_text_c(mod_tiny, SAFE_W / 2, 168, z!("2 = A B C 2, press again to cycle"), pal(5), pal(0));
        gfx_text_c(
            mod_tiny,
            SAFE_W / 2,
            196,
            if r.sel != 0 { z!("1: -   # or Back: delete") } else { z!("0: space   1: . , ? ! - /   # or Back: delete") },
            pal(5),
            pal(0),
        );
        gfx_text_c(mod_tiny, SAFE_W / 2, 214, z!("OK: done"), pal(5), pal(0));
    }
}
/// your symbol: a grid to pick from
unsafe fn symgrid(r: &Aprs) {
    unsafe {
        mod_app_title(z!("Your symbol"));
        gfx_fill(0, 50, SAFE_W, 260, pal(0));
        for i in 0..r.ncells {
            let x = 10 + (i % 4) * 50;
            let y = 56 + (i / 4) * 50;
            let bg = if i == r.n { pal(4) } else { pal(1) };
            gfx_round(x, y, 46, 46, 10, bg, pal(0));
            let (mut t, mut c) = (0 as c_char, 0 as c_char);
            mod_aprs_sympair(i, &mut t, &mut c);
            mod_aprs_sym(x + (46 - r.symn) / 2, y + (46 - r.symn) / 2, t, c, bg);
        }
        gfx_text_c(mod_small, SAFE_W / 2, 262, cp(&r.a), pal(4), pal(0));
        gfx_text_c(mod_tiny, SAFE_W / 2, 290, z!("Up Dn P1 P2: move   OK: choose"), pal(5), pal(0));
    }
}
/// the group: who is in range
unsafe fn group(r: &Aprs) {
    unsafe {
        if r.full != 0 {
            mod_app_title(z!("Group"));
            gfx_fill(0, 50, SAFE_W, 270, pal(0));
        }
        for i in 0..5usize {
            let y = 52 + (i as c_int) * 42;
            let sel = i as i32 == r.sel;
            let bg = if sel { if sel_on() { pal(6) } else { pal(2) } } else { pal(1) };
            let m = &r.gr[i];
            gfx_round(CARD_X, y, CARD_W, 39, 10, bg, pal(0));
            if m.used == 0 {
                gfx_text(mod_small, 16, y + 10, z!("(free)"), sel_tx(pal(5), sel), bg);
                continue;
            }
            let t = [b'1' + i as u8, 0u8];
            let inn = m.state == 1;
            mod_circle_bg(22, y + 19, 18, if inn { GREEN } else { pal(3) }, bg);
            gfx_text_c(mod_tiny, 22, y + 13, cp(&t), if inn { pal(0) } else { pal(4) }, if inn { GREEN } else { pal(3) });
            gfx_text(mod_small, 38, y + 2, cp(&m.call), sel_tx(pal(4), sel), bg);
            gfx_text_r(
                mod_small,
                206,
                y + 2,
                if inn { z!("IN") } else if m.state == 2 { z!("OUT") } else { z!("--") },
                sel_tx(if inn { GREEN } else if m.state == 2 { RED } else { pal(5) }, sel),
                bg,
            );
            gfx_text(mod_tiny, 38, y + 22, cp(&m.det), sel_tx(pal(5), sel), bg);
        }
        gfx_fill(0, 264, SAFE_W, 50, pal(0));
        gfx_text_c(mod_tiny, SAFE_W / 2, 264, cp(&r.a), r.col, pal(0));
        gfx_text_c(mod_tiny, SAFE_W / 2, 280, z!("OK: card  #: radar  *: ping  0: ping all"), pal(5), pal(0));
        gfx_text_c(mod_tiny, SAFE_W / 2, 296, z!("Add or remove: * on a station's card"), pal(5), pal(0));
    }
}
/// My beacon: nine panels, each its name on the left and its value on the right
unsafe fn bk_line(i: c_int, b: &Bk) {
    unsafe {
        let y = 56 + i * 21;
        let w = CARD_W - 16;
        let vw = gfx_text_w(mod_small, cp(&b.val));
        let f = if vw + gfx_text_w(mod_small, cp(&b.lab)) + 10 <= w { mod_small } else { mod_tiny };
        let fw = gfx_text_w(f, cp(&b.val));
        let it = [
            Item { f: mod_small, x: (CARD_X + 10) as i16, y: y as i16, fg: pal(5), s: cp(&b.lab) },
            Item {
                f,
                x: (if b.lab[0] != 0 { CARD_X + 8 + w - fw } else { CARD_X + 8 + (w - fw) / 2 }) as i16,
                y: (y + if f == mod_tiny { 3 } else { 0 }) as i16,
                fg: b.col,
                s: cp(&b.val),
            },
        ];
        if b.lab[0] != 0 {
            gfx_text_panel(CARD_X + 8, y, w, 21, pal(1), it.as_ptr(), 2);
        } else {
            gfx_text_panel(CARD_X + 8, y, w, 21, pal(1), it.as_ptr().add(1), 1);
        }
    }
}
unsafe fn beacon(r: &Aprs) {
    unsafe {
        if r.full != 0 {
            mod_app_title(z!("My beacon"));
            gfx_fill(0, 50, SAFE_W, SAFE_H - 50, pal(0));
            gfx_round(CARD_X, 52, CARD_W, 9 * 21 + 10, 14, pal(1), pal(0));
            gfx_text_c(mod_tiny, SAFE_W / 2, 270, z!("P2: send now   #: beacon mode"), pal(5), pal(0));
            gfx_text_c(mod_tiny, SAFE_W / 2, 288, z!("*: callsign   Back: the list"), pal(5), pal(0));
        }
        for i in 0..9usize {
            bk_line(i as c_int, &r.bk[i]);
        }
    }
}
/// the stations heard: the list is the firmware's; under it the line of how the beacon is, and the keys
unsafe fn list(r: &Aprs) {
    unsafe {
        mod_aprs_list(z!("APRS"));
        if r.n == 0 {
            mod_empty_card(52, IC_APRS, GREEN, cp(&r.a), z!("Stations show here when heard"), core::ptr::null());
        }
        gfx_fill(0, 268, SAFE_W, 42, pal(0));
        gfx_text_c(mod_tiny, SAFE_W / 2, 270, cp(&r.b), r.col, pal(0));
        gfx_text_c(mod_tiny, SAFE_W / 2, 288, z!("OK info 1 msg 5 group 9 setup 0 map"), pal(5), pal(0));
    }
}
unsafe fn setup(r: &Aprs) {
    unsafe {
        mod_aprs_list(z!("APRS setup"));
        gfx_fill(0, 268, SAFE_W, 42, pal(0));
        gfx_text_c(mod_tiny, SAFE_W / 2, 272, cp(&r.b), CYAN, pal(0));
        gfx_text_c(mod_tiny, SAFE_W / 2, 290, z!("OK P2: next  P1: back  Back: save"), pal(5), pal(0));
    }
}
/// a station's card: its symbol and what it is, then a line for each thing known, then its comment and the keys
unsafe fn info(r: &Aprs) {
    unsafe {
        mod_app_title(cp(&r.a));
        gfx_fill(0, 50, SAFE_W, 270, pal(0));
        gfx_round(CARD_X, 52, CARD_W, 226, 14, pal(1), pal(0));
        let mut y: c_int = 60;
        let sx = if mod_aprs_sym(14, y + if r.symn > 20 { -4 } else { 1 }, r.sym_t, r.sym_c, pal(1)) != 0 { 14 + r.symn + 6 } else { 14 };
        gfx_text(mod_small, sx, y, cp(&r.b), r.col, pal(1));
        y += if r.symn > 20 { 28 } else { 24 };
        for i in 0..r.n as usize {
            gfx_text(mod_tiny, 14, y, cp(&r.ln[i].lab), pal(5), pal(1));
            mod_text_fit(mod_small, 74, y - 2, cp(&r.ln[i].val), pal(4), pal(1), 208);
            y += 22;
        }
        if r.txt[0] != 0 {
            let mut ln = [[0u8; 52]; 3];
            let n = mod_text_wrap(cp(&r.txt), ln.as_mut_ptr().cast::<u8>());
            let mut l = 0;
            while l < n && y < 262 {
                gfx_text(mod_tiny, 14, y, cp(&ln[l as usize]), pal(4), pal(1));
                y += 16;
                l += 1;
            }
        }
        gfx_text_c(mod_tiny, SAFE_W / 2, 288, cp(&r.c), pal(5), pal(0));
    }
}
/// APRS messages: the bubbles (yours on the right), and the line being typed
unsafe fn msgs(r: &Aprs) {
    unsafe {
        if r.full != 0 {
            mod_app_title(z!("APRS messages"));
            gfx_text_c(mod_tiny, SAFE_W / 2, 294, z!("OK: send  #: delete  *: to  Up Dn: who"), pal(5), pal(0));
        }
        gfx_fill(0, 50, SAFE_W, 204, pal(0));
        if r.n == 0 {
            mod_empty_card(60, IC_CHAT, GREEN, z!("No messages yet"), z!("Messages to you and bulletins"), z!("show here; acks go by themselves"));
        }
        let m = &mut *(&raw mut MSG).cast::<Msg>();
        let mut y: c_int = 246;
        let mut i = r.n - 1;
        while i >= 0 && y > 60 {
            mod_aprs_msg(i, m);
            let mine = m.kind == 0;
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
            let cc = if m.red != 0 { RED } else { pal(5) };
            if mine {
                gfx_text_r(mod_tiny, 214, y - 12, cp(&m.cap), cc, pal(0));
            } else {
                gfx_text(mod_tiny, 10, y - 12, cp(&m.cap), pal(5), pal(0));
            }
            y -= 14 + h;
            if y < 64 {
                break;
            }
            let x = if mine { 214 - w } else { 6 };
            let bg = if mine { BLUE } else if m.kind == 2 { pal(3) } else { pal(2) };
            gfx_round(x, y, w, h, 10, bg, pal(0));
            for l in 0..lines as usize {
                gfx_text(mod_tiny, x + 8, y + 4 + (l as c_int) * 16, cp(&ln[l]), if mine { WHITE } else { pal(4) }, bg);
            }
            y -= 6;
            i -= 1;
        }
        gfx_round(CARD_X, 256, CARD_W, 32, 12, pal(1), pal(0));
        let x = 12 + gfx_text_w(mod_tiny, cp(&r.a));
        gfx_text(mod_tiny, 10, 266, cp(&r.a), CYAN, pal(1));
        if r.sel != 0 {
            let mut s = cp(&r.b);
            while *s != 0 && gfx_text_w(mod_small, s) > 200 - x {
                s = s.add(1);
            }
            gfx_text(mod_small, x + 2, 262, s, pal(4), pal(1));
            gfx_fill(x + 3 + gfx_text_w(mod_small, s), 263, 2, 17, BLUE);
        } else {
            gfx_text(mod_small, x + 2, 262, z!("Type a message"), pal(5), pal(1));
        }
    }
}
/// the map: the stations heard around you, north up, with range rings; the numbers are the firmware's
unsafe fn map() {
    unsafe {
        let r = &mut *(&raw mut MAP).cast::<Map>();
        mod_aprs_map_get(r);
        mod_app_title(if r.team != 0 { z!("Group radar") } else { z!("APRS map") });
        gfx_fill(0, 52, SAFE_W, 268, pal(0));
        if r.have == 0 {
            mod_empty_card(52, IC_GPS, BLUE, z!("No position yet"), z!("The map needs a GPS fix"), core::ptr::null());
            gfx_text_c(mod_tiny, SAFE_W / 2, 288, z!("0: the list"), pal(5), pal(0));
            return;
        }
        for k in 0..2usize {
            let mut px = r.ring[k][0][0] as c_int;
            let mut py = r.ring[k][0][1] as c_int;
            for q in 1..33usize {
                let x = r.ring[k][q][0] as c_int;
                let y = r.ring[k][q][1] as c_int;
                mod_line(px, py, x, y, 1, pal(3));
                px = x;
                py = y;
            }
        }
        mod_line(MAP_CX - MAP_R, MAP_CY, MAP_CX + MAP_R, MAP_CY, 1, pal(2));
        mod_line(MAP_CX, MAP_CY - MAP_R, MAP_CX, MAP_CY + MAP_R, 1, pal(2));
        gfx_text_c(mod_tiny, MAP_CX, MAP_CY - MAP_R - 14, z!("N"), RED, pal(0));
        gfx_text(mod_tiny, MAP_CX + MAP_R - 30, MAP_CY + 4, cp(&r.lab), pal(5), pal(0));
        mod_circle_bg(MAP_CX, MAP_CY, 7, CYAN, pal(0));
        for i in 0..r.n as usize {
            let s = &r.st[i];
            let (x, y) = (s.x as c_int, s.y as c_int);
            let mut h = r.symn / 2;
            if s.kind != 0 {
                let mut bg = pal(0);
                if s.kind == 2 {
                    mod_circle_bg(x, y, r.symn + 10, s.col, pal(0));
                    bg = s.col;
                    h += 4;
                }
                mod_aprs_sym(x - r.symn / 2, y - r.symn / 2, s.sym_t, s.sym_c, bg);
            } else {
                mod_circle_bg(x, y, if s.cur != 0 { 8 } else { 6 }, s.col, pal(0));
                h = 4;
            }
            let w = gfx_text_w(mod_tiny, cp(&s.call));
            let tx = if x + h + 2 + w > SAFE_W { x - h - 2 - w } else { x + h + 2 };
            gfx_text(mod_tiny, tx, y - 6, cp(&s.call), if s.cur != 0 { pal(4) } else { pal(5) }, pal(0));
        }
        if r.sel[0] != 0 {
            gfx_text_c(mod_small, SAFE_W / 2, 270, cp(&r.sel), pal(4), pal(0));
        } else if r.shown == 0 {
            gfx_text_c(mod_small, SAFE_W / 2, 270, z!("No positions heard yet"), pal(5), pal(0));
        }
        gfx_text_c(
            mod_tiny,
            SAFE_W / 2,
            292,
            if r.ranged != 0 { z!("P1 P2: station  Up Dn: range  0: list") } else { z!("P1 P2: station  Up Dn: range (auto)") },
            pal(5),
            pal(0),
        );
    }
}
/// the banners over any screen: a message heard, an emergency heard, a note (in range, man down)
unsafe fn banner(r: &Aprs) {
    unsafe {
        if r.part == 14 {
            let bg = pal(2);
            gfx_round(2, 2, SAFE_W - 4, 76, 16, bg, pal(0));
            gfx_round(12, 10, 26, 26, 7, GREEN, bg);
            mod_icon_aprs_small(15, 13, WHITE, GREEN);
            gfx_text(mod_tiny, 46, 15, z!("APRS MESSAGE"), pal(5), bg);
            gfx_text_r(mod_tiny, SAFE_W - 14, 15, z!("now"), pal(5), bg);
            gfx_text(mod_small, 14, 36, cp(&r.a), pal(4), bg);
            mod_text_fit(mod_small, 14, 55, cp(&r.b), pal(5), bg, SAFE_W - 14);
        } else if r.part == 15 {
            gfx_round(2, 2, SAFE_W - 4, 76, 16, RED, pal(0));
            gfx_text(mod_tiny, 14, 12, z!("APRS EMERGENCY"), WHITE, RED);
            gfx_text(mod_med, 14, 28, cp(&r.a), WHITE, RED);
            gfx_text(mod_small, 14, 54, cp(&r.b), WHITE, RED);
        } else {
            gfx_round(2, 2, SAFE_W - 4, 76, 16, r.col, pal(0));
            gfx_text(mod_tiny, 14, 12, cp(&r.a), WHITE, r.col);
            mod_text_fit(mod_med, 14, 32, cp(&r.b), WHITE, r.col, SAFE_W - 14);
        }
    }
}
extern "C" fn aprs_draw(part: c_int) {
    unsafe {
        let r = &mut *(&raw mut SNAP).cast::<Aprs>();
        mod_aprs_get(r, part);
        match r.part {
            1 => callsign(r),
            14..=16 => banner(r),
            2 => map(),
            3 => info(r),
            4 | 5 => msgs(r),
            6 => setup(r),
            7 => typing(r),
            8 => symgrid(r),
            9 | 10 => group(r),
            11 | 12 => beacon(r),
            13 => list(r),
            _ => {}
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
pub static aprs_module: Module = Module {
    open: None,
    draw: Some(aprs_draw),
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
