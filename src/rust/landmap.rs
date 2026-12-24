// SPDX-License-Identifier: GPL-3.0-or-later
//! WaveX DM-32: the land map's logic (landmap.h) in Rust: the view and its zoom, the land row by row, where each station and its
//! name goes, the scale. No drawing, no hardware. It is landmap.c's twin behind the same landmap.h, and the same tests run on
//! both. `unsafe` is only in the last part, the border with C, and in `with()`.
//! A panic is one trap instruction (rust.mk).
#![no_std]

use core::cell::UnsafeCell;
use core::ffi::c_int;

// landmap.h's numbers, under its names (tests/landmap_rs_test.sh compares them)
const LM_W: i32 = 220;
const LM_Y0: i32 = 54;
const LM_Y1: i32 = 256;
const LM_PTS: usize = 400;
const LM_DOTS: usize = 16;
const LM_CROSS: usize = 48;
const LM_NOWHERE: i32 = 0x7FFFFFFF;

// landmap.h's and map.h's structures
#[repr(C)]
pub struct Ring {
    n: u16,
    xy: *const [u16; 2],
}
#[repr(C)]
pub struct Area {
    name: *const u8,
    south: i32,
    north: i32,
    west: i32,
    east: i32,
    rings: u16,
    ring: *const Ring,
}
#[repr(C)]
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
pub struct Span {
    x0: i16,
    x1: i16,
}

impl Area {
    #[inline(never)]
    fn has(&self, s: &Station) -> bool {
        (self.south..=self.north).contains(&s.lat) && (self.west..=self.east).contains(&s.lon) // (LM_NOWHERE is north of any)
    }
    /// A position in the area's own units, 0..65535 each way
    fn units(&self, s: &Station) -> (i32, i32) {
        (part(s.lon, self.west, self.east), part(s.lat, self.south, self.north))
    }
}

#[inline(never)]
fn part(v: i32, lo: i32, hi: i32) -> i32 {
    ((v - lo) as i64 * 65535).checked_div((hi - lo) as i64).unwrap_or(0) as i32
}

struct Map {
    area: Option<&'static Area>,
    cos_lat: f64,
    zoom: u8, // 0..3: 1x, 2x, 4x, 8x
    centre: (i32, i32), // the view, in the area's units
    kx: i32, // pixels per full width
    ky: i32, // 16ths of a pixel per full height
    np: usize,
    px: [[i16; 2]; LM_PTS], // the area's points on the screen
}
impl Map {
    /// A station's place on the screen, if it is on the map
    #[inline(never)]
    fn place(&self, s: &Station) -> Option<(i32, i32)> {
        self.area.filter(|a| a.has(s)).map(|a| self.screen(a.units(s)))
    }
    fn screen(&self, (u, v): (i32, i32)) -> (i32, i32) {
        (
            LM_W / 2 + (((u - self.centre.0) >> 2).wrapping_mul(self.kx) >> 14),
            (LM_Y0 + LM_Y1) / 2 - (((v - self.centre.1) >> 2).wrapping_mul(self.ky) >> 18),
        )
    }
    fn view(&mut self, chosen: Option<&Station>) {
        let Some(a) = self.area else { return };
        // the middle at 1x, the chosen station zoomed
        self.centre = match chosen {
            Some(s) if self.zoom > 0 && a.has(s) => a.units(s),
            _ => (32768, 32768),
        };
        self.kx = LM_W << self.zoom;
        let shape = (a.north - a.south) as f64 / ((a.east - a.west) as f64 * self.cos_lat);
        self.ky = whole(self.kx as f64 * shape * 16.0 + 0.5);
        let mut np = 0;
        for r in rings(a) {
            for p in points(r) {
                let (x, y) = self.screen((p[0] as i32, p[1] as i32));
                let Some(q) = self.px.get_mut(np) else { break };
                *q = [x as i16, y as i16];
                np += 1;
            }
        }
        self.np = np;
    }
    /// The land on row y, even-odd over the rings
    fn row(&self, y: i32, out: &mut [Span]) -> usize {
        let Some(a) = self.area else { return 0 };
        let mut xs = [0i32; LM_CROSS];
        let mut nx = 0;
        let mut rest = self.px.get(..self.np).unwrap_or(&[]);
        for r in rings(a) {
            let Some((ring, after)) = rest.split_at_checked(r.n as usize) else { break };
            rest = after;
            let Some((&first, others)) = ring.split_first() else { continue };
            let mut from = first;
            for &to in others.iter().chain(core::iter::once(&first)) {
                let ([x0, y0], [x1, y1]) = (from.map(i32::from), to.map(i32::from));
                from = to;
                if (y0 <= y) == (y1 <= y) {
                    continue; // the edge doesn't cross this row
                }
                let x = x0 + ((y - y0) * (x1 - x0)).checked_div(y1 - y0).unwrap_or(0);
                insert(&mut xs, &mut nx, x);
            }
        }
        let mut n = 0;
        for p in xs.get(..nx).unwrap_or(&[]).chunks_exact(2) {
            let (x0, x1) = (p[0].max(0), p[1].min(LM_W));
            if x1 > x0 && let Some(o) = out.get_mut(n) {
                *o = Span { x0: x0 as i16, x1: x1 as i16 };
                n += 1;
            }
        }
        n
    }
    fn scale(&self, units: c_int) -> (i32, i32) {
        let Some(a) = self.area else { return (1, 0) };
        let per_px = (a.east - a.west) as f64 / 1e5 * 111.32 * self.cos_lat / (LM_W << self.zoom) as f64; // km
        let (mut km, mut px) = (0, 0);
        for &k in &BARS {
            let p = k as f64 / per_px;
            if km != 0 && p > 70.0 {
                break;
            }
            (km, px) = (k as i32, whole(p));
        }
        let v = match units {
            2 => km * 621 / 1000,
            1 => km * 540 / 1000,
            _ => km,
        };
        (v.max(1), px)
    }
}

