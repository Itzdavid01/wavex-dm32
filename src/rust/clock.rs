// SPDX-License-Identifier: GPL-3.0-or-later
//! WaveX DM-32: Clock (Apps > Clock) as a whole app in Rust: the time, the date and a stopwatch or a timer.
//! (Copyright (C) 2026 Manuel - EA7JRS.) Seconds, the day of the week, UTC beside the local time, where the time comes from and how long ago,
//! a page to type the time when there is no GPS (Down) and one for the radio's own clock (Up, Eric, PR #157). The readings (mod_ck_get), the
//! time zone, the radio's clock and the timer's and the stopwatch's counting are the firmware's; this is the three pages and their keys.
//! clock_app.c is its twin (`make CLOCK=c`); tests/clock_app_test.sh draws both and compares the pictures.
#![no_std]

use core::ffi::{c_char, c_int};

const SAFE_W: c_int = 220;
const CARD_X: c_int = 4;
const CARD_W: c_int = 212;
const K_0: c_int = 1;
const K_9: c_int = 10;
const K_STAR: c_int = 11;
const K_OK: c_int = 13;
const K_UP: c_int = 15;
const K_DOWN: c_int = 16;

const fn rgb(r: u16, g: u16, b: u16) -> u16 {
    ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3)
}
const GREEN: u16 = rgb(48, 209, 88);
const ORANGE: u16 = rgb(255, 159, 10);
const RED: u16 = rgb(255, 69, 58);
const TEAL: u16 = rgb(64, 200, 224);

