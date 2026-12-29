// SPDX-License-Identifier: GPL-3.0-or-later
//! WaveX DM-32: the shell's screens in Rust: the app grid (pages of 3 x 3 tiles, their dots, the dock of four), the power-on PIN screen and About. Which
//! apps there are, the selected one, the unread badge and every string are the firmware's (ui.c, through mod_shell_get); this draws them, each tile whole
//! a row at a time so turning the page doesn't blink. launcher_app.c is the twin (`make LAUNCHER=c`); tests/launcher_app_test.sh draws both and compares the pictures.
#![no_std]

use core::ffi::{c_char, c_int};

const SAFE_W: c_int = 220;
const SAFE_H: c_int = 310;

const fn rgb(r: u16, g: u16, b: u16) -> u16 {
    ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3)
}
const WHITE: u16 = rgb(255, 255, 255);
const BLUE: u16 = rgb(10, 132, 255);
const RED: u16 = rgb(255, 69, 58);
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
/// mod.h's mod_shell_t, field for field
#[repr(C)]
pub struct Shell {
    part: i32,
    arg: i32,
    page: i32,
    npages: i32,
    nv: i32,
    sel: i32,
    cx: i32,
    y: i32,
    nb: i32,
    isz: i32,
    ism: i32,
    th: i32,
    pin_n: i32,
    pin_new: i32,
    color: u16,
    ic: *const u8,
    ic2: *const u8,
    name: [u8; 16],
    q: [u8; 24],
    hint: [u8; 24],
    s: [[u8; 48]; 5],
}
unsafe extern "C" {
    static gfx_pal: [u16; 9];
    static mod_tiny: *const Font;
    static mod_small: *const Font;
    static mod_med: *const Font;
    static mod_big: *const Font;
    fn mod_shell_get(r: *mut Shell, part: c_int, arg: c_int);
    fn mod_status_bar();
    fn mod_icon_big(ic: *const u8, x: c_int, y: c_int, fg: u16, bg: u16);
    fn gfx_fill(x: c_int, y: c_int, w: c_int, h: c_int, c: u16);
    fn gfx_round(x: c_int, y: c_int, w: c_int, h: c_int, r: c_int, c: u16, bg: u16);
    fn gfx_text_c(f: *const Font, cx: c_int, y: c_int, s: *const c_char, fg: u16, bg: u16) -> c_int;
    fn gfx_text_w(f: *const Font, s: *const c_char) -> c_int;
    fn gfx_text_box(f: *const Font, x: c_int, y: c_int, w: c_int, h: c_int, tx: c_int, ty: c_int, s: *const c_char, fg: u16, bg: u16);
    fn gfx_tile(x: c_int, y: c_int, w: c_int, h: c_int, r: c_int, t: c_int, c: u16, fill: u16, bg: u16, mask: *const u8, ix: c_int, iy: c_int, size: c_int, fg: u16);
    fn gfx_blend(fg: u16, bg: u16, a16: u32) -> u16;
    fn gfx_round_row_over(row: *mut u16, w: c_int, r: c_int, i: c_int, c: u16);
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
fn cp(a: &[u8]) -> *const c_char {
    a.as_ptr().cast()
}

static mut SNAP: core::mem::MaybeUninit<Shell> = core::mem::MaybeUninit::uninit();
fn snap() -> &'static mut Shell {
    unsafe { &mut *(&raw mut SNAP).cast::<Shell>() }
}

