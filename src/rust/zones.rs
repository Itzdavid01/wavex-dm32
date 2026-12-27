// SPDX-License-Identifier: GPL-3.0-or-later
//! WaveX DM-32: Channels and Zones as whole apps in Rust, their screens included: the zone list (with the channel-mode tick), a zone's
//! channels, and the keys that add, move, delete, rename, tick and copy. The channel editor is the firmware's (`mod_ched_*`). It is
//! zones_app.c's twin (`make ZONES=c`); tests/zones_test.sh draws both and compares the pictures. No range slices (the build leaves
//! core's panic functions out), no `%` by a variable (the chip has no divide). `unsafe` is only at the border with C. A panic is
//! one trap instruction (rust.mk).
#![no_std]

use core::ffi::{c_char, c_int};

const K_0: c_int = 1;
const K_1: c_int = 2;
const K_2: c_int = 3;
const K_3: c_int = 4;
const K_4: c_int = 5;
const K_5: c_int = 6;
const K_7: c_int = 8;
const K_8: c_int = 9;
const K_9: c_int = 10;
const K_STAR: c_int = 11;
const K_HASH: c_int = 12;
const K_OK: c_int = 13;
const K_BACK: c_int = 14;
const K_UP: c_int = 15;
const K_DOWN: c_int = 16;
const K_P1: c_int = 17;
const K_P2: c_int = 18;
const ZONE_MEM: c_int = 1;
const ZONE_RPT: c_int = 2;
const IC_CHANNELS: c_int = 7;
const CARD_X: c_int = 4;
const CARD_W: c_int = 212;
const SAFE_W: c_int = 220;
const ZTICK_W: usize = 14;

