// SPDX-License-Identifier: GPL-3.0-or-later
//! WaveX DM-32: P25 (Digital > P25 trunking) as a whole app in Rust: a live monitor of the receiver (conventional and trunked): what PTT sends
//! (NAC, talk group, ID), the frequency and what is heard, the three last calls and the receiver's numbers. The keys type a talk group (*) or a NAC
//! (#), turn trunking on (0), filter (1), set the systems (2 3), skip (4) and hold (5) a talk group. The readings (mod_p25_get), the log of recent
//! calls and what the keys do to the radio and the settings are the firmware's (mod_p25_key); this is the screen. p25_app.c is its twin
//! (`make P25=c`); tests/p25_app_test.sh draws both and compares the pictures.
#![no_std]

use core::ffi::{c_char, c_int};

const SAFE_W: c_int = 220;
const CARD_X: c_int = 4;
const CARD_W: c_int = 212;

const fn rgb(r: u16, g: u16, b: u16) -> u16 {
    ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3)
}
const GREEN: u16 = rgb(48, 209, 88);
const ORANGE: u16 = rgb(255, 159, 10);
const RED: u16 = rgb(255, 69, 58);
const PURPLE: u16 = rgb(191, 90, 242);
const CYAN: u16 = rgb(46, 183, 255);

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
pub struct P25 {
    gone: u32,
    on: u32,
    editing: u32,
    tg_edit: u32,
    nac_edit: u32,
    nac_n: u32,
    rx: u32,
    hz: u32,
    tx: u32,
    nac_now: u32,
    tg_now: u32,
    id_now: u32,
    trunking: u32,
    tvoice: u32,
    thz: u32,
    cc_lost: u32,
    t_seen: u32,
    t_sysid: u32,
    t_site: u32,
    oob: u32,
    grants: u32,
    phase2: u32,
    t_enc: u32,
    oob_hz: u32,
    phase2_tg: u32,
    tsbks: u32,
    lockouts: u32,
    system: u32,
    filter_tg: u32,
    p_nac: u32,
    lc_ok: u32,
    group: u32,
    tg: u32,
    dst: u32,
    src: u32,
    es_ok: u32,
    alg: u32,
    prot: u32,
    ldus: u32,
    bad: u32,
    dsp: u32,
    encrypted: u32,
    nlog: u32,
    mode: u32,
    mode_name: [u8; 16],
    tgline: [u8; 56],
    logt: [[u8; 64]; 3],
}
unsafe extern "C" {
    static gfx_pal: [u16; 9];
    static mod_tiny: *const Font;
    static mod_small: *const Font;
    static mod_med: *const Font;
    fn mod_title(s: *const c_char);
    fn mod_put_s(p: *mut u8, s: *const c_char) -> *mut u8;
    fn mod_put_u(p: *mut u8, v: u32, digits: c_int, pad: c_char) -> *mut u8;
    fn mod_put_freq(p: *mut u8, hz: u32, decimals: c_int) -> *mut u8;
    fn mod_p25_get(r: *mut P25);
    fn mod_p25_key(k: c_int, after: *mut *const c_char) -> c_int;
    fn mod_p25_back() -> c_int;
    fn ui_toast(s: *const c_char);
    fn mod_fit_item(it: *mut Item, buf: *mut u8, f: *const Font, x: c_int, y: c_int, s: *const u8, fg: u16, right: c_int);
    fn gfx_text_w(f: *const Font, s: *const c_char) -> c_int;
    fn gfx_round(x: c_int, y: c_int, w: c_int, h: c_int, r: c_int, c: u16, bg: u16);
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
const HX: &[u8; 16] = b"0123456789ABCDEF";
const SP: c_char = b' ' as c_char;

unsafe fn ps(p: *mut u8, s: *const c_char) -> *mut u8 {
    unsafe { mod_put_s(p, s) }
}
unsafe fn pu(p: *mut u8, v: u32) -> *mut u8 {
    unsafe { mod_put_u(p, v, 1, SP) }
}
unsafe fn put_hex3(mut p: *mut u8, v: u32) -> *mut u8 {
    unsafe {
        let mut i: i32 = 8;
        while i >= 0 {
            p.write(HX[((v >> i) & 15) as usize]);
            p = p.add(1);
            i -= 4;
        }
        p
    }
}
struct Panel {
    it: [Item; 6],
    bf: [[u8; 96]; 6],
    n: usize,
}
impl Panel {
    fn new() -> Panel {
        Panel { it: [Item { f: core::ptr::null(), x: 0, y: 0, fg: 0, s: core::ptr::null() }; 6], bf: [[0; 96]; 6], n: 0 }
    }
    unsafe fn add(&mut self, f: *const Font, x: c_int, y: c_int, s: *const u8, fg: u16) {
        unsafe {
            let n = self.n;
            let mut i = 0;
            while i < 95 {
                let c = s.add(i).read();
                if c == 0 {
                    break;
                }
                self.bf[n][i] = c;
                i += 1;
            }
            self.bf[n][i] = 0;
            self.it[n] = Item { f, x: x as i16, y: y as i16, fg, s: self.bf[n].as_ptr().cast() };
            self.n = n + 1;
        }
    }
    unsafe fn addc(&mut self, f: *const Font, y: c_int, s: *const u8, fg: u16) {
        unsafe { self.add(f, SAFE_W / 2 - gfx_text_w(f, s.cast()) / 2, y, s, fg) }
    }
}

unsafe fn draw_all(mut full: bool) {
    unsafe {
        let mut r: P25 = core::mem::zeroed();
        mod_p25_get(&raw mut r);
        if r.gone != 0 {
            full = true;
        }
        let on = r.on != 0;
        if full {
            mod_title(z!("P25"));
            gfx_text_c(
                mod_tiny,
                SAFE_W / 2,
                278,
                if r.editing == 2 {
                    z!("NAC: P1 P2 for A-F   # heard   OK sets")
                } else if on {
                    z!("*: TG   #: NAC   0: trunking   1: filter")
                } else {
                    z!("OK: listen to P25 here")
                },
                pal(5),
                pal(0),
            );
            if on {
                gfx_text_c(mod_tiny, SAFE_W / 2, 293, z!("2 3: systems   4: skip TG   5: hold TG"), pal(5), pal(0));
            }
        }
        let mut tb = [0u8; 96];
        let t = tb.as_mut_ptr();
        let mut pn = Panel::new();
        // what PTT sends
        let mut p = ps(t, if r.tx != 0 { z!("SENDING  NAC ") } else { z!("TX  NAC ") });
        if r.editing == 2 {
            let mut i = r.nac_n as i32 * 4 - 4;
            while i >= 0 {
                p.write(HX[((r.nac_edit >> i) & 15) as usize]);
                p = p.add(1);
                i -= 4;
            }
            p.write(b'_');
            p = p.add(1);
        } else {
            p = put_hex3(p, r.nac_now);
        }
        p = ps(p, z!("  TG "));
        if r.editing == 1 {
            p = pu(p, r.tg_edit);
            p.write(b'_');
            p = p.add(1);
            p.write(0);
        } else {
            p = pu(p, r.tg_now);
        }
        p = ps(p, z!("  ID "));
        if r.id_now != 0 {
            pu(p, r.id_now);
        } else {
            ps(p, z!("not set"));
        }
        pn.addc(mod_tiny, 262, t, if r.tx != 0 { RED } else if r.editing != 0 { ORANGE } else { pal(4) });
        gfx_text_panel(0, 260, SAFE_W, 16, pal(0), pn.it.as_ptr(), pn.n as c_int);
        if full {
            gfx_round(CARD_X, 46, CARD_W, 92, 14, pal(1), pal(0));
        }
        pn = Panel::new();
        p = mod_put_freq(t, r.hz, 4);
        ps(p, z!(" MHz"));
        pn.add(mod_med, 14, 52, t, pal(4));
        if !on {
            p = ps(t, z!("Off: the radio is on "));
            ps(p, r.mode_name.as_ptr().cast());
        } else if r.trunking != 0 {
            if r.tvoice != 0 {
                p = ps(t, if r.rx != 0 { z!("TRUNK CALL  ") } else { z!("TRUNK  ") });
                mod_put_freq(p, r.thz, 4);
            } else if r.cc_lost != 0 {
                ps(t, z!("Control ch. lost: trying"));
            } else if r.t_seen != 0 {
                p = ps(t, z!("Control ch.  sys "));
                p = put_hex3(p, r.t_sysid);
                p = ps(p, z!(" site "));
                pu(p, r.t_site);
            } else {
                ps(t, z!("Trunk: finding control ch."));
            }
        } else if r.rx != 0 {
            ps(t, z!("IN CALL"));
        } else {
            ps(t, z!("Listening"));
        }
        pn.add(mod_small, 14, 76, t, if !on { pal(5) } else if r.rx != 0 { GREEN } else if r.trunking != 0 { PURPLE } else { pal(4) });
        if on {
            let mut nb = [0u8; 12];
            let n = nb.as_mut_ptr();
            p = ps(n, z!("NAC "));
            p = put_hex3(p, r.p_nac);
            p.write(0);
            if r.lc_ok != 0 {
                if r.group != 0 {
                    ps(t, r.tgline.as_ptr().cast());
                } else {
                    p = ps(t, z!("To "));
                    pu(p, r.dst);
                }
            } else {
                ps(t, n.cast());
            }
            let k = pn.n;
            mod_fit_item(&raw mut pn.it[k], pn.bf[k].as_mut_ptr(), mod_small, 14, 96, t, CYAN, 200);
            pn.n = k + 1;
            if r.es_ok != 0 && r.alg != 0x80 {
                p = ps(t, z!("Encrypted (alg "));
                p.write(HX[(r.alg >> 4) as usize & 15]);
                p.add(1).write(HX[(r.alg & 15) as usize]);
                p = ps(p.add(2), z!(")"));
            } else if r.prot != 0 {
                p = ps(t, z!("Encrypted"));
            } else if r.lc_ok != 0 && r.src != 0 {
                p = ps(t, z!("From "));
                p = pu(p, r.src);
            } else {
                p = ps(t, if r.ldus != 0 { z!("Clear voice") } else { z!("No P25 heard yet") });
            }
            if r.lc_ok != 0 && 14 + gfx_text_w(mod_small, t.cast()) + gfx_text_w(mod_small, z!("   ")) + gfx_text_w(mod_small, n.cast()) <= 200 {
                p = ps(p, z!("   "));
                ps(p, n.cast());
            }
            pn.add(mod_small, 14, 116, t, if r.encrypted != 0 { ORANGE } else { pal(4) });
        }
        gfx_text_panel(12, 50, 198, 85, pal(1), pn.it.as_ptr(), pn.n as c_int);
        // the log
        if full {
            gfx_round(CARD_X, 144, CARD_W, 86, 14, pal(1), pal(0));
        }
        pn = Panel::new();
        pn.add(mod_tiny, 14, 148, z!("RECENT CALLS").cast(), pal(5));
        if r.nlog == 0 {
            pn.add(mod_small, 14, 168, z!("None yet").cast(), pal(5));
        }
        let mut i = 0usize;
        while i < r.nlog as usize && pn.n < 6 {
            pn.add(mod_small, 14, 166 + (i as c_int) * 20, r.logt[i].as_ptr(), if i != 0 { pal(5) } else { pal(4) });
            i += 1;
        }
        gfx_text_panel(12, 146, 197, 79, pal(1), pn.it.as_ptr(), pn.n as c_int);
        // the receiver's numbers
        pn = Panel::new();
        if on {
            if r.trunking != 0 {
                if r.oob != 0 && r.grants <= r.oob + r.phase2 + r.t_enc {
                    p = ps(t, z!("Calls on "));
                    p = mod_put_freq(p, r.oob_hz, 3);
                    ps(p, z!(": out of range"));
                } else if r.phase2 != 0 && r.grants <= r.oob + r.phase2 + r.t_enc {
                    p = ps(t, z!("Phase 2: can't follow TG "));
                    pu(p, r.phase2_tg);
                } else {
                    p = ps(t, z!("Blocks "));
                    p = pu(p, r.tsbks);
                    p = ps(p, z!("  calls "));
                    p = pu(p, r.grants);
                    if r.t_enc != 0 {
                        p = ps(p, z!("  enc "));
                        p = pu(p, r.t_enc);
                    }
                    if r.lockouts != 0 {
                        p = ps(p, z!("  skip "));
                        p = pu(p, r.lockouts);
                    }
                    if r.system != 0 {
                        p = ps(p, z!("  sys "));
                        p = pu(p, r.system);
                    }
                    ps(p, if r.filter_tg != 0 { z!("  TG only") } else { z!("") });
                }
            } else {
                p = ps(t, z!("Frames "));
                p = pu(p, r.ldus);
                p = ps(p, z!("  errors "));
                p = pu(p, r.bad);
                p = ps(p, z!("  LC "));
                p = pu(p, r.lc_ok);
                p = ps(p, z!("  DSP "));
                p = pu(p, r.dsp);
                ps(p, z!("%"));
            }
            pn.addc(mod_tiny, 240, t, if r.trunking != 0 && r.phase2 != 0 { ORANGE } else { pal(5) });
        }
        gfx_text_panel(0, 236, SAFE_W, 20, pal(0), pn.it.as_ptr(), pn.n as c_int);
    }
}
extern "C" fn draw(full: c_int) {
    unsafe { draw_all(full != 0) }
}
extern "C" fn key(k: c_int) {
    unsafe {
        let mut after: *const c_char = core::ptr::null();
        let r = mod_p25_key(k, &raw mut after);
        if r == 0 {
            return;
        }
        draw_all(r == 2);
        if !after.is_null() {
            ui_toast(after);
        }
    }
}
extern "C" fn back() -> c_int {
    unsafe {
        let r = mod_p25_back();
        if r == 0 {
            return 0;
        }
        draw_all(r == 2);
        1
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
pub static p25_module: Module = Module {
    open: None,
    draw: Some(draw),
    key: Some(key),
    back: Some(back),
    action: None,
    tick: None,
    key_raw: None,
    key_first: None,
    ptt: None,
    tx_begin: None,
    tx_end: None,
};
