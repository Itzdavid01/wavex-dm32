// SPDX-License-Identifier: GPL-3.0-or-later
//! WaveX DM-32: Reference (Tools > Reference) as a whole app in Rust, its screen included: pages of radio facts to look up in the
//! field. Up/Down scroll, P1/P2 page. It is reference_app.c's twin (`make REFERENCE=c`); tests/reference_test.sh draws both and
//! compares every page and scroll position pixel for pixel. It uses the firmware only through mod.h's services (the title, the
//! text and the rounded card), and keeps its own page and scroll. `unsafe` is only in the last part, the border with C.
//! A panic is one trap instruction (rust.mk).
#![no_std]

use core::ffi::{c_char, c_int};

const CARD_X: c_int = 4;
const CARD_W: c_int = 212;
const SAFE_W: c_int = 220;
const K_UP: c_int = 15; // ui.h's K_* (tests/reference_test.sh compares them)
const K_DOWN: c_int = 16;
const K_P1: c_int = 17;
const K_P2: c_int = 18;
const MAX_LINE: usize = 39; // a line is cut here, as the C one's buffer does
const SHOWN: usize = 10; // lines below the first that can still scroll in

const TITLE: [&[u8]; 8] = [
    b"Phonetic alphabet\0",
    b"Q codes\0",
    b"2 m band (US)\0",
    b"70 cm band (US)\0",
    b"GMRS / FRS\0",
    b"Signal reports\0",
    b"Weather radio\0",
    b"Common tones\0",
];
const TEXT: [&[u8]; 8] = [
    b"A Alfa      N November\nB Bravo     O Oscar\nC Charlie   P Papa\nD Delta     Q Quebec\nE Echo      R Romeo\nF Foxtrot   S Sierra\nG Golf      T Tango\nH Hotel     U Uniform\nI India     V Victor\nJ Juliett   W Whiskey\nK Kilo      X X-ray\nL Lima      Y Yankee\nM Mike      Z Zulu",
    b"QRM  interference\nQRN  static, noise\nQRO  more power\nQRP  low power\nQRT  stopping\nQRZ  who is calling?\nQSB  signal fading\nQSL  received, confirm\nQSO  a contact\nQSY  change frequency\nQTH  location",
    b"144.00-144.10  CW, weak\n144.10-144.30  SSB\n144.39  APRS\n145.10-145.50  rpt, -600k\n145.80  ISS, satellites\n146.52  national simplex\n146.61-147.00  rpt, -600k\n147.00-147.39  rpt, +600k\nSimplex: 146.40-146.58",
    b"420-432  ATV, links\n432.10  SSB, weak signal\n435-438  satellites\n440-445  repeaters\n  input +5 MHz above\n  (ARS sets it)\n446.00  national simplex\n441.00  DMR simplex",
    b"1-7  462.5625-.7125\n  5 W, shared with FRS\n8-14  467.5625-.7125\n  0.5 W, narrow\n15-22  462.550-.725\n  50 W, repeater outputs\nRepeater input +5 MHz\nGMRS needs a license\n(FCC, no test, 10 years)",
    b"R  readability 1-5\n  1 unreadable, 5 perfect\nS  strength 1-9\n  S9 = -73 dBm (HF),\n  -93 dBm (VHF/UHF)\nT  tone 1-9 (CW)\n59  a perfect phone report\n599  a perfect CW report",
    b"NOAA weather radio\n1  162.550   5  162.450\n2  162.400   6  162.500\n3  162.475   7  162.525\n4  162.425\nThe Weather app shows\nwhich one is strongest",
    b"CTCSS often used here:\n100.0  103.5  110.9\n114.8  123.0  127.3\n131.8  136.5  141.3\n146.2  151.4  156.7\nTools > Tone scan finds\nthe one a station uses",
];

/// one line of a page: where it starts and how long it is (up to the first newline, cut at MAX_LINE), and where the next one starts.
/// (No range slices in this file: they pull in core's panic functions, which the build leaves out. Index loops only.)
fn line_at(s: &[u8], from: usize) -> (usize, usize, usize) {
    let mut n = 0;
    while from + n < s.len() && s[from + n] != b'\n' && n < MAX_LINE {
        n += 1;
    }
    let mut next = from + n;
    if next < s.len() && s[next] == b'\n' {
        next += 1;
    }
    (from, n, next)
}

/// a line with a gap of three spaces or more is two columns: how long the left one is, and where the right one starts (after its spaces)
fn columns(s: &[u8], from: usize, len: usize) -> Option<(usize, usize)> {
    let mut i = 1;
    while i + 2 < len {
        if s[from + i] == b' ' && s[from + i + 1] == b' ' && s[from + i + 2] == b' ' {
            let mut r = i;
            while r < len && s[from + r] == b' ' {
                r += 1;
            }
            return Some((i, r));
        }
        i += 1;
    }
    None
}

fn lines_in(s: &[u8]) -> usize {
    1 + s.iter().filter(|&&c| c == b'\n').count()
}