#[repr(C)]
pub struct Font {
    _private: [u8; 0],
}
/// mod.h's mod_zc_t
#[repr(C)]
struct Zc {
    name: [u8; 17],
    rx: u32,
    digital: u8,
}
unsafe extern "C" {
    static gfx_pal: [u16; 9];
    static mod_tiny: *const Font;
    static mod_small: *const Font;
    static mod_med: *const Font;
    fn mod_title(s: *const c_char);
    fn mod_put_s(p: *mut c_char, s: *const c_char) -> *mut c_char;
    fn mod_put_u(p: *mut c_char, v: u32, digits: c_int, pad: c_char) -> *mut c_char;
    fn mod_put_freq(p: *mut c_char, hz: u32, decimals: c_int) -> *mut c_char;
    fn mod_multitap(s: *mut c_char, max: c_int, k: c_int);
    fn mod_tap_reset();
    fn mod_home();
    fn mod_is_vfo() -> c_int;
    fn mod_zchan(z: c_int, i: c_int, c: *mut Zc);
    fn mod_zcount() -> c_int;
    fn mod_zlen(z: c_int) -> c_int;
    fn mod_zname(z: c_int) -> *const c_char;
    fn mod_zmine(z: c_int) -> c_int;
    fn mod_zcode(z: c_int) -> c_int;
    fn mod_zone_shown(z: c_int) -> c_int;
    fn mod_cur_zone() -> c_int;
    fn mod_cur_index() -> c_int;
    fn mod_select(z: c_int, i: c_int);
    fn mod_zone_ch(z: c_int) -> c_int;
    fn mod_zone_ch_set(z: c_int, on: c_int) -> c_int;
    fn mod_zone_ch_count() -> c_int;
    fn mod_chan_skip(z: c_int, i: c_int) -> c_int;
    fn mod_chan_skip_set(z: c_int, i: c_int, on: c_int) -> c_int;
    fn mod_prio(z: *mut c_int, i: *mut c_int) -> c_int;
    fn mod_set_prio(z: c_int, i: c_int);
    fn mod_prio_on() -> c_int;
    fn mod_zone_delete(z: c_int) -> c_int;
    fn mod_zone_copy(z: c_int) -> c_int;
    fn mod_zone_new(nm: *const c_char) -> c_int;
    fn mod_zone_rename(z: c_int, nm: *const c_char) -> c_int;
    fn mod_zones_n() -> c_int;
    fn mod_chan_move(z: c_int, from: c_int, to: c_int) -> c_int;
    fn mod_chan_remove(z: c_int, i: c_int) -> c_int;
    fn mod_mem_delete(i: c_int);
    fn mod_mem_rename(i: c_int, nm: *const c_char);
    fn mod_offer() -> c_int;
    fn mod_offer_save() -> c_int;
    fn mod_share_chan(z: c_int, i: c_int) -> *const c_char;
    fn mod_ched_edit(z: c_int, i: c_int);
    fn mod_ched_add(z: c_int);
    fn mod_open_find();
    fn mod_set_app_channels();
    fn mod_list_set(n: c_int, sel: c_int, f: extern "C" fn(c_int, *mut c_char, *mut c_char));
    fn mod_list_icon(f: extern "C" fn(c_int, c_int, c_int, u16), w: c_int);
    fn mod_list_draw(title: *const c_char, hint: *const c_char);
    fn mod_list_hint(h: *const c_char);
    fn mod_list_key(k: c_int) -> c_int;
    fn mod_list_sel() -> c_int;
    fn mod_list_n() -> c_int;
    fn mod_list_top() -> c_int;
    fn mod_list_set_sel(i: c_int);
    fn mod_list_set_top(t: c_int);
    fn mod_list_row(i: c_int);
    fn mod_lrows() -> c_int;
    fn mod_list_empty(icon: c_int, col: u16, l1: *const c_char, l2: *const c_char);
    fn ui_toast(s: *const c_char);
    fn gfx_round(x: c_int, y: c_int, w: c_int, h: c_int, r: c_int, c: u16, bg: u16);
    fn gfx_fill(x: c_int, y: c_int, w: c_int, h: c_int, c: u16);
    fn gfx_text(f: *const Font, x: c_int, y: c_int, s: *const c_char, fg: u16, bg: u16) -> c_int;
    fn gfx_text_c(f: *const Font, cx: c_int, y: c_int, s: *const c_char, fg: u16, bg: u16) -> c_int;
    fn gfx_text_w(f: *const Font, s: *const c_char) -> c_int;
    fn gfx_round_row(row: *mut u16, w: c_int, r: c_int, i: c_int, c: u16, bg: u16);
    fn gfx_row(x: c_int, y: c_int, px: *const u16, w: c_int);
}
const fn rgb(r: u16, g: u16, b: u16) -> u16 {
    ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3)
}
macro_rules! z {
    ($s:expr) => {
        concat!($s, "\0").as_ptr().cast::<c_char>()
    };
}
unsafe fn ps(p: *mut c_char, s: *const c_char) -> *mut c_char {
    unsafe { mod_put_s(p, s) }
}
unsafe fn pu(p: *mut c_char, v: u32) -> *mut c_char {
    unsafe { mod_put_u(p, v, 1, b' ' as c_char) }
}
unsafe fn toast(s: *const c_char) {
    unsafe { ui_toast(s) }
}
fn slen(s: &[u8]) -> usize {
    let mut n = 0;
    while n < s.len() && s[n] != 0 {
        n += 1;
    }
    n
}
/// copy a C text of at most n letters into d (0 ended)
unsafe fn copy(d: *mut u8, s: *const c_char, n: usize) {
    unsafe {
        let mut i = 0;
        while i < n && *s.add(i) != 0 {
            *d.add(i) = *s.add(i) as u8;
            i += 1;
        }
        *d.add(i) = 0;
    }
}

static mut CH_ZONE: c_int = 0;
static mut CH_TITLE: [u8; 24] = [0; 24];
static mut CH_EDIT: bool = false;
static mut CH_TAP: c_int = -1;
static mut CH_TAPI: usize = 0;
static mut CH_NAME: [u8; 12] = [0; 12];
static mut CH_TAP_MS: u32 = 0;
static mut DEL_MS: u32 = 999_999;
static mut DEL_I: c_int = -1;
static mut ZMAP: [u8; 200] = [0; 200];
static mut ZMAP_N: c_int = 0;
static mut ZDEL_Z: c_int = -1;
static mut ZR_ON: bool = false;
static mut ZR_Z: c_int = 0;
static mut ZR_BUF: [u8; 17] = [0; 17];

