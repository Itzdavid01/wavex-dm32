// SPDX-License-Identifier: GPL-3.0-or-later
//! WaveX DM-32: Waypoints (Tools > Waypoints) as a whole app in Rust, its screens included (1.7, GitHub #167): up to 20 named places
//! (waypts.h), saved where you are, typed in, or from the PC. The list says how far and which way each is; OK opens one: the rose
//! points at it, with the distance, the bearing, where you are and when you are there; # GO TO (with turn and time left). The rose
//! itself (its trigonometry: the Rust build has no float) is the firmware's: mod_wp_rose. It is waypts_app.c's twin (`make WAYPTS=c`);
//! tests/waypts_test.sh draws both and compares the pictures. No range slices in this file (they pull in core's panic functions,
//! which the build leaves out). `unsafe` is only at the border with C. A panic is one trap instruction (rust.mk).
#![no_std]

use core::ffi::{c_char, c_int};

const CARD_X: c_int = 4;
const CARD_W: c_int = 212;
const SAFE_W: c_int = 220;
const WP_MAX: c_int = 20; // waypts.h's
const WP_NAME: usize = 12;
const K_0: c_int = 1; // ui.h's keys (tests/waypts_test.sh compares them)
const K_9: c_int = 10;
const K_STAR: c_int = 11;
const K_HASH: c_int = 12;
const K_OK: c_int = 13;
const K_UP: c_int = 15;
const K_DOWN: c_int = 16;
const K_P1: c_int = 17;
const K_P2: c_int = 18;

#[repr(C)]
#[derive(Clone, Copy)]
pub struct Waypt {
    lat: i32,
    lon: i32,
    name: [u8; WP_NAME + 1],
    flags: u8,
}
#[repr(C)]
pub struct Gps {
    fix: c_int,
    lat_e5: i32,
    lon_e5: i32,
    avg_n: c_int,
    course: c_int,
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
        pub static mod_big: *const Font;
        pub fn mod_title(s: *const c_char);
        pub fn mod_clear(c: u16);
        pub fn mod_app_open(m: *const super::Module) -> c_int;
        pub fn mod_toast_on() -> c_int;
        pub fn mod_units() -> c_int;
        pub fn ui_toast(s: *const c_char);
        pub fn mod_put_s(p: *mut c_char, s: *const c_char) -> *mut c_char;
        pub fn mod_put_u(p: *mut c_char, v: u32, digits: c_int, pad: c_char) -> *mut c_char;
        pub fn mod_put_dist10(p: *mut c_char, tenths: u32) -> *mut c_char;
        pub fn mod_put_coord(p: *mut c_char, e5: i32, lon: c_int) -> *mut c_char;
        pub fn mod_gps(g: *mut Gps);
        pub fn mod_gps_best(la: *mut i32, lo: *mut i32) -> c_int;
        pub fn mod_metres_to(la: i32, lo: i32) -> u32;
        pub fn mod_bearing_to(la: i32, lo: i32) -> c_int;
        pub fn mod_multitap(s: *mut c_char, max: c_int, k: c_int);
        pub fn mod_tap_reset();
        pub fn mod_nav_goto(kind: c_int, name: *const c_char, la: i32, lo: i32);
        pub fn mod_wp_rose(cx: c_int, cy: c_int, r: c_int, fix: c_int, there: c_int, b: c_int, course: c_int);
        pub fn mod_list_set(n: c_int, sel: c_int, f: extern "C" fn(c_int, *mut c_char, *mut c_char));
        pub fn mod_list_refresh(n: c_int, f: extern "C" fn(c_int, *mut c_char, *mut c_char));
        pub fn mod_list_draw(title: *const c_char, hint: *const c_char);
        pub fn mod_list_rows();
        pub fn mod_list_key(k: c_int) -> c_int;
        pub fn mod_list_hint(h: *const c_char);
        pub fn mod_list_sel() -> c_int;
        pub fn waypts_count() -> c_int;
        pub fn waypts_get(i: c_int) -> *const Waypt;
        pub fn waypts_add(w: *const Waypt) -> c_int;
        pub fn waypts_set(i: c_int, w: *const Waypt) -> c_int;
        pub fn waypts_del(i: c_int) -> c_int;
        pub fn waypts_valid(lat: i32, lon: i32) -> c_int;
        pub fn gfx_round(x: c_int, y: c_int, w: c_int, h: c_int, r: c_int, c: u16, bg: u16);
        pub fn gfx_text_c(f: *const Font, cx: c_int, y: c_int, s: *const c_char, fg: u16, bg: u16) -> c_int;
        pub fn gfx_text_w(f: *const Font, s: *const c_char) -> c_int;
        pub fn gfx_text_box(f: *const Font, x: c_int, y: c_int, w: c_int, h: c_int, tx: c_int, ty: c_int, s: *const c_char, fg: u16, bg: u16);
    }
}
use sys::*;

