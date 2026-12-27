// SPDX-License-Identifier: GPL-3.0-or-later
//! WaveX DM-32: the Signal graph (Tools > Signal graph) as a whole app in Rust, its screen included: dBm on this frequency over the
//! last seconds, even with the squelch shut (antenna pointing). OK: auto or fixed scale, Up/Down: the time across. It is graph_app.c's
//! twin (`make GRAPH=c`); tests/graph_test.sh draws both and compares the pictures. No range slices in this file (they pull in core's
//! panic functions, which the build leaves out). `unsafe` is only at the border with C. A panic is one trap instruction (rust.mk).
#![no_std]

use core::ffi::{c_char, c_int};

const GR_X: c_int = 34;
const GR_Y: c_int = 96;
const GR_W: c_int = 180;
const GR_H: c_int = 150;
const SAFE_W: c_int = 220;
const K_OK: c_int = 13; // ui.h's K_OK, K_UP, K_DOWN (tests/graph_test.sh compares them)
const K_UP: c_int = 15;
const K_DOWN: c_int = 16;
const SECS: [u32; 5] = [2, 5, 10, 20, 30];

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
        pub fn mod_title(s: *const c_char);
        pub fn mod_dbm() -> c_int;
        pub fn mod_hz() -> u32;
        pub fn mod_app_open(m: *const super::Module) -> c_int;
        pub fn mod_put_s(p: *mut c_char, s: *const c_char) -> *mut c_char;
        pub fn mod_put_u(p: *mut c_char, v: u32, digits: c_int, pad: c_char) -> *mut c_char;
        pub fn mod_put_freq(p: *mut c_char, hz: u32, decimals: c_int) -> *mut c_char;
        pub fn gfx_fill(x: c_int, y: c_int, w: c_int, h: c_int, c: u16);
        pub fn gfx_round(x: c_int, y: c_int, w: c_int, h: c_int, r: c_int, c: u16, bg: u16);
        pub fn gfx_text_c(f: *const Font, cx: c_int, y: c_int, s: *const c_char, fg: u16, bg: u16) -> c_int;
        pub fn gfx_text_r(f: *const Font, rx: c_int, y: c_int, s: *const c_char, fg: u16, bg: u16) -> c_int;
        pub fn gfx_text_w(f: *const Font, s: *const c_char) -> c_int;
        pub fn gfx_text_box(f: *const Font, x: c_int, y: c_int, w: c_int, h: c_int, tx: c_int, ty: c_int, s: *const c_char, fg: u16, bg: u16);
    }
}
use sys::*;

const GREEN: u16 = rgb(48, 209, 88);
const ORANGE: u16 = rgb(255, 159, 10);
const CYAN: u16 = rgb(46, 183, 255);
const fn rgb(r: u16, g: u16, b: u16) -> u16 {
    ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3)
}
macro_rules! z {
    ($s:expr) => {
        concat!($s, "\0").as_ptr().cast::<c_char>()
    };
}

struct Graph {
    x: c_int,
    auto: bool,
    lo: c_int,
    hi: c_int,
    win: usize,
    acc: u32,
    v: [i16; GR_W as usize],
}