extern "C" fn ch_row(i: c_int, a: *mut c_char, b: *mut c_char) {
    unsafe {
        let mut c = Zc { name: [0; 17], rx: 0, digital: 0 };
        mod_zchan(CH_ZONE, i, &mut c);
        c.name[16] = 0;
        copy(a.cast(), c.name.as_ptr().cast(), 16);
        let mut p = mod_put_freq(b, c.rx, 3);
        const DTAG: [*const c_char; 9] = [z!(""), z!(" DMR"), z!(" NXDN"), z!(" P25"), z!(" NX96"), z!(" dPMR"), z!(" YSF"), z!(" M17"), z!(" DS")];
        let tag = DTAG[if c.digital <= 8 { c.digital as usize } else { 5 }];
        if c.digital != 0 && gfx_text_w(mod_small, a) + gfx_text_w(mod_small, b) + gfx_text_w(mod_small, tag) + 10 <= 188 {
            p = ps(p, tag);
        }
        if mod_chan_skip(CH_ZONE, i) != 0 {
            ps(p, z!("  skip"));
        }
    }
}
unsafe fn zmap_build() {
    unsafe {
        ZMAP_N = 0;
        let nz = mod_zcount();
        let mut z = 0;
        while z < nz && ZMAP_N < 200 {
            if mod_zone_shown(z) != 0 {
                ZMAP[ZMAP_N as usize] = z as u8;
                ZMAP_N += 1;
            }
            z += 1;
        }
        if ZMAP_N == 0 {
            ZMAP[0] = 0;
            ZMAP_N = 1;
        }
    }
}
unsafe fn zmap_pos(z: c_int) -> c_int {
    unsafe {
        let mut i = 0;
        while i < ZMAP_N {
            if ZMAP[i as usize] as c_int == z {
                return i;
            }
            i += 1;
        }
        0
    }
}
unsafe fn zmap_step(z: c_int, d: c_int) -> c_int {
    unsafe {
        zmap_build();
        let mut p = zmap_pos(z) + d;
        if p < 0 {
            p += ZMAP_N;
        }
        if p >= ZMAP_N {
            p -= ZMAP_N;
        }
        ZMAP[p as usize] as c_int
    }
}
extern "C" fn zone_row(i: c_int, a: *mut c_char, b: *mut c_char) {
    unsafe {
        let zn = if i < ZMAP_N { ZMAP[i as usize] as c_int } else { 0 };
        copy(a.cast(), mod_zname(zn), 14);
        let p = pu(b, mod_zlen(zn) as u32);
        ps(p, if mod_zcode(zn) != 0 { z!(" ch  old") } else { z!(" ch") });
    }
}
extern "C" fn zone_tick_icon(i: c_int, x: c_int, y: c_int, bg: u16) {
    unsafe {
        let pal = gfx_pal;
        let (cbg, dim) = (pal[0], pal[5]);
        let green = rgb(48, 209, 88);
        let zn = if i < ZMAP_N { ZMAP[i as usize] as c_int } else { 0 };
        let checked = mod_zone_ch(zn) != 0;
        let mut row = [0u16; ZTICK_W];
        let w = ZTICK_W as c_int;
        let mut line: c_int = 0;
        while line < w {
            let edge = if line < w / 2 { line } else { w - 1 - line };
            gfx_round_row(row.as_mut_ptr(), w, 4, edge, if checked { green } else { dim }, bg);
            if !checked && edge >= 2 {
                gfx_round_row(row.as_mut_ptr().add(2), w - 4, 3, edge - 2, bg, dim);
            }
            if checked {
                let mut k: c_int = 0;
                while k < 3 {
                    if line == 7 + k || line == 8 + k {
                        row[(3 + k) as usize] = cbg;
                        row[(4 + k) as usize] = cbg;
                    }
                    k += 1;
                }
                k = 0;
                while k < 5 {
                    if line == 8 - k || line == 9 - k {
                        row[(6 + k) as usize] = cbg;
                        row[(7 + k) as usize] = cbg;
                    }
                    k += 1;
                }
            }
            gfx_row(x, y + line, row.as_ptr(), w);
            line += 1;
        }
    }
}
unsafe fn zones_list_set(sel: c_int) {
    unsafe {
        mod_list_set(ZMAP_N, sel, zone_row);
        mod_list_icon(zone_tick_icon, ZTICK_W as c_int);
    }
}
/// a zone's channels (also the editor's way back)
#[unsafe(no_mangle)]
pub extern "C" fn channels_open(zn: c_int) {
    unsafe {
        CH_ZONE = zn;
        mod_list_set(mod_zlen(zn), if zn == mod_cur_zone() && mod_is_vfo() == 0 { mod_cur_index() } else { 0 }, ch_row);
        copy((&raw mut CH_TITLE).cast(), mod_zname(zn), 16);
    }
}
#[unsafe(no_mangle)]
pub extern "C" fn channels_draw() {
    unsafe {
        let pal = gfx_pal;
        let (bg, card, text, dim) = (pal[0], pal[1], pal[4], pal[5]);
        let blue = rgb(10, 132, 255);
        let green = rgb(48, 209, 88);
        if CH_EDIT {
            mod_title(z!("Rename"));
            gfx_round(CARD_X, 120, CARD_W, 40, 12, card, bg);
            let nm: *const c_char = (&raw const CH_NAME).cast();
            gfx_text(mod_med, 16, 128, nm, text, card);
            gfx_fill(16 + gfx_text_w(mod_med, nm) + 1, 130, 2, 20, blue);
            gfx_text_c(mod_tiny, SAFE_W / 2, 180, z!("Letters on 2-9, 0 space"), dim, bg);
            gfx_text_c(mod_tiny, SAFE_W / 2, 196, z!("OK: save   Back: delete / leave"), dim, bg);
            return;
        }
        let n = mod_list_n();
        let mine = mod_zmine(CH_ZONE) != 0;
        let hint = if CH_ZONE == ZONE_MEM {
            if n != 0 {
                if mod_offer() != 0 { z!("8: save the shared channel") } else { z!("OK: listen   *: delete   #: rename   0: share   4: scan skip") }
            } else {
                z!("Tools > Save VFO adds channels")
            }
        } else if mine {
            if n != 0 { z!("OK: listen   #: edit   5: add   *: delete   2 8: move") } else { z!("5: add a channel here") }
        } else if CH_ZONE == 0 {
            z!("OK: listen   4: scan skip   1: find")
        } else {
            z!("OK: listen   P1 P2: zone   1: find")
        };
        mod_list_draw((&raw const CH_TITLE).cast(), hint);
        if n == 0 {
            mod_list_empty(
                IC_CHANNELS,
                green,
                z!("No channels yet"),
                if CH_ZONE == ZONE_MEM {
                    z!("Tools > Save VFO keeps what you hear")
                } else if mine {
                    z!("5 adds the one the radio is on")
                } else {
                    z!("This zone is empty")
                },
            );
        }
    }
}
extern "C" fn ch_draw(_full: c_int) {
    channels_draw();
}
unsafe fn view(sel: c_int, t: c_int, r: c_int) -> c_int {
    // the same view where it can be: the top moves only as far as the choice needs
    if sel < t {
        sel
    } else if sel >= t + r {
        sel - r + 1
    } else {
        t
    }
}
unsafe fn channels_key11(k: c_int) -> bool {
    unsafe {
        let mine = mod_zmine(CH_ZONE) != 0;
        let mut n = mod_list_n();
        let mut i = mod_list_sel();
        if k == K_1 {
            mod_open_find();
            return true;
        }
        if (k == K_3 || k == K_9) && n != 0 {
            let step = if k == K_9 { mod_lrows() } else { -mod_lrows() };
            let s = if i + step < 0 {
                0
            } else if i + step >= n {
                n - 1
            } else {
                i + step
            };
            let t = view(s, mod_list_top(), mod_lrows());
            mod_list_set_sel(s);
            mod_list_set_top(t);
            channels_draw();
            return true;
        }
        if k == K_7 && n != 0 {
            let (mut pz, mut pi) = (0, 0);
            if mod_prio(&mut pz, &mut pi) != 0 && pz == CH_ZONE && pi == i {
                mod_set_prio(-1, 0);
                toast(z!("Priority channel off"));
            } else {
                mod_set_prio(CH_ZONE, i);
                toast(if mod_prio_on() != 0 { z!("Priority channel set") } else { z!("Priority set: turn on Settings >\nScan & more > Priority ch.") });
            }
            return true;
        }
        if k == K_4 && n != 0 {
            let on = (mod_chan_skip(CH_ZONE, i) == 0) as c_int;
            if mod_chan_skip_set(CH_ZONE, i, on) != 0 {
                mod_list_row(i);
                toast(if on != 0 { z!("Left out of scans") } else { z!("Back in the scans") });
            } else {
                toast(z!("Yours, Memories and WaveX's channels only"));
            }
            return true;
        }
        if !mine {
            return false;
        }
        if k == K_HASH && n != 0 {
            mod_ched_edit(CH_ZONE, i);
            return true;
        }
        if k == K_5 {
            mod_ched_add(CH_ZONE);
            return true;
        }
        if k == K_STAR && n != 0 {
            if DEL_I == i && DEL_MS < 2000 {
                DEL_I = -1;
                let ok = mod_chan_remove(CH_ZONE, i);
                let keep = i;
                channels_open(CH_ZONE);
                n = mod_list_n();
                i = if keep < n { keep } else { n - 1 };
                if i < 0 {
                    i = 0;
                }
                mod_list_set_sel(i);
                mod_list_set_top(if i >= mod_lrows() { i - mod_lrows() + 1 } else { 0 });
                channels_draw();
                toast(if ok != 0 { z!("Deleted") } else { z!("Not deleted") });
                return true;
            }
            DEL_I = i;
            DEL_MS = 0;
            toast(z!("Press * again to delete"));
            return true;
        }
        if (k == K_2 || k == K_8) && n > 1 {
            let to = i + if k == K_8 { 1 } else { -1 };
            if to < 0 || to >= n {
                return true;
            }
            if mod_chan_move(CH_ZONE, i, to) != 0 {
                let t = view(to, mod_list_top(), mod_lrows());
                mod_list_set_sel(to);
                mod_list_set_top(t);
                channels_draw();
            } else {
                toast(z!("Not moved"));
            }
            return true;
        }
        false
    }
}
extern "C" fn ch_key(k: c_int) {
    unsafe {
        if CH_EDIT {
            let n = slen(&*(&raw const CH_NAME));
            if k >= K_0 && k <= 10 {
                const NT: [&[u8]; 10] = [b" 0", b"-/1", b"ABC2", b"DEF3", b"GHI4", b"JKL5", b"MNO6", b"PQRS7", b"TUV8", b"WXYZ9"];
                let d = k - K_0;
                let set = NT[d as usize];
                let m = set.len();
                if d == CH_TAP && CH_TAP_MS < 1000 && n != 0 {
                    CH_TAPI += 1;
                    if CH_TAPI >= m {
                        CH_TAPI = 0;
                    }
                    CH_NAME[n - 1] = set[CH_TAPI];
                } else if n < 11 {
                    CH_TAPI = 0;
                    CH_NAME[n] = set[0];
                    CH_NAME[n + 1] = 0;
                }
                CH_TAP = d;
                CH_TAP_MS = 0;
            } else if k == K_OK {
                if n != 0 {
                    mod_mem_rename(mod_list_sel(), (&raw const CH_NAME).cast());
                }
                CH_EDIT = false;
                channels_open(ZONE_MEM);
                toast(z!("Renamed"));
            }
            channels_draw();
            return;
        }
        if channels_key11(k) {
            return;
        }
        if k == K_8 && CH_ZONE == ZONE_MEM && mod_offer() != 0 {
            if mod_offer_save() != 0 {
                channels_open(ZONE_MEM);
                toast(z!("Shared channel saved"));
            } else {
                toast(z!("Memories full or bad channel"));
            }
            channels_draw();
            return;
        }
        if k == K_0 && mod_list_n() != 0 {
            toast(mod_share_chan(CH_ZONE, mod_list_sel()));
            return;
        }
        if k == K_HASH && CH_ZONE == ZONE_MEM && mod_list_n() != 0 {
            CH_EDIT = true;
            CH_NAME[0] = 0;
            CH_TAP = -1;
            channels_draw();
            return;
        }
        if k == K_OK && mod_list_n() != 0 {
            mod_select(CH_ZONE, mod_list_sel());
            mod_home();
            return;
        }
        if k == K_STAR && CH_ZONE == ZONE_MEM && mod_list_n() != 0 {
            mod_mem_delete(mod_list_sel());
            channels_open(ZONE_MEM);
            channels_draw();
            toast(z!("Deleted"));
            return;
        }
        if (k == K_P1 || k == K_P2) && mod_zcount() > 1 {
            channels_open(zmap_step(CH_ZONE, if k == K_P2 { 1 } else { -1 }));
            channels_draw();
            return;
        }
        mod_list_key(k);
    }
}
extern "C" fn ch_back() -> c_int {
    unsafe {
        if !CH_EDIT {
            return 0;
        }
        let n = slen(&*(&raw const CH_NAME));
        if n != 0 {
            CH_NAME[n - 1] = 0;
        } else {
            CH_EDIT = false;
        }
        CH_TAP = -1;
        channels_draw();
        1
    }
}
extern "C" fn ch_tick(ms: u32) {
    unsafe {
        CH_TAP_MS = CH_TAP_MS.wrapping_add(ms);
        DEL_MS = DEL_MS.wrapping_add(ms);
    }
}

