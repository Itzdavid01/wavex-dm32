// SPDX-License-Identifier: GPL-3.0-or-later
//! WaveX DM-32: the list toolkit's drawing in Rust: the rows of a list (one line or the tall two-line kind of the Inbox and the Pager), a Settings row, the
//! scroll bar and the hint under a list. ui.c decides what goes where (which size, what is cut, which row is chosen, the keys); this paints it, each row
//! whole a line at a time (no clearing first: no blink). lists_app.c is the twin (`make LISTS=c`); every app's pixel test draws lists too, and
//! tests/lists_app_test.sh compares both on the lists and Settings.
#![no_std]

use core::ffi::{c_char, c_int};

const SAFE_W: c_int = 220;

const fn rgb(r: u16, g: u16, b: u16) -> u16 {
    ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3)
}
const WHITE: u16 = rgb(255, 255, 255);

macro_rules! z {
    ($s:expr) => {
        concat!($s, "\0").as_ptr().cast::<c_char>()
    };
}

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
/// mod.h's mod_lists_t, field for field
#[repr(C)]
pub struct L {
    part: i32,
    y: i32,
    i: i32,
    r: i32,
    sel: i32,
    last: i32,
    med: i32,
    more: i32,
    tx: i32,
    wb: i32,
    icon_w: i32,
    icon_top: i32,
    nosep: i32,
    wt: i32,
    h: i32,
    th: i32,
    top: i32,
    shown: i32,
    n: i32,
    two: i32,
    had2: i32,
    ax: i32,
    ay: i32,
    bx: i32,
    by: i32,
    small: i32,
    isz: i32,
    nc: u16,
    right: u16,
    hc: u16,
    tc: u16,
    rc: u16,
    bg: u16,
    icol: u16,
    a: *const c_char,
    b: *const c_char,
    l1: *const c_char,
    l2: *const c_char,
    icon: *const u8,
}
unsafe extern "C" {
    static gfx_pal: [u16; 9];
    static mod_tiny: *const Font;
    static mod_small: *const Font;
    static mod_med: *const Font;
    fn gfx_fill(x: c_int, y: c_int, w: c_int, h: c_int, c: u16);
    fn gfx_round(x: c_int, y: c_int, w: c_int, h: c_int, r: c_int, c: u16, bg: u16);
    fn gfx_text_w(f: *const Font, s: *const c_char) -> c_int;
    fn gfx_text_box(f: *const Font, x: c_int, y: c_int, w: c_int, h: c_int, tx: c_int, ty: c_int, s: *const c_char, fg: u16, bg: u16);
    fn gfx_blend(fg: u16, bg: u16, a16: u32) -> u16;
    fn gfx_round_row(row: *mut u16, w: c_int, r: c_int, i: c_int, c: u16, bg: u16);
    fn gfx_round_row_over(row: *mut u16, w: c_int, r: c_int, i: c_int, c: u16);
    fn gfx_text_row(row: *mut u16, x: c_int, y: c_int, w: c_int, it: *const Item, n: c_int);
    fn gfx_row(x: c_int, y: c_int, px: *const u16, w: c_int);
}
fn pal(i: usize) -> u16 {
    unsafe { gfx_pal[i] }
}