const GREEN: u16 = rgb(48, 209, 88);
const fn rgb(r: u16, g: u16, b: u16) -> u16 {
    ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3)
}
macro_rules! z {
    ($s:expr) => {
        concat!($s, "\0").as_ptr().cast::<c_char>()
    };
}

fn len(s: &[u8]) -> usize {
    let mut n = 0;
    while n < s.len() && s[n] != 0 {
        n += 1;
    }
    n
}
fn dir16(b: c_int) -> *const c_char {
    const N: [&str; 16] = ["N\0", "NNE\0", "NE\0", "ENE\0", "E\0", "ESE\0", "SE\0", "SSE\0", "S\0", "SSW\0", "SW\0", "WSW\0", "W\0", "WNW\0", "NW\0", "NNW\0"];
    N[(((b * 10 + 112) / 225) % 16) as usize].as_ptr().cast()
}
/// metres (feet) when close, else tenths of a mile in the units set
fn put_dist_m(p: *mut c_char, m: u32) -> *mut c_char {
    unsafe {
        let u = mod_units();
        if u != 2 && m < 1000 {
            let p = mod_put_u(p, m, 1, b' ' as c_char);
            return mod_put_s(p, z!(" m"));
        }
        if u == 2 && m < 300 {
            let p = mod_put_u(p, m * 328 / 100, 1, b' ' as c_char);
            return mod_put_s(p, z!(" ft"));
        }
        mod_put_dist10(p, (m + 50) / 100)
    }
}
fn ink_ptr(s: &mut [u8; 80]) -> *mut c_char {
    s.as_mut_ptr().cast()
}

/// the strings the C functions copy a name or text into: nothing but zeros to start with
const NOWPT: Waypt = Waypt { lat: 0, lon: 0, name: [0; WP_NAME + 1], flags: 0 };

struct Wp {
    i: c_int,       // the point open (its index in waypts.c)
    v: u8,          // 0 the list, 1 a point, 2 typing a position (latitude, then longitude), 3 typing a name
    field: u8,      // typing: 0 latitude, 1 longitude
    buf: [u8; 14],
    neg: bool,
    lat: i32,
    del_ms: u32,    // '*' (delete) and OK (move here) want a second press within 3 s
    move_ms: u32,
    key: u32,
    there: bool,
    acc: u32,
}

extern "C" fn row(i: c_int, a: *mut c_char, b: *mut c_char) {
    let mut g = Gps { fix: 0, lat_e5: 0, lon_e5: 0, avg_n: 0, course: -1 };
    unsafe {
        mod_gps(&mut g);
        if i == 0 {
            mod_put_s(a, z!("Save where you are"));
            mod_put_s(b, if g.fix != 0 { z!("+") } else { z!("") });
            return;
        }
        if i == 1 {
            mod_put_s(a, z!("Type a position"));
            mod_put_s(b, z!(">"));
            return;
        }
        let w = waypts_get(i - 2);
        if w.is_null() {
            *a = 0;
            *b = 0;
            return;
        }
        mod_put_s(a, (*w).name.as_ptr().cast());
        if g.fix != 0 {
            let m = mod_metres_to((*w).lat, (*w).lon);
            let mut p = put_dist_m(b, m);
            if m >= 30 {
                p = mod_put_s(p, z!(" "));
                mod_put_s(p, dir16(mod_bearing_to((*w).lat, (*w).lon)));
            }
        } else {
            mod_put_s(b, z!(">"));
        }
    }
}