/// what a screen needs: where the text goes, and the number line, made as bytes (no heap here)
struct Page {
    page: usize,
    top: usize,
}

fn put_u(buf: &mut [u8], mut at: usize, v: usize) -> usize {
    let mut d = [0u8; 8];
    let mut n = 0;
    let mut v = v;
    loop {
        d[n] = b'0' + (v % 10) as u8;
        n += 1;
        v /= 10;
        if v == 0 {
            break;
        }
    }
    while n > 0 {
        n -= 1;
        buf[at] = d[n];
        at += 1;
    }
    at
}

impl Page {
    const fn new() -> Page {
        Page { page: 0, top: 0 }
    }

    fn key(&mut self, k: c_int) -> bool {
        let n = TITLE.len();
        match k {
            K_P2 | K_P1 => {
                self.page = (self.page + if k == K_P2 { 1 } else { n - 1 }) % n;
                self.top = 0;
            }
            K_DOWN => {
                if self.top + SHOWN < lines_in(TEXT[self.page]) {
                    self.top += 1;
                }
            }
            K_UP => {
                if self.top > 0 {
                    self.top -= 1;
                }
            }
            _ => return false,
        }
        true
    }
}

// ---- the border with C: the firmware's drawing, and the one module_t this file gives it ----
mod sys {
    use super::*;
    #[repr(C)]
    pub struct Font {
        _private: [u8; 0],
    }
    unsafe extern "C" {
        pub static gfx_pal: [u16; 9];
        pub static mod_small: *const Font;
        pub static mod_tiny: *const Font;
        pub fn mod_title(s: *const c_char);
        pub fn gfx_round(x: c_int, y: c_int, w: c_int, h: c_int, r: c_int, c: u16, bg: u16);
        pub fn gfx_text(f: *const Font, x: c_int, y: c_int, s: *const c_char, fg: u16, bg: u16) -> c_int;
        pub fn gfx_text_c(f: *const Font, cx: c_int, y: c_int, s: *const c_char, fg: u16, bg: u16) -> c_int;
    }
}

/// part of a line for gfx_text: its bytes from `from`, `len` of them, and a closing zero, in a buffer of the right size
fn z(s: &[u8], from: usize, len: usize, buf: &mut [u8; MAX_LINE + 1]) -> *const c_char {
    let mut i = 0;
    while i < len {
        buf[i] = s[from + i];
        i += 1;
    }
    buf[len] = 0;
    buf.as_ptr().cast()
}

struct Cell(core::cell::UnsafeCell<Page>);
// SAFETY: the firmware's one thread (the main loop) is the only caller, and not from an interrupt
unsafe impl Sync for Cell {}
static STATE: Cell = Cell(core::cell::UnsafeCell::new(Page::new()));

fn with<R>(f: impl FnOnce(&mut Page) -> R) -> R {
    // SAFETY: see Cell
    unsafe { f(&mut *STATE.0.get()) }
}

extern "C" fn draw(_full: c_int) {
    let (page, top) = with(|p| (p.page, p.top));
    let pal = unsafe { sys::gfx_pal };
    let (bg, card, text, dim) = (pal[0], pal[1], pal[4], pal[5]);
    let s = TEXT[page];
    unsafe {
        sys::mod_title(TITLE[page].as_ptr().cast());
        sys::gfx_round(CARD_X, 50, CARD_W, 220, 14, card, bg);
        let (mut at, mut line, mut y) = (0, 0, 58);
        let (mut a, mut b) = ([0u8; MAX_LINE + 1], [0u8; MAX_LINE + 1]);
        while at < s.len() {
            let (from, len, next) = line_at(s, at);
            at = next;
            line += 1;
            if line - 1 < top {
                continue;
            }
            if y > 250 {
                break;
            }
            match columns(s, from, len) {
                Some((left, right)) => {
                    sys::gfx_text(sys::mod_small, 14, y, z(s, from, left, &mut a), text, card);
                    sys::gfx_text(sys::mod_small, 112, y, z(s, from + right, len - right, &mut b), text, card);
                }
                None => {
                    sys::gfx_text(sys::mod_small, 14, y, z(s, from, len, &mut a), text, card);
                }
            }
            y += 20;
        }
        // "3/8   P1 P2: page   Up Dn: scroll"
        let mut t = [0u8; 48];
        let mut n = put_u(&mut t, 0, page + 1);
        t[n] = b'/';
        n = put_u(&mut t, n + 1, TITLE.len());
        for &c in b"   P1 P2: page   Up Dn: scroll" {
            t[n] = c;
            n += 1;
        }
        sys::gfx_text_c(sys::mod_tiny, SAFE_W / 2, 284, t.as_ptr().cast(), dim, bg);
    }
}

extern "C" fn key(k: c_int) {
    if with(|p| p.key(k)) {
        draw(1);
    }
}

/// mod.h's module_t, field for field: open, draw, key, back, action, tick, key_raw, key_first, ptt, tx_begin, tx_end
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
pub static reference_module: Module = Module {
    open: None, // the page and the scroll stay as they were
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
