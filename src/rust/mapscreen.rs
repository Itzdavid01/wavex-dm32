// SPDX-License-Identifier: GPL-3.0-or-later
//! WaveX DM-32: the land map's screen (the MAP tile: the stations heard on a land map) in Rust: the drawing and the keys. It is a
//! module inside the APRS app, which keeps the stations, the frequency and the decoder (the MAP tile opens that app with this on
//! the screen). Where everything goes is worked out in landmap.h (landmap.rs, or its C twin). It is landmap_app.c's twin
//! (`make MAPSCREEN=c`); tests/mapscreen_test.sh draws both and compares the pictures. It opens on Puerto Rico, built in, with no
//! GPS fix and no station heard. North up. Up Dn zoom 1x 2x 4x 8x: at 1x the whole area, zoomed the view is centred on the chosen
//! station. No range slices in this file (they pull in core's panic functions, which the build leaves out). `unsafe` is only at the
//! border with C. A panic is one trap instruction (rust.mk).
#![no_std]

use core::ffi::{c_char, c_int};

const LM_Y0: c_int = 54; // landmap.h's (tests/mapscreen_test.sh compares them)
const LM_Y1: c_int = 256;
const LM_DOTS: usize = 16;
const LM_CROSS: usize = 48;
const LM_NOWHERE: i32 = 0x7FFF_FFFF;
const SAFE_W: c_int = 220;
const K_0: c_int = 1; // ui.h's keys
const K_OK: c_int = 13;
const K_UP: c_int = 15;
const K_DOWN: c_int = 16;
const K_P1: c_int = 17;
const K_P2: c_int = 18;

#[repr(C)]
#[derive(Clone, Copy)]
pub struct Station {
    lat: i32,
    lon: i32,
    name_w: i16,
}
#[repr(C)]
#[derive(Clone, Copy)]
pub struct Dot {
    x: i16,
    y: i16,
    name_x: i16,
    name_y: i16,
    dot: u8,
    name: u8,
}
#[repr(C)]
#[derive(Clone, Copy)]
pub struct Span {
    x0: i16,
    x1: i16,
}
/// mod.h's mod_stn_t
#[repr(C)]
pub struct Stn {
    call: [u8; 8],
    full: [u8; 10],
    lat: i32,
    lon: i32,
    emerg: c_int,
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
        pub fn mod_title(s: *const c_char);
        pub fn mod_map_open();
        pub fn mod_map_name() -> *const c_char;
        pub fn mod_nstations() -> c_int;
        pub fn mod_station_info(i: c_int, s: *mut Stn);
        pub fn mod_you(lat: *mut i32, lon: *mut i32) -> c_int;
        pub fn mod_gps_fix() -> c_int;
        pub fn mod_station() -> c_int;
        pub fn mod_station_choose(i: c_int);
        pub fn mod_station_card();
        pub fn mod_station_list();
        pub fn mod_units() -> c_int;
        pub fn mod_unit(u: c_int) -> *const c_char;
        pub fn mod_put_dist(p: *mut c_char, lat: i32, lon: i32) -> *mut c_char;
        pub fn mod_put_s(p: *mut c_char, s: *const c_char) -> *mut c_char;
        pub fn mod_put_u(p: *mut c_char, v: u32, digits: c_int, pad: c_char) -> *mut c_char;
        pub fn mod_circle(x: c_int, y: c_int, d: c_int, c: u16);
        pub fn mod_line(x0: c_int, y0: c_int, x1: c_int, y1: c_int, w: c_int, c: u16);
        pub fn gfx_fill(x: c_int, y: c_int, w: c_int, h: c_int, c: u16);
        pub fn gfx_text(f: *const Font, x: c_int, y: c_int, s: *const c_char, fg: u16, bg: u16) -> c_int;
        pub fn gfx_text_c(f: *const Font, cx: c_int, y: c_int, s: *const c_char, fg: u16, bg: u16) -> c_int;
        pub fn gfx_text_w(f: *const Font, s: *const c_char) -> c_int;
        pub fn lm_zoom(step: c_int) -> c_int;
        pub fn lm_times() -> c_int;
        pub fn lm_inside(lat: i32, lon: i32) -> c_int;
        pub fn lm_first(s: *const Station, n: c_int, from: c_int) -> c_int;
        pub fn lm_next(s: *const Station, n: c_int, from: c_int, back: c_int) -> c_int;
        pub fn lm_view(s: *const Station, n: c_int, chosen: c_int);
        pub fn lm_row(y: c_int, span: *mut Span) -> c_int;
        pub fn lm_you(lat: i32, lon: i32, x: *mut c_int, y: *mut c_int) -> c_int;
        pub fn lm_stations(s: *const Station, n: c_int, chosen: c_int, out: *mut Dot) -> c_int;
        pub fn lm_scale(units: c_int, px: *mut c_int) -> c_int;
    }
}
use sys::*;

