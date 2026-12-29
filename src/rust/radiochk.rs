// SPDX-License-Identifier: GPL-3.0-or-later
//! WaveX DM-32: Radio check (Apps > Tools > Radio check) as a whole app in Rust: what the chips report, for photos. The readings are
//! the firmware's (mod_rc_get takes them at one moment); this is the screen: every line gathered and the card's inside painted once
//! (issue #74). radiochk_app.c is its twin (`make RADIOCHK=c`); tests/radiochk_app_test.sh draws both and compares the pictures.
#![no_std]

use core::ffi::{c_char, c_int};

const CARD_X: c_int = 4;
const CARD_W: c_int = 212;
const K_OK: c_int = 13;
const K_8: c_int = 9;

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
pub struct Rc {
    section: i32,
    chip_id: i32,
    dbm: i32,
    quiet: i32,
    rssi_raw: i32,
    tone_on: i32,
    tone_rx: i32,
    noise: u32,
    open: u32,
    sub: u32,
    sub_found: u32,
    sub_n: u32,
    sub_tail: u32,
    ste_n: u32,
    flash_id: u32,
    ids: u32,
    zfound: u32,
    cal_page: u32,
    cal_rx: u32,
    cal_txc: u32,
    reg0: u32,
    reg1: u32,
    reg2: u32,
    dcs_c: i32,
    dcs_inv: i32,
    hz10: u32,
    pa0: u32,
    pa1: u32,
    pa2: u32,
    fm_chip: i32,
    rx_count: u32,
    frames_ok: u32,
    errors: u32,
    sys_mhz: u32,
    uart_div: u32,
    p25mode: i32,
    dsp_load: u32,
    p25_0: u32,
    p25_1: u32,
    p25_2: u32,
    battery_raw: i32,
    hz: u32,
    pll_fail: u32,
    codec_ready: i32,
    codec: [u8; 56],
    st: i32,
    ns: u32,
    crash_magic: i32,
    crash_count: u32,
    vec: u32,
    pc: u32,
    stack_low: u32,
    stack_low_warn: i32,
    stack_free: u32,
    chunks: u32,
    underruns: u32,
    ds_dev: i32,
}
unsafe extern "C" {
    static gfx_pal: [u16; 9];
    static mod_tiny: *const Font;
    static mod_small: *const Font;
    fn mod_title(s: *const c_char);
    fn mod_put_s(p: *mut u8, s: *const c_char) -> *mut u8;
    fn mod_put_u(p: *mut u8, v: u32, digits: c_int, pad: c_char) -> *mut u8;
    fn mod_put_freq(p: *mut u8, hz: u32, decimals: c_int) -> *mut u8;
    fn mod_rc_get(r: *mut Rc);
    fn mod_rc_selftest() -> c_int;
    fn mod_rc_dstar() -> c_int;
    fn ui_toast(s: *const c_char);
    fn mod_tiny_h() -> c_int;
    fn mod_fit_item(it: *mut Item, buf: *mut u8, f: *const Font, x: c_int, y: c_int, s: *const u8, fg: u16, right: c_int);
    fn gfx_round(x: c_int, y: c_int, w: c_int, h: c_int, r: c_int, c: u16, bg: u16);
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
const HX: &[u8; 16] = b"0123456789ABCDEF";
const SP: c_char = b' ' as c_char;
const ZERO: c_char = b'0' as c_char;

unsafe fn cat(p: *mut u8, s: &[u8]) -> *mut u8 {
    unsafe {
        let mut i = 0;
        while i < s.len() {
            p.add(i).write(s[i]);
            i += 1;
        }
        p.add(s.len())
    }
}
unsafe fn hex(mut p: *mut u8, v: u32, top: i32) -> *mut u8 {
    unsafe {
        let mut k = top;
        while k >= 0 {
            p.write(HX[((v >> k) & 15) as usize]);
            p = p.add(1);
            k -= 4;
        }
        p
    }
}
unsafe fn len(p: *const u8) -> usize {
    unsafe {
        let mut n = 0;
        while *p.add(n) != 0 {
            n += 1;
        }
        n
    }
}
unsafe fn ps(p: *mut u8, s: *const c_char) -> *mut u8 {
    unsafe { mod_put_s(p, s) }
}
unsafe fn pu(p: *mut u8, v: u32) -> *mut u8 {
    unsafe { mod_put_u(p, v, 1, SP) }
}
unsafe fn cut(p: *mut u8) {
    unsafe { p.write(0) }
}

unsafe fn draw_all(full: bool) {
    unsafe {
        let mut r: Rc = core::mem::zeroed();
        mod_rc_get(&mut r);
        let mut t = [0u8; 96];
        let tp = t.as_mut_ptr();
        if full {
            mod_title(z!("Radio check"));
            gfx_round(CARD_X, 48, CARD_W, 262, 14, pal(1), pal(0));
        }
        let mut it = [Item { f: core::ptr::null(), x: 0, y: 0, fg: 0, s: core::ptr::null() }; 12];
        let mut bf = [[0u8; 96]; 12];
        let mut ni: usize = 0;
        // RC_ADD: the text copied (at most 95 characters) into its own buffer
        macro_rules! add {
            ($f:expr, $x:expr, $y:expr, $c:expr) => {{
                let mut i = 0;
                while i < 95 && t[i] != 0 {
                    bf[ni][i] = t[i];
                    i += 1;
                }
                bf[ni][i] = 0;
                it[ni] = Item { f: $f, x: $x as i16, y: $y as i16, fg: $c, s: bf[ni].as_ptr().cast() };
                ni += 1;
            }};
        }
        macro_rules! fit {
            ($f:expr, $x:expr, $y:expr, $c:expr, $r:expr) => {{
                let (itp, bp) = (&raw mut it[ni], bf[ni].as_mut_ptr());
                mod_fit_item(itp, bp, $f, $x, $y, tp, $c, $r);
                ni += 1;
            }};
        }
        let mut y: c_int = 52;
        let mut p = ps(tp, z!("RF section "));
        ps(p, if r.section == b'A' as i32 { z!("A  FD6818") } else if r.section == b'B' as i32 { z!("B  FD6818B") } else { z!("- (no lock: no TX)") });
        if r.chip_id != 0 && r.chip_id != 0x4819 && r.chip_id != 0x4829 {
            let q = tp.add(len(tp));
            p = cat(q, b"  ID ");
            p = hex(p, r.chip_id as u32, 12);
            cut(p);
        }
        add!(mod_small, 16, y, if r.section == b'-' as i32 { RED } else { pal(4) });
        y += 24;
        p = ps(tp, z!("Signal "));
        p = ps(p, if r.dbm < 0 { z!("-") } else { z!("") });
        p = pu(p, if r.dbm < 0 { (-r.dbm) as u32 } else { r.dbm as u32 });
        p = ps(p, z!("  quiet "));
        p = ps(p, if r.quiet < 0 { z!("-") } else { z!("") });
        p = pu(p, if r.quiet < 0 { (-r.quiet) as u32 } else { r.quiet as u32 });
        p = ps(p, z!("  raw "));
        pu(p, r.rssi_raw as u32);
        fit!(mod_small, 16, y, pal(4), 206);
        y += 24;
        if r.tone_on != 0 {
            p = ps(tp, z!("Nz "));
            p = pu(p, r.noise);
            p = ps(p, if r.open != 0 { z!(" open ") } else { z!(" shut ") });
            p = hex(p, r.sub, 12);
            p = ps(p, z!(" F"));
            p = pu(p, r.sub_found);
            p.write(b'/');
            p = pu(p.add(1), r.sub_n);
            p = ps(p, z!(" T"));
            p = pu(p, r.sub_tail);
            cut(p);
        } else {
            p = ps(tp, z!("Noise "));
            p = pu(p, r.noise);
            p = ps(p, if r.open != 0 { z!("  open") } else { z!("  closed") });
            p = ps(p, z!("  tails cut "));
            pu(p, r.ste_n);
        }
        {
            let sm = r.tone_on != 0;
            let (f, x, yy) = if sm { (mod_tiny, 10, y + 3) } else { (mod_small, 16, y) };
            fit!(f, x, yy, if r.open != 0 { GREEN } else { pal(4) }, 214);
            y += 24;
        }
        p = ps(tp, z!("Flash "));
        p = hex(p, r.flash_id, 20);
        p = ps(p, z!("  IDs "));
        p = pu(p, r.ids);
        cut(p);
        add!(mod_small, 16, y, if r.flash_id != 0 { pal(4) } else { RED });
        y += 24;
        p = ps(tp, z!("Z"));
        p = pu(p, r.zfound);
        if r.cal_page != 0 {
            p = ps(p, z!(" Cal "));
            p = hex(p, r.cal_page, 16);
            p = ps(p, z!(" rx"));
            p = pu(p, r.cal_rx);
            p.write(b'/');
            pu(p.add(1), r.cal_txc);
        } else {
            ps(p, z!("  Cal: none"));
        }
        fit!(mod_small, 16, y, if r.cal_page != 0 { pal(4) } else { RED }, 206);
        y += 24;
        if r.tone_rx != 0 {
            p = tp;
            let v = [r.reg0, r.reg1, r.reg2];
            let mut i = 0;
            while i < 3 {
                p.write(b"89A"[i]);
                p.add(1).write(b' ');
                p = hex(p.add(2), v[i], 12);
                p.write(b' ');
                p = p.add(1);
                i += 1;
            }
            let c = r.dcs_c as u32;
            if c != 0 {
                p.write(b'D');
                p.add(1).write(b'0' + (c >> 6) as u8);
                p.add(2).write(b'0' + ((c >> 3) & 7) as u8);
                p.add(3).write(b'0' + (c & 7) as u8);
                p.add(4).write(if r.dcs_inv != 0 { b'I' } else { b'N' });
                p = p.add(5);
            } else if v[0] & 0x8000 == 0 {
                let hz10 = r.hz10;
                p = pu(p, hz10 / 10);
                p.write(b'.');
                p.add(1).write(b'0' + (hz10 % 10) as u8);
                p = ps(p.add(2), z!("Hz"));
            }
            cut(p);
        } else {
            p = ps(tp, z!("PA L/M/H "));
            p = pu(p, r.pa0);
            p.write(b'/');
            p = pu(p.add(1), r.pa1);
            p.write(b'/');
            pu(p.add(1), r.pa2);
        }
        add!(mod_tiny, 16, y + 2, pal(4));
        y += 20;
        p = ps(tp, z!("FM "));
        p = ps(p, if r.fm_chip < 0 { z!("-") } else if r.fm_chip != 0 { z!("ok") } else { z!("none") });
        p = ps(p, z!("  Cable "));
        p = pu(p, r.rx_count);
        p = ps(p, z!(" ok"));
        p = pu(p, r.frames_ok);
        if r.errors != 0 {
            p = ps(p, z!(" err"));
            p = pu(p, r.errors);
        }
        if r.uart_div != 45 {
            p = ps(p, z!(" "));
            p = pu(p, r.sys_mhz);
            p = ps(p, z!("/"));
            p = pu(p, r.uart_div);
        }
        cut(p);
        fit!(mod_small, 16, y, if r.fm_chip == 0 { RED } else if r.uart_div != 45 || r.errors != 0 { ORANGE } else { pal(4) }, 206);
        y += 24;
        if r.p25mode != 0 {
            p = ps(tp, z!("DSP "));
            p = pu(p, r.dsp_load);
            p = ps(p, z!("%  dem "));
            p = pu(p, r.p25_0);
            p = ps(p, z!(" fec "));
            p = pu(p, r.p25_1);
            p = ps(p, z!(" voc "));
            pu(p, r.p25_2);
        } else {
            p = ps(tp, z!("Battery ADC "));
            p = pu(p, r.battery_raw as u32);
            p = ps(p, z!("  DSP "));
            p = pu(p, r.dsp_load);
            ps(p, z!("%  "));
        }
        add!(mod_small, 16, y, pal(4));
        y += 24;
        p = ps(tp, z!("Freq "));
        p = mod_put_freq(p, r.hz, 4);
        p = ps(p, z!("  no-lock "));
        p = pu(p, r.pll_fail);
        // 1.8 (GitHub #175): the last digital transmission's slots that were late, of those sent; a trimmed D-STAR deviation
        if r.chunks != 0 {
            p = ps(p, z!("  TX late "));
            p = pu(p, r.underruns);
            p = cat(p, b"/");
            p = pu(p, r.chunks);
        }
        if r.ds_dev != 1000 {
            p = ps(p, z!("  DS "));
            p = pu(p, r.ds_dev as u32);
        }
        cut(p);
        fit!(mod_small, 16, y, if r.underruns != 0 { ORANGE } else { pal(4) }, 206);
        y += 24;
        {
            let mut ct = [0u8; 80];
            let cp = ct.as_mut_ptr();
            p = ps(cp, z!("Codec: "));
            let mut i = 0;
            while i < 50 && r.codec[i] != 0 {
                p.add(i).write(r.codec[i]);
                i += 1;
            }
            p.add(i).write(0);
            let (itp, bp) = (&raw mut it[ni], bf[ni].as_mut_ptr());
            mod_fit_item(itp, bp, mod_tiny, 16, y + 2, cp, if r.codec_ready != 0 { GREEN } else { ORANGE }, 206);
            ni += 1;
        }
        let mut st = r.st;
        p = ps(tp, z!("Settings: "));
        if r.crash_magic != 0 && r.crash_count != 0 {
            p = ps(tp, z!("Crash "));
            p = pu(p, r.crash_count);
            p = ps(p, z!("x  v"));
            p = pu(p, r.vec);
            p = ps(p, z!(" at "));
            p = hex(p, r.pc, 28);
            cut(p);
            st = 0;
        } else if st < 0 {
            ps(p, z!("loaded, none saved yet"));
        } else {
            p = ps(p, if st != 0 { z!("saved OK (") } else { z!("SAVE FAILED (") });
            p = pu(p, r.ns);
            ps(p, z!(")"));
        }
        if r.stack_low_warn != 0 {
            p = tp.add(len(tp));
            p = ps(p, z!("  Stack low "));
            p = pu(p, r.stack_low);
            ps(p, z!(" B"));
            st = 0;
        } else if !(r.crash_magic != 0 && r.crash_count != 0) && r.stack_free != 0 {
            p = tp.add(len(tp));
            p = ps(p, z!("  Stack "));
            p = pu(p, r.stack_free / 1024);
            p.write(b'.');
            p = mod_put_u(p.add(1), (r.stack_free % 1024) * 10 / 1024, 1, ZERO);
            ps(p, z!("k"));
        }
        add!(mod_tiny, 16, y + 22, if st == 0 { RED } else { pal(5) });
        gfx_text_panel(10, 52, 204, y + 22 + mod_tiny_h() - 52, pal(1), it.as_ptr(), ni as c_int);
    }
}
extern "C" fn draw(full: c_int) {
    unsafe { draw_all(full != 0) }
}
extern "C" fn key(k: c_int) {
    unsafe {
        if k == K_8 {
            // 1.8: the D-STAR transmit deviation, for tests against a hotspot's BER
            let mut m = [0u8; 40];
            let mp = m.as_mut_ptr();
            let mut p = cat(mp, b"D-STAR TX dev ");
            p = pu(p, mod_rc_dstar() as u32);
            p = cat(p, b" Hz");
            cut(p);
            ui_toast(mp.cast());
            draw_all(true);
            return;
        }
        if k == K_OK && mod_rc_selftest() != 0 {
            draw_all(true);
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
pub static radiochk_module: Module = Module {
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
