// SPDX-License-Identifier: GPL-3.0-or-later
//! WaveX DM-32: DTMF dialer (Apps > Tools > DTMF) as a whole app in Rust: type a sequence, OK sends it on the air (FM), 100 ms a digit.
//! The sending itself (transmitter, lead-in, tones) stays in C (mod_dtmf_send). It is dtmf_app.c's twin (`make DTMF=c`);
//! tests/dtmf_app_test.sh draws both and compares the pictures.
#![no_std]

use core::ffi::{c_char, c_int};

const SAFE_W: c_int = 220;
const CARD_X: c_int = 4;
const CARD_W: c_int = 212;
const K_0: c_int = 1;
const K_9: c_int = 10;
const K_STAR: c_int = 11;
const K_HASH: c_int = 12;
const K_OK: c_int = 13;
const K_P1: c_int = 17;
const K_P2: c_int = 18;

#[repr(C)]
pub struct Font {
    _private: [u8; 0],
}
unsafe extern "C" {
    static gfx_pal: [u16; 9];
    static mod_tiny: *const Font;
    static mod_med: *const Font;
    static mod_big: *const Font;
    fn mod_title(s: *const c_char);
    fn mod_text_fit(f: *const Font, x: c_int, y: c_int, s: *const c_char, fg: u16, bg: u16, right: c_int) -> c_int;
    fn mod_dtmf_send(txt: *const c_char, n: c_int) -> c_int;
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
static mut DF_TXT: [u8; 24] = [0; 24];
static mut DF_N: c_int = 0;

unsafe fn draw_part(full: bool) {
    unsafe {
        if full {
            mod_title(z!("DTMF dialer"));
            gfx_text_c(mod_tiny, SAFE_W / 2, 262, z!("0-9 * #: digits   P1 P2: A B"), pal(5), pal(0));
            gfx_text_c(mod_tiny, SAFE_W / 2, 278, z!("OK: send on air   Back: delete"), pal(5), pal(0));
        }
        gfx_round(CARD_X, 60, CARD_W, 70, 14, pal(1), pal(0));
        if *(&raw const DF_N) != 0 {
            mod_text_fit(mod_big, 14, 82, (&raw const DF_TXT).cast::<c_char>(), pal(4), pal(1), SAFE_W - 10);
        } else {
            gfx_text_c(mod_med, SAFE_W / 2, 84, z!("Type digits"), pal(3), pal(1));
        }
        gfx_round(CARD_X, 140, CARD_W, 110, 14, pal(1), pal(0));
        gfx_text_c(mod_tiny, SAFE_W / 2, 150, z!("Repeater control, autopatch,"), pal(5), pal(1));
        gfx_text_c(mod_tiny, SAFE_W / 2, 166, z!("EchoLink and AllStar nodes"), pal(5), pal(1));
        gfx_text_c(mod_tiny, SAFE_W / 2, 194, z!("While talking on FM, the"), pal(5), pal(1));
        gfx_text_c(mod_tiny, SAFE_W / 2, 210, z!("keypad sends DTMF too"), pal(5), pal(1));
    }
}
extern "C" fn draw(full: c_int) {
    unsafe { draw_part(full != 0) }
}
extern "C" fn back() -> c_int {
    unsafe {
        let n = *(&raw const DF_N);
        if n == 0 {
            return 0;
        }
        (&raw mut DF_TXT).cast::<u8>().add((n - 1) as usize).write(0);
        *(&raw mut DF_N) = n - 1;
        draw_part(false);
        1
    }
}
extern "C" fn key(k: c_int) {
    unsafe {
        let mut c: u8 = 0;
        if k >= K_0 && k <= K_9 {
            c = b'0' + (k - K_0) as u8;
        } else if k == K_STAR {
            c = b'*';
        } else if k == K_HASH {
            c = b'#';
        } else if k == K_P1 {
            c = b'A';
        } else if k == K_P2 {
            c = b'B';
        }
        let n = *(&raw const DF_N);
        if c != 0 {
            if n < 22 {
                let p = (&raw mut DF_TXT).cast::<u8>();
                p.add(n as usize).write(c);
                p.add(n as usize + 1).write(0);
                *(&raw mut DF_N) = n + 1;
            }
            draw_part(false);
            return;
        }
        if k != K_OK || n == 0 {
            return;
        }
        if mod_dtmf_send((&raw const DF_TXT).cast::<c_char>(), n) != 0 {
            draw_part(true);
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
pub static dtmf_module: Module = Module {
    open: None,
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