const LAND: u16 = rgb(46, 82, 58);
const GREEN: u16 = rgb(48, 209, 88);
const ORANGE: u16 = rgb(255, 159, 10);
const RED: u16 = rgb(255, 69, 58);
const CYAN: u16 = rgb(46, 183, 255);
const fn rgb(r: u16, g: u16, b: u16) -> u16 {
    ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3)
}
macro_rules! z {
    ($s:expr) => {
        concat!($s, "\0").as_ptr().cast::<c_char>()
    };
}

const NO_STN: Stn = Stn { call: [0; 8], full: [0; 10], lat: 0, lon: 0, emerg: 0 };
const NO_ST: Station = Station { lat: 0, lon: 0, name_w: 0 };

fn name_of(i: c_int) -> ([u8; 8], Stn) {
    let mut s = NO_STN;
    unsafe { mod_station_info(i, &mut s) };
    (s.call, s)
}
fn list(s: &mut [Station; LM_DOTS]) -> c_int {
    let mut n = unsafe { mod_nstations() };
    if n > LM_DOTS as c_int {
        n = LM_DOTS as c_int;
    }
    let mut i = 0;
    while i < n {
        let (call, st) = name_of(i);
        let w = unsafe { gfx_text_w(mod_tiny, call.as_ptr().cast()) };
        s[i as usize] = Station { lat: st.lat, lon: st.lon, name_w: w as i16 };
        i += 1;
    }
    n
}

