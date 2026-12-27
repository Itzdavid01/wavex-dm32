// SPDX-License-Identifier: GPL-3.0-or-later
//! WaveX DM-32: the band scope (Apps > Scope) as a whole app in Rust, its screen included (EA7JRS' design, as scope.inc had it): a
//! frequency scale, a marker to listen where you choose, a jump from signal to signal, the level in S units, a peak hold, the noise
//! floor, a waterfall scaled to that noise, and a pause. It is scope_app.c's twin (`make SCOPE=c`); tests/scope_test.sh draws both and
//! compares the pictures. No range slices, no `%` or `/` by a constant the chip can't do. `unsafe` only at the border with C.
#![no_std]

use core::ffi::{c_char, c_int};

const SAFE_W: c_int = 220;
const CARD_X: c_int = 4;
const CARD_W: c_int = 212;
const K_0: c_int = 1;
const K_1: c_int = 2;
const K_3: c_int = 4;
const K_5: c_int = 6;
const K_STAR: c_int = 11;
const K_HASH: c_int = 12;
const K_OK: c_int = 13;
const K_UP: c_int = 15;
const K_DOWN: c_int = 16;
const K_P1: c_int = 17;
const K_P2: c_int = 18;
const SCOPE_N: usize = 41;
const SC_X: c_int = 9;
const SC_Y: c_int = 54;
const SC_H: c_int = 70;
const SC_SCALE_Y: c_int = SC_Y + SC_H + 2;
const WF_Y: c_int = SC_SCALE_Y + 14;
const WF_ROWS: c_int = 64;
const SPANS: [u32; 5] = [5000, 12500, 25000, 50000, 100000];
const NSPANS: c_int = 5;

#[repr(C)]
pub struct Font {
    _private: [u8; 0],
}
unsafe extern "C" {
    static gfx_pal: [u16; 9];
    static mod_tiny: *const Font;
    static mod_small: *const Font;
    fn mod_title(s: *const c_char);
    fn mod_hz() -> u32;
    fn mod_app_open(m: *const Module) -> c_int;
    fn mod_put_s(p: *mut c_char, s: *const c_char) -> *mut c_char;
    fn mod_put_u(p: *mut c_char, v: u32, digits: c_int, pad: c_char) -> *mut c_char;
    fn mod_put_freq(p: *mut c_char, hz: u32, decimals: c_int) -> *mut c_char;
    fn mod_put_fix(p: *mut c_char, v: i32, decimals: c_int) -> *mut c_char;
    fn mod_scope_start(center: u32, step: u32);
    fn mod_scope_pass() -> c_int;
    fn mod_scope_center() -> u32;
    fn mod_scope_step() -> u32;
    fn mod_scope_dbm(i: c_int) -> i16;
    fn mod_scope_listen(hz: u32);
    fn mod_wf() -> *mut u8;
    fn mod_scol(i: c_int) -> u16;
    fn mod_tiny_num(x: c_int, y: c_int, s: *const c_char, c: u16);
    fn gfx_fill(x: c_int, y: c_int, w: c_int, h: c_int, c: u16);
    fn gfx_round(x: c_int, y: c_int, w: c_int, h: c_int, r: c_int, c: u16, bg: u16);
    fn gfx_text(f: *const Font, x: c_int, y: c_int, s: *const c_char, fg: u16, bg: u16) -> c_int;
    fn gfx_text_c(f: *const Font, cx: c_int, y: c_int, s: *const c_char, fg: u16, bg: u16) -> c_int;
    fn gfx_text_r(f: *const Font, rx: c_int, y: c_int, s: *const c_char, fg: u16, bg: u16) -> c_int;
}
const fn rgb(r: u16, g: u16, b: u16) -> u16 {
    ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3)
}
const ORANGE: u16 = rgb(255, 159, 10);
const CYAN: u16 = rgb(46, 183, 255);
const GRAY: u16 = rgb(142, 142, 147);
macro_rules! z {
    ($s:expr) => {
        concat!($s, "\0").as_ptr().cast::<c_char>()
    };
}
fn c_bg() -> u16 {
    unsafe { gfx_pal[0] }
}
fn c_card() -> u16 {
    unsafe { gfx_pal[1] }
}
fn c_sep() -> u16 {
    unsafe { gfx_pal[3] }
}
fn c_text() -> u16 {
    unsafe { gfx_pal[4] }
}
fn c_dim() -> u16 {
    unsafe { gfx_pal[5] }
}