// ---- the zones list
#[unsafe(no_mangle)]
pub extern "C" fn zones_open() {
    unsafe {
        zmap_build();
        ZDEL_Z = -1;
        zones_list_set(zmap_pos(mod_cur_zone()));
    }
}
unsafe fn zren_draw() {
    unsafe {
        let pal = gfx_pal;
        let (bg, card, text, dim) = (pal[0], pal[1], pal[4], pal[5]);
        let mut t = [0 as c_char; 80];
        let p = ps(t.as_mut_ptr(), (&raw const ZR_BUF).cast());
        ps(p, z!("_"));
        mod_title(z!("Zone name"));
        gfx_round(CARD_X, 70, CARD_W, 70, 14, card, bg);
        gfx_text_c(if gfx_text_w(mod_med, t.as_ptr()) <= CARD_W - 16 { mod_med } else { mod_small }, SAFE_W / 2, 94, t.as_ptr(), text, card);
        gfx_text_c(mod_tiny, SAFE_W / 2, 262, z!("0-9: letters   #: delete"), dim, bg);
        gfx_text_c(mod_tiny, SAFE_W / 2, 278, z!("OK: save   Back: leave it"), dim, bg);
    }
}
unsafe fn zone_hint() -> *const c_char {
    unsafe {
        let zn = if mod_list_n() != 0 && mod_list_sel() < ZMAP_N { ZMAP[mod_list_sel() as usize] as c_int } else { -1 };
        if zn >= 0 && mod_zmine(zn) != 0 {
            if ZDEL_Z == zn { z!("* again: delete this zone") } else { z!("OK: open   0: tick   #: new zone   *: delete   7: rename") }
        } else if zn >= 0 && mod_zcode(zn) != 0 {
            z!("OK: open   0: tick   5: copy to my zones")
        } else {
            z!("OK: open   0: tick   #: new zone")
        }
    }
}
extern "C" fn zones_draw(_full: c_int) {
    unsafe {
        if ZR_ON {
            zren_draw();
            return;
        }
        mod_list_draw(z!("Zones"), zone_hint());
    }
}
/// a zone's new name is being typed (its keys come first, Back included)
#[unsafe(no_mangle)]
pub extern "C" fn zones_typing() -> c_int {
    unsafe { ZR_ON as c_int }
}
extern "C" fn zones_key(k: c_int) {
    unsafe {
        if ZR_ON {
            let n = slen(&*(&raw const ZR_BUF));
            if k >= K_0 && k <= 10 {
                mod_multitap((&raw mut ZR_BUF).cast(), 16, k);
            } else if k == K_HASH {
                if n != 0 {
                    ZR_BUF[n - 1] = 0;
                }
                mod_tap_reset();
            } else if k == K_BACK {
                ZR_ON = false;
            } else if k == K_OK {
                ZR_ON = false;
                let ok = n != 0 && mod_zone_rename(ZR_Z, (&raw const ZR_BUF).cast()) != 0;
                zones_draw(1);
                if n != 0 {
                    toast(if ok { z!("Renamed") } else { z!("Not renamed") });
                }
                return;
            } else {
                return;
            }
            zones_draw(1);
            return;
        }
        let n = mod_list_n();
        let i = mod_list_sel();
        if k == K_HASH {
            let mut nm = [0 as c_char; 80];
            ps(nm.as_mut_ptr(), z!("My channels"));
            let zn = mod_zones_n();
            if zn != 0 {
                let p = ps(nm.as_mut_ptr(), z!("Zone "));
                pu(p, zn as u32 + 1);
            }
            let nz = mod_zone_new(nm.as_ptr());
            if nz < 0 {
                toast(z!("No room for another zone"));
                return;
            }
            channels_open(3 + nz);
            mod_set_app_channels();
            channels_draw();
            toast(z!("New zone: 5 adds a channel"));
            return;
        }
        if k == K_OK && n != 0 {
            channels_open(ZMAP[i as usize] as c_int);
            mod_set_app_channels();
            channels_draw();
            return;
        }
        if k == K_STAR && n != 0 && mod_zmine(ZMAP[i as usize] as c_int) != 0 {
            let zn = ZMAP[i as usize] as c_int;
            if ZDEL_Z != zn || DEL_MS > 3000 {
                ZDEL_Z = zn;
                DEL_MS = 0;
                zones_draw(1);
                return;
            }
            toast(z!("Deleting..."));
            let ok = mod_zone_delete(zn);
            ZDEL_Z = -1;
            zmap_build();
            zones_list_set(if i < ZMAP_N { i } else { ZMAP_N - 1 });
            toast(if ok != 0 { z!("Zone deleted") } else { z!("Couldn't delete it") });
            zones_draw(1);
            return;
        }
        if k == K_0 && n != 0 {
            let zn = ZMAP[i as usize] as c_int;
            let on = (mod_zone_ch(zn) == 0) as c_int;
            ZDEL_Z = -1;
            if mod_zone_ch_set(zn, on) == 0 {
                toast(z!("Couldn't save that"));
                return;
            }
            let moved = on != 0 && mod_zlen(zn) != 0 && (mod_is_vfo() != 0 || mod_zone_ch(mod_cur_zone()) == 0);
            if moved {
                mod_select(zn, 0);
            }
            zones_draw(1);
            toast(if on == 0 {
                z!("Out of channel mode")
            } else if moved {
                z!("In channel mode: on this zone now")
            } else if mod_zone_ch_count() > 1 {
                z!("In channel mode with the others")
            } else if mod_zlen(zn) != 0 {
                z!("In channel mode")
            } else {
                z!("In channel mode (no channels yet)")
            });
            return;
        }
        if k == K_7 && n != 0 && mod_zmine(ZMAP[i as usize] as c_int) != 0 {
            ZR_Z = ZMAP[i as usize] as c_int;
            ZR_ON = true;
            mod_tap_reset();
            copy((&raw mut ZR_BUF).cast(), mod_zname(ZR_Z), 16);
            zones_draw(1);
            return;
        }
        if k == K_STAR && n != 0 {
            let zn = ZMAP[i as usize] as c_int;
            toast(if zn == 0 {
                z!("Built in. Settings can hide it")
            } else if zn == ZONE_MEM {
                z!("Open it: * deletes a memory")
            } else if zn == ZONE_RPT {
                z!("Loaded from the PC page")
            } else if mod_zcode(zn) != 0 {
                z!("Old zone: 5 copies it")
            } else {
                z!("Part of this firmware")
            });
            return;
        }
        if k == K_5 && n != 0 && mod_zcode(ZMAP[i as usize] as c_int) != 0 {
            toast(z!("Copying..."));
            let nz = mod_zone_copy(ZMAP[i as usize] as c_int);
            zmap_build();
            zones_list_set(if nz >= 0 { zmap_pos(nz) } else { i });
            toast(if nz >= 0 { z!("Copied to your zones") } else { z!("No room for another zone") });
            zones_draw(1);
            return;
        }
        ZDEL_Z = -1;
        mod_list_key(k);
        if k == K_UP || k == K_DOWN {
            mod_list_hint(zone_hint());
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
pub static channels_module: Module = Module {
    open: None,
    draw: Some(ch_draw),
    key: Some(ch_key),
    back: Some(ch_back),
    action: None,
    tick: Some(ch_tick),
    key_raw: None,
    key_first: None,
    ptt: None,
    tx_begin: None,
    tx_end: None,
};
#[unsafe(no_mangle)]
pub static zones_module: Module = Module {
    open: None,
    draw: Some(zones_draw),
    key: Some(zones_key),
    back: None,
    action: None,
    tick: None,
    key_raw: None,
    key_first: None,
    ptt: None,
    tx_begin: None,
    tx_end: None,
};