fn hint(wp: &Wp) -> *const c_char {
    unsafe {
        if wp.del_ms != 0 {
            return z!("* again: delete this waypoint");
        }
        let sel = mod_list_sel();
        if sel >= 2 {
            return z!("OK: open   #: GO TO   *: delete   0: rename");
        }
        if waypts_count() >= WP_MAX {
            return z!("20 waypoints: delete one to add");
        }
        let mut g = Gps { fix: 0, lat_e5: 0, lon_e5: 0, avg_n: 0, course: -1 };
        mod_gps(&mut g);
        if sel == 0 && g.fix == 0 { z!("Needs a GPS fix (outside)") } else { z!("OK: add one") }
    }
}

impl Wp {
    const fn new() -> Wp {
        Wp { i: 0, v: 0, field: 0, buf: [0; 14], neg: false, lat: 0, del_ms: 0, move_ms: 0, key: 0xFFFF_FFFF, there: false, acc: 0 }
    }
    fn list(&self, sel: c_int) {
        unsafe {
            mod_list_set(2 + waypts_count(), sel, row);
            mod_list_draw(z!("Waypoints"), hint(self));
        }
    }
    /// typing a position or a name
    fn card(&self, title: *const c_char, big: *const c_char, help: *const c_char, keys: *const c_char) {
        let pal = unsafe { gfx_pal };
        let (bg, card, text, dim) = (pal[0], pal[1], pal[4], pal[5]);
        unsafe {
            mod_title(title);
            gfx_round(CARD_X, 80, CARD_W, 60, 14, card, bg);
            gfx_text_c(if gfx_text_w(mod_big, big) <= CARD_W - 16 { mod_big } else { mod_med }, SAFE_W / 2, 94, big, text, card);
            gfx_text_c(mod_small, SAFE_W / 2, 160, help, dim, bg);
            gfx_text_c(mod_small, SAFE_W / 2, 184, keys, dim, bg);
        }
    }
    fn draw(&mut self, full: bool) {
        let pal = unsafe { gfx_pal };
        let (bg, card, text, dim) = (pal[0], pal[1], pal[4], pal[5]);
        let mut tb = [0u8; 80];
        let t = ink_ptr(&mut tb);
        unsafe {
            if self.v == 0 {
                if full {
                    mod_list_refresh(2 + waypts_count(), row);
                    mod_list_draw(z!("Waypoints"), hint(self));
                } else {
                    mod_list_rows();
                }
                return;
            }
            if self.v == 2 {
                let mut p = t;
                if self.neg {
                    *p = b'-' as c_char;
                    p = p.add(1);
                }
                let p = mod_put_s(p, self.buf.as_ptr().cast());
                mod_put_s(p, z!("_"));
                mod_clear(bg);
                let f = self.field != 0;
                self.card(
                    if f { z!("Longitude") } else { z!("Latitude") },
                    t,
                    if f { z!("Degrees, -180 to 180") } else { z!("Degrees, -90 to 90") },
                    if f { z!("*: decimal point   #: E / W") } else { z!("*: decimal point   #: N / S") },
                );
                gfx_text_c(mod_small, SAFE_W / 2, 208, if f { z!("OK: save   Back: delete") } else { z!("OK: next   Back: delete") }, dim, bg);
                return;
            }
            if self.v == 3 {
                let p = mod_put_s(t, self.buf.as_ptr().cast());
                mod_put_s(p, z!("_"));
                mod_clear(bg);
                self.card(z!("Name"), t, z!("0-9: letters (12 at most)"), z!("Back: delete    OK: save"));
                return;
            }
            let w = waypts_get(self.i);
            if w.is_null() {
                self.v = 0;
                self.draw(true);
                return;
            }
            let (cx, cy, r) = (SAFE_W / 2, 162, 50);
            let mut g = Gps { fix: 0, lat_e5: 0, lon_e5: 0, avg_n: 0, course: -1 };
            mod_gps(&mut g);
            let fix = g.fix != 0;
            let (la, lo) = ((*w).lat, (*w).lon);
            let m = if fix { mod_metres_to(la, lo) } else { 0 };
            let there = fix && m < 30;
            let b = if fix && !there { mod_bearing_to(la, lo) } else { -1 };
            let course = g.course; // moving: your course as a thin line
            let key = (self.i as u32) | (fix as u32) << 5 | (there as u32) << 6 | ((b + 1) as u32) << 7 | ((course + 1) as u32) << 16;
            if full {
                mod_clear(bg);
                mod_title((*w).name.as_ptr().cast());
                gfx_round(CARD_X, 50, CARD_W, 212, 14, card, bg);
                gfx_text_c(mod_tiny, SAFE_W / 2, 270, z!("P1 P2: other   #: GO TO   0: rename"), dim, bg);
                gfx_text_c(mod_tiny, SAFE_W / 2, 286, z!("OK twice: move it here   * twice: delete"), dim, bg);
                self.key = 0xFFFF_FFFF;
                let p = mod_put_coord(t, la, 0);
                let p = mod_put_s(p, z!("  "));
                mod_put_coord(p, lo, 1);
                gfx_text_box(mod_tiny, CARD_X + 4, 60, CARD_W - 8, 16, (CARD_W - 8 - gfx_text_w(mod_tiny, t)) / 2, 1, t, dim, card);
            }
            if key != self.key {
                // the rose: north up, the arrow points at the waypoint
                mod_wp_rose(cx, cy, r, fix as c_int, there as c_int, b, course);
                self.key = key;
            }
            // the figures, in panels (no flicker when they change)
            if !fix {
                mod_put_s(t, z!("Waiting for the GPS"));
            } else {
                let mut p = put_dist_m(t, m);
                if b >= 0 {
                    p = mod_put_s(p, z!("   "));
                    p = mod_put_u(p, b as u32, 1, b' ' as c_char);
                    p = mod_put_s(p, z!(" deg "));
                    mod_put_s(p, dir16(b));
                }
            }
            let f = if fix { mod_med } else { mod_small };
            gfx_text_box(f, CARD_X + 4, 216, CARD_W - 8, 24, (CARD_W - 8 - gfx_text_w(f, t)) / 2, if fix { 0 } else { 4 }, t, if fix { text } else { dim }, card);
            let mut c2 = dim;
            if there {
                mod_put_s(t, if mod_units() == 2 { z!("You are there (within 100 ft)") } else { z!("You are there (within 30 m)") });
                c2 = GREEN;
            } else if fix {
                let p = mod_put_s(t, z!("You "));
                let p = mod_put_coord(p, g.lat_e5, 0);
                let p = mod_put_s(p, z!(" "));
                mod_put_coord(p, g.lon_e5, 1);
            } else {
                mod_put_s(t, z!("Outside, with a view of the sky"));
            }
            gfx_text_box(mod_tiny, CARD_X + 4, 242, CARD_W - 8, 16, (CARD_W - 8 - gfx_text_w(mod_tiny, t)) / 2, 2, t, c2, card);
            if there && !self.there {
                ui_toast(z!("You have arrived"));
            }
            self.there = if fix && m < 60 { there || self.there } else { false }; // (again only after 60 m away)
        }
    }
    fn open_point(&mut self, i: c_int) {
        self.i = i;
        self.v = 1;
        self.del_ms = 0;
        self.move_ms = 0;
        self.there = false;
        self.draw(true);
    }
    fn type_start(&mut self) {
        self.v = 2;
        self.field = 0;
        self.buf[0] = 0;
        self.neg = false;
        self.draw(true);
    }
    /// "45.12345" to 1e-5 degree
    fn parse(&self, max: i32) -> Option<i32> {
        let (mut whole, mut frac, mut nf, mut dot, mut any) = (0i32, 0i32, 0, false, false);
        let mut i = 0;
        while i < self.buf.len() && self.buf[i] != 0 {
            let c = self.buf[i];
            i += 1;
            if c == b'.' {
                if dot {
                    return None;
                }
                dot = true;
                continue;
            }
            any = true;
            if !dot {
                whole = whole * 10 + (c as i32 - b'0' as i32);
                if whole > 180 {
                    return None;
                }
            } else if nf < 5 {
                frac = frac * 10 + (c as i32 - b'0' as i32);
                nf += 1;
            }
        }
        while nf < 5 {
            frac *= 10;
            nf += 1;
        }
        let v = whole * 100000 + frac;
        if any && v <= max { Some(if self.neg { -v } else { v }) } else { None }
    }
    /// "Point N" as a new waypoint's name
    fn new_name(w: &mut Waypt) {
        unsafe {
            let p = mod_put_s(w.name.as_mut_ptr().cast(), z!("Point "));
            mod_put_u(p, waypts_count() as u32 + 1, 1, b' ' as c_char);
        }
    }
    fn key(&mut self, k: c_int) {
        let dig = if k >= K_0 && k <= K_9 { k - K_0 } else { -1 };
        unsafe {
            if self.v == 2 {
                // typing a position
                let n = len(&self.buf);
                if dig >= 0 && n < 9 {
                    self.buf[n] = b'0' + dig as u8;
                    self.buf[n + 1] = 0;
                } else if k == K_STAR && n < 9 {
                    let mut dot = false;
                    let mut i = 0;
                    while i < n {
                        dot |= self.buf[i] == b'.';
                        i += 1;
                    }
                    if !dot {
                        self.buf[n] = b'.';
                        self.buf[n + 1] = 0;
                    }
                } else if k == K_HASH {
                    self.neg = !self.neg;
                } else if k == K_OK {
                    let max = if self.field != 0 { 18000000 } else { 9000000 };
                    let v = match self.parse(max) {
                        Some(v) => v,
                        None => {
                            ui_toast(if self.field != 0 { z!("Longitude: -180 to 180") } else { z!("Latitude: -90 to 90") });
                            return;
                        }
                    };
                    if self.field == 0 {
                        self.lat = v;
                        self.field = 1;
                        self.buf[0] = 0;
                        self.neg = false;
                    } else {
                        let mut w = NOWPT;
                        w.lat = self.lat;
                        w.lon = v;
                        if waypts_valid(w.lat, w.lon) == 0 {
                            ui_toast(z!("Not a position"));
                            return;
                        }
                        Wp::new_name(&mut w);
                        let i = waypts_add(&w);
                        if i < 0 {
                            ui_toast(if waypts_count() >= WP_MAX { z!("20 waypoints: delete one first") } else { z!("Not saved: flash busy") });
                            return;
                        }
                        self.i = i;
                        self.v = 3;
                        let mut j = 0;
                        while j < 14 {
                            self.buf[j] = if j < WP_NAME + 1 { w.name[j] } else { 0 };
                            j += 1;
                        }
                        mod_tap_reset(); // then its name
                        self.draw(true);
                        ui_toast(z!("Saved: now its name"));
                        return;
                    }
                } else {
                    return;
                }
                self.draw(true);
                return;
            }
            if self.v == 3 {
                // typing a name
                if dig >= 0 {
                    mod_multitap(self.buf.as_mut_ptr().cast(), WP_NAME as c_int, k);
                    self.draw(true);
                    return;
                }
                if k == K_OK {
                    let o = waypts_get(self.i);
                    if o.is_null() {
                        self.v = 0;
                        self.draw(true);
                        return;
                    }
                    let mut w = *o;
                    let mut n = 0;
                    while self.buf[n] == b' ' {
                        n += 1;
                    }
                    if self.buf[n] == 0 {
                        ui_toast(z!("Type a name"));
                        return;
                    }
                    let mut j = 0;
                    while j < WP_NAME + 1 {
                        w.name[j] = 0;
                        j += 1;
                    }
                    j = 0;
                    while j < WP_NAME && self.buf[n + j] != 0 {
                        w.name[j] = self.buf[n + j];
                        j += 1;
                    }
                    if waypts_set(self.i, &w) == 0 {
                        ui_toast(z!("Not saved: flash busy"));
                        return;
                    }
                    self.open_point(self.i);
                    ui_toast(z!("Saved"));
                }
                return;
            }
            let mut g = Gps { fix: 0, lat_e5: 0, lon_e5: 0, avg_n: 0, course: -1 };
            if self.v == 1 {
                // a point
                let w = waypts_get(self.i);
                if w.is_null() {
                    self.v = 0;
                    self.draw(true);
                    return;
                }
                if k != K_STAR {
                    self.del_ms = 0;
                }
                if k != K_OK {
                    self.move_ms = 0;
                }
                if k == K_P1 || k == K_P2 || k == K_UP || k == K_DOWN {
                    let n = waypts_count();
                    self.open_point((self.i + if k == K_P2 || k == K_DOWN { 1 } else { n - 1 }) % n);
                    return;
                }
                if k == K_HASH {
                    mod_nav_goto(2, (*w).name.as_ptr().cast(), (*w).lat, (*w).lon);
                    return;
                }
                if k == K_0 {
                    let mut j = 0;
                    while j < 14 {
                        self.buf[j] = if j < WP_NAME + 1 { (*w).name[j] } else { 0 };
                        j += 1;
                    }
                    mod_tap_reset();
                    self.v = 3;
                    self.draw(true);
                    return;
                }
                if k == K_STAR {
                    if self.del_ms == 0 {
                        self.del_ms = 1;
                        ui_toast(z!("* again: delete it"));
                        return;
                    }
                    self.del_ms = 0;
                    if waypts_del(self.i) == 0 {
                        ui_toast(z!("Not saved: flash busy"));
                        return;
                    }
                    self.v = 0;
                    self.list(if self.i + 2 < 2 + waypts_count() { self.i + 2 } else { 1 + waypts_count() });
                    ui_toast(z!("Deleted"));
                    return;
                }
                if k == K_OK {
                    mod_gps(&mut g);
                    if g.fix == 0 {
                        ui_toast(z!("No GPS fix yet"));
                        return;
                    }
                    if self.move_ms == 0 {
                        self.move_ms = 1;
                        ui_toast(z!("OK again: move it to where you are"));
                        return;
                    }
                    self.move_ms = 0;
                    let mut m = *w;
                    mod_gps_best(&mut m.lat, &mut m.lon);
                    if waypts_set(self.i, &m) == 0 {
                        ui_toast(z!("Not saved: flash busy"));
                        return;
                    }
                    self.open_point(self.i);
                    ui_toast(if g.avg_n >= 10 { z!("Moved here (averaged)") } else { z!("Moved here") });
                }
                return;
            }
            // the list
            if mod_list_key(k) != 0 {
                self.del_ms = 0;
                mod_list_hint(hint(self));
                return;
            }
            if k != K_STAR {
                let was = self.del_ms != 0;
                self.del_ms = 0;
                if was {
                    mod_list_hint(hint(self));
                }
            }
            let sel = mod_list_sel();
            let pi = sel - 2;
            if k == K_OK {
                if sel == 0 {
                    mod_gps(&mut g);
                    if g.fix == 0 {
                        ui_toast(z!("No GPS fix yet"));
                        return;
                    }
                    let mut w = NOWPT;
                    mod_gps_best(&mut w.lat, &mut w.lon);
                    Wp::new_name(&mut w);
                    let i = waypts_add(&w);
                    if i < 0 {
                        ui_toast(if waypts_count() >= WP_MAX { z!("20 waypoints: delete one first") } else { z!("Not saved: flash busy") });
                        return;
                    }
                    self.list(i + 2);
                    ui_toast(if g.avg_n >= 10 { z!("Saved here (averaged)   0: name it") } else { z!("Saved here   0: name it") });
                    return;
                }
                if sel == 1 {
                    if waypts_count() >= WP_MAX {
                        ui_toast(z!("20 waypoints: delete one first"));
                        return;
                    }
                    self.type_start();
                    return;
                }
                self.open_point(pi);
                return;
            }
            if pi < 0 || waypts_get(pi).is_null() {
                return;
            }
            if k == K_HASH {
                let w = waypts_get(pi);
                mod_nav_goto(2, (*w).name.as_ptr().cast(), (*w).lat, (*w).lon);
                return;
            }
            if k == K_0 {
                self.i = pi;
                let w = waypts_get(pi);
                let mut j = 0;
                while j < 14 {
                    self.buf[j] = if j < WP_NAME + 1 { (*w).name[j] } else { 0 };
                    j += 1;
                }
                mod_tap_reset();
                self.v = 3;
                self.draw(true);
                return;
            }
            if k == K_STAR {
                if self.del_ms == 0 {
                    self.del_ms = 1;
                    mod_list_hint(hint(self));
                    return;
                }
                self.del_ms = 0;
                if waypts_del(pi) == 0 {
                    ui_toast(z!("Not saved: flash busy"));
                    return;
                }
                let s = mod_list_sel();
                self.list(if s < 2 + waypts_count() { s } else { 1 + waypts_count() });
                ui_toast(z!("Deleted"));
            }
        }
    }
    /// Back inside the app: typing deletes, then out to the list
    fn back(&mut self) -> c_int {
        if self.v == 2 {
            let n = len(&self.buf);
            if n != 0 {
                self.buf[n - 1] = 0;
                self.draw(true);
                return 1;
            }
            if self.field != 0 {
                self.field = 0;
                self.draw(true);
                return 1;
            }
            self.v = 0;
            self.list(1);
            return 1;
        }
        if self.v == 3 {
            let n = len(&self.buf);
            if n != 0 {
                self.buf[n - 1] = 0;
                self.draw(true);
                return 1;
            }
            self.open_point(self.i);
            return 1;
        }
        if self.v == 1 {
            self.v = 0;
            self.list(self.i + 2);
            return 1;
        }
        0
    }
    /// the distances and the rose follow you
    fn tick(&mut self, ms: u32) {
        unsafe {
            if mod_app_open(&waypts_module) == 0 {
                return;
            }
            if self.del_ms != 0 {
                self.del_ms += ms;
                if self.del_ms > 3000 {
                    self.del_ms = 0;
                    if self.v == 0 {
                        mod_list_hint(hint(self));
                    }
                }
            }
            if self.move_ms != 0 {
                self.move_ms += ms;
                if self.move_ms > 3000 {
                    self.move_ms = 0;
                }
            }
            self.acc += ms;
            if self.acc < 2000 || mod_toast_on() != 0 {
                return;
            }
            self.acc = 0;
            let mut g = Gps { fix: 0, lat_e5: 0, lon_e5: 0, avg_n: 0, course: -1 };
            mod_gps(&mut g);
            if self.v == 0 && g.fix != 0 {
                mod_list_rows();
            } else if self.v == 1 {
                self.draw(false);
            }
        }
    }
}