static mut SPAN_I: c_int = 1;
static mut SEEN: c_int = 0;
static mut WF_TOP: c_int = 0;
static mut WF_N: c_int = 0;
static mut CUR: [i16; SCOPE_N] = [0; SCOPE_N];
static mut HOLD: [i16; SCOPE_N] = [0; SCOPE_N];
static mut NOISE: i16 = -125;
static mut MK: c_int = (SCOPE_N / 2) as c_int;
static mut PAUSE: bool = false;
static mut HAVE: bool = false;

fn wf_color(v: c_int) -> u16 {
    let v = v as u16;
    if v < 64 {
        rgb(0, 0, 40 + v * 2)
    } else if v < 128 {
        rgb(0, (v - 64) * 4, 168)
    } else if v < 192 {
        rgb((v - 128) * 4, 255, 168 - (v - 128) * 2)
    } else {
        rgb(255, 255 - (v - 192) * 4, 40)
    }
}
fn sc_y(d: c_int) -> c_int {
    let h = (d + 130) * SC_H / 90;
    SC_Y + SC_H - (if h < 0 { 0 } else if h > SC_H { SC_H } else { h })
}
/// the home S-meter's segment of a level (S9 = -93 dBm, 6 dB an S point, 10 dB above S9); -1 below S1
fn sc_seg(d: c_int) -> c_int {
    if d >= -93 {
        let s = 8 + (d + 93) / 10;
        return if s > 14 { 14 } else { s };
    }
    let s = 8 - (-93 - d + 5) / 6;
    if s < 0 { -1 } else { s }
}
/// "S7", "S9+20", "S0"
unsafe fn put_slevel(p: *mut c_char, d: c_int) -> *mut c_char {
    unsafe {
        let s = sc_seg(d);
        let mut p = p;
        *p = b'S' as c_char;
        p = p.add(1);
        if s <= 8 {
            *p = (b'1' as c_int + if s < 0 { -1 } else { s }) as c_char;
            p = p.add(1);
            *p = 0;
            return p;
        }
        *p = b'9' as c_char;
        p = p.add(1);
        *p = b'+' as c_char;
        p = p.add(1);
        mod_put_u(p, ((s - 8) * 10) as u32, 1, b' ' as c_char)
    }
}
unsafe fn sc_hz(i: c_int) -> u32 {
    unsafe { mod_scope_center().wrapping_add(((i - (SCOPE_N / 2) as c_int) * mod_scope_step() as c_int) as u32) }
}
/// a signal: above the noise by 10 dB and the top of its own hill
unsafe fn sc_signal(i: usize) -> bool {
    unsafe {
        let d = CUR[i];
        if d < NOISE + 10 {
            return false;
        }
        (i == 0 || d >= CUR[i - 1]) && (i == SCOPE_N - 1 || d > CUR[i + 1])
    }
}
/// a new window: what was shown and held is no longer there
unsafe fn restart() {
    unsafe {
        mod_scope_start(mod_scope_center(), SPANS[SPAN_I as usize]);
        let mut i = 0;
        while i < SCOPE_N {
            HOLD[i] = -160;
            CUR[i] = -160;
            i += 1;
        }
        HAVE = false;
        WF_N = 0;
    }
}
unsafe fn bars() {
    unsafe {
        let mut i = 0;
        while i < SCOPE_N {
            let d = CUR[i] as c_int;
            let y = sc_y(d);
            let x = SC_X + (i as c_int) * 5;
            let s = sc_seg(d);
            gfx_fill(x, SC_Y, 4, y - SC_Y, c_card());
            if y < SC_Y + SC_H {
                gfx_fill(x, y, 4, SC_Y + SC_H - y, if s < 0 { c_sep() } else { mod_scol(s) });
            }
            let hy = sc_y(HOLD[i] as c_int);
            if HOLD[i] as c_int > d + 2 && hy < SC_Y + SC_H {
                gfx_fill(x, hy, 4, 1, c_text()); // the peak held
            }
            i += 1;
        }
        // the S points (dotted) and the noise floor (dashed), over the bars' background
        const SP: [c_int; 5] = [-117, -105, -93, -73, -53]; // S5, S7, S9, +20, +40
        let sl = [z!("5"), z!("7"), z!("9"), z!("+20"), z!("+40")];
        let mut k = 0;
        while k < 5 {
            let y = sc_y(SP[k]);
            let mut i = 0;
            while i < SCOPE_N {
                if sc_y(CUR[i] as c_int) > y {
                    gfx_fill(SC_X + (i as c_int) * 5 + 1, y, 1, 1, c_sep());
                }
                i += 1;
            }
            mod_tiny_num(SC_X + 1, y - 6, sl[k], if k == 2 { mod_scol(8) } else { c_dim() });
            k += 1;
        }
        let ny = sc_y(NOISE as c_int);
        let mut i = 0;
        while i < SCOPE_N {
            let odd = i & 1 != 0;
            if sc_y(CUR[i] as c_int) > ny || odd {
                gfx_fill(SC_X + (i as c_int) * 5, ny, 3, 1, if odd { c_card() } else { GRAY });
            }
            i += 1;
        }
        // the marker: a dotted amber line through the spectrum
        let mx = SC_X + MK * 5 + 1;
        let mut y = SC_Y;
        while y < SC_Y + SC_H {
            gfx_fill(mx, y, 2, 1, ORANGE);
            y += 3;
        }
    }
}
/// the frequencies under the spectrum: the two ends, the centre and the marker
unsafe fn scale() {
    unsafe {
        let mut t = [0 as c_char; 16];
        gfx_fill(10, SC_SCALE_Y, 202, 13, c_card());
        let mut k = 0;
        while k < 5 {
            gfx_fill(SC_X + k * 50 + 1, SC_SCALE_Y, 1, if k == 2 { 4 } else { 2 }, c_dim());
            k += 1;
        }
        gfx_fill(SC_X + MK * 5, SC_SCALE_Y, 4, 2, ORANGE);
        mod_put_freq(t.as_mut_ptr(), sc_hz(0), 3);
        gfx_text(mod_tiny, 12, SC_SCALE_Y + 1, t.as_ptr(), c_dim(), c_card());
        mod_put_freq(t.as_mut_ptr(), mod_scope_center(), 3);
        gfx_text_c(mod_tiny, SAFE_W / 2, SC_SCALE_Y + 1, t.as_ptr(), CYAN, c_card());
        mod_put_freq(t.as_mut_ptr(), sc_hz(SCOPE_N as c_int - 1), 3);
        gfx_text_r(mod_tiny, 210, SC_SCALE_Y + 1, t.as_ptr(), c_dim(), c_card());
    }
}
unsafe fn waterfall() {
    unsafe {
        let mx = SC_X + MK * 5;
        let wf = mod_wf();
        let mut r = 0;
        while r < WF_N {
            let mut row = WF_TOP + r;
            if row >= WF_ROWS {
                row -= WF_ROWS;
            }
            let mut i = 0;
            while i < SCOPE_N {
                gfx_fill(SC_X + (i as c_int) * 5, WF_Y + r, 5, 1, wf_color(*wf.add((row as usize) * SCOPE_N + i) as c_int));
                i += 1;
            }
            r += 1;
        }
        if WF_N < WF_ROWS {
            gfx_fill(SC_X, WF_Y + WF_N, (SCOPE_N as c_int) * 5, WF_ROWS - WF_N, c_card());
        }
        gfx_fill(mx + 2, WF_Y + WF_ROWS, 1, 3, ORANGE); // where the marker is, under the waterfall
    }
}
unsafe fn info() {
    unsafe {
        let mut t = [0 as c_char; 48];
        let tp = t.as_mut_ptr();
        let d = CUR[MK as usize] as c_int;
        let mut n = 0u32;
        let mut i = 0;
        while i < SCOPE_N {
            n += sc_signal(i) as u32;
            i += 1;
        }
        gfx_fill(0, 214, SAFE_W, 36, c_bg());
        let mut p = mod_put_freq(tp, sc_hz(MK), 4);
        p = mod_put_s(p, z!("   "));
        if HAVE {
            p = put_slevel(p, d);
            p = mod_put_s(p, z!("  "));
            p = mod_put_fix(p, d, 0);
            mod_put_s(p, z!(" dBm"));
        } else {
            mod_put_s(p, z!("..."));
        }
        gfx_text_c(mod_small, SAFE_W / 2, 214, tp, if HAVE && sc_seg(d) >= 0 { mod_scol(sc_seg(d)) } else { c_text() }, c_bg());
        let names = [z!("100 kHz"), z!("250 kHz"), z!("500 kHz"), z!("1 MHz"), z!("2 MHz")];
        p = mod_put_s(tp, if PAUSE { z!("PAUSED  +/- ") } else { z!("+/- ") });
        p = mod_put_s(p, names[SPAN_I as usize]);
        if !PAUSE {
            p = mod_put_s(p, z!("  noise "));
            p = put_slevel(p, NOISE as c_int);
        }
        p = mod_put_s(p, z!("  "));
        p = mod_put_u(p, n, 1, b' ' as c_char);
        mod_put_s(p, if n == 1 { z!(" signal") } else { z!(" signals") });
        gfx_text_c(mod_tiny, SAFE_W / 2, 234, tp, if PAUSE { ORANGE } else { c_dim() }, c_bg());
    }
}
unsafe fn draw_part(full: bool) {
    unsafe {
        if full {
            mod_title(z!("Scope"));
            gfx_round(CARD_X, SC_Y - 4, CARD_W, WF_Y + WF_ROWS + 6 - (SC_Y - 4), 12, c_card(), c_bg());
            gfx_text_c(mod_tiny, SAFE_W / 2, 254, z!("* # knob: marker   OK: listen there"), c_dim(), c_bg());
            gfx_text_c(mod_tiny, SAFE_W / 2, 270, z!("P1 P2: signals   1 3: width   5: center"), c_dim(), c_bg());
            gfx_text_c(mod_tiny, SAFE_W / 2, 286, z!("Up Dn: move   0: pause"), c_dim(), c_bg());
            waterfall();
        }
        bars();
        scale();
        info();
    }
}
/// a sweep is done: shown, held, the noise, a waterfall row
unsafe fn sweep() {
    unsafe {
        if PAUSE {
            return;
        }
        let mut s = [0i16; SCOPE_N];
        let mut i = 0;
        while i < SCOPE_N {
            let v = mod_scope_dbm(i as c_int);
            CUR[i] = v;
            s[i] = v;
            let h = HOLD[i] - 1;
            HOLD[i] = if h > v { h } else { v };
            i += 1;
        }
        i = 1;
        while i < SCOPE_N {
            let v = s[i];
            let mut j = i;
            while j > 0 && s[j - 1] > v {
                s[j] = s[j - 1];
                j -= 1;
            }
            s[j] = v;
            i += 1;
        }
        let med = s[SCOPE_N / 2] as c_int;
        NOISE = (if HAVE { (3 * NOISE as c_int + med) / 4 } else { med }) as i16;
        HAVE = true;
        WF_TOP = WF_TOP + WF_ROWS - 1;
        if WF_TOP >= WF_ROWS {
            WF_TOP -= WF_ROWS;
        }
        let wf = mod_wf();
        i = 0;
        while i < SCOPE_N {
            let v = (CUR[i] as c_int - NOISE as c_int + 5) * 255 / 55; // the waterfall from the noise (dark) to 50 dB over it (red)
            *wf.add((WF_TOP as usize) * SCOPE_N + i) = (if v < 0 { 0 } else if v > 255 { 255 } else { v }) as u8;
            i += 1;
        }
        if WF_N < WF_ROWS {
            WF_N += 1;
        }
        waterfall();
        draw_part(false);
    }
}
extern "C" fn open() {
    unsafe {
        SEEN = 0;
        PAUSE = false;
        MK = (SCOPE_N / 2) as c_int;
        mod_scope_start(mod_hz(), SPANS[SPAN_I as usize]);
        restart();
    }
}
extern "C" fn draw(_full: c_int) {
    unsafe { draw_part(true) }
}
extern "C" fn key(k: c_int) {
    unsafe {
        if k == K_UP || k == K_DOWN {
            let c = mod_scope_center();
            let d = 10 * SPANS[SPAN_I as usize];
            mod_scope_start(if k == K_UP { c.wrapping_add(d) } else { c.wrapping_sub(d) }, SPANS[SPAN_I as usize]);
            restart();
            PAUSE = false;
        } else if k == K_1 || k == K_3 {
            // narrower / wider, round the marker
            let hz = sc_hz(MK);
            let ni = SPAN_I + if k == K_3 { 1 } else { -1 };
            if ni < 0 || ni >= NSPANS {
                return;
            }
            SPAN_I = ni;
            mod_scope_start(hz, SPANS[SPAN_I as usize]);
            restart();
            MK = (SCOPE_N / 2) as c_int;
            PAUSE = false;
        } else if k == K_5 {
            let hz = sc_hz(MK);
            mod_scope_start(hz, SPANS[SPAN_I as usize]);
            restart();
            MK = (SCOPE_N / 2) as c_int;
            PAUSE = false;
        } else if k == K_STAR || k == K_HASH {
            let m = MK + if k == K_HASH { 1 } else { -1 };
            if m < 0 || m >= SCOPE_N as c_int {
                return;
            }
            MK = m;
        } else if k == K_P1 || k == K_P2 {
            // the next signal that way (round the end)
            let mut n = 1;
            while n < SCOPE_N as c_int {
                let mut i = MK + if k == K_P2 { n } else { SCOPE_N as c_int - n };
                if i >= SCOPE_N as c_int {
                    i -= SCOPE_N as c_int;
                }
                if sc_signal(i as usize) {
                    MK = i;
                    break;
                }
                n += 1;
            }
        } else if k == K_0 {
            PAUSE = !PAUSE;
        } else if k == K_OK {
            mod_scope_listen(sc_hz(MK));
            return;
        } else {
            return;
        }
        if k == K_STAR || k == K_HASH || k == K_P1 || k == K_P2 || k == K_0 {
            bars();
            scale();
            info();
            gfx_fill(SC_X, WF_Y + WF_ROWS, (SCOPE_N as c_int) * 5, 3, c_card());
            gfx_fill(SC_X + MK * 5 + 2, WF_Y + WF_ROWS, 1, 3, ORANGE);
        } else {
            draw_part(true);
        }
    }
}
/// every 100 ms (ui.c): a sweep is done
#[unsafe(no_mangle)]
pub extern "C" fn scope_slow() {
    unsafe {
        if mod_app_open(&scope_module) == 0 {
            return;
        }
        if mod_scope_pass() != SEEN {
            SEEN = mod_scope_pass();
            sweep();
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
pub static scope_module: Module = Module {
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
