// SPDX-License-Identifier: GPL-3.0-or-later
//! WaveX DM-32: Hunt (Apps > Hunt) as a whole app in Rust, its screen included: find a nearby transmitter (a sweep of VHF and UHF,
//! then a fine one round the strongest), or fox-hunt on the current frequency (the signal big, with its peak). It is hunt_app.c's
//! twin (`make HUNT=c`); tests/hunt_test.sh draws both and compares the pictures. No range slices in this file (they pull in core's
//! panic functions, which the build leaves out). `unsafe` is only at the border with C. A panic is one trap instruction (rust.mk).
#![no_std]

use core::ffi::{c_char, c_int};

const CARD_X: c_int = 4;
const CARD_W: c_int = 212;
const SAFE_W: c_int = 220;
const K_0: c_int = 1; // ui.h's keys (tests/hunt_test.sh compares them)
const K_1: c_int = 2;
const K_6: c_int = 7;
const K_STAR: c_int = 11;
const K_HASH: c_int = 12;
const K_OK: c_int = 13;
const HUNT_STEP: u32 = 100000; // coarse: 41 points 100 kHz apart = 4.1 MHz a window, the whole of 136-174 + 400-480 in about 12 s
const HUNT_WIN: u32 = 41 * HUNT_STEP;
const HUNT_VHF: c_int = ((38000000 + HUNT_WIN - 1) / HUNT_WIN) as c_int; // windows over 136-174
const HUNT_WINS: c_int = HUNT_VHF + ((80000000 + HUNT_WIN - 1) / HUNT_WIN) as c_int; // and 400-480 MHz

#[repr(C)]
pub struct Item {
    f: *const sys::Font,
    x: i16,
    y: i16,
    fg: u16,
    s: *const c_char,
}

mod sys {
    use super::*;
    #[repr(C)]
    pub struct Font {
        _private: [u8; 0],
    }
    unsafe extern "C" {
        pub static gfx_pal: [u16; 9];
        pub static mod_tiny: *const Font;
        pub static mod_small: *const Font;
        pub static mod_med: *const Font;
        pub static mod_freq: *const Font;
        pub fn mod_title(s: *const c_char);
        pub fn mod_dbm() -> c_int;
        pub fn mod_hz() -> u32;
        pub fn mod_app_open(m: *const super::Module) -> c_int;
        pub fn mod_put_s(p: *mut c_char, s: *const c_char) -> *mut c_char;
        pub fn mod_put_u(p: *mut c_char, v: u32, digits: c_int, pad: c_char) -> *mut c_char;
        pub fn mod_put_freq(p: *mut c_char, hz: u32, decimals: c_int) -> *mut c_char;
        pub fn mod_atten_on() -> c_int;
        pub fn mod_atten_toggle();
        pub fn mod_quick_tune();
        pub fn mod_scope_start(center: u32, step: u32);
        pub fn mod_scope_stop();
        pub fn mod_scope_pass() -> c_int;
        pub fn mod_scope_peak(dbm: *mut c_int, hz: *mut u32);
        pub fn mod_hunt_go(hz: u32);
        pub fn ui_toast(s: *const c_char);
        pub fn gfx_fill(x: c_int, y: c_int, w: c_int, h: c_int, c: u16);
        pub fn gfx_row(x: c_int, y: c_int, px: *const u16, w: c_int);
        pub fn gfx_round(x: c_int, y: c_int, w: c_int, h: c_int, r: c_int, c: u16, bg: u16);
        pub fn gfx_text_c(f: *const Font, cx: c_int, y: c_int, s: *const c_char, fg: u16, bg: u16) -> c_int;
        pub fn gfx_text_w(f: *const Font, s: *const c_char) -> c_int;
        pub fn gfx_text_box(f: *const Font, x: c_int, y: c_int, w: c_int, h: c_int, tx: c_int, ty: c_int, s: *const c_char, fg: u16, bg: u16);
        pub fn gfx_text_panel(x: c_int, y: c_int, w: c_int, h: c_int, bg: u16, it: *const super::Item, n: c_int);
    }
}
use sys::*;

const GREEN: u16 = rgb(48, 209, 88);
const ORANGE: u16 = rgb(255, 159, 10);
const RED: u16 = rgb(255, 69, 58);
const CYAN: u16 = rgb(46, 183, 255);
const TEAL: u16 = rgb(64, 200, 224);
const fn rgb(r: u16, g: u16, b: u16) -> u16 {
    ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3)
}
macro_rules! z {
    ($s:expr) => {
        concat!($s, "\0").as_ptr().cast::<c_char>()
    };
}

fn abs(v: c_int) -> u32 {
    (if v < 0 { -v } else { v }) as u32
}
fn sign(v: c_int) -> *const c_char {
    if v < 0 { z!("-") } else { z!("") }
}

