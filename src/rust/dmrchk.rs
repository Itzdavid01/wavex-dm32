// SPDX-License-Identifier: GPL-3.0-or-later
//! WaveX DM-32: DMR check (Apps > Digital > DMR check) as a whole app in Rust: what this radio's DMR modem received and sent, for photos.
//! The counters, the modem and its keys are the firmware's (mod_dc_get takes the readings); this is the two pages (key 0: the last data
//! packet and control messages in hex) and the keys. dmrchk_app.c is its twin (`make DMRCHK=c`); tests/dmrchk_app_test.sh compares the two.
#![no_std]

use core::ffi::{c_char, c_int};

const SAFE_W: c_int = 220;
const CARD_X: c_int = 4;
const CARD_W: c_int = 212;
const K_0: c_int = 1;
const K_OK: c_int = 13;

const fn rgb(r: u16, g: u16, b: u16) -> u16 {
    ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3)
}
const GREEN: u16 = rgb(48, 209, 88);
const ORANGE: u16 = rgb(255, 159, 10);
const RED: u16 = rgb(255, 69, 58);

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
pub struct Dc {
    on: i32,
    section: i32,
    cc: i32,
    ts: i32,
    any: i32,
    cc_auto: i32,
    tx: i32,
    bset: i32,
    bset_kept: i32,
    lvl: i32,
    call_active: i32,
    call_group: i32,
    def: u32,
    use_: u32,
    voice: u32,
    lc: u32,
    term: u32,
    fec: u32,
    call_src: u32,
    call_dst: u32,
    call_cc: u32,
    phase: u32,
    phase_bad: u32,
    phase_now: u32,
    rfmode: u32,
    info: u32,
    info_bad: u32,
    err: u32,
    tk: u32,
    sent: u32,
    rfn: u32,
    pa: u32,
    pll_fail: u32,
    restarts: u32,
    stalls: u32,
    stuck: u32,
    stale: u32,
    nosync: u32,
    moves: u32,
    sys_ints: u32,
    ticks: u32,
    cap_shown: i32,
    cap_crc_bad: i32,
    cap_ncsbk: i32,
    cap_n: u32,
    hdr: [u8; 10],
    pkt: [u8; 48],
    csbk: [[u8; 10]; 3],
}
unsafe extern "C" {
    static gfx_pal: [u16; 9];
    static mod_tiny: *const Font;
    static mod_small: *const Font;
    fn mod_title(s: *const c_char);
    fn mod_put_s(p: *mut u8, s: *const c_char) -> *mut u8;
    fn mod_put_u(p: *mut u8, v: u32, digits: c_int, pad: c_char) -> *mut u8;
    fn mod_dc_get(r: *mut Dc);
    fn mod_dc_reset();
    fn mod_dc_clearcap();
    fn mod_dc_key(k: c_int, toast: *mut *const c_char) -> c_int;
    fn ui_toast(s: *const c_char);
    fn mod_fit_item(it: *mut Item, buf: *mut u8, f: *const Font, x: c_int, y: c_int, s: *const u8, fg: u16, right: c_int);
    fn gfx_text_w(f: *const Font, s: *const c_char) -> c_int;
    fn gfx_round(x: c_int, y: c_int, w: c_int, h: c_int, r: c_int, c: u16, bg: u16);
    fn gfx_text_panel(x: c_int, y: c_int, w: c_int, h: c_int, bg: u16, it: *const Item, n: c_int);
    fn gfx_text_c(f: *const Font, cx: c_int, y: c_int, s: *const c_char, fg: u16, bg: u16) -> c_int;
}
macro_rules! z {
    ($s:expr) => {
        concat!($s, "\0").as_ptr().cast::<c_char>()
    };
}
fn pal(i: usize) -> u16 {
    unsafe { gfx_pal[i] }
}
const HX: &[u8; 16] = b"0123456789ABCDEF";
const SP: c_char = b' ' as c_char;
const ZERO: c_char = b'0' as c_char;
static mut DCK_PAGE: u32 = 0;

