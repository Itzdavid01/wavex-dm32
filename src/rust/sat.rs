// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
//! WaveX DM-32: Satellites (Apps > SAT) as a whole app in Rust: the list sorted by the next pass with a countdown; three pages for a satellite: the
//! figures (pass to the second, where it rises, peaks and sets, the two passes after it, the age of the orbit data), the sky and pointing (the dials:
//! still the firmware's drawing, as the GPS compass is). Doppler: the two links followed on every page, the shift shown, a trim and the 74.4 Hz tone
//! that arms SO-50. The orbits (SGP4, in floating point), the passes, the Doppler and the radio are the firmware's (mod_sat_*); this is the screen of
//! the list and the figures. sat_app.c is its twin (`make SAT=c`); tests/sat_app_test.sh draws both and compares the pictures.
#![no_std]

use core::ffi::{c_char, c_int};

const SAFE_W: c_int = 220;
const CARD_X: c_int = 4;
const CARD_W: c_int = 212;
const LIST_Y: c_int = 52;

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
/// mod.h's mod_sat_t, field for field
#[repr(C)]
pub struct Sat {
    view: i32,
    page: i32,
    tuned: i32,
    ready: i32,
    tone: i32,
    hint_orange: i32,
    when: i32,
    st_col: i32,
    azel_col: u16,
    l1_col: u16,
    l1r_col: u16,
    age_col: u16,
    name: [u8; 20],
    hint: [u8; 48],
    st: [u8; 40],
    azel: [u8; 40],
    range: [u8; 24],
    rate: [u8; 24],
    rx: [u8; 28],
    rx_shift: [u8; 16],
    tx: [u8; 28],
    tx_shift: [u8; 16],
    l1: [u8; 40],
    l1r: [u8; 24],
    l2: [u8; 48],
    l2r: [u8; 24],
    l3: [u8; 48],
    l4: [u8; 64],
    note: [u8; 40],
    age: [u8; 16],
}
unsafe extern "C" {
    static gfx_pal: [u16; 9];
    static mod_tiny: *const Font;
    static mod_small: *const Font;
    static mod_med: *const Font;
    static mod_big: *const Font;
    fn mod_app_title(s: *const c_char);
    fn mod_list_draw(title: *const c_char, hint: *const c_char);
    fn mod_list_h() -> c_int;
    fn mod_sat_get(r: *mut Sat);
    fn mod_sat_extra(full: c_int);
    fn mod_sat_open();
    fn mod_sat_sort();
    fn mod_sat_back() -> c_int;
    fn mod_sat_plan() -> c_int;
    fn mod_sat_key(k: c_int) -> c_int;
    fn gfx_fill(x: c_int, y: c_int, w: c_int, h: c_int, c: u16);
    fn gfx_round(x: c_int, y: c_int, w: c_int, h: c_int, r: c_int, c: u16, bg: u16);
    fn gfx_text(f: *const Font, x: c_int, y: c_int, s: *const c_char, fg: u16, bg: u16) -> c_int;
    fn gfx_text_r(f: *const Font, rx: c_int, y: c_int, s: *const c_char, fg: u16, bg: u16) -> c_int;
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

static mut SAT: core::mem::MaybeUninit<Sat> = core::mem::MaybeUninit::uninit();

unsafe fn line(y: c_int, l: &[u8], lc: u16, r: Option<(&[u8], u16)>) {
    unsafe {
        gfx_fill(12, y, 198, 18, pal(1));
        gfx_text(mod_small, 16, y, cp(l), lc, pal(1));
        if let Some((s, c)) = r {
            gfx_text_r(mod_small, 204, y, cp(s), c, pal(1));
        }
    }
}
unsafe fn data(r: &Sat, full: bool) {
    unsafe {
        if full {
            gfx_round(CARD_X, 52, CARD_W, 212, 14, pal(1), pal(0));
        }
        gfx_fill(12, 58, 198, 34, pal(1));
        gfx_text(mod_big, 16, 58, cp(&r.azel), r.azel_col, pal(1));
        line(94, &r.range, pal(5), Some((&r.rate, pal(5))));
        gfx_fill(12, 114, 198, 50, pal(1));
        gfx_text(mod_med, 16, 114, cp(&r.rx), pal(4), pal(1));
        gfx_text_r(mod_small, 204, 118, cp(&r.rx_shift), CYAN, pal(1));
        gfx_text(mod_med, 16, 139, cp(&r.tx), pal(4), pal(1));
        gfx_text_r(mod_small, 204, 143, cp(&r.tx_shift), CYAN, pal(1));
        if r.when != 0 {
            line(166, &r.l1, r.l1_col, Some((&r.l1r, r.l1r_col)));
            line(184, &r.l2, pal(4), Some((&r.l2r, pal(5))));
            line(202, &r.l3, pal(5), None);
            line(220, &r.l4, pal(5), None);
        } else {
            line(166, &r.l1, pal(5), None);
            gfx_fill(12, 184, 198, 54, pal(1));
        }
        line(240, &r.note, pal(5), Some((&r.age, r.age_col)));
        gfx_fill(0, 268, SAFE_W, 18, pal(0));
        gfx_text_c(mod_small, SAFE_W / 2, 268, cp(&r.st), if r.st_col != 0 { GREEN } else { ORANGE }, pal(0));
    }
}
unsafe fn detail(r: &Sat, full: bool) {
    unsafe {
        if full {
            mod_app_title(cp(&r.name));
            gfx_fill(0, 48, SAFE_W, 246, pal(0));
        }
        if r.ready == 0 {
            if full {
                gfx_round(CARD_X, 52, CARD_W, 212, 14, pal(1), pal(0));
                gfx_text_c(mod_small, SAFE_W / 2, 120, z!("Needs a GPS fix once"), pal(5), pal(1));
            }
            return;
        }
        if full {
            let h = if r.page == 0 && r.tone != 0 {
                z!("Up Dn: sky  * #: trim  0: 74.4 Hz")
            } else if r.page == 0 {
                z!("Up Dn: sky, pointing   * #: trim")
            } else if r.page == 1 {
                z!("Up Dn: pointing, figures  * #: trim")
            } else {
                z!("Up Dn: figures, sky   * #: trim")
            };
            gfx_text_c(mod_tiny, SAFE_W / 2, 294, h, pal(5), pal(0));
        }
        if r.page == 1 || r.page == 2 {
            mod_sat_extra(full as c_int);
        } else {
            data(r, full);
        }
    }
}
unsafe fn whole() {
    unsafe {
        let r = &mut *(&raw mut SAT).cast::<Sat>();
        mod_sat_get(r);
        if r.view >= 0 {
            detail(r, true);
            return;
        }
        mod_sat_sort();
        mod_list_draw(z!("Satellites"), z!(""));
        let y = LIST_Y + mod_list_h() + 8;
        gfx_fill(0, y, SAFE_W, 14, pal(0));
        gfx_text_c(mod_tiny, SAFE_W / 2, y, cp(&r.hint), if r.hint_orange != 0 { ORANGE } else { pal(5) }, pal(0));
    }
}
unsafe fn lines() {
    unsafe {
        let r = &mut *(&raw mut SAT).cast::<Sat>();
        mod_sat_get(r);
        if r.view >= 0 {
            detail(r, false);
        }
    }
}
extern "C" fn open() {
    unsafe { mod_sat_open() }
}
extern "C" fn draw(full: c_int) {
    unsafe {
        if full != 0 {
            whole();
            return;
        }
        match mod_sat_plan() {
            1 => whole(),
            2 => lines(),
            _ => {}
        }
    }
}
extern "C" fn key(k: c_int) {
    unsafe {
        match mod_sat_key(k) {
            1 => whole(),
            2 => lines(),
            _ => {}
        }
    }
}
extern "C" fn back() -> c_int {
    unsafe {
        if mod_sat_back() == 0 {
            return 0;
        }
        whole();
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
pub static sat_module: Module = Module {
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