extern "C" fn open() {
    // the first station on the area is the chosen one
    let mut s = [NO_ST; LM_DOTS];
    let n = list(&mut s);
    unsafe {
        mod_map_open();
        if n != 0 {
            mod_station_choose(lm_first(s.as_ptr(), n, mod_station()));
        }
    }
}
extern "C" fn draw(_full: c_int) {
    let pal = unsafe { gfx_pal };
    let (bg, text, dim) = (pal[0], pal[4], pal[5]);
    let mut s = [NO_ST; LM_DOTS];
    let mut d = [Dot { x: 0, y: 0, name_x: 0, name_y: 0, dot: 0, name: 0 }; LM_DOTS];
    let mut land = [Span { x0: 0, x1: 0 }; LM_CROSS / 2];
    let n = list(&mut s);
    let mut t = [0u8; 80];
    let tp: *mut c_char = t.as_mut_ptr().cast();
    unsafe {
        let sel = mod_station();
        mod_title(mod_map_name());
        gfx_fill(0, 52, SAFE_W, 268, bg);
        lm_view(s.as_ptr(), n, sel);
        let mut y = LM_Y0;
        while y < LM_Y1 {
            let m = lm_row(y, land.as_mut_ptr());
            let mut k = 0;
            while k < m as usize {
                gfx_fill(land[k].x0 as c_int, y, (land[k].x1 - land[k].x0) as c_int, 1, LAND);
                k += 1;
            }
            y += 1;
        }
        let (mut x, mut yy) = (0 as c_int, 0 as c_int);
        let (mut la, mut lo) = (0i32, 0i32);
        if mod_you(&mut la, &mut lo) != 0 && lm_you(la, lo, &mut x, &mut yy) != 0 {
            mod_circle(x, yy, 7, CYAN);
        }
        let heard = lm_stations(s.as_ptr(), n, sel, d.as_mut_ptr());
        let mut i = 0;
        while i < n {
            let iu = i as usize;
            if d[iu].name != 0 {
                let (call, _) = name_of(i);
                gfx_text(mod_tiny, d[iu].name_x as c_int, d[iu].name_y as c_int, call.as_ptr().cast(), if i == sel { text } else { dim }, bg);
            }
            i += 1;
        }
        // the dots over the names, the chosen one on top
        i = 0;
        while i < n {
            let iu = i as usize;
            if d[iu].dot != 0 && i != sel {
                let (_, st) = name_of(i);
                mod_circle(d[iu].x as c_int, d[iu].y as c_int, 6, if st.emerg != 0 { RED } else { GREEN });
            }
            i += 1;
        }
        if sel < n && d[sel as usize].dot != 0 {
            let (_, st) = name_of(sel);
            mod_circle(d[sel as usize].x as c_int, d[sel as usize].y as c_int, 8, if st.emerg != 0 { RED } else { ORANGE });
        }
        let u = mod_units();
        let v = lm_scale(u, &mut x);
        mod_line(6, LM_Y1 - 4, 6 + x, LM_Y1 - 4, 2, text);
        let p = mod_put_u(tp, v as u32, 1, b' ' as c_char);
        mod_put_s(p, mod_unit(u));
        gfx_text(mod_tiny, 6 + x + 5, LM_Y1 - 11, tp, dim, bg);
        let p = mod_put_u(tp, lm_times() as u32, 1, b' ' as c_char);
        mod_put_s(p, z!("x"));
        gfx_text(mod_tiny, SAFE_W - 6 - gfx_text_w(mod_tiny, tp), LM_Y1 - 11, tp, dim, bg);
        if sel < n && s[sel as usize].lat != LM_NOWHERE {
            // what is chosen, and the keys
            let (_, st) = name_of(sel);
            let mut p = mod_put_s(tp, st.full.as_ptr().cast());
            if lm_inside(s[sel as usize].lat, s[sel as usize].lon) == 0 {
                mod_put_s(p, z!("  (outside this map)"));
            } else if mod_gps_fix() != 0 {
                p = mod_put_s(p, z!("  "));
                mod_put_dist(p, s[sel as usize].lat, s[sel as usize].lon);
            }
            gfx_text_c(mod_small, SAFE_W / 2, 262, tp, if st.emerg != 0 { RED } else { text }, bg);
        } else {
            gfx_text_c(mod_small, SAFE_W / 2, 262, if heard != 0 { z!("No station chosen") } else { z!("No positions heard yet") }, dim, bg);
        }
        gfx_text_c(mod_tiny, SAFE_W / 2, 281, z!("P1 P2: station   Up Dn: zoom"), dim, bg);
        gfx_text_c(mod_tiny, SAFE_W / 2, 296, z!("OK: details   0: list   Back: exit"), dim, bg);
    }
}
extern "C" fn key(k: c_int) {
    let mut s = [NO_ST; LM_DOTS];
    let n = list(&mut s);
    unsafe {
        if k == K_UP || k == K_DOWN {
            if lm_zoom(if k == K_UP { 1 } else { -1 }) != 0 {
                draw(1);
            }
        } else if (k == K_P1 || k == K_P2) && n != 0 {
            mod_station_choose(lm_next(s.as_ptr(), n, mod_station(), (k == K_P1) as c_int));
            draw(1);
        } else if k == K_OK && mod_station() < n {
            mod_station_card();
        } else if k == K_0 {
            mod_station_list();
        }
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
pub static landmap_module: Module = Module {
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