/// a row's card: rounded at the top of the first row and the bottom of the last, the chosen one's colour inside
unsafe fn menu_line(row: *mut u16, line: c_int, height: c_int, first: bool, last: bool, selected: bool) {
    unsafe {
        let bottom = height - 1 - line;
        let edge = if first && line < 14 {
            line
        } else if last {
            bottom
        } else {
            14
        };
        gfx_round_row(row, 208, 14, edge, pal(1), pal(0));
        if selected && line >= 2 && bottom >= 2 {
            gfx_round_row_over(row.add(2), 204, 12, (if line < bottom { line } else { bottom }) - 2, pal(6));
        }
    }
}
/// a thin chevron for "more", 6 x 11 pixels, each with its alpha (0-15)
unsafe fn chevron_row(row: *mut u16, line: c_int, fg: u16, bg: u16) {
    unsafe {
        const A: [u32; 11] = [0x150000, 0x5f6000, 0x0bf400, 0x01ce20, 0x002ec1, 0x0007f6, 0x002ec1, 0x01ce20, 0x0bf400, 0x5f6000, 0x150000];
        for k in 0..6 {
            *row.add(k) = gfx_blend(fg, bg, (A[line as usize] >> (20 - 4 * k)) & 15);
        }
    }
}
unsafe fn list_row(m: &L) {
    unsafe {
        let mut row = [0u16; 208];
        let rp = row.as_mut_ptr();
        let items = [
            Item { f: if m.med != 0 { mod_med } else { mod_small }, x: m.tx as i16, y: if m.med != 0 { 10 } else { 12 }, fg: m.nc, s: m.a },
            Item { f: mod_small, x: (204 - m.wb) as i16, y: 12, fg: m.right, s: m.b },
        ];
        for line in 0..m.h {
            menu_line(rp, line, m.h, m.r == 0, m.last != 0, m.sel != 0);
            gfx_text_row(rp, 6, line, 208, items.as_ptr(), if m.more != 0 { 1 } else { 2 });
            let arrow = line - (m.h - 11) / 2;
            if m.more != 0 && arrow >= 0 && arrow < 11 {
                chevron_row(rp.add(192), arrow, m.right, m.bg);
            }
            if line == m.h - 1 && m.sel == 0 && m.last == 0 && m.nosep != 0 {
                for px in 16..206 {
                    row[px - 6] = pal(3);
                }
            }
            if m.icon_w != 0 && line >= m.icon_top && line < m.icon_top + m.icon_w {
                gfx_row(6, m.y + line, rp, 8);
                gfx_row(14 + m.icon_w, m.y + line, rp.add((8 + m.icon_w) as usize), 200 - m.icon_w);
            } else {
                gfx_row(6, m.y + line, rp, 208);
            }
        }
    }
}
unsafe fn tall_row(m: &L) {
    unsafe {
        let mut row = [0u16; 208];
        let rp = row.as_mut_ptr();
        let items = [
            Item { f: mod_small, x: 16, y: 6, fg: m.hc, s: m.a },
            Item { f: mod_tiny, x: (204 - m.wt) as i16, y: 9, fg: m.rc, s: m.b },
            Item { f: mod_small, x: 16, y: 29, fg: m.tc, s: m.l1 },
            Item { f: mod_small, x: 16, y: 50, fg: m.tc, s: m.l2 },
        ];
        for line in 0..m.h {
            menu_line(rp, line, m.h, m.r == 0, m.last != 0, m.sel != 0);
            gfx_text_row(rp, 6, line, 208, items.as_ptr(), 4);
            if line == m.h - 1 && m.sel == 0 && m.last == 0 && m.nosep != 0 {
                for px in 16..206 {
                    row[px - 6] = pal(3);
                }
            }
            gfx_row(6, m.y + line, rp, 208);
        }
    }
}
unsafe fn scroll_bar(m: &L) {
    unsafe {
        let (y, h) = (m.y, m.h);
        let mut th = if m.n > m.shown { h * m.shown / m.n } else { h };
        let mut ty = if m.n > m.shown { (h - th) * m.top / (m.n - m.shown) } else { 0 };
        if th < 14 {
            th = 14;
        }
        if ty > h - th {
            ty = h - th;
        }
        if m.n <= m.shown {
            gfx_fill(SAFE_W - 4, y, 3, h, pal(0));
            return;
        }
        if ty > 0 {
            gfx_fill(SAFE_W - 4, y, 3, ty, pal(0));
        }
        gfx_round(SAFE_W - 4, y + ty, 3, th, 1, pal(5), pal(0));
        if ty + th < h {
            gfx_fill(SAFE_W - 4, y + ty + th, 3, h - ty - th, pal(0));
        }
    }
}
unsafe fn hint(m: &L) {
    unsafe {
        gfx_text_box(mod_tiny, 0, m.y, SAFE_W, m.th, SAFE_W / 2 - gfx_text_w(mod_tiny, m.l1) / 2, 0, m.l1, pal(5), pal(0));
        if !m.l2.is_null() || m.had2 != 0 {
            let s = if m.l2.is_null() { z!("") } else { m.l2 };
            gfx_text_box(mod_tiny, 0, m.y + 15, SAFE_W, m.th, SAFE_W / 2 - gfx_text_w(mod_tiny, s) / 2, 0, s, pal(5), pal(0));
        }
    }
}
/// a Settings row: its coloured icon square, the name and value, the chevron
unsafe fn set_row(m: &L) {
    unsafe {
        let mut row = [0u16; 208];
        let rp = row.as_mut_ptr();
        let items = [
            Item { f: if m.med != 0 { mod_med } else { mod_small }, x: m.ax as i16, y: m.ay as i16, fg: m.nc, s: m.a },
            Item { f: mod_small, x: m.bx as i16, y: m.by as i16, fg: m.right, s: m.b },
        ];
        for line in 0..m.h {
            menu_line(rp, line, m.h, m.r == 0, m.last != 0, m.sel != 0);
            if line >= 8 && line < 38 {
                let l = line - 8;
                gfx_round_row(rp.add(10), 30, 8, if l < 15 { l } else { 29 - l }, m.icol, m.bg);
                if l >= 5 && l < 25 {
                    for k in 0..20usize {
                        let bits = *m.icon.add(((l - 5) * 10) as usize + (k >> 1));
                        row[10 + 5 + k] = gfx_blend(WHITE, m.icol, if k & 1 != 0 { (bits & 15) as u32 } else { (bits >> 4) as u32 });
                    }
                }
            }
            gfx_text_row(rp, 6, line, 208, items.as_ptr(), 2);
            let arrow = line - (m.h - 11) / 2;
            if arrow >= 0 && arrow < 11 {
                chevron_row(rp.add(190), arrow, m.rc, m.bg);
            }
            if line == m.h - 1 && m.sel == 0 && m.last == 0 && m.nosep != 0 {
                for px in 56..206 {
                    row[px - 6] = pal(3);
                }
            }
            gfx_row(6, m.y + line, rp, 208);
        }
    }
}
#[unsafe(no_mangle)]
pub extern "C" fn lists_draw(m: &L) {
    unsafe {
        match m.part {
            1 => list_row(m),
            2 => tall_row(m),
            3 => scroll_bar(m),
            4 => hint(m),
            5 => set_row(m),
            _ => {}
        }
    }
}
