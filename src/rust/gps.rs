// SPDX-License-Identifier: GPL-3.0-or-later
//! WaveX DM-32: GPS (Apps > GPS) as a whole app in Rust: a sky view of the satellites, their signals and the position.
//! APRS+ (Copyright (C) 2026 Manuel - EA7JRS): the satellites in the colour of their constellation, solid when they are part of the
//! fix; signal bars; 2D / 3D and HDOP; the last position with its age when the fix is lost; units (OK) and degrees or degrees and
//! minutes (#). The readings (mod_gv_get), the page and the keys that change settings are the firmware's; the second page (the compass
//! and GO TO) is still C (mod_nav_*). gps_app.c is its twin (`make GPS=c`); tests/gps_app_test.sh draws both and compares the pictures.
#![no_std]

use core::ffi::{c_char, c_int};

const SAFE_W: c_int = 220;
const CARD_X: c_int = 4;
const CARD_W: c_int = 212;
const K_UP: c_int = 15;
const K_DOWN: c_int = 16;
const K_P1: c_int = 17;
const K_P2: c_int = 18;

const fn rgb(r: u16, g: u16, b: u16) -> u16 {
    ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3)
}
const GREEN: u16 = rgb(48, 209, 88);
const ORANGE: u16 = rgb(255, 159, 10);
const RED: u16 = rgb(255, 69, 58);
const BLUE: u16 = rgb(10, 132, 255);
const GRAY: u16 = rgb(142, 142, 147);
const LGRAY: u16 = rgb(200, 200, 205);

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
pub struct Gv {
    gps_on: i32,
    fix: i32,
    mode: i32,
    quality: i32,
    used: i32,
    in_view: i32,
    nsat: i32,
    sentences: i32,
    had_fix: i32,
    have_time: i32,
    alt_ok: i32,
    hdg_conf: i32,
    good: i32,
    units: i32,
    dm: i32,
    avg_n: i32,
    error_m: i32,
    hdop10: i32,
    speed10: i32,
    hour: i32,
    minute: i32,
    second: i32,
    lat_e5: i32,
    lon_e5: i32,
    alt_dm: i32,
    hdg10: i32,
    age_s: u32,
    prn: [u8; 32],
    elev: [u8; 32],
    snr: [u8; 32],
    sys: [u8; 32],
    az: [u16; 32],
    loc: [u8; 12],
}
unsafe extern "C" {
    static gfx_pal: [u16; 9];
    static mod_tiny: *const Font;
    static mod_small: *const Font;
    fn mod_title(s: *const c_char);
    fn mod_put_s(p: *mut u8, s: *const c_char) -> *mut u8;
    fn mod_put_u(p: *mut u8, v: u32, digits: c_int, pad: c_char) -> *mut u8;
    fn mod_put_fix(p: *mut u8, v: i32, decimals: c_int) -> *mut u8;
    fn mod_put_coord(p: *mut u8, e5: i32, lon: c_int) -> *mut u8;
    fn mod_put_speed(p: *mut u8, kmh10: u32) -> *mut u8;
    fn mod_tiny_num(x: c_int, y: c_int, s: *const c_char, c: u16);
    fn mod_gv_get(r: *mut Gv);
    fn mod_gps_page() -> c_int;
    fn mod_gps_flip();
    fn mod_gps_key(k: c_int, toast: *mut *const c_char) -> c_int;
    fn mod_nav_draw(full: c_int);
    fn mod_nav_key(k: c_int);
    fn ui_toast(s: *const c_char);
    fn gfx_blend(fg: u16, bg: u16, a: u32) -> u16;
    fn gfx_fill(x: c_int, y: c_int, w: c_int, h: c_int, c: u16);
    fn gfx_round(x: c_int, y: c_int, w: c_int, h: c_int, r: c_int, c: u16, bg: u16);
    fn gfx_text(f: *const Font, x: c_int, y: c_int, s: *const c_char, fg: u16, bg: u16) -> c_int;
    fn gfx_text_w(f: *const Font, s: *const c_char) -> c_int;
    fn gfx_text_c(f: *const Font, cx: c_int, y: c_int, s: *const c_char, fg: u16, bg: u16) -> c_int;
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
static mut SKY_SEEN: u32 = 0;
static mut BARS_SEEN: u32 = 0;
static mut LEGEND_SEEN: i32 = -1;
static mut PITCH_WAS: i32 = 0;
static mut PRN_AT: [u16; 32] = [0; 32];
const SN: [i32; 16] = [0, 383, 707, 924, 1000, 924, 707, 383, 0, -383, -707, -924, -1000, -924, -707, -383];

unsafe fn ps(p: *mut u8, s: *const c_char) -> *mut u8 {
    unsafe { mod_put_s(p, s) }
}
unsafe fn pu(p: *mut u8, v: u32) -> *mut u8 {
    unsafe { mod_put_u(p, v, 1, SP) }
}
unsafe fn pud(p: *mut u8, v: u32, d: c_int, pad: c_char) -> *mut u8 {
    unsafe { mod_put_u(p, v, d, pad) }
}
fn sys_color(sys: u8) -> u16 {
    let s = sys & 7;
    match if s > 4 { 4 } else { s } {
        0 => GREEN,
        1 => GRAY,
        2 => RED,
        3 => BLUE,
        _ => LGRAY,
    }
}
fn blank_item() -> Item {
    Item { f: core::ptr::null(), x: 0, y: 0, fg: 0, s: core::ptr::null() }
}
unsafe fn copy_item(dst: &mut [u8; 32], src: *const u8) {
    let mut i = 0;
    while i < 31 {
        let c = unsafe { src.add(i).read() };
        if c == 0 {
            break;
        }
        dst[i] = c;
        i += 1;
    }
    dst[i] = 0;
}

unsafe fn draw_part(full: bool) {
    unsafe {
        if mod_gps_page() != 0 {
            mod_nav_draw(full as c_int);
            return;
        }
        if full {
            mod_title(z!("GPS"));
        }
        let mut g: Gv = core::mem::zeroed();
        mod_gv_get(&raw mut g);
        let mut t = [0u8; 80];
        let tp = t.as_mut_ptr();
        let mut sky: u32 = 2166136261;
        let mut bars: u32 = 2166136261;
        let n = g.nsat as usize;
        let mut i = 0;
        while i < n {
            let s = g.sys[i] as u32;
            let v = g.elev[i] as u32 | (g.az[i] as u32) << 8 | (if g.snr[i] != 0 { 1u32 } else { 0 }) << 17 | (if s & 0x80 != 0 { 1u32 } else { 0 }) << 18 | s << 19;
            sky = (sky ^ v).wrapping_mul(16777619);
            bars = (bars ^ (g.snr[i] as u32 | (g.prn[i] as u32) << 8 | s << 16)).wrapping_mul(16777619);
            i += 1;
        }
        sky ^= (n as u32) << 24;
        bars ^= (n as u32) << 24;
        let prn_at = &mut *(&raw mut PRN_AT);
        if full {
            *(&raw mut SKY_SEEN) = !sky;
            *(&raw mut BARS_SEEN) = !bars;
            *(&raw mut LEGEND_SEEN) = -1;
            let mut i = 0;
            while i < 32 {
                prn_at[i] = 0xFFFF;
                i += 1;
            }
        }
        let mut told = false;
        i = 0;
        while i < n {
            if g.sys[i] & 0x80 != 0 {
                told = true;
            }
            i += 1;
        }
        let (cx, cy, r) = (50, 98, 44);
        if sky != *(&raw const SKY_SEEN) {
            *(&raw mut SKY_SEEN) = sky;
            gfx_round(cx - r, cy - r, 2 * r, 2 * r, r, pal(1), pal(0));
            gfx_round(cx - r * 2 / 3, cy - r * 2 / 3, r * 4 / 3, r * 4 / 3, r * 2 / 3, pal(2), pal(1));
            gfx_round(cx - r / 3, cy - r / 3, r * 2 / 3, r * 2 / 3, r / 3, pal(3), pal(2));
            gfx_text_c(mod_tiny, cx, cy - r + 1, z!("N"), pal(5), pal(1));
            let mut pass = 0;
            while pass < 2 {
                let mut i = 0;
                while i < n {
                    let is_in = !told || g.sys[i] & 0x80 != 0;
                    if (is_in as c_int) == pass {
                        let el = if g.elev[i] > 90 { 90 } else { g.elev[i] as c_int };
                        let rr = (90 - el) * r / 90;
                        let a = ((g.az[i] as c_int + 11) / 22) & 15;
                        let x = cx + rr * SN[a as usize] / 1000;
                        let y = cy - rr * SN[((a + 4) & 15) as usize] / 1000;
                        let under = if rr > r * 2 / 3 { pal(1) } else if rr > r / 3 { pal(2) } else { pal(3) };
                        let c = if g.snr[i] != 0 { sys_color(g.sys[i]) } else { pal(5) };
                        gfx_round(x - 4, y - 4, 8, 8, 4, c, under);
                        if !is_in {
                            gfx_round(x - 2, y - 2, 4, 4, 2, under, c);
                        }
                    }
                    i += 1;
                }
                pass += 1;
            }
        }
        // facts on the right, drawn in one go
        let x: c_int = 104;
        let y: c_int = 52;
        let mut it = [blank_item(); 5];
        let mut bf = [[0u8; 32]; 5];
        let mut ni = 0usize;
        macro_rules! add {
            ($yy:expr, $c:expr) => {{
                copy_item(&mut bf[ni], tp);
                it[ni] = Item { f: mod_small, x: x as i16, y: ($yy) as i16, fg: $c, s: bf[ni].as_ptr().cast() };
                ni += 1;
            }};
        }
        let st = if g.gps_on == 0 {
            z!("GPS off")
        } else if g.fix == 0 {
            if g.sentences != 0 { z!("Searching") } else { z!("No data") }
        } else if g.mode == 2 {
            z!("2D fix")
        } else if g.mode == 3 {
            if g.quality == 2 { z!("3D fix +SBAS") } else { z!("3D fix") }
        } else {
            z!("Fix")
        };
        ps(tp, st);
        add!(y, if g.fix != 0 { if g.mode == 2 || g.good == 0 { ORANGE } else { GREEN } } else { ORANGE });
        let mut p = pu(tp, g.used as u32);
        p = ps(p, z!(" of "));
        p = pu(p, g.in_view as u32);
        ps(p, z!(" sats"));
        add!(y + 19, pal(4));
        if g.hdop10 != 0 && g.hdop10 < 990 {
            p = ps(tp, z!("HDOP "));
            p = pu(p, (g.hdop10 / 10) as u32);
            p.write(b'.');
            pud(p.add(1), (g.hdop10 % 10) as u32, 1, ZERO);
            add!(y + 38, if g.hdop10 <= 20 { pal(4) } else if g.hdop10 <= 50 { ORANGE } else { RED });
            if g.fix != 0 {
                let e = g.error_m as u32;
                p = ps(tp, z!("about "));
                p = pu(p, if g.units == 2 { e * 328 / 100 } else { e });
                p = ps(p, if g.units == 2 { z!(" ft") } else { z!(" m") });
                if g.avg_n >= 10 {
                    ps(p, z!(" avg"));
                }
                add!(y + 57, if g.avg_n >= 10 { GREEN } else { pal(5) });
            }
        }
        if g.fix == 0 && g.had_fix != 0 {
            p = ps(tp, z!("Last "));
            if g.age_s < 60 {
                p = pu(p, g.age_s);
                ps(p, z!(" s ago"));
            } else if g.age_s < 3600 {
                p = pu(p, g.age_s / 60);
                ps(p, z!(" min ago"));
            } else {
                p = pu(p, g.age_s / 3600);
                ps(p, z!(" h ago"));
            }
            add!(y + 57, ORANGE);
        }
        if g.have_time != 0 {
            p = pud(tp, g.hour as u32, 2, ZERO);
            p.write(b':');
            p = pud(p.add(1), g.minute as u32, 2, ZERO);
            p.write(b':');
            p = pud(p.add(1), g.second as u32, 2, ZERO);
            ps(p, z!(" UTC"));
            add!(y + 76, pal(5));
        }
        gfx_text_panel(x, y, SAFE_W - x, 96, pal(0), it.as_ptr(), ni as c_int);
        // signals: a bar for each satellite, by constellation
        if bars != *(&raw const BARS_SEEN) {
            *(&raw mut BARS_SEEN) = bars;
            let ni_ = g.nsat;
            let mut pitch = 212 / if ni_ < 12 { 12 } else { ni_ };
            let mut k: c_int = 0;
            if pitch > 14 {
                pitch = 14;
            }
            if pitch != *(&raw const PITCH_WAS) {
                *(&raw mut PITCH_WAS) = pitch;
                let mut i = 0;
                while i < 32 {
                    prn_at[i] = 0xFFFF;
                    i += 1;
                }
            }
            if ni_ == 0 {
                gfx_fill(0, 145, SAFE_W, 33, pal(0));
            }
            let mut sys = 0;
            while sys < 5 && ni_ != 0 {
                let mut i = 0;
                while i < n {
                    let ss = (g.sys[i] & 7) as c_int;
                    if (if ss > 4 { 4 } else { ss }) == sys {
                        let bx = 4 + k * pitch;
                        k += 1;
                        let mut h = (g.snr[i] as c_int) * 22 / 50;
                        if h > 22 {
                            h = 22;
                        }
                        let mut c = sys_color(g.sys[i]);
                        if told && g.sys[i] & 0x80 == 0 {
                            c = gfx_blend(c, pal(0), 6);
                        }
                        gfx_fill(bx, 145, pitch, 167 - 145 - h, pal(0));
                        if h != 0 {
                            gfx_fill(bx, 167 - h, pitch - 2, h, c);
                        }
                        gfx_fill(bx + pitch - 2, 167 - h, 2, h, pal(0));
                        gfx_fill(bx, 167, pitch - 2, 1, pal(3));
                        gfx_fill(bx + pitch - 2, 167, 2, 1, pal(0));
                        if k - 1 >= 32 || prn_at[(k - 1) as usize] != g.prn[i] as u16 {
                            if k - 1 < 32 {
                                prn_at[(k - 1) as usize] = g.prn[i] as u16;
                            }
                            gfx_fill(bx, 168, pitch, 10, pal(0));
                            if pitch >= 10 {
                                let pr = g.prn[i] as u8;
                                let d = [b'0' + pr % 100 / 10, b'0' + pr % 10, 0u8];
                                mod_tiny_num(bx + (pitch - 9) / 2, 170, d.as_ptr().cast(), pal(5));
                            }
                        }
                    }
                    i += 1;
                }
                sys += 1;
            }
            if ni_ != 0 {
                gfx_fill(4 + k * pitch, 145, SAFE_W - 4 - k * pitch, 33, pal(0));
            }
            let mut i = k as usize;
            while i < 32 {
                prn_at[i] = 0xFFFF;
                i += 1;
            }
        }
        // position card
        if full {
            gfx_round(CARD_X, 178, CARD_W, 112, 14, pal(1), pal(0));
        }
        let lab: [*const c_char; 6] = [z!("Latitude"), z!("Longitude"), z!("Grid"), z!("Altitude"), z!("Speed"), z!("Course")];
        let have = g.fix != 0 || g.had_fix != 0;
        let vc = if g.fix != 0 { pal(4) } else { pal(5) };
        let mut pv = [blank_item(); 12];
        let mut pb = [[0u8; 32]; 6];
        let mut i = 0usize;
        while i < 6 {
            let yy = 180 + (i as c_int) * 18;
            pv[i] = Item { f: mod_small, x: 16, y: yy as i16, fg: pal(5), s: lab[i] };
            p = tp;
            if !have {
                ps(p, z!("--"));
            } else if i == 0 {
                mod_put_coord(p, g.lat_e5, 0);
            } else if i == 1 {
                mod_put_coord(p, g.lon_e5, 1);
            } else if i == 2 {
                let mut j = 0;
                while j < 12 {
                    t[j] = g.loc[j];
                    j += 1;
                }
            } else if i == 3 {
                if g.fix == 0 || g.alt_ok == 0 {
                    ps(p, if g.fix != 0 { z!("2D: none") } else { z!("--") });
                } else if g.units == 2 {
                    p = mod_put_fix(p, g.alt_dm * 328 / 1000, 0);
                    ps(p, z!(" ft"));
                } else {
                    p = mod_put_fix(p, g.alt_dm / 10, 0);
                    ps(p, z!(" m"));
                }
            } else if g.fix == 0 {
                ps(p, z!("--"));
            } else if i == 4 {
                mod_put_speed(p, g.speed10 as u32);
            } else if g.hdg_conf == 0 {
                ps(p, z!("--"));
            } else {
                let c = (g.hdg10 + 5) / 10 % 360;
                p = pud(p, c as u32, 3, ZERO);
                p = ps(p, z!(" T  "));
                let pt: [*const c_char; 8] = [z!("N"), z!("NE"), z!("E"), z!("SE"), z!("S"), z!("SW"), z!("W"), z!("NW")];
                p = ps(p, pt[((c * 2 + 45) / 90 % 8) as usize]);
                if g.hdg_conf == 1 {
                    ps(p, z!(" ~"));
                }
            }
            copy_item(&mut pb[i], tp);
            let w = gfx_text_w(mod_small, pb[i].as_ptr().cast());
            pv[6 + i] = Item { f: mod_small, x: (204 - w) as i16, y: yy as i16, fg: if i == 5 && g.speed10 == 0 { pal(5) } else { vc }, s: pb[i].as_ptr().cast() };
            i += 1;
        }
        gfx_text_panel(16, 180, 190, 6 * 18, pal(1), pv.as_ptr(), 12);
        // the constellations and the keys
        let lk = if g.gps_on == 0 { 2 } else { (g.sentences != 0) as i32 };
        if *(&raw const LEGEND_SEEN) == lk {
            return;
        }
        *(&raw mut LEGEND_SEEN) = lk;
        gfx_fill(0, 290, SAFE_W, 18, pal(0));
        if lk == 2 {
            gfx_text_c(mod_tiny, SAFE_W / 2, 291, z!("GPS is off: * turns it on"), ORANGE, pal(0));
        } else if g.sentences == 0 {
            gfx_text_c(mod_tiny, SAFE_W / 2, 291, z!("No data from the GPS yet"), pal(5), pal(0));
        } else {
            let nm: [*const c_char; 4] = [z!("GPS"), z!("GLO"), z!("BDS"), z!("GAL")];
            let nc: [u16; 4] = [GREEN, GRAY, RED, BLUE];
            let mut lx: c_int = 6;
            let mut i = 0;
            while i < 4 {
                gfx_round(lx, 295, 6, 6, 3, nc[i], pal(0));
                gfx_text(mod_tiny, lx + 8, 291, nm[i], pal(5), pal(0));
                lx += 10 + gfx_text_w(mod_tiny, nm[i]) + 4;
                i += 1;
            }
            gfx_round(SAFE_W - 20, 295, 6, 6, 3, pal(4), pal(0));
            gfx_round(SAFE_W - 10, 295, 6, 6, 3, pal(3), pal(0));
        }
    }
}
extern "C" fn draw(full: c_int) {
    unsafe { draw_part(full != 0) }
}
extern "C" fn key(k: c_int) {
    unsafe {
        if k == K_UP || k == K_DOWN || k == K_P1 || k == K_P2 {
            mod_gps_flip();
            draw_part(true);
            return;
        }
        if mod_gps_page() != 0 {
            mod_nav_key(k);
            return;
        }
        let mut tst: *const c_char = core::ptr::null();
        if mod_gps_key(k, &raw mut tst) == 0 {
            return;
        }
        draw_part(false);
        if !tst.is_null() {
            ui_toast(tst);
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
pub static gps_module: Module = Module {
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