static BARS: [u8; 7] = [1, 2, 5, 10, 20, 50, 100]; // km

/// Into its place among the crossings, smallest first; one too many is left out
fn insert(xs: &mut [i32; LM_CROSS], n: &mut usize, x: i32) {
    if *n >= LM_CROSS {
        return;
    }
    let mut x = x;
    for q in xs.iter_mut().take(*n) {
        if *q > x {
            core::mem::swap(q, &mut x);
        }
    }
    if let Some(q) = xs.get_mut(*n) {
        *q = x;
        *n += 1;
    }
}

/// Where the dots and the names go. Gives how many stations have a position, on the map or not.
fn stations(m: &Map, s: &[Station], chosen: usize, out: &mut [Dot]) -> usize {
    let mut heard = 0;
    for (s, o) in s.iter().zip(out.iter_mut()) {
        heard += (s.lat != LM_NOWHERE) as usize;
        (o.dot, o.name) = (0, 0);
        if let Some((x, y)) = m.place(s) && (3..=LM_W - 3).contains(&x) && (LM_Y0..=LM_Y1).contains(&y) {
            (o.x, o.y, o.dot) = (x as i16, y as i16, 1);
        }
    }
    // the names: the chosen one always; the others only where there is room (not on a dot, not on another name), else the dot alone
    name(s, chosen, true, out);
    for i in 0..s.len() {
        if i != chosen {
            name(s, i, false, out);
        }
    }
    heard
}
#[inline(never)]
fn name(s: &[Station], i: usize, chosen: bool, out: &mut [Dot]) {
    let (Some(me), Some(&d)) = (s.get(i), out.get(i)) else { return };
    if d.dot == 0 {
        return;
    }
    let (w, x, y) = (me.name_w as i32, d.x as i32, d.y as i32);
    let free = |&(bx, by): &(i32, i32)| {
        bx >= 0 && bx + w <= LM_W && by >= LM_Y0 - 4 && by <= LM_Y1 - 8
            && s.iter().zip(out.iter()).enumerate().all(|(k, (t, o))| {
                let (ox, oy, nx, ny) = (o.x as i32, o.y as i32, o.name_x as i32, o.name_y as i32);
                // (another dot's circle is 9 px wide each way)
                !(k != i && o.dot != 0 && ox + 9 > bx - 1 && ox - 9 < bx + w + 1 && oy + 9 > by - 1 && oy - 9 < by + 13)
                    && !(o.name != 0 && nx < bx + w + 2 && nx + t.name_w as i32 > bx - 2 && ny < by + 13 && ny + 13 > by)
            })
    };
    // right of the dot, then left (the chosen one: then above, below)
    let places = [(x + 8, y - 6), (x - 8 - w, y - 6), (x - w / 2, y - 20), (x - w / 2, y + 9)];
    let place = match places.iter().take(if chosen { 4 } else { 2 }).find(|p| free(p)) {
        Some(&p) => p,
        None if !chosen => return,
        None if x + 8 + w > LM_W => places[1], // no free place: beside its dot all the same
        None => places[0],
    };
    if let Some(o) = out.get_mut(i) {
        (o.name_x, o.name_y, o.name) = (place.0 as i16, place.1 as i16, 1);
    }
}

/// From station i on, or back, round the end: the first with a position, or the first on `area`; i itself comes last
#[inline(never)]
fn step(s: &[Station], i: c_int, by: c_int, area: Option<&Area>) -> Option<c_int> {
    let n = s.len() as c_int;
    let mut j = i.checked_rem_euclid(n)?;
    for _ in 0..n {
        j += by;
        if j < 0 {
            j = n - 1;
        } else if j >= n {
            j = 0;
        }
        if s.get(j as usize).is_some_and(|s| area.map_or(s.lat != LM_NOWHERE, |a| a.has(s))) {
            return Some(j);
        }
    }
    None
}

