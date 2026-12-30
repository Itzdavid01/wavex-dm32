// SPDX-License-Identifier: GPL-3.0-or-later
//! WaveX DM-32: the quick menu as a whole app in Rust, its screen included: nine functions on a 3 x 3 grid, the keys 1-9 run them.
//! It is qmenu_app.c's twin (`make QMENU=c`); tests/qmenu_test.sh draws both and compares the pictures. `unsafe` is only at the
//! border with C. A panic is one trap instruction (rust.mk).
#![no_std]

use core::ffi::{c_char, c_int};

const K_1: c_int = 2;
const K_9: c_int = 10;
const K_OK: c_int = 13;
const K_BACK: c_int = 14;
const K_UP: c_int = 15;
const K_DOWN: c_int = 16;
const K_P1: c_int = 17;
const K_P2: c_int = 18;
const KEYACT_QMENU: c_int = 21;
const QMSLOT_N: c_int = 26;
const SAFE_W: c_int = 220;

#[repr(C)]
pub struct Font {
    _private: [u8; 0],
}
unsafe extern "C" {
    static gfx_pal: [u16; 9];
    static mod_tiny: *const Font;
    static mod_big: *const Font;
    fn mod_title(s: *const c_char);
    fn mod_qm_slot(i: c_int) -> c_int;
    fn mod_do_action(a: c_int);
    fn mod_home();
    fn mod_knob() -> c_int;
    fn gfx_round(x: c_int, y: c_int, w: c_int, h: c_int, r: c_int, c: u16, bg: u16);
    fn gfx_text_c(f: *const Font, cx: c_int, y: c_int, s: *const c_char, fg: u16, bg: u16) -> c_int;
}
const fn rgb(r: u16, g: u16, b: u16) -> u16 {
    ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3)
}
macro_rules! z {
    ($s:expr) => {
        concat!($s, "\0").as_ptr().cast::<c_char>()
    };
}
struct Names([*const c_char; 31]);
unsafe impl Sync for Names {}
static SHORT: Names = Names([
    z!(""), z!("FM radio"), z!("Light"), z!("Monitor"), z!("Scan"), z!("Call"), z!("S-meter"), z!("VFO/Chan"), z!("Zone +"),
    z!("Power"), z!("Lock"), z!("Dual"), z!("Text"), z!("GPS"), z!("Weather"), z!("Find"), z!("Quick"), z!("Zone -"),
    z!("Contact +"), z!("Contact -"), z!("Contact"), z!(""), z!(""), z!("Slot"), z!("Color"), z!("RAN"), z!(""), z!(""), z!("Set NAC"), z!(""), z!("Talk"),
]);
const DEFAULT: [c_int; 9] = [4, 3, 2, 11, 9, 8, 20, 10, 1];

static mut SEL: c_int = 0;

fn action(i: c_int) -> c_int {
    let mut v = unsafe { mod_qm_slot(i) };
    if v == 0 {
        v = DEFAULT[i as usize];
    }
    if v == QMSLOT_N - 1 {
        return 30; // slot 25: Talkaround (key action 30)
    }
    if v >= KEYACT_QMENU && v < QMSLOT_N - 2 {
        return v + 2;
    }
    if v == QMSLOT_N - 2 {
        return 28; // slot 24: Set NAC (key action 28)
    }
    if v >= 1 && v < KEYACT_QMENU { v } else { DEFAULT[i as usize] }
}
extern "C" fn open() {
    unsafe { SEL = 0 };
}
extern "C" fn draw(_full: c_int) {
    const TW: c_int = 68;
    const TH: c_int = 62;
    const GAP: c_int = 4;
    const X0: c_int = 4;
    const Y0: c_int = 54;
    unsafe {
        let pal = gfx_pal;
        let (bg, card, text, dim) = (pal[0], pal[1], pal[4], pal[5]);
        let white = rgb(255, 255, 255);
        let blue = rgb(10, 132, 255);
        mod_title(z!("Quick menu"));
        let mut i: c_int = 0;
        let mut y = Y0;
        while i < 9 {
            let mut x = X0;
            let mut c = 0;
            while c < 3 {
                let sel = i == SEL;
                let b = if sel { blue } else { card };
                let d = [b'1' + i as u8, 0u8];
                gfx_round(x, y, TW, TH, 12, b, bg);
                gfx_text_c(mod_big, x + TW / 2, y + 6, d.as_ptr().cast(), if sel { white } else { dim }, b);
                gfx_text_c(mod_tiny, x + TW / 2, y + TH - 22, SHORT.0[action(i) as usize], if sel { white } else { text }, b);
                x += TW + GAP;
                i += 1;
                c += 1;
            }
            y += TH + GAP;
        }
        gfx_text_c(mod_tiny, SAFE_W / 2, Y0 + 3 * (TH + GAP) + 6, z!("1-9 or OK: do it    Back: close"), dim, bg);
    }
}
extern "C" fn key(k: c_int) {
    unsafe {
        if k == K_BACK {
            mod_home();
            return;
        }
        if k >= K_1 && k <= K_9 {
            mod_do_action(action(k - K_1));
            return;
        }
        if k == K_OK {
            mod_do_action(action(SEL));
            return;
        }
        let knob = mod_knob() != 0;
        let d = if k == K_UP {
            if knob { -1 } else { -3 }
        } else if k == K_DOWN {
            if knob { 1 } else { 3 }
        } else if k == K_P1 {
            -1
        } else if k == K_P2 {
            1
        } else {
            0
        };
        if d != 0 {
            let mut n = SEL + d;
            if n < 0 {
                n += 9;
            }
            if n >= 9 {
                n -= 9;
            }
            SEL = n;
            draw(1);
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
pub static qmenu_module: Module = Module {
    open: Some(open),
    draw: Some(draw),
    key: Some(key),
    back: None,
    action: None,
    tick: None,
    key_raw: None,
    key_first: None,
    ptt: None,
    tx_begin: None,
    tx_end: None,
};