impl Graph {
    const fn new() -> Graph {
        Graph { x: 0, auto: false, lo: -130, hi: -40, win: 3, acc: 0, v: [0; GR_W as usize] }
    }
    fn y(&self, dbm: c_int) -> c_int {
        let y = GR_Y + GR_H - 1 - (dbm - self.lo) * (GR_H - 1) / (self.hi - self.lo);
        if y < GR_Y {
            GR_Y
        } else if y > GR_Y + GR_H - 1 {
            GR_Y + GR_H - 1
        } else {
            y
        }
    }
    fn labels(&self, pal: &[u16; 9]) {
        let mut t = [0u8; 80];
        let tp: *mut c_char = t.as_mut_ptr().cast();
        unsafe {
            gfx_fill(0, GR_Y - 10, GR_X - 3, GR_H + 20, pal[0]);
            let mut d = -120;
            while d <= -40 {
                if d > self.lo && d < self.hi {
                    let y = self.y(d);
                    t[0] = b'-';
                    mod_put_u(tp.add(1), (-d) as u32, 1, b' ' as c_char);
                    gfx_text_r(mod_tiny, GR_X - 5, y - 8, tp, pal[5], pal[0]);
                }
                d += 20;
            }
        }
    }
    /// one column of the card with its grid lines (the sweep clears as it goes)
    fn grid_col(&self, x: c_int, pal: &[u16; 9]) {
        let mut y0 = GR_Y;
        let mut d = -40;
        unsafe {
            while d >= -120 {
                if d > self.lo && d < self.hi {
                    let y = self.y(d);
                    if y > y0 {
                        gfx_fill(GR_X + x, y0, 1, y - y0, pal[1]);
                    }
                    if y >= y0 {
                        gfx_fill(GR_X + x, y, 1, 1, pal[2]);
                        y0 = y + 1;
                    }
                }
                d -= 20;
            }
            if y0 < GR_Y + GR_H {
                gfx_fill(GR_X + x, y0, 1, GR_Y + GR_H - y0, pal[1]);
            }
        }
    }
    fn frame(&self, pal: &[u16; 9]) {
        unsafe {
            gfx_round(GR_X - 2, GR_Y - 2, GR_W + 4, GR_H + 4, 6, pal[1], pal[0]);
            let mut d = -120;
            while d <= -40 {
                if d > self.lo && d < self.hi {
                    gfx_fill(GR_X, self.y(d), GR_W, 1, pal[2]);
                }
                d += 20;
            }
        }
        self.labels(pal);
    }
    fn draw(&mut self, full: bool) {
        let pal = unsafe { gfx_pal };
        let (bg, card, group, dim, text) = (pal[0], pal[1], pal[2], pal[5], pal[4]);
        let d = unsafe { mod_dbm() };
        let mut t = [0u8; 80];
        let tp: *mut c_char = t.as_mut_ptr().cast();
        unsafe {
            if full {
                mod_title(z!("Signal graph"));
                let p = mod_put_freq(tp, mod_hz(), 4);
                mod_put_s(p, z!(" MHz"));
                gfx_text_c(mod_small, SAFE_W / 2, 52, tp, dim, bg);
                let s = if self.auto { z!("OK: fixed scale   (auto now)") } else { z!("OK: auto scale   (fixed now)") };
                gfx_text_c(mod_tiny, SAFE_W / 2, 270, s, dim, bg);
                let p = mod_put_s(tp, z!("Up Dn: "));
                let p = mod_put_u(p, SECS[self.win], 1, b' ' as c_char);
                mod_put_s(p, z!(" s across"));
                gfx_text_c(mod_tiny, SAFE_W / 2, 286, tp, dim, bg);
                self.frame(&pal);
                let mut i = 0;
                while i < GR_W as usize {
                    self.v[i] = -200;
                    i += 1;
                }
                self.x = 0;
            }
            // the value now, big, on the right of the frequency line
            let p = mod_put_s(tp, if d < 0 { z!("-") } else { z!("") });
            let p = mod_put_u(p, (if d < 0 { -d } else { d }) as u32, 1, b' ' as c_char);
            mod_put_s(p, z!(" dBm"));
            let c = if d > -80 { GREEN } else if d > -105 { ORANGE } else { text };
            gfx_text_box(mod_med, 0, 70, SAFE_W, 24, (SAFE_W - gfx_text_w(mod_med, tp)) / 2, 0, tp, c, bg);
            if full {
                return;
            }
        }
        // a sweep: this column drawn, the next few cleared (no full redraw, no flicker)
        let w = GR_W as usize;
        let xi = self.x as usize;
        self.v[xi] = d as i16;
        self.grid_col((self.x + 3) % GR_W, &pal);
        let prev = self.v[(xi + w - 1) % w] as c_int;
        let y = self.y(d);
        let y0 = if prev > -200 { self.y(prev) } else { y };
        let top = if y < y0 { y } else { y0 };
        let h = (if y < y0 { y0 - y } else { y - y0 }) + 2;
        {
            // this column in one pass, the card and its grid dots round the trace
            let bar = if d > -80 { GREEN } else if d > -105 { ORANGE } else { CYAN };
            let mut run: u16 = 0;
            let mut rs = GR_Y;
            let mut gy = [0 as c_int; 5];
            let mut ng = 0usize;
            let mut g = -120;
            while g <= -40 {
                if g > self.lo && g < self.hi {
                    gy[ng] = self.y(g);
                    ng += 1;
                }
                g += 20;
            }
            let mut yy = GR_Y;
            while yy <= GR_Y + GR_H {
                let mut c: u16 = 0;
                if yy < GR_Y + GR_H {
                    c = if yy >= top && yy < top + h { bar } else { card };
                    if c == card {
                        let mut k = 0;
                        while k < ng {
                            if gy[k] == yy {
                                c = group;
                            }
                            k += 1;
                        }
                    }
                }
                if yy == GR_Y {
                    run = c;
                } else if yy == GR_Y + GR_H || c != run {
                    unsafe { gfx_fill(GR_X + self.x, rs, 1, yy - rs, run) };
                    rs = yy;
                    run = c;
                }
                yy += 1;
            }
            if top + h > GR_Y + GR_H {
                unsafe { gfx_fill(GR_X + self.x, GR_Y + GR_H, 1, top + h - (GR_Y + GR_H), bar) };
            }
        }
        self.x = (self.x + 1) % GR_W;
        if self.auto && self.x == 0 {
            // auto: the next sweep fitted to what this one saw
            let mut lo = 0;
            let mut hi = -200;
            let mut i = 0;
            while i < w {
                let q = self.v[i] as c_int;
                if q > -200 {
                    if q < lo {
                        lo = q;
                    }
                    if q > hi {
                        hi = q;
                    }
                }
                i += 1;
            }
            if hi > lo {
                self.lo = lo - 5;
                self.hi = if hi + 5 > self.lo + 20 { hi + 5 } else { self.lo + 20 };
                self.frame(&pal);
            }
        }
    }
    fn key(&mut self, k: c_int) {
        if k == K_OK {
            self.auto = !self.auto;
            if !self.auto {
                self.lo = -130;
                self.hi = -40;
            }
            self.draw(true);
        }
        if k == K_UP || k == K_DOWN {
            self.win = (self.win + if k == K_UP { 1 } else { 4 }) % 5;
            self.draw(true);
        }
    }
    /// one more column every window / width
    fn tick(&mut self, ms: u32) {
        if unsafe { mod_app_open(&graph_module) } != 0 {
            self.acc += ms;
            if self.acc >= SECS[self.win] * 1000 / GR_W as u32 {
                self.acc = 0;
                self.draw(false);
            }
        }
    }
}

struct Cell(core::cell::UnsafeCell<Graph>);
// SAFETY: the firmware's one thread (the main loop) is the only caller, and not from an interrupt
unsafe impl Sync for Cell {}
static STATE: Cell = Cell(core::cell::UnsafeCell::new(Graph::new()));

fn with<R>(f: impl FnOnce(&mut Graph) -> R) -> R {
    // SAFETY: see Cell
    unsafe { f(&mut *STATE.0.get()) }
}

extern "C" fn draw(full: c_int) {
    with(|g| g.draw(full != 0));
}
extern "C" fn key(k: c_int) {
    with(|g| g.key(k));
}
extern "C" fn tick(ms: u32) {
    with(|g| g.tick(ms));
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
pub static graph_module: Module = Module {
    open: None,
    draw: Some(draw),
    key: Some(key),
    back: None,
    action: None,
    tick: Some(tick),
    key_raw: None,
    key_first: None,
    ptt: None,
    tx_begin: None,
    tx_end: None,
};
