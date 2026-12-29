// SPDX-License-Identifier: GPL-3.0-or-later
//! WaveX DM-32: Number entry (opened from Settings) as a whole app in Rust: a custom repeater offset (kHz, # for + / -), a custom DMR talk group,
//! the UTC offset (1.3; Up / Down step through the offsets in use, 1.5: GitHub #75), the APRS frequency (1.5.1, GitHub #111) and a talk group on
//! this channel (Quick settings, PR #153). Where it starts and what OK saves are the firmware's (mod_ne_*); this is the screen and the digits.
//! nument_app.c is its twin (`make NUMENT=c`); tests/nument_app_test.sh draws both and compares the pictures.
#![no_std]

use core::ffi::{c_char, c_int};

const SAFE_W: c_int = 220;
const CARD_X: c_int = 4;
const CARD_W: c_int = 212;
const K_0: c_int = 1;
const K_9: c_int = 10;
const K_HASH: c_int = 12;
const K_OK: c_int = 13;
const K_BACK: c_int = 14;
const K_UP: c_int = 15;
const K_DOWN: c_int = 16;

#[repr(C)]
pub struct Font {
    _private: [u8; 0],
}
#[repr(C)]
pub struct Ne {
    kind: i32,
    neg: i32,
    nd: i32,
    fresh: i32,
    val: u32,
}
unsafe extern "C" {
    static gfx_pal: [u16; 9];
    static mod_tiny: *const Font;
    static mod_small: *const Font;
    static mod_big: *const Font;
    fn mod_title(s: *const c_char);
    fn mod_put_s(p: *mut u8, s: *const c_char) -> *mut u8;
    fn mod_put_u(p: *mut u8, v: u32, digits: c_int, pad: c_char) -> *mut u8;
    fn mod_ne_init(s: *mut Ne);
    fn mod_ne_time(h: *mut c_int, m: *mut c_int, h24: *mut c_int) -> c_int;
    fn mod_ne_ok(kind: c_int, val: u32, neg: c_int, nd: c_int) -> c_int;
    fn mod_ne_leave(kind: c_int);
    fn gfx_round(x: c_int, y: c_int, w: c_int, h: c_int, r: c_int, c: u16, bg: u16);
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
static mut KIND: i32 = 0;
static mut NEG: i32 = 0;
static mut ND: i32 = 0;
static mut FRESH: i32 = 0;
static mut VAL: u32 = 0;
const UTC_OFFS: [i16; 38] = [
    -720, -660, -600, -570, -540, -480, -420, -360, -300, -240, -210, -180, -120, -60, 0, 60, 120, 180, 210, 240, 270, 300, 330, 345, 360, 390, 420, 480, 525, 540, 570, 600, 630, 660, 720, 765, 780, 840,
];

unsafe fn ps(p: *mut u8, s: *const c_char) -> *mut u8 {
    unsafe { mod_put_s(p, s) }
}
unsafe fn pu(p: *mut u8, v: u32) -> *mut u8 {
    unsafe { mod_put_u(p, v, 1, SP) }
}
unsafe fn pud(p: *mut u8, v: u32, d: c_int) -> *mut u8 {
    unsafe { mod_put_u(p, v, d, ZERO) }
}
unsafe fn minutes() -> i32 {
    unsafe {
        let v = *(&raw const VAL);
        let r = v % 100;
        let m = (v / 100 * 60 + if r > 59 { 59 } else { r }) as i32;
        if *(&raw const NEG) != 0 { -m } else { m }
    }
}
unsafe fn set_minutes(m: i32) {
    unsafe {
        *(&raw mut NEG) = (m < 0) as i32;
        let a = if m < 0 { -m } else { m } as u32;
        *(&raw mut VAL) = a / 60 * 100 + a % 60;
    }
}
unsafe fn draw_all() {
    unsafe {
        let kind = *(&raw const KIND);
        let neg = *(&raw const NEG) != 0;
        let nd = *(&raw const ND);
        let val = *(&raw const VAL);
        mod_title(match kind {
            1 => z!("Custom offset"),
            3 => z!("UTC offset"),
            4 => z!("APRS frequency"),
            _ => z!("Talk group"),
        });
        gfx_round(CARD_X, 70, CARD_W, 110, 14, pal(1), pal(0));
        let mut tb = [0u8; 40];
        let t = tb.as_mut_ptr();
        let tc = t.cast::<c_char>();
        let mut p = t;
        if kind == 1 {
            p.write(if neg { b'-' } else { b'+' });
            p = pu(p.add(1), val / 1000);
            p.write(b'.');
            p = pud(p.add(1), val % 1000, 3);
            ps(p, z!(" MHz"));
        } else if kind == 3 {
            p = ps(p, z!("UTC"));
            p.write(if neg { b'-' } else { b'+' });
            p = pu(p.add(1), val / 100);
            p.write(b':');
            pud(p.add(1), val % 100, 2);
        } else if kind == 4 {
            let mut d = [0u8; 8];
            let mut v = val;
            let mut k = nd - 1;
            while k >= 0 {
                d[k as usize] = b'0' + (v % 10) as u8;
                v /= 10;
                k -= 1;
            }
            let mut k = 0;
            while k < 6 {
                if k == 3 {
                    p.write(b'.');
                    p = p.add(1);
                }
                p.write(if k < nd { d[k as usize] } else { b'_' });
                p = p.add(1);
                k += 1;
            }
            ps(p, z!(" MHz"));
        } else if val != 0 {
            pu(p, val);
        } else {
            ps(p, z!("_"));
        }
        gfx_text_c(mod_big, SAFE_W / 2, if kind == 3 { 82 } else { 104 }, tc, pal(4), pal(1));
        if kind == 3 {
            let (mut uh, mut um, mut h24) = (0, 0, 0);
            if mod_ne_time(&raw mut uh, &raw mut um, &raw mut h24) != 0 {
                let lm = ((uh * 60 + um + minutes()) % 1440 + 1440) % 1440;
                let mut h = lm / 60;
                p = ps(t, z!("Local time "));
                if h24 == 0 {
                    h = if h % 12 != 0 { h % 12 } else { 12 };
                }
                p = pu(p, h as u32);
                p.write(b':');
                p = pud(p.add(1), (lm % 60) as u32, 2);
                p = ps(p, z!("   UTC "));
                p = pud(p, uh as u32, 2);
                p.write(b':');
                pud(p.add(1), um as u32, 2);
                gfx_text_c(mod_small, SAFE_W / 2, 126, tc, pal(4), pal(1));
            } else {
                gfx_text_c(mod_small, SAFE_W / 2, 126, z!("No time yet (GPS)"), pal(5), pal(1));
            }
            gfx_text_c(mod_tiny, SAFE_W / 2, 152, z!("Up Dn: change   or type 545 = 5:45"), pal(5), pal(1));
        } else if kind == 4 {
            gfx_text_c(mod_tiny, SAFE_W / 2, 136, z!("Type 144630 for 144.630 MHz"), pal(5), pal(1));
            gfx_text_c(mod_tiny, SAFE_W / 2, 154, z!("144.000 to 148.000 MHz"), pal(5), pal(1));
        } else {
            gfx_text_c(
                mod_tiny,
                SAFE_W / 2,
                150,
                if kind == 1 { z!("Type kHz: 7600 = 7.6 MHz") } else if kind == 5 { z!("On this channel until you change it") } else { z!("Any DMR talk group number") },
                pal(5),
                pal(1),
            );
        }
        gfx_text_c(mod_tiny, SAFE_W / 2, 262, if kind == 1 || kind == 3 { z!("#: + / -   OK: save   Back: delete") } else { z!("OK: save   Back: delete") }, pal(5), pal(0));
    }
}
extern "C" fn draw(_full: c_int) {
    unsafe { draw_all() }
}
extern "C" fn open() {
    unsafe {
        let mut s: Ne = core::mem::zeroed();
        mod_ne_init(&raw mut s);
        *(&raw mut KIND) = s.kind;
        *(&raw mut NEG) = s.neg;
        *(&raw mut ND) = s.nd;
        *(&raw mut FRESH) = s.fresh;
        *(&raw mut VAL) = s.val;
        draw_all();
    }
}
extern "C" fn key(k: c_int) {
    unsafe {
        let kind = *(&raw const KIND);
        let val = *(&raw const VAL);
        let nd = *(&raw const ND);
        let neg = *(&raw const NEG);
        let digit = k >= K_0 && k <= K_9;
        if kind == 4 {
            if digit {
                if *(&raw const FRESH) != 0 {
                    *(&raw mut VAL) = 0;
                    *(&raw mut ND) = 0;
                    *(&raw mut FRESH) = 0;
                }
                if *(&raw const ND) < 6 {
                    *(&raw mut VAL) = *(&raw const VAL) * 10 + (k - K_0) as u32;
                    *(&raw mut ND) = *(&raw const ND) + 1;
                }
                draw_all();
                return;
            }
            if k == K_BACK && nd != 0 {
                *(&raw mut VAL) = val / 10;
                *(&raw mut ND) = nd - 1;
                *(&raw mut FRESH) = 0;
                draw_all();
                return;
            }
            if k == K_OK {
                if mod_ne_ok(kind, val, neg, nd) == 0 {
                    return;
                }
            } else if k != K_BACK {
                return;
            }
            mod_ne_leave(kind);
            return;
        }
        if digit {
            let m: u32 = if kind == 1 { 99999 } else if kind == 3 { 1400 } else { 16777215 };
            let v = val * 10 + (k - K_0) as u32;
            if v <= m {
                *(&raw mut VAL) = v;
            }
            draw_all();
            return;
        }
        if k == K_HASH && (kind == 1 || kind == 3) {
            *(&raw mut NEG) = neg ^ 1;
            draw_all();
            return;
        }
        if (k == K_UP || k == K_DOWN) && kind == 3 {
            let m = minutes();
            let n = UTC_OFFS.len();
            if k == K_UP {
                let mut j = 0;
                while j < n && UTC_OFFS[j] as i32 <= m {
                    j += 1;
                }
                if j < n {
                    set_minutes(UTC_OFFS[j] as i32);
                }
            } else {
                let mut j = n as i32 - 1;
                while j >= 0 && UTC_OFFS[j as usize] as i32 >= m {
                    j -= 1;
                }
                if j >= 0 {
                    set_minutes(UTC_OFFS[j as usize] as i32);
                }
            }
            draw_all();
            return;
        }
        if k == K_BACK && val != 0 {
            *(&raw mut VAL) = val / 10;
            draw_all();
            return;
        }
        if k == K_OK || k == K_BACK {
            if k == K_OK && mod_ne_ok(kind, val, neg, nd) == 0 {
                return;
            }
            mod_ne_leave(kind);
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
pub static nument_module: Module = Module {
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