struct Global(UnsafeCell<Map>);
// SAFETY: one thread. Everything in landmap.h is called from the main loop only, and nothing here calls back into C.
unsafe impl Sync for Global {}
static MAP: Global = Global(UnsafeCell::new(Map {
    area: None, cos_lat: 0.0, zoom: 0, centre: (0, 0), kx: 0, ky: 0, np: 0, px: [[0; 2]; LM_PTS],
}));
fn with<R>(f: impl FnOnce(&mut Map) -> R) -> R {
    // SAFETY: see Global: never entered twice
    f(unsafe { &mut *MAP.0.get() })
}

// ---------------------------------------------------------------- the border with C
fn rings(a: &Area) -> &[Ring] {
    // SAFETY: map.h: `rings` rings, constant data (lm_open's caller)
    unsafe { core::slice::from_raw_parts(a.ring, a.rings as usize) }
}
fn points(r: &Ring) -> &[[u16; 2]] {
    // SAFETY: map.h: n points, x y x y ..., constant data
    unsafe { core::slice::from_raw_parts(r.xy, r.n as usize) }
}
/// A small positive number without its fraction
fn whole(v: f64) -> i32 {
    // SAFETY: the callers' numbers are far inside an i32 (Rust's own `as` checks for that, with code the radio has no use for)
    unsafe { v.to_int_unchecked() }
}
/// SAFETY: n stations at s, or n is 0
unsafe fn list<'a>(s: *const Station, n: c_int) -> &'a [Station] {
    if n <= 0 { &[] } else { unsafe { core::slice::from_raw_parts(s, n as usize) } }
}

/// SAFETY: a is an area that stays (constant data)
#[unsafe(no_mangle)]
pub unsafe extern "C" fn lm_open(a: *const Area, cos_lat: f64) {
    with(|m| (m.area, m.cos_lat, m.zoom) = (unsafe { a.as_ref() }, cos_lat, 0))
}
#[unsafe(no_mangle)]
pub extern "C" fn lm_zoom(step: c_int) -> c_int {
    with(|m| {
        let z = m.zoom as c_int + step;
        let ok = (0..=3).contains(&z);
        if ok {
            m.zoom = z as u8;
        }
        ok as c_int
    })
}
#[unsafe(no_mangle)]
pub extern "C" fn lm_times() -> c_int {
    with(|m| 1 << m.zoom)
}
#[unsafe(no_mangle)]
pub extern "C" fn lm_inside(lat: i32, lon: i32) -> c_int {
    with(|m| m.area.is_some_and(|a| a.has(&Station { lat, lon, name_w: 0 })) as c_int)
}
/// SAFETY: n stations at s
#[unsafe(no_mangle)]
pub unsafe extern "C" fn lm_first(s: *const Station, n: c_int, from: c_int) -> c_int {
    let s = unsafe { list(s, n) };
    with(|m| m.area.and_then(|a| step(s, from - 1, 1, Some(a)))).unwrap_or(from)
}
/// SAFETY: n stations at s
#[unsafe(no_mangle)]
pub unsafe extern "C" fn lm_next(s: *const Station, n: c_int, from: c_int, back: c_int) -> c_int {
    let s = unsafe { list(s, n) };
    step(s, from, if back != 0 { -1 } else { 1 }, None).unwrap_or(from)
}
/// SAFETY: n stations at s
#[unsafe(no_mangle)]
pub unsafe extern "C" fn lm_view(s: *const Station, n: c_int, chosen: c_int) {
    let s = unsafe { list(s, n) };
    with(|m| m.view(s.get(chosen as usize)))
}
/// SAFETY: room for LM_CROSS / 2 pieces at span
#[unsafe(no_mangle)]
pub unsafe extern "C" fn lm_row(y: c_int, span: *mut Span) -> c_int {
    let out = unsafe { core::slice::from_raw_parts_mut(span, LM_CROSS / 2) };
    with(|m| m.row(y, out) as c_int)
}
/// SAFETY: x and y can be written
#[unsafe(no_mangle)]
pub unsafe extern "C" fn lm_you(lat: i32, lon: i32, x: *mut c_int, y: *mut c_int) -> c_int {
    let Some((px, py)) = with(|m| m.place(&Station { lat, lon, name_w: 0 })) else { return 0 };
    unsafe { (*x, *y) = (px, py) };
    (px > 3 && px < LM_W - 3 && py > LM_Y0 && py < LM_Y1) as c_int
}
/// SAFETY: n stations at s, room for LM_DOTS at out
#[unsafe(no_mangle)]
pub unsafe extern "C" fn lm_stations(s: *const Station, n: c_int, chosen: c_int, out: *mut Dot) -> c_int {
    let n = n.clamp(0, LM_DOTS as c_int);
    let (s, out) = unsafe { (list(s, n), core::slice::from_raw_parts_mut(out, n as usize)) };
    with(|m| stations(m, s, chosen as usize, out) as c_int)
}
/// SAFETY: px can be written
#[unsafe(no_mangle)]
pub unsafe extern "C" fn lm_scale(units: c_int, px: *mut c_int) -> c_int {
    let (v, len) = with(|m| m.scale(units));
    unsafe { *px = len };
    v
}