unsafe fn ps(p: *mut u8, s: *const c_char) -> *mut u8 {
    unsafe { mod_put_s(p, s) }
}
unsafe fn pu(p: *mut u8, v: u32) -> *mut u8 {
    unsafe { mod_put_u(p, v, 1, SP) }
}
unsafe fn put_hex(mut p: *mut u8, v: u32, digits: i32) -> *mut u8 {
    unsafe {
        let mut i = 4 * (digits - 1);
        while i >= 0 {
            p.write(HX[((v >> i) & 15) as usize]);
            p = p.add(1);
            i -= 4;
        }
        p.write(0);
        p
    }
}
unsafe fn put_hexb(mut p: *mut u8, b: &[u8], n: usize) -> *mut u8 {
    unsafe {
        let mut i = 0;
        while i < n {
            p = put_hex(p, b[i] as u32, 2);
            i += 1;
        }
        p.write(0);
        p
    }
}
unsafe fn put_phase(mut p: *mut u8, ph: u32) -> *mut u8 {
    unsafe {
        let mut hi = ((ph >> 16) & 0x3FFF) as i32;
        let mut lo = (ph & 0x3FFF) as i32;
        if hi & 0x2000 != 0 {
            hi -= 0x4000;
        }
        if lo & 0x2000 != 0 {
            lo -= 0x4000;
        }
        p.write(if hi < 0 { b'-' } else { b'+' });
        p = pu(p.add(1), if hi < 0 { (-hi) as u32 } else { hi as u32 });
        p.write(b' ');
        p.add(1).write(if lo < 0 { b'-' } else { b'+' });
        pu(p.add(2), if lo < 0 { (-lo) as u32 } else { lo as u32 })
    }
}
unsafe fn dck_line(y: &mut c_int, t: *const u8, c: u16, tiny: bool) {
    unsafe {
        let mut it = Item { f: core::ptr::null(), x: 0, y: 0, fg: 0, s: core::ptr::null() };
        let mut b = [0u8; 64];
        if tiny || 16 + gfx_text_w(mod_small, t.cast()) > 210 {
            mod_fit_item(&mut it, b.as_mut_ptr(), mod_tiny, 12, *y + if tiny { 1 } else { 3 }, t, c, 212);
        } else {
            mod_fit_item(&mut it, b.as_mut_ptr(), mod_small, 16, *y, t, c, 999);
        }
        gfx_text_panel(8, *y, 204, if tiny { 18 } else { 22 }, pal(1), &it, 1);
        *y += if tiny { 19 } else { 23 };
    }
}
unsafe fn cap_draw(c: &Dc) {
    unsafe {
        let mut t = [0u8; 96];
        let tp = t.as_mut_ptr();
        let mut y: c_int = 52;
        let st = if c.cap_shown != 0 {
            z!("read")
        } else if c.cap_crc_bad != 0 {
            z!("CRC bad")
        } else if c.cap_n != 0 {
            z!("not read")
        } else {
            z!("no blocks")
        };
        let have = c.hdr[0] != 0 || c.hdr[1] != 0 || c.hdr[2] != 0 || c.hdr[5] != 0;
        if have {
            let mut p = ps(tp, z!("Data DPF "));
            p = pu(p, (c.hdr[0] & 0x0F) as u32);
            p = ps(p, z!(" SAP "));
            p = pu(p, (c.hdr[1] >> 4) as u32);
            p = ps(p, z!(" blk "));
            p = pu(p, (c.hdr[8] & 0x7F) as u32);
            p = ps(p, z!("  "));
            ps(p, st);
        } else {
            ps(tp, z!("Data: none yet"));
        }
        dck_line(&mut y, tp, if !have { pal(5) } else if c.cap_shown != 0 { GREEN } else { ORANGE }, false);
        if have {
            let mut p = ps(tp, if c.hdr[0] & 0x80 != 0 { z!("TG ") } else { z!("to ") });
            p = pu(p, (c.hdr[2] as u32) << 16 | (c.hdr[3] as u32) << 8 | c.hdr[4] as u32);
            p = ps(p, z!(" from "));
            p = pu(p, (c.hdr[5] as u32) << 16 | (c.hdr[6] as u32) << 8 | c.hdr[7] as u32);
            p = ps(p, z!(" len "));
            pu(p, c.cap_n);
        } else {
            t[0] = 0;
        }
        dck_line(&mut y, tp, pal(4), false);
        let p = ps(tp, z!("H  "));
        if have {
            put_hexb(p, &c.hdr, 10);
        } else {
            p.write(0);
        }
        let empty = [0u8; 1];
        dck_line(&mut y, if have { tp } else { empty.as_ptr() }, pal(4), true);
        let mut off: i32 = 0;
        while off < 48 {
            let n = c.cap_n as i32;
            let mut k = if n > off { if n - off < 10 { n - off } else { 10 } } else { 0 };
            if off + k > 48 {
                k = 48 - off;
            }
            if k != 0 {
                let mut p = mod_put_u(tp, off as u32, 2, ZERO);
                p = ps(p, z!(" "));
                put_hexb(p, &c.pkt[off as usize..], k as usize);
            } else {
                t[0] = 0;
            }
            dck_line(&mut y, tp, pal(4), true);
            off += 10;
        }
        let mut i = 0;
        while i < 3 {
            if i < c.cap_ncsbk {
                let mut p = ps(tp, z!("C"));
                p = pu(p, i as u32 + 1);
                p = ps(p, z!(" "));
                put_hexb(p, &c.csbk[i as usize], 10);
            } else {
                t[0] = 0;
            }
            dck_line(&mut y, tp, pal(4), true);
            i += 1;
        }
    }
}
unsafe fn draw_all(full: bool) {
    unsafe {
        let mut r: Dc = core::mem::zeroed();
        mod_dc_get(&mut r);
        let mut t = [0u8; 96];
        let tp = t.as_mut_ptr();
        if full {
            mod_title(z!("DMR check"));
            gfx_round(CARD_X, 48, CARD_W, 262, 14, pal(1), pal(0));
        }
        if *(&raw const DCK_PAGE) != 0 {
            cap_draw(&r);
            if full {
                gfx_text_c(mod_tiny, SAFE_W / 2, 291, z!("0 back to the counters   OK clear"), pal(5), pal(1));
            }
            return;
        }
        let mut y: c_int = 52;
        let on = r.on != 0;
        let mut p = ps(tp, z!("RF "));
        p.write(r.section as u8);
        p.add(1).write(0);
        p = p.add(1);
        if on {
            p = ps(p, z!("  CC"));
            p = pu(p, r.cc as u32);
            p = ps(p, z!(" TS"));
            p = pu(p, r.ts as u32);
            p = ps(p, if r.any != 0 { z!("  any CC") } else { z!("  CC match") });
            if r.cc_auto != 0 {
                ps(p, z!(" (auto)"));
            }
        } else {
            ps(p, z!("  not on DMR (SK1 sets it)"));
        }
        dck_line(&mut y, tp, if on { pal(4) } else { ORANGE }, false);
        p = ps(tp, z!("RX slots "));
        p = pu(p, r.def);
        p = ps(p, z!("  good "));
        pu(p, r.use_);
        dck_line(&mut y, tp, if r.use_ != 0 { GREEN } else if r.def != 0 { RED } else { pal(4) }, false);
        p = ps(tp, z!("voice "));
        p = pu(p, r.voice);
        p = ps(p, z!("  LC "));
        p = pu(p, r.lc);
        p = ps(p, z!("  end "));
        p = pu(p, r.term);
        p = ps(p, z!("  fec "));
        pu(p, r.fec);
        dck_line(&mut y, tp, pal(4), false);
        p = ps(tp, z!("from "));
        p = pu(p, r.call_src);
        p = ps(p, if r.call_group != 0 { z!(" > TG ") } else { z!(" > ID ") });
        p = pu(p, r.call_dst);
        p = ps(p, z!("  cc"));
        pu(p, r.call_cc);
        dck_line(&mut y, tp, if r.call_active != 0 { GREEN } else { pal(5) }, false);
        p = ps(tp, z!("AF burst "));
        p = put_phase(p, r.phase);
        p = ps(p, z!("  bad "));
        p = put_phase(p, r.phase_bad);
        p.write(0);
        dck_line(&mut y, tp, pal(4), true);
        {
            let m = r.rfmode;
            p = ps(tp, z!("AF now "));
            p = put_phase(p, r.phase_now);
            p = ps(p, z!(" g"));
            p = put_hex(p, (m >> 16) & 0xFF, 2);
            if on && r.bset != 0 {
                p = ps(p, z!(" s"));
                p.write(b'0' + r.bset as u8);
                p.add(1).write(if r.bset_kept != 0 { b'k' } else { b'a' });
                p = p.add(2);
                p.write(0);
            }
            if on && r.bset != 0 {
                let mut l = r.lvl;
                p.write(b' ');
                p = p.add(1);
                if l < 0 {
                    p.write(b'-');
                    p = p.add(1);
                    l = -l;
                }
                p = pu(p, l as u32);
                p.write(0);
            }
        }
        dck_line(&mut y, tp, pal(4), true);
        p = put_hex(tp, r.info, 8);
        p.write(b' ');
        p = put_hex(p.add(1), r.info_bad, 8);
        p = ps(p, z!(" err "));
        p = pu(p, r.err >> 24);
        p.write(b'/');
        pu(p.add(1), r.err & 0xFF);
        dck_line(&mut y, tp, pal(4), true);
        p = ps(tp, z!("TX slots "));
        p = pu(p, r.tk);
        p = ps(p, z!("  sent "));
        pu(p, r.sent);
        dck_line(&mut y, tp, if r.tx != 0 && r.tk == 0 { RED } else if r.tx != 0 { ORANGE } else { pal(4) }, false);
        p = ps(tp, z!("rf "));
        p = pu(p, r.rfn);
        p = ps(p, z!("  pa "));
        p = pu(p, r.pa);
        p = ps(p, z!("  no-lock "));
        pu(p, r.pll_fail);
        dck_line(&mut y, tp, if r.sent != 0 && (r.rfn == 0 || r.pa == 0) { RED } else { pal(4) }, false);
        p = ps(tp, z!("rst "));
        p = pu(p, r.restarts);
        p = ps(p, z!(" stall "));
        p = pu(p, r.stalls);
        p = ps(p, z!(" lost "));
        p = pu(p, r.stuck);
        p = ps(p, z!(" stale "));
        p = pu(p, r.stale);
        if r.bset != 0 {
            p = ps(p, z!(" ns "));
            p = pu(p, r.nosync);
            p.write(b'/');
            pu(p.add(1), r.moves);
        }
        dck_line(&mut y, tp, if r.stalls != 0 || r.stuck != 0 { ORANGE } else { pal(4) }, true);
        p = ps(tp, z!("ints "));
        p = pu(p, r.sys_ints);
        p = ps(p, z!(" slots "));
        p = pu(p, r.ticks);
        p = ps(p, z!(" m "));
        put_hex(p, r.rfmode, 8);
        dck_line(&mut y, tp, pal(4), true);
        if full {
            gfx_text_c(mod_tiny, SAFE_W / 2, 291, z!("5 CC 1/3 gain 7 pol 9 set OK clr 0 raw"), pal(5), pal(1));
        }
    }
}
extern "C" fn draw(full: c_int) {
    unsafe { draw_all(full != 0) }
}
extern "C" fn key(k: c_int) {
    unsafe {
        if k == K_0 {
            *(&raw mut DCK_PAGE) = *(&raw const DCK_PAGE) ^ 1;
            draw_all(true);
            return;
        }
        if *(&raw const DCK_PAGE) != 0 {
            if k == K_OK {
                mod_dc_clearcap();
                draw_all(false);
            }
            return;
        }
        if k == K_OK {
            mod_dc_reset();
            draw_all(false);
            return;
        }
        let mut tst: *const c_char = core::ptr::null();
        if mod_dc_key(k, &mut tst) == 0 {
            return;
        }
        draw_all(false);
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
pub static dmrchk_module: Module = Module {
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
