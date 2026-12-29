// SPDX-License-Identifier: GPL-3.0-or-later
// Weather app changes: Copyright (C) 2026 Manuel - EA7JRS
//! WaveX DM-32: Weather (Apps > Weather) as a whole app in Rust: four pages (P1 / P2). NOAA: the seven NOAA Weather Radio channels (WaveX zone,
//! 5-11) with an S-meter each (OK: listen, Up Dn: change). Alerts: the SAME headers decoded, newest first: what, issued when, for how long, where,
//! by whom (OK: one in full). APRS: the weather stations heard on APRS, nearest first (anywhere in the world, not only where NOAA is). Area: up to
//! four SAME county codes; with any set, only alerts for them sound (the others are kept, dimmed). What the pages say (the alerts' words, the
//! stations' readings in the units the settings choose, the S levels), the keys' work and the SAME headers are the firmware's (mod_we_*); this is
//! the screen. weather_app.c is its twin (`make WEATHER=c`); tests/weather_app_test.sh draws both and compares the pictures.
#![no_std]

use core::ffi::{c_char, c_int};

const SAFE_W: c_int = 220;
const CARD_X: c_int = 4;
const CARD_W: c_int = 212;
const LIST_Y: c_int = 52;
const IC_WEATHER: c_int = 12;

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
pub struct Item {
    f: *const Font,
    x: i16,
    y: i16,
    fg: u16,
    s: *const c_char,
}
#[repr(C)]
pub struct Row {
    a: [u8; 40],
    b: [u8; 72],
    c: [u8; 20],
    col: u16,
}
/// mod.h's mod_we_t, field for field
#[repr(C)]
pub struct We {
    page: i32,
    sel: i32,
    detail: i32,
    edit_n: i32,
    listening: i32,
    n: i32,
    top: i32,
    ncodes: i32,
    edit: [u8; 8],
    dbm: [i16; 7],
    seg: [i8; 7],
    codes: [u32; 4],
    hz: [u32; 7],
    row: [Row; 5],
    d_name: [u8; 48],
    d_org: [u8; 48],
    d_when: [u8; 32],
    d_area: [u8; 72],
    d_by: [u8; 48],
    listen: [u8; 32],
    d_col: u16,
}
unsafe extern "C" {
    static gfx_pal: [u16; 9];
    static mod_tiny: *const Font;
    static mod_small: *const Font;
    static mod_med: *const Font;
    static mod_big: *const Font;
    fn mod_title(s: *const c_char);
    fn mod_scol(i: c_int) -> u16;
    fn mod_put_s(p: *mut u8, s: *const c_char) -> *mut u8;
    fn mod_put_u(p: *mut u8, v: u32, digits: c_int, pad: c_char) -> *mut u8;
    fn mod_put_freq(p: *mut u8, hz: u32, decimals: c_int) -> *mut u8;
    fn mod_empty_card(y: c_int, icon: c_int, col: u16, l1: *const c_char, l2: *const c_char, l3: *const c_char);
    fn mod_we_get(r: *mut We);
    fn mod_we_open();
    fn mod_we_key(k: c_int) -> c_int;
    fn mod_we_back() -> c_int;
    fn gfx_fill(x: c_int, y: c_int, w: c_int, h: c_int, c: u16);
    fn gfx_round(x: c_int, y: c_int, w: c_int, h: c_int, r: c_int, c: u16, bg: u16);
    fn gfx_blend(fg: u16, bg: u16, a16: u32) -> u16;
    fn gfx_text(f: *const Font, x: c_int, y: c_int, s: *const c_char, fg: u16, bg: u16) -> c_int;
    fn gfx_text_r(f: *const Font, rx: c_int, y: c_int, s: *const c_char, fg: u16, bg: u16) -> c_int;
    fn gfx_text_w(f: *const Font, s: *const c_char) -> c_int;
    fn gfx_text_c(f: *const Font, cx: c_int, y: c_int, s: *const c_char, fg: u16, bg: u16) -> c_int;
    fn gfx_text_box(f: *const Font, x: c_int, y: c_int, w: c_int, h: c_int, tx: c_int, ty: c_int, s: *const c_char, fg: u16, bg: u16);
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
const SP: c_char = b' ' as c_char;
/// text on a row: its own colour on the selected bar when the theme has one (gfx.h's SEL_TX)
fn sel_tx(c: u16, sel: bool) -> u16 {
    if sel && pal(7) != pal(4) { pal(7) } else { c }
}
fn cp(a: &[u8]) -> *const c_char {
    a.as_ptr().cast()
}
unsafe fn strlen(a: &[u8]) -> usize {
    let mut n = 0usize;
    while n < a.len() && a[n] != 0 {
        n += 1;
    }
    n
}

static mut WE: core::mem::MaybeUninit<We> = core::mem::MaybeUninit::uninit();

unsafe fn page_title(r: &We) {
    unsafe {
        mod_title(match r.page & 3 {
            0 => z!("Weather"),
            1 => z!("Weather alerts"),
            2 => z!("APRS weather"),
            _ => z!("Alert area"),
        });
        gfx_fill(0, 286, SAFE_W, 24, pal(0));
        gfx_text_c(mod_tiny, SAFE_W / 2, 290, z!("P1 P2: NOAA, alerts, APRS, area"), pal(5), pal(0));
    }
}
unsafe fn noaa_row(r: &We, i: usize) {
    unsafe {
        let mut t = [0u8; 16];
        let mut f = [0u8; 16];
        let y: c_int = 54 + (i as c_int) * 28;
        let sel = i as i32 == r.sel;
        let ls = i as i32 == r.listening;
        let bg = if sel { pal(6) } else { pal(1) };
        t[0] = b'W';
        t[1] = b'X';
        t[2] = b'1' + i as u8;
        mod_put_freq(f.as_mut_ptr(), r.hz[i], 3);
        let it = [
            Item { f: mod_small, x: 16, y: (y + 4) as i16, fg: sel_tx(if ls { CYAN } else { pal(4) }, sel), s: cp(&t) },
            Item { f: mod_small, x: 56, y: (y + 4) as i16, fg: sel_tx(if ls { CYAN } else { pal(5) }, sel), s: cp(&f) },
        ];
        gfx_text_panel(10, y, 112, 27, bg, it.as_ptr(), 2);
        let d = r.dbm[i] as c_int;
        let s = r.seg[i] as c_int;
        gfx_fill(122, y, 45, 9, bg);
        gfx_fill(122, y + 18, 45, 9, bg);
        let mut x: c_int = 122;
        let mut k: c_int = 0;
        while k < 9 {
            let c = mod_scol(k);
            gfx_fill(x, y + 9, 4, 9, if k <= s { c } else { gfx_blend(c, bg, 2) });
            gfx_fill(x + 4, y + 9, 1, 9, bg);
            x += 5;
            k += 1;
        }
        let mut p = t.as_mut_ptr();
        if d <= -160 {
            mod_put_s(p, z!("--"));
        } else {
            p.write(b'S');
            p = p.add(1);
            if s <= 8 {
                p.write((b'1' as i32 + if s < 0 { -1 } else { s }) as u8);
                p.add(1).write(0);
            } else {
                p.write(b'9');
                p.add(1).write(b'+');
                mod_put_u(p.add(2), ((s - 8) * 10) as u32, 1, SP);
            }
        }
        let col = if s >= 0 { mod_scol(if s < 14 { s } else { 14 }) } else { pal(5) };
        gfx_text_box(mod_small, 167, y, 43, 27, 39 - gfx_text_w(mod_small, cp(&t)), 4, cp(&t), sel_tx(col, sel), bg);
    }
}
unsafe fn noaa_draw(r: &We, full: bool) {
    unsafe {
        if full {
            gfx_round(CARD_X, 50, CARD_W, 7 * 28 + 8, 12, pal(1), pal(0));
            gfx_fill(0, 258, SAFE_W, 28, pal(0));
            gfx_text_c(mod_tiny, SAFE_W / 2, 262, z!("OK: listen   Up Dn: change"), pal(5), pal(0));
        }
        for i in 0..7 {
            noaa_row(r, i);
        }
    }
}
/// centred, on two lines at the space that fits best; the next y
unsafe fn lines(s: &[u8], f: *const Font, y: c_int, c: u16, bg: u16) -> c_int {
    unsafe {
        let mut a = [0u8; 48];
        let mut n = strlen(s);
        if n > 47 {
            n = 47;
        }
        let mut i = 0usize;
        while i < n {
            a[i] = s[i];
            i += 1;
        }
        let lh: c_int = if f == mod_big { 32 } else if f == mod_small { 20 } else { 24 };
        if gfx_text_w(f, cp(&a)) <= 196 {
            gfx_text_c(f, SAFE_W / 2, y, cp(&a), c, bg);
            return y + lh + 2;
        }
        let mut best: usize = 0;
        let mut found = false;
        let mut bw: c_int = 9999;
        let mut i = 1usize;
        while i < n {
            if a[i] == b' ' {
                a[i] = 0;
                let w1 = gfx_text_w(f, cp(&a));
                let w2 = gfx_text_w(f, a.as_ptr().add(i + 1).cast());
                a[i] = b' ';
                let w = if w1 > w2 { w1 } else { w2 };
                if w < bw {
                    bw = w;
                    best = i;
                    found = true;
                }
            }
            i += 1;
        }
        if !found || bw > 196 {
            if f == mod_small {
                gfx_text_c(f, SAFE_W / 2, y, cp(&a), c, bg);
                return y + 24;
            }
            return lines(s, mod_small, y, c, bg);
        }
        a[best] = 0;
        gfx_text_c(f, SAFE_W / 2, y, cp(&a), c, bg);
        gfx_text_c(f, SAFE_W / 2, y + lh, a.as_ptr().add(best + 1).cast(), c, bg);
        y + 2 * lh + 2
    }
}
unsafe fn alerts_draw(r: &We) {
    unsafe {
        if r.detail != 0 {
            gfx_fill(0, 50, SAFE_W, 236, pal(0));
            gfx_round(CARD_X, 52, CARD_W, 200, 14, pal(1), pal(0));
            let mut y = lines(&r.d_name, mod_med, 62, r.d_col, pal(1));
            gfx_text_c(mod_small, SAFE_W / 2, y, cp(&r.d_org), r.d_col, pal(1));
            y += 22;
            gfx_text_c(mod_small, SAFE_W / 2, y, cp(&r.d_when), r.d_col, pal(1));
            y += 22;
            gfx_text_c(mod_tiny, SAFE_W / 2, y, cp(&r.d_area), r.d_col, pal(1));
            y += 16;
            gfx_text_c(mod_tiny, SAFE_W / 2, y, cp(&r.d_by), r.d_col, pal(1));
            gfx_fill(0, 258, SAFE_W, 28, pal(0));
            gfx_text_c(mod_tiny, SAFE_W / 2, 262, z!("Back: the list"), pal(5), pal(0));
            return;
        }
        gfx_fill(0, 50, SAFE_W, 236, pal(0));
        if r.n == 0 {
            mod_empty_card(LIST_Y, IC_WEATHER, ORANGE, z!("No alerts yet"), z!("SAME headers heard on NOAA"), z!("show here"));
        }
        let mut y: c_int = 52;
        let mut i = 0i32;
        while i < r.n && i < 5 {
            let row = &r.row[i as usize];
            let sel = i == r.sel;
            let bg = if sel { pal(6) } else { pal(1) };
            gfx_round(CARD_X, y, CARD_W, 39, 10, bg, pal(0));
            let f = if gfx_text_w(mod_small, cp(&row.a)) > 190 { mod_tiny } else { mod_small };
            gfx_text(f, 16, y + 2, cp(&row.a), sel_tx(row.col, sel), bg);
            gfx_text(mod_tiny, 16, y + 22, cp(&row.b), sel_tx(pal(5), sel), bg);
            y += 41;
            i += 1;
        }
        gfx_fill(0, 258, SAFE_W, 28, pal(0));
        if r.n != 0 {
            gfx_text_c(mod_tiny, SAFE_W / 2, 262, z!("OK: the alert in full"), pal(5), pal(0));
        }
    }
}
unsafe fn aprs_draw(r: &We) {
    unsafe {
        gfx_fill(0, 50, SAFE_W, 236, pal(0));
        if r.n == 0 {
            mod_empty_card(LIST_Y, IC_WEATHER, CYAN, z!("No APRS weather yet"), cp(&r.listen), core::ptr::null());
        }
        let mut y: c_int = 52;
        let mut q = 0i32;
        while q < 5 && r.top + q < r.n {
            let row = &r.row[q as usize];
            let sel = r.top + q == r.sel;
            let bg = if sel { pal(6) } else { pal(1) };
            gfx_round(CARD_X, y, CARD_W, 39, 10, bg, pal(0));
            gfx_text(mod_small, 16, y + 2, cp(&row.a), sel_tx(pal(4), sel), bg);
            if row.c[0] != 0 {
                gfx_text_r(mod_small, 206, y + 2, cp(&row.c), sel_tx(pal(5), sel), bg);
            }
            gfx_text(mod_tiny, 16, y + 22, if row.b[0] != 0 { cp(&row.b) } else { z!("weather station") }, sel_tx(pal(5), sel), bg);
            y += 41;
            q += 1;
        }
        gfx_fill(0, 258, SAFE_W, 28, pal(0));
        if r.n != 0 {
            gfx_text_c(mod_tiny, SAFE_W / 2, 262, z!("OK: its APRS card"), pal(5), pal(0));
        }
    }
}
unsafe fn area_draw(r: &We) {
    unsafe {
        let mut t = [0u8; 24];
        gfx_fill(0, 50, SAFE_W, 236, pal(0));
        gfx_round(CARD_X, 52, CARD_W, 4 * 30 + 8, 12, pal(1), pal(0));
        let mut y: c_int = 56;
        for k in 0..4usize {
            let sel = k as i32 == r.sel;
            let bg = if sel { pal(6) } else { pal(1) };
            gfx_fill(10, y, 200, 29, bg);
            let p = mod_put_s(t.as_mut_ptr(), z!("Code "));
            mod_put_u(p, k as u32 + 1, 1, SP);
            gfx_text(mod_small, 16, y + 5, cp(&t), sel_tx(pal(5), sel), bg);
            if sel && r.edit_n != 0 {
                let n = r.edit_n as usize;
                for i in 0..6usize {
                    t[i] = if i < n { r.edit[i] } else { b'_' };
                }
                t[6] = 0;
                gfx_text_r(mod_med, 204, y + 2, cp(&t), sel_tx(ORANGE, sel), bg);
            } else if r.codes[k] != 0 {
                let e = mod_put_u(t.as_mut_ptr(), r.codes[k], 6, b'0' as c_char);
                e.write(0);
                gfx_text_r(mod_med, 204, y + 2, cp(&t), sel_tx(pal(4), sel), bg);
            } else {
                gfx_text_r(mod_small, 204, y + 5, z!("none"), sel_tx(pal(5), sel), bg);
            }
            y += 30;
        }
        let y = 56 + 4 * 30 + 12;
        if r.ncodes != 0 {
            gfx_text_c(mod_small, SAFE_W / 2, y, z!("Only these sound"), GREEN, pal(0));
        } else {
            gfx_text_c(mod_small, SAFE_W / 2, y, z!("None: every alert sounds"), pal(5), pal(0));
        }
        gfx_text_c(mod_tiny, SAFE_W / 2, y + 24, z!("Your county's 6-digit SAME code:"), pal(5), pal(0));
        gfx_text_c(mod_tiny, SAFE_W / 2, y + 40, z!("weather.gov/nwr/counties"), pal(5), pal(0));
        gfx_fill(0, 258, SAFE_W, 28, pal(0));
        gfx_text_c(mod_tiny, SAFE_W / 2, 262, z!("0-9: type   *: delete   #: clear"), pal(5), pal(0));
    }
}
unsafe fn draw_page(full: bool) {
    unsafe {
        let r = &mut *(&raw mut WE).cast::<We>();
        mod_we_get(r);
        if full {
            page_title(r);
        }
        match r.page {
            0 => noaa_draw(r, full),
            1 => alerts_draw(r),
            2 => aprs_draw(r),
            _ => area_draw(r),
        }
    }
}
extern "C" fn open() {
    unsafe { mod_we_open() }
}
extern "C" fn draw(full: c_int) {
    unsafe { draw_page(full != 0) }
}
extern "C" fn key(k: c_int) {
    unsafe {
        let r = mod_we_key(k);
        if r == 1 {
            draw_page(true);
        } else if r == 2 {
            draw_page(false);
        }
    }
}
extern "C" fn back() -> c_int {
    unsafe {
        let r = mod_we_back();
        if r == 0 {
            return 0;
        }
        draw_page(r == 1);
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
pub static weather_module: Module = Module {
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