struct Cell(core::cell::UnsafeCell<Wp>);
// SAFETY: the firmware's one thread (the main loop) is the only caller, and not from an interrupt
unsafe impl Sync for Cell {}
static STATE: Cell = Cell(core::cell::UnsafeCell::new(Wp::new()));

fn with<R>(f: impl FnOnce(&mut Wp) -> R) -> R {
    // SAFETY: see Cell
    unsafe { f(&mut *STATE.0.get()) }
}

extern "C" fn open() {
    with(|w| {
        w.v = 0;
        w.del_ms = 0;
        w.move_ms = 0;
        unsafe { mod_list_set(2 + waypts_count(), 0, row) }; // (open_app draws it)
    });
}
extern "C" fn draw(full: c_int) {
    with(|w| w.draw(full != 0));
}
extern "C" fn key(k: c_int) {
    with(|w| w.key(k));
}
extern "C" fn back() -> c_int {
    with(|w| w.back())
}
extern "C" fn tick(ms: u32) {
    with(|w| w.tick(ms));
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
pub static waypts_module: Module = Module {
    open: Some(open),
    draw: Some(draw),
    key: Some(key),
    back: Some(back),
    action: None,
    tick: Some(tick),
    key_raw: None,
    key_first: None,
    ptt: None,
    tx_begin: None,
    tx_end: None,
};