#[repr(C)]
pub struct Font {
    _private: [u8; 0],
}
#[repr(C)]
#[derive(Clone, Copy)]
pub struct Item {
    f: *const Font,
    x: i16,
    y: i16,
    fg: u16,
    s: *const c_char,
}
#[repr(C)]
pub struct Ck {
    time_known: i32,
    hours24: i32,
    hour: i32,
    minute: i32,
    second: i32,
    lt_day: i32,
    lt_month: i32,
    lt_year: i32,
    wd: i32,
    src: i32,
    utc_h: i32,
    utc_m: i32,
    utc_s: i32,
    gps_ready: i32,
    confirm: i32,
    rtc_read: i32,
    rtc_date: i32,
    rtc_h: i32,
    rtc_m: i32,
    rtc_s: i32,
    rtc_y: i32,
    rtc_mo: i32,
    rtc_d: i32,
    tm_mode: i32,
    tm_run: i32,
    tm_alarm: i32,
    tm_ms_set: i32,
    age_s: u32,
    tm_ms: u32,
    tm_set: u32,
    sw_ms: u32,
    sw_run: u32,
    text: [u8; 16],
    tz: [u8; 12],
}
unsafe extern "C" {
    static gfx_pal: [u16; 9];
    static mod_tiny: *const Font;
    static mod_small: *const Font;
    static mod_med: *const Font;
    static mod_freq: *const Font;
    fn mod_title(s: *const c_char);
    fn mod_put_s(p: *mut u8, s: *const c_char) -> *mut u8;
    fn mod_put_u(p: *mut u8, v: u32, digits: c_int, pad: c_char) -> *mut u8;
    fn mod_ck_get(r: *mut Ck);
    fn mod_ck_rtc_read();
    fn mod_ck_confirm(on: c_int);
    fn mod_ck_rtc_key(k: c_int, toast: *mut *const c_char) -> c_int;
    fn mod_ck_set_apply(dig: *const u8, n: c_int) -> c_int;
    fn mod_ck_key(k: c_int) -> c_int;
    fn ui_toast(s: *const c_char);
    fn gfx_round(x: c_int, y: c_int, w: c_int, h: c_int, r: c_int, c: u16, bg: u16);
    fn gfx_text(f: *const Font, x: c_int, y: c_int, s: *const c_char, fg: u16, bg: u16) -> c_int;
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
const ZERO: c_char = b'0' as c_char;
static mut CK_SET: u32 = 0;
static mut CK_N: usize = 0;
static mut CK_DIG: [u8; 11] = [0; 11];
const MON: [*const c_char; 12] = [z!("Jan"), z!("Feb"), z!("Mar"), z!("Apr"), z!("May"), z!("Jun"), z!("Jul"), z!("Aug"), z!("Sep"), z!("Oct"), z!("Nov"), z!("Dec")];

unsafe fn ps(p: *mut u8, s: *const c_char) -> *mut u8 {
    unsafe { mod_put_s(p, s) }
}
unsafe fn pu(p: *mut u8, v: u32) -> *mut u8 {
    unsafe { mod_put_u(p, v, 1, SP) }
}
unsafe fn pud(p: *mut u8, v: u32, d: c_int) -> *mut u8 {
    unsafe { mod_put_u(p, v, d, ZERO) }
}
unsafe fn line_c(f: *const Font, py: c_int, ph: c_int, ty: c_int, t: *const c_char, fg: u16) {
    unsafe { gfx_text_box(f, 0, py, SAFE_W, ph, (SAFE_W - gfx_text_w(f, t)) / 2, ty - py, t, fg, pal(0)) }
}
unsafe fn set_draw(full: bool) {
    unsafe {
        if full {
            mod_title(z!("Set the time"));
            gfx_round(CARD_X, 56, CARD_W, 116, 14, pal(1), pal(0));
            gfx_text_c(mod_tiny, SAFE_W / 2, 182, z!("Your local time, then the date:"), pal(5), pal(0));
            gfx_text_c(mod_tiny, SAFE_W / 2, 198, z!("hour, minute, day, month, year"), pal(5), pal(0));
            gfx_text_c(mod_tiny, SAFE_W / 2, 222, z!("OK: set (the time alone will do)"), pal(5), pal(0));
            gfx_text_c(mod_tiny, SAFE_W / 2, 238, z!("*: delete   Up: back to the clock"), pal(5), pal(0));
            gfx_text_c(mod_tiny, SAFE_W / 2, 270, z!("The GPS sets it by itself"), pal(5), pal(0));
            gfx_text_c(mod_tiny, SAFE_W / 2, 286, z!("when it has the time"), pal(5), pal(0));
        }
        let n = *(&raw const CK_N);
        let dig = &*(&raw const CK_DIG);
        let mut t = [0u8; 24];
        let mut d = [0u8; 16];
        let mut i = 0;
        while i < 4 {
            t[i + (i >= 2) as usize] = if i < n { dig[i] } else { b'-' };
            i += 1;
        }
        t[2] = b':';
        t[5] = 0;
        i = 0;
        while i < 6 {
            d[i + i / 2] = if 4 + i < n { dig[4 + i] } else { b'-' };
            i += 1;
        }
        d[2] = b'/';
        d[5] = b'/';
        d[8] = 0;
        let dmy = z!("day / month / year");
        let tp = t.as_ptr().cast::<c_char>();
        let dp = d.as_ptr().cast::<c_char>();
        let it = [
            Item { f: mod_freq, x: (SAFE_W / 2 - gfx_text_w(mod_freq, tp) / 2) as i16, y: 66, fg: if n >= 4 { pal(4) } else { ORANGE }, s: tp },
            Item { f: mod_med, x: (SAFE_W / 2 - gfx_text_w(mod_med, dp) / 2) as i16, y: 122, fg: if n > 4 { if n == 10 { pal(4) } else { ORANGE } } else { pal(5) }, s: dp },
            Item { f: mod_tiny, x: (SAFE_W / 2 - gfx_text_w(mod_tiny, dmy) / 2) as i16, y: 150, fg: pal(5), s: dmy },
        ];
        gfx_text_panel(12, 60, 198, 108, pal(1), it.as_ptr(), 3);
    }
}
unsafe fn rtc_draw(full: bool, c: &Ck) {
    unsafe {
        let mut tb = [0u8; 40];
        let t = tb.as_mut_ptr();
        let tc = t.cast::<c_char>();
        if full {
            mod_title(z!("Radio's clock"));
            line_c(mod_tiny, 236, 16, 238, z!("It keeps the time while the radio is off"), pal(5));
            line_c(mod_tiny, 258, 24, 262, z!("OK: set it from the GPS   Back: cancel"), pal(5));
        }
        let mut p;
        if c.time_known != 0 {
            p = pud(t, c.hour as u32, 2);
            p.write(b':');
            p = pud(p.add(1), c.minute as u32, 2);
            p.write(b':');
            pud(p.add(1), c.second as u32, 2);
        } else {
            ps(t, z!("--:--:--"));
        }
        line_c(mod_freq, 52, 44, 56, tc, pal(4));
        if c.lt_day != 0 {
            p = pu(t, c.lt_day as u32);
            p.write(b' ');
            p = ps(p.add(1), MON[((c.lt_month + 11) % 12) as usize]);
            p.write(b' ');
            pud(p.add(1), 2000 + c.lt_year as u32, 4);
        } else {
            ps(t, z!("No date yet"));
        }
        line_c(mod_small, 96, 20, 96, tc, pal(4));
        line_c(mod_tiny, 116, 20, 118, if c.gps_ready != 0 { z!("Local time from the GPS") } else { z!("Waiting for the GPS time") }, if c.gps_ready != 0 { GREEN } else { ORANGE });
        let ok = c.rtc_date != 0;
        if ok {
            p = pud(t, c.rtc_h as u32, 2);
            p.write(b':');
            p = pud(p.add(1), c.rtc_m as u32, 2);
            p.write(b':');
            pud(p.add(1), c.rtc_s as u32, 2);
        } else {
            ps(t, z!("--:--:--"));
        }
        line_c(mod_freq, 140, 44, 144, tc, if ok { pal(4) } else { pal(5) });
        if ok {
            p = pu(t, c.rtc_d as u32);
            p.write(b' ');
            p = ps(p.add(1), MON[((c.rtc_mo + 11) % 12) as usize]);
            p.write(b' ');
            pud(p.add(1), c.rtc_y as u32, 4);
        } else {
            ps(t, if c.rtc_read != 0 { z!("Not set") } else { z!("Can't be read") });
        }
        line_c(mod_small, 184, 20, 184, tc, if ok { pal(4) } else { pal(5) });
        line_c(mod_tiny, 204, 20, 206, z!("In the radio's clock now"), TEAL);
    }
}
unsafe fn part(full: bool) {
    unsafe {
        let mut c: Ck = core::mem::zeroed();
        mod_ck_get(&raw mut c);
        if c.confirm != 0 {
            if full {
                mod_ck_rtc_read();
                mod_ck_get(&raw mut c);
            }
            rtc_draw(full, &c);
            return;
        }
        if *(&raw const CK_SET) != 0 {
            set_draw(full);
            return;
        }
        if full {
            mod_title(z!("Clock"));
        }
        let mut tb = [0u8; 80];
        let t = tb.as_mut_ptr();
        let tc = t.cast::<c_char>();
        let mut i = 0;
        while i < 16 {
            t.add(i).write(c.text[i]);
            i += 1;
        }
        let w = gfx_text_w(mod_freq, tc);
        let x0 = (SAFE_W - w - if c.time_known != 0 { 30 } else { 0 }) / 2;
        let mut sx = [0u8; 4];
        if c.time_known != 0 {
            pud(sx.as_mut_ptr(), c.second as u32, 2).write(0);
        }
        let it = [
            Item { f: mod_freq, x: x0 as i16, y: 56, fg: pal(4), s: tc },
            Item { f: mod_small, x: (x0 + w + 6) as i16, y: 74, fg: pal(5), s: sx.as_ptr().cast() },
            Item { f: mod_tiny, x: (x0 + w + 7) as i16, y: 60, fg: pal(5), s: if c.hour < 12 { z!("AM") } else { z!("PM") } },
        ];
        gfx_text_panel(0, 56, SAFE_W, 44, pal(0), it.as_ptr(), if c.time_known != 0 { if c.hours24 != 0 { 2 } else { 3 } } else { 1 });
        // the second line etc. use their own buffer, so the one the panel just drew from is left as it is
        let mut ub = [0u8; 80];
        let u = ub.as_mut_ptr();
        let uc = u.cast::<c_char>();
        if c.time_known != 0 {
            let wd: [*const c_char; 7] = [z!("Sat"), z!("Sun"), z!("Mon"), z!("Tue"), z!("Wed"), z!("Thu"), z!("Fri")];
            let mut p;
            if c.lt_day != 0 {
                p = ps(u, wd[c.wd as usize]);
                p.write(b' ');
                p = pu(p.add(1), c.lt_day as u32);
                p.write(b' ');
                p = ps(p.add(1), MON[((c.lt_month + 11) % 12) as usize]);
                p = ps(p, z!(" 20"));
                p = pud(p, c.lt_year as u32, 2);
                p = ps(p, z!("  "));
            } else {
                p = ps(u, z!("No date yet  "));
            }
            ps(p, c.tz.as_ptr().cast());
            line_c(mod_small, 100, 21, 102, uc, pal(5));
            p = ps(u, z!("UTC "));
            p = pud(p, c.utc_h as u32, 2);
            p.write(b':');
            p = pud(p.add(1), c.utc_m as u32, 2);
            p.write(b':');
            pud(p.add(1), c.utc_s as u32, 2).write(0);
            line_c(mod_small, 121, 20, 121, uc, pal(4));
            let src: [*const c_char; 6] = [z!(""), z!("From the GPS"), z!("From another station"), z!("Set by hand"), z!("From the radio's clock"), z!("From FM radio (RDS)")];
            p = ps(u, src[if c.src >= 0 && c.src < 6 { c.src as usize } else { 0 }]);
            let a = c.age_s;
            if c.src == 1 && a < 3 {
                p = ps(p, z!(", in step"));
            } else if a < 90 {
                p = ps(p, z!(", "));
                p = pu(p, a);
                p = ps(p, z!(" s ago"));
            } else if a < 5400 {
                p = ps(p, z!(", "));
                p = pu(p, a / 60);
                p = ps(p, z!(" min ago"));
            } else {
                p = ps(p, z!(", "));
                p = pu(p, a / 3600);
                p = ps(p, z!(" h ago"));
            }
            p.write(0);
            line_c(mod_tiny, 141, 15, 141, uc, if c.src == 1 && a < 3 { GREEN } else { ORANGE });
        } else {
            line_c(mod_small, 100, 21, 102, z!("No time yet"), pal(5));
            line_c(mod_tiny, 121, 20, 124, z!("It comes from the GPS,"), pal(5));
            line_c(mod_tiny, 141, 15, 141, z!("or press Down to type it"), pal(5));
        }
        if full {
            gfx_round(CARD_X, 162, CARD_W, 90, 14, pal(1), pal(0));
            gfx_text(mod_small, 16, 168, if c.tm_mode != 0 { z!("TIMER") } else { z!("STOPWATCH") }, pal(5), pal(1));
            gfx_text_c(mod_tiny, SAFE_W / 2, 260, if c.tm_mode != 0 { z!("0-9: minutes  OK: start/stop  *: clear") } else { z!("OK: start / stop   *: reset   #: timer") }, pal(5), pal(0));
            gfx_text_c(mod_tiny, SAFE_W / 2, 278, if c.tm_mode != 0 { z!("#: stopwatch   Down: set the time") } else { z!("Down: set the time by hand") }, pal(5), pal(0));
            gfx_text_c(mod_tiny, SAFE_W / 2, 294, z!("Up: the radio's clock from the GPS"), pal(5), pal(0));
        }
        let mut vb = [0u8; 24];
        let v = vb.as_mut_ptr();
        let col;
        if c.tm_mode != 0 {
            let s = if c.tm_run != 0 || c.tm_ms != 0 { (c.tm_ms + 999) / 1000 } else { c.tm_set * 60 };
            let p = pud(v, s / 60, 2);
            p.write(b':');
            pud(p.add(1), s % 60, 2);
            col = if c.tm_alarm != 0 { RED } else if c.tm_run != 0 { GREEN } else { pal(4) };
        } else {
            let s = c.sw_ms / 1000;
            let mut p = pud(v, s / 60, 2);
            p.write(b':');
            p = pud(p.add(1), s % 60, 2);
            p.write(b'.');
            pud(p.add(1), (c.sw_ms % 1000) / 100, 1);
            col = if c.sw_run != 0 { GREEN } else { pal(4) };
        }
        let sw = Item { f: mod_freq, x: 16, y: 190, fg: col, s: v.cast() };
        gfx_text_panel(16, 190, 190, 46, pal(1), &sw, 1);
    }
}
extern "C" fn draw(full: c_int) {
    unsafe { part(full != 0) }
}
extern "C" fn key(k: c_int) {
    unsafe {
        let mut c: Ck = core::mem::zeroed();
        mod_ck_get(&raw mut c);
        if c.confirm != 0 {
            // the radio's clock page: OK sets it from the GPS, Back leaves
            let mut tst: *const c_char = core::ptr::null();
            mod_ck_rtc_key(k, &raw mut tst);
            part(true);
            if k == K_OK && !tst.is_null() {
                ui_toast(tst);
            }
            return;
        }
        if *(&raw const CK_SET) != 0 {
            // the time typed
            let n = *(&raw const CK_N);
            if k >= K_0 && k <= K_9 && n < 10 {
                (*(&raw mut CK_DIG))[n] = b'0' + (k - K_0) as u8;
                *(&raw mut CK_N) = n + 1;
            } else if k == K_STAR && n != 0 {
                *(&raw mut CK_N) = n - 1;
            } else if k == K_UP || k == K_DOWN {
                *(&raw mut CK_SET) = 0;
                part(true);
                return;
            } else if k == K_OK {
                if mod_ck_set_apply((&raw const CK_DIG).cast::<u8>(), n as c_int) != 0 {
                    *(&raw mut CK_SET) = 0;
                    part(true);
                    ui_toast(z!("Time set"));
                    return;
                }
                ui_toast(if n == 4 || n == 10 { z!("Not a time or a date") } else { z!("Type 4 or 10 digits") });
            }
            part(false);
            return;
        }
        if k == K_UP {
            mod_ck_confirm(1);
            part(true);
            return;
        }
        if k == K_DOWN {
            *(&raw mut CK_SET) = 1;
            *(&raw mut CK_N) = 0;
            part(true);
            return;
        }
        part(mod_ck_key(k) != 0);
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
pub static clock_module: Module = Module {
    open: None,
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