/// one tile of the grid or one of the dock's four, whole
unsafe fn tile(i: c_int) {
    unsafe {
        let r = snap();
        mod_shell_get(r, 3, i);
        let sel = i == r.sel;
        if i >= r.nv {
            gfx_tile(r.cx - 19, r.y - 1, 38, 38, 10, if sel { 3 } else { 1 }, if sel { pal(8) } else { pal(2) }, r.color, pal(2), r.ic, 9, 9, r.ism, WHITE);
            return;
        }
        let (cx, y, c, nb) = (r.cx, r.y, r.color, r.nb);
        let under = pal(0);
        let ring = if sel { pal(8) } else { under };
        let t: c_int = if sel { 3 } else { 1 };
        let b = [if nb > 9 { b'9' } else { b'0' + nb as u8 }, if nb > 9 { b'+' } else { 0 }, 0u8, 0u8];
        let bi = Item { f: mod_tiny, x: (cx + 23 - gfx_text_w(mod_tiny, cp(&b)) / 2) as i16, y: (y - 2) as i16, fg: WHITE, s: cp(&b) };
        let stride = (r.isz + 1) >> 1;
        let mut row = [0u16; 60];
        for j in -4..54 {
            for q in 0..60 {
                row[q] = under;
            }
            if j >= 0 {
                let e = if j < 14 { j } else if 53 - j < 14 { 53 - j } else { 14 };
                gfx_round_row_over(row.as_mut_ptr(), 54, 14, e, ring);
                if j >= t && j < 54 - t {
                    let ei = if j - t < 14 - t { j - t } else if 53 - t - j < 14 - t { 53 - t - j } else { 14 - t };
                    gfx_round_row_over(row.as_mut_ptr().add(t as usize), 54 - 2 * t, 14 - t, ei, c);
                }
                if j >= 12 && j < 12 + r.isz {
                    for q in 0..r.isz {
                        let v = *r.ic.add(((j - 12) * stride + (q >> 1)) as usize);
                        let al = if q & 1 != 0 { v & 15 } else { v >> 4 };
                        if al != 0 {
                            row[(12 + q) as usize] = gfx_blend(WHITE, c, al as u32);
                        }
                    }
                }
            }
            if nb != 0 && j < 14 {
                let e = if j + 4 < 9 { j + 4 } else if 13 - j < 9 { 13 - j } else { 9 };
                gfx_round_row_over(row.as_mut_ptr().add(41), 18, 9, e, RED);
                gfx_text_row(row.as_mut_ptr(), cx - 27, y - 1 + j, 60, &bi, 1);
            }
            gfx_row(cx - 27, y - 1 + j, row.as_ptr(), 60);
        }
        gfx_text_box(mod_tiny, cx - 36, y + 54, 73, r.th, 36 - gfx_text_w(mod_tiny, cp(&r.name)) / 2, 0, cp(&r.name), if sel { pal(4) } else { pal(5) }, under);
    }
}
unsafe fn dock() {
    unsafe {
        gfx_round(7, 261, 206, 46, 14, pal(2), pal(0));
        let nv = snap().nv;
        for k in 0..4 {
            tile(nv + k);
        }
    }
}
/// a page of tiles and its dots, each tile over the page before (an empty slot cleared)
unsafe fn page(pg: c_int) {
    unsafe {
        let r = snap();
        mod_shell_get(r, 2, pg);
        let (nv, np, th) = (r.nv, r.npages, r.th);
        let (mut col, mut rw) = (0, 0);
        for k in 0..9 {
            let i = pg * 9 + k;
            if i < nv {
                tile(i);
            } else {
                gfx_fill(37 + col * 73 - 36, 27 + rw * 73 - 5, 73, 59 + th, pal(0));
            }
            col += 1;
            if col == 3 {
                col = 0;
                rw += 1;
            }
        }
        for p in 0..np {
            gfx_round(SAFE_W / 2 - np * 6 + p * 12 + 3, 250, 6, 6, 3, if p == pg { pal(4) } else { pal(3) }, pal(0));
        }
    }
}
unsafe fn pin_part() {
    unsafe {
        let r = snap();
        mod_shell_get(r, 6, 0);
        gfx_text_box(mod_med, 0, 122, SAFE_W, 28, (SAFE_W - gfx_text_w(mod_med, cp(&r.q))) / 2, 2, cp(&r.q), pal(4), pal(0));
        for i in 0..4 {
            gfx_round(56 + i * 30, 170, 18, 18, 9, if i < r.pin_n { pal(4) } else { pal(3) }, pal(0));
        }
        gfx_text_box(mod_tiny, 0, 268, SAFE_W, 18, (SAFE_W - gfx_text_w(mod_tiny, cp(&r.hint))) / 2, 2, cp(&r.hint), pal(5), pal(0));
        gfx_fill(0, 286, SAFE_W, SAFE_H - 286, pal(0));
    }
}
unsafe fn about() {
    unsafe {
        let r = snap();
        mod_shell_get(r, 7, 0);
        gfx_fill(0, 0, SAFE_W, SAFE_H, pal(0));
        mod_status_bar();
        gfx_round(70, 34, 80, 80, 22, BLUE, pal(0));
        mod_icon_big(r.ic, 95, 59, WHITE, BLUE);
        gfx_text_c(mod_big, SAFE_W / 2, 126, z!("WaveX"), pal(4), pal(0));
        gfx_text_c(mod_small, SAFE_W / 2, 156, z!("for the Baofeng DM-32"), pal(5), pal(0));
        gfx_text_c(mod_med, SAFE_W / 2, 186, cp(&r.s[4]), pal(4), pal(0));
        gfx_text_c(mod_small, SAFE_W / 2, 212, z!("wavexradio.com"), CYAN, pal(0));
        gfx_text_c(mod_small, SAFE_W / 2, 230, cp(&r.s[0]), pal(5), pal(0));
        gfx_text_c(mod_tiny, SAFE_W / 2, 248, cp(&r.s[1]), pal(5), pal(0));
        gfx_text_c(mod_tiny, SAFE_W / 2, 261, cp(&r.s[2]), pal(5), pal(0));
        gfx_text_c(mod_tiny, SAFE_W / 2, 274, cp(&r.s[3]), pal(5), pal(0));
        gfx_text_c(mod_tiny, SAFE_W / 2, 292, z!("Back: Settings"), pal(5), pal(0));
    }
}
#[unsafe(no_mangle)]
pub extern "C" fn shell_draw(part: c_int, arg: c_int) {
    unsafe {
        match part {
            1 => {
                let r = snap();
                mod_shell_get(r, 1, 0);
                let pg = r.page;
                gfx_fill(0, 0, SAFE_W, SAFE_H, pal(0));
                mod_status_bar();
                page(pg);
                dock();
            }
            2 => page(arg),
            3 => tile(arg),
            4 => dock(),
            5 => {
                let r = snap();
                mod_shell_get(r, 5, 0);
                gfx_fill(0, 0, SAFE_W, SAFE_H, pal(0));
                mod_status_bar();
                gfx_round(80, 50, 60, 60, 16, BLUE, pal(0));
                mod_icon_big(r.ic, 95, 65, WHITE, BLUE);
                pin_part();
            }
            6 => pin_part(),
            7 => about(),
            _ => {}
        }
    }
}