struct Hunt {
    mode: bool, // false find, true fox
    win: c_int,
    fine: bool,
    seen: c_int,
    best_hz: u32,
    found_hz: u32,
    best: c_int,
    found: c_int,
    fox_peak: c_int,
    list_hz: [u32; 6],
    list_dbm: [c_int; 6],
    n: usize,
    fx: c_int,
}

fn center(w: c_int) -> u32 {
    if w < HUNT_VHF {
        136000000 + HUNT_WIN / 2 + w as u32 * HUNT_WIN
    } else {
        400000000 + HUNT_WIN / 2 + (w - HUNT_VHF) as u32 * HUNT_WIN
    }
}

impl Hunt {
    const fn new() -> Hunt {
        Hunt { mode: false, win: 0, fine: false, seen: 0, best_hz: 0, found_hz: 0, best: 0, found: -200, fox_peak: -200, list_hz: [0; 6], list_dbm: [0; 6], n: 0, fx: 0 }
    }
    fn start(&mut self) {
        self.win = 0;
        self.fine = false;
        self.best = -200;
        unsafe {
            mod_scope_start(center(0), HUNT_STEP);
            self.seen = mod_scope_pass();
        }
    }
    /// what the fine sweeps found, the strongest first: up to six frequencies with the strongest reading of each (one within 15 kHz
    /// of another is the same signal); 1-6 listens there, * clears the list
    fn note(&mut self, hz: u32, dbm: c_int) {
        let mut i = 0;
        while i < self.n && (if hz > self.list_hz[i] { hz - self.list_hz[i] } else { self.list_hz[i] - hz }) > 15000 {
            i += 1;
        }
        if i < self.n {
            if dbm > self.list_dbm[i] {
                self.list_dbm[i] = dbm;
                self.list_hz[i] = hz;
            }
        } else if self.n < 6 {
            self.list_hz[self.n] = hz;
            self.list_dbm[self.n] = dbm;
            self.n += 1;
        } else if dbm > self.list_dbm[5] {
            self.list_hz[5] = hz;
            self.list_dbm[5] = dbm;
        }
        let mut a = 1;
        while a < self.n {
            let mut b = a;
            while b > 0 && self.list_dbm[b] > self.list_dbm[b - 1] {
                let td = self.list_dbm[b];
                self.list_dbm[b] = self.list_dbm[b - 1];
                self.list_dbm[b - 1] = td;
                let th = self.list_hz[b];
                self.list_hz[b] = self.list_hz[b - 1];
                self.list_hz[b - 1] = th;
                b -= 1;
            }
            a += 1;
        }
    }
    fn draw(&mut self, full: bool) {
        let pal = unsafe { gfx_pal };
        let (bg, card, group, text, dim) = (pal[0], pal[1], pal[2], pal[4], pal[5]);
        let mut t = [0u8; 80];
        let tp: *mut c_char = t.as_mut_ptr().cast();
        unsafe {
            if full {
                mod_title(z!("Hunt"));
                let h = if self.mode { z!("#: find mode   *: reset peak") } else { z!("OK 1-6: listen   *: clear   #: fox hunt") };
                gfx_text_c(mod_tiny, SAFE_W / 2, 278, h, dim, bg);
                gfx_text_c(mod_tiny, SAFE_W / 2, 293, z!("0: attenuator (for close by)"), dim, bg);
                gfx_round(CARD_X, 52, CARD_W, 210, 14, card, bg);
            }
            let att = mod_atten_on() != 0;
            if self.mode {
                // fox: the signal on this frequency (redrawn in place 5 times a second)
                let d = mod_dbm();
                if d > self.fox_peak {
                    self.fox_peak = d;
                }
                let p = mod_put_freq(tp, mod_hz(), 4);
                mod_put_s(p, if att { z!(" MHz  ATT") } else { z!(" MHz") });
                if full {
                    gfx_text_c(mod_small, SAFE_W / 2, 60, tp, dim, card);
                }
                let p = mod_put_s(tp, sign(d));
                mod_put_u(p, abs(d), 1, b' ' as c_char);
                let nw = gfx_text_w(mod_freq, tp);
                let uw = gfx_text_w(mod_small, z!(" dBm"));
                let x0 = SAFE_W / 2 - (nw + uw) / 2;
                let c = if d > -80 { GREEN } else if d > -105 { ORANGE } else { text };
                let it = [
                    Item { f: mod_freq, x: x0 as i16, y: 90, fg: c, s: tp },
                    Item { f: mod_small, x: (x0 + nw) as i16, y: 108, fg: dim, s: z!(" dBm") },
                ];
                gfx_text_panel(14, 88, 192, 46, card, it.as_ptr(), 2);
                let mut w = (d + 130) * 190 / 90;
                if w < 0 {
                    w = 0;
                }
                if w > 190 {
                    w = 190;
                }
                let mut pw = (self.fox_peak + 130) * 190 / 90;
                if pw < 0 {
                    pw = 0;
                }
                if pw > 190 {
                    pw = 190;
                }
                // the bar and the peak mark, a row at a time
                let mut row = [0u16; 192];
                let bc = if d > -80 { GREEN } else if d > -105 { ORANGE } else { TEAL };
                let mut y = 154;
                while y < 188 {
                    let mut x = 0;
                    while x < 192 {
                        let bx = x - 1; // (the bar from x 15, the row from x 14)
                        let mut c = card;
                        if y >= 160 && y < 182 && bx >= 0 && bx < 190 {
                            c = if bx < w { bc } else { group };
                        }
                        if pw > 0 && y >= 156 && y < 186 && bx >= pw - 2 && bx < pw + 1 {
                            c = RED;
                        }
                        row[x as usize] = c;
                        x += 1;
                    }
                    gfx_row(14, y, row.as_ptr(), 192);
                    y += 1;
                }
                let p = mod_put_s(tp, z!("Peak "));
                let p = mod_put_s(p, sign(self.fox_peak));
                let p = mod_put_u(p, abs(self.fox_peak), 1, b' ' as c_char);
                mod_put_s(p, z!(" dBm"));
                gfx_text_box(mod_small, 14, 198, 192, 22, SAFE_W / 2 - gfx_text_w(mod_small, tp) / 2 - 14, 2, tp, text, card);
                return;
            }
            let h = if self.fine {
                if att { z!("FINE SWEEP  ATT") } else { z!("FINE SWEEP") }
            } else if att {
                z!("SWEEPING VHF + UHF  ATT")
            } else {
                z!("SWEEPING VHF + UHF")
            };
            gfx_text_box(mod_tiny, 14, 56, 192, 16, 0, 2, h, dim, card);
            let done = if self.fine { HUNT_WINS } else { self.win };
            let dw = done * 190 / HUNT_WINS;
            if dw > 0 {
                gfx_fill(15, 76, dw, 6, CYAN);
            }
            if dw < 190 {
                gfx_fill(15 + dw, 76, 190 - dw, 6, group);
            }
            let mut t2 = [0u8; 80];
            let t2p: *mut c_char = t2.as_mut_ptr().cast();
            let mut it = [Item { f: mod_small, x: 0, y: 0, fg: 0, s: tp }, Item { f: mod_small, x: 0, y: 0, fg: 0, s: tp }];
            let mut n = 1;
            if self.found > -200 {
                let p = mod_put_freq(tp, self.found_hz, 4);
                mod_put_s(p, z!(" MHz"));
                it[0] = Item { f: mod_med, x: (SAFE_W / 2 - gfx_text_w(mod_med, tp) / 2) as i16, y: 110, fg: text, s: tp };
                let p = mod_put_s(t2p, sign(self.found));
                let p = mod_put_u(p, abs(self.found), 1, b' ' as c_char);
                mod_put_s(p, z!(" dBm, strongest heard"));
                it[1] = Item { f: mod_small, x: (SAFE_W / 2 - gfx_text_w(mod_small, t2p) / 2) as i16, y: 146, fg: if self.found > -90 { GREEN } else { dim }, s: t2p };
                n = 2;
            } else if self.best > -100 {
                // something well over the noise already
                let p = mod_put_s(tp, z!("Strongest so far "));
                mod_put_freq(p, self.best_hz, 3);
                it[0] = Item { f: mod_small, x: (SAFE_W / 2 - gfx_text_w(mod_small, tp) / 2) as i16, y: 120, fg: ORANGE, s: tp };
            } else {
                let w = z!("Waiting for a nearby radio");
                it[0] = Item { f: mod_small, x: (SAFE_W / 2 - gfx_text_w(mod_small, w) / 2) as i16, y: 120, fg: dim, s: w };
            }
            gfx_text_panel(10, 100, 200, 70, card, it.as_ptr(), n);
            if self.n != 0 {
                // the list, each box painted once (it covers the two lines below)
                gfx_text_box(mod_tiny, 14, 182, 192, 16, 0, 0, z!("Found, strongest first"), dim, card);
                let mut i = 0usize;
                while i < 6 {
                    // the key's digit dim, then the frequency and the reading
                    let nb = [b'1' + i as u8, 0u8];
                    let mut c = [0u8; 32];
                    let cp: *mut c_char = c.as_mut_ptr().cast();
                    let x = 14 + (i as c_int & 1) * 96;
                    let y = 198 + (i as c_int >> 1) * 16;
                    let d = if i < self.n { self.list_dbm[i] } else { 0 };
                    let q = mod_put_freq(cp, if i < self.n { self.list_hz[i] } else { 0 }, 3);
                    *q = b' ' as c_char;
                    let q = mod_put_s(q.add(1), sign(d));
                    mod_put_u(q, abs(d), 1, b' ' as c_char);
                    let it2 = [
                        Item { f: mod_tiny, x: x as i16, y: y as i16, fg: dim, s: nb.as_ptr().cast() },
                        Item { f: mod_tiny, x: (x + 11) as i16, y: y as i16, fg: text, s: cp },
                    ];
                    gfx_text_panel(x, y, 96, 16, card, it2.as_ptr(), if i < self.n { 2 } else { 0 });
                    i += 1;
                }
            } else if full {
                gfx_text_c(mod_tiny, SAFE_W / 2, 190, z!("Key up a radio close by: it shows"), dim, card);
                gfx_text_c(mod_tiny, SAFE_W / 2, 206, z!("here as the strongest signal"), dim, card);
            }
        }
    }
    /// a sweep finished: the next window, then the fine sweep round the best
    fn step(&mut self) {
        unsafe {
            if mod_scope_pass() == self.seen {
                return;
            }
            self.seen = mod_scope_pass();
            let mut peak: c_int = 0;
            let mut hz: u32 = 0;
            mod_scope_peak(&mut peak, &mut hz);
            if self.fine {
                // the fine sweep's peak is the answer; then round again
                self.found = peak;
                self.found_hz = hz;
                if peak > -105 {
                    self.note(hz, peak);
                }
                self.start();
            } else {
                // the strongest reading of the whole sweep wins: a radio close by overloads the front end, so it also shows
                // (weaker) all over the band, and the first window that "stands out" was often the wrong one
                if peak > self.best {
                    self.best = peak;
                    self.best_hz = hz;
                }
                self.win += 1;
                if self.win < HUNT_WINS {
                    mod_scope_start(center(self.win), HUNT_STEP);
                } else if self.best > -120 {
                    self.fine = true;
                    mod_scope_start(self.best_hz, 5000); // +-100 kHz round it
                } else {
                    self.start(); // nothing above the noise: round again
                }
                self.seen = mod_scope_pass();
            }
            if mod_app_open(&hunt_module) != 0 {
                self.draw(false);
            }
        }
    }
    fn key(&mut self, k: c_int) {
        unsafe {
            if k == K_HASH {
                self.mode = !self.mode;
                if self.mode {
                    mod_scope_stop();
                    self.fox_peak = -200;
                } else {
                    self.start();
                }
                self.draw(true);
                return;
            }
            if k == K_STAR && self.mode {
                self.fox_peak = -200;
                self.draw(false);
                return;
            }
            if k == K_OK && !self.mode && self.found > -200 {
                mod_hunt_go(self.found_hz);
                return;
            }
            if k >= K_1 && k <= K_6 && !self.mode && ((k - K_1) as usize) < self.n {
                mod_hunt_go(self.list_hz[(k - K_1) as usize]);
                return;
            }
            if k == K_STAR && !self.mode && self.n != 0 {
                self.n = 0;
                self.draw(true);
                ui_toast(z!("List cleared"));
                return;
            }
            if k == K_0 {
                // the attenuator, for a strong transmitter close by
                mod_atten_toggle();
                if self.mode {
                    mod_quick_tune(); // (the sweep takes it at its next step)
                }
                self.fox_peak = -200;
                ui_toast(if mod_atten_on() != 0 { z!("Attenuator on: for close by") } else { z!("Attenuator off") });
                self.draw(true);
            }
        }
    }
}

struct Cell(core::cell::UnsafeCell<Hunt>);
// SAFETY: the firmware's one thread (the main loop) is the only caller, and not from an interrupt
unsafe impl Sync for Cell {}
static STATE: Cell = Cell(core::cell::UnsafeCell::new(Hunt::new()));

fn with<R>(f: impl FnOnce(&mut Hunt) -> R) -> R {
    // SAFETY: see Cell
    unsafe { f(&mut *STATE.0.get()) }
}

extern "C" fn open() {
    with(|h| {
        if h.mode {
            h.fox_peak = -200;
        } else {
            h.start();
        }
    });
}
extern "C" fn draw(full: c_int) {
    with(|h| h.draw(full != 0));
}
extern "C" fn key(k: c_int) {
    with(|h| h.key(k));
}
/// every 100 ms: the sweep goes on, or the fox's signal is redrawn every other time
#[unsafe(no_mangle)]
pub extern "C" fn hunt_slow() {
    if unsafe { mod_app_open(&hunt_module) } == 0 {
        return;
    }
    with(|h| {
        if !h.mode {
            h.step();
        } else {
            h.fx += 1;
            if h.fx >= 2 {
                h.fx = 0;
                h.draw(false);
            }
        }
    });
}
#[unsafe(no_mangle)]
pub extern "C" fn hunt_fox() -> c_int {
    with(|h| h.mode as c_int)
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
pub static hunt_module: Module = Module {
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
