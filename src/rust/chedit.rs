// SPDX-License-Identifier: GPL-3.0-or-later
//! WaveX DM-32: the channel editor (your zones) as a whole app in Rust, its screen included: Up/Down field, P1 P2 / OK change, digits
//! type, Back saves, * cancels. 1.7: the rows follow the channel's mode, each digital mode with its own settings (chmode.h). "Default"
//! is the radio's own setting (Contacts, Settings), so a field left alone works as before. It is chedit_app.c's twin (`make CHEDIT=c`;
//! a build without M17 uses the twin); tests/chedit_mod_test.sh draws both and compares the pictures and checks the numbers and the
//! channel's layout against the C headers. No range slices (the build leaves core's panic functions out), no `%` by a variable (the
//! chip has no divide). `unsafe` is only at the border with C. A panic is one trap instruction (rust.mk).
#![no_std]

use core::ffi::{c_char, c_int};

const K_0: c_int = 1;
const K_9: c_int = 10;
const K_STAR: c_int = 11;
const K_HASH: c_int = 12;
const K_OK: c_int = 13;
const K_BACK: c_int = 14;
const K_UP: c_int = 15;
const K_DOWN: c_int = 16;
const K_P1: c_int = 17;
const K_P2: c_int = 18;
const CH_RXG: c_int = 16;
const M17REF_N: c_int = 243;
const DREF_N_REF: c_int = 295;
const DREF_N_XRF: c_int = 612;
const DREF_N_DCS: c_int = 548;
const CHM_DMR: u8 = 1;
const CHM_NXDN: u8 = 2;
const CHM_P25: u8 = 3;
const CHM_NXDN96: u8 = 4;
const CHM_DPMR: u8 = 5;
const CHM_YSF: u8 = 6;
const CHM_M17: u8 = 7;
const CHM_DSTAR: u8 = 8;
const TGN_DMR: c_int = 1;
const TGN_P25: c_int = 2;
const TGN_NXDN: c_int = 3;
const TGN_DPMR: c_int = 4;
const TGN_YSF: c_int = 5;
const DS_DIRECT: c_int = 31;
const DSR_NONE: c_int = 0;
const DSR_REF: c_int = 1;
const DSR_XRF: c_int = 2;
const DSR_DCS: c_int = 3;
const M17TO_ALL: c_int = 1;
const M17TO_ECHO: c_int = 2;
const DSUR_CQ: c_int = 1;
const DSUR_ECHO: c_int = 2;

/// radio.h's chan_t, field for field (tests/chedit_mod_test.sh compares the size and every place with the C header's)
#[repr(C)]
#[derive(Clone, Copy)]
pub struct Chan {
    name: [u8; 17],
    rx: u32,
    tx: u32,
    rx_tone: u16,
    tx_tone: u16,
    digital: u8,
    wide: u8,
    cc: u8,
    ts: u8,
    group: u8,
    tg: u32,
    power: u8,
    sq: u8,
    am: u8,
    rxg: u8,
    skip: u8,
    xt: [u8; 4],
    xb: [u8; 5],
    x28: u8,
}
// radio.h's chan_t: its size and each place (tests/chedit_mod_test.sh reads these numbers from the header)
const CHAN_LAYOUT: [usize; 20] = [60, 0, 20, 24, 28, 30, 32, 33, 34, 35, 36, 40, 44, 45, 46, 47, 48, 49, 53, 58];
const _: () = {
    use core::mem::{offset_of, size_of};
    let o = [
        size_of::<Chan>(), offset_of!(Chan, name), offset_of!(Chan, rx), offset_of!(Chan, tx), offset_of!(Chan, rx_tone),
        offset_of!(Chan, tx_tone), offset_of!(Chan, digital), offset_of!(Chan, wide), offset_of!(Chan, cc), offset_of!(Chan, ts),
        offset_of!(Chan, group), offset_of!(Chan, tg), offset_of!(Chan, power), offset_of!(Chan, sq), offset_of!(Chan, am),
        offset_of!(Chan, rxg), offset_of!(Chan, skip), offset_of!(Chan, xt), offset_of!(Chan, xb), offset_of!(Chan, x28),
    ];
    let mut i = 0;
    while i < 20 {
        assert!(o[i] == CHAN_LAYOUT[i]);
        i += 1;
    }
};
const CHAN0: Chan = Chan {
    name: [0; 17],
    rx: 0,
    tx: 0,
    rx_tone: 0,
    tx_tone: 0,
    digital: 0,
    wide: 0,
    cc: 0,
    ts: 0,
    group: 0,
    tg: 0,
    power: 0,
    sq: 0,
    am: 0,
    rxg: 0,
    skip: 0,
    xt: [0; 4],
    xb: [0; 5],
    x28: 0,
};

#[repr(C)]
pub struct Font {
    _private: [u8; 0],
}
unsafe extern "C" {
    fn mod_put_s(p: *mut c_char, s: *const c_char) -> *mut c_char;
    fn mod_put_u(p: *mut c_char, v: u32, digits: c_int, pad: c_char) -> *mut c_char;
    fn mod_put_freq(p: *mut c_char, hz: u32, decimals: c_int) -> *mut c_char;
    fn mod_multitap(s: *mut c_char, max: c_int, k: c_int);
    fn mod_put_tone(p: *mut c_char, t: u16) -> *mut c_char;
    fn mod_put_hex3(p: *mut c_char, v: c_int) -> *mut c_char;
    fn mod_parse_mhz(b: *const c_char) -> u32;
    fn mod_tap_reset();
    fn mod_mt_hit(d: c_int) -> c_int;
    fn mod_mt_note(d: c_int);
    fn mod_ctcss(i: c_int) -> u16;
    fn mod_dcs(i: c_int) -> u16;
    fn mod_m17_refl(i: c_int) -> *const c_char;
    fn mod_dstar_refl(i: c_int) -> *const c_char;
    fn mod_open_ched();
    fn mod_set_app_channels();
    fn mod_list_clear();
    fn mod_list_set(n: c_int, sel: c_int, f: extern "C" fn(c_int, *mut c_char, *mut c_char));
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
    fn ui_toast(s: *const c_char);
    fn channels_open(z: c_int);
    fn channels_draw();
    fn zone_mine_index(z: c_int) -> c_int;
    fn zone_len(z: c_int) -> c_int;
    fn chans_add(z: c_int, at: c_int, c: *const Chan) -> c_int;
    fn chans_set(z: c_int, i: c_int, c: *const Chan) -> c_int;
    fn chans_rxg(n: c_int, name: *mut c_char, tg: *mut u32) -> c_int;
    fn chans_tg_name(kind: c_int, n: u32) -> *const c_char;
    fn chans_tg_step(kind: c_int, from: u32, dir: c_int) -> u32;
    fn radio_ysf_vw_default() -> c_int;
    fn dpmr_id_put(p: *mut c_char, id: u32) -> *mut c_char;
    fn dpmr_id_parse(s: *const c_char) -> u32;
    fn chm_reset(c: *mut Chan);
    fn chm_has_tg(mode: c_int) -> c_int;
    fn chm_has_rxg(mode: c_int) -> c_int;
    fn chm_nac_rx(c: *const Chan) -> c_int;
    fn chm_nac_tx(c: *const Chan) -> c_int;
    fn chm_set_nac_rx(c: *mut Chan, v: c_int);
    fn chm_set_nac_tx(c: *mut Chan, v: c_int);
    fn chm_ran_rx(c: *const Chan) -> c_int;
    fn chm_ran_tx(c: *const Chan) -> c_int;
    fn chm_set_ran_rx(c: *mut Chan, v: c_int);
    fn chm_set_ran_tx(c: *mut Chan, v: c_int);
    fn chm_dpmr_cc(c: *const Chan) -> c_int;
    fn chm_set_dpmr_cc(c: *mut Chan, v: c_int);
    fn chm_own_id(c: *const Chan) -> u32;
    fn chm_set_own_id(c: *mut Chan, id: u32);
    fn chm_selective(c: *const Chan) -> c_int;
    fn chm_set_selective(c: *mut Chan, on: c_int);
    fn chm_dgid_tx(c: *const Chan) -> c_int;
    fn chm_set_dgid_tx(c: *mut Chan, d: c_int);
    fn chm_dgid_rx(c: *const Chan) -> c_int;
    fn chm_set_dgid_rx(c: *mut Chan, d: c_int);
    fn chm_room(c: *const Chan) -> u32;
    fn chm_set_room(c: *mut Chan, r: u32);
    fn chm_ysf_vw(c: *const Chan) -> c_int;
    fn chm_set_ysf_vw(c: *mut Chan, v: c_int);
    fn chm_can(c: *const Chan) -> c_int;
    fn chm_set_can(c: *mut Chan, v: c_int);
    fn chm_can_only(c: *const Chan) -> c_int;
    fn chm_set_can_only(c: *mut Chan, on: c_int);
    fn chm_m17_to(c: *const Chan) -> c_int;
    fn chm_set_m17_to(c: *mut Chan, v: c_int);
    fn chm_m17_refl(c: *const Chan, name: *mut c_char, module: *mut c_char) -> c_int;
    fn chm_set_m17_refl(c: *mut Chan, name: *const c_char, module: c_char) -> c_int;
    fn chm_ds_route(c: *const Chan) -> c_int;
    fn chm_set_ds_route(c: *mut Chan, r: c_int);
    fn chm_ds_rpt(c: *const Chan, call: *mut c_char) -> c_int;
    fn chm_set_ds_rpt(c: *mut Chan, call: *const c_char) -> c_int;
    fn chm_ds_ur(c: *const Chan) -> c_int;
    fn chm_set_ds_ur(c: *mut Chan, v: c_int);
    fn chm_ds_refl(c: *const Chan) -> u32;
    fn chm_set_ds_refl(c: *mut Chan, v: u32);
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

// the rows (a field of the channel)
const EF_NAME: u8 = 0;
const EF_RX: u8 = 1;
const EF_TX: u8 = 2;
const EF_MODE: u8 = 3;
const EF_WIDE: u8 = 4;
const EF_RXT: u8 = 5;
const EF_TXT: u8 = 6;
const EF_TG: u8 = 7;
const EF_CC: u8 = 8;
const EF_TS: u8 = 9;
const EF_GRP: u8 = 10;
const EF_RXG: u8 = 11;
const EF_SQ: u8 = 12;
const EF_POW: u8 = 13;
const EF_SCAN: u8 = 14;
const EF_ID: u8 = 15;
const EF_NAC: u8 = 16;
const EF_TNAC: u8 = 17;
const EF_SEL: u8 = 18;
const EF_RAN: u8 = 19;
const EF_TRAN: u8 = 20;
const EF_DCC: u8 = 21;
const EF_DGTX: u8 = 22;
const EF_DGRX: u8 = 23;
const EF_ROOM: u8 = 24;
const EF_CAN: u8 = 25;
const EF_CANONLY: u8 = 26;
const EF_M17TO: u8 = 27;
const EF_M17REF: u8 = 28;
const EF_M17MOD: u8 = 29;
const EF_DSROUTE: u8 = 30;
const EF_DSRPT: u8 = 31;
const EF_DSUR: u8 = 32;
const EF_DSREF: u8 = 33;
const EF_DSNUM: u8 = 34;
const EF_DSMOD: u8 = 35;
const EF_YSFVW: u8 = 36;
const EF_N: usize = 37;
struct Labels([*const c_char; EF_N]);
unsafe impl Sync for Labels {}
static LABEL: Labels = Labels([
    z!("Name"), z!("Receive"), z!("Transmit"), z!("Mode"), z!("Width"), z!("RX tone"), z!("TX tone"), z!("Talk group"), z!("Color code"),
    z!("Timeslot"), z!("Call"), z!("RX list"), z!("Squelch"), z!("Power"), z!("Scan"),
    z!("My ID"), z!("NAC"), z!("TX NAC"), z!("Hear"), z!("RAN"), z!("TX RAN"), z!("Color code"), z!("DG-ID TX"), z!("DG-ID RX"), z!("Room"),
    z!("CAN"), z!("Hear"), z!("Talk to"), z!("Reflector"), z!("Module"), z!("Route"), z!("Repeater"), z!("To (UR)"), z!("Reflector"), z!("Ref number"), z!("Ref module"), z!("Voice"),
]);
const ED_MODES: [u8; 11] = [0, 100, 101, 1, 2, 3, 4, 5, 6, 7, 8];
const ED_NMODES: c_int = 11;
const END: u8 = 0xFF;
const ER_FM: [u8; 11] = [EF_NAME, EF_RX, EF_TX, EF_MODE, EF_WIDE, EF_RXT, EF_TXT, EF_SQ, EF_POW, EF_SCAN, END];
const ER_RX: [u8; 7] = [EF_NAME, EF_RX, EF_MODE, EF_WIDE, EF_SQ, EF_SCAN, END];
const ER_DMR: [u8; 13] = [EF_NAME, EF_RX, EF_TX, EF_MODE, EF_CC, EF_TS, EF_TG, EF_GRP, EF_RXG, EF_ID, EF_POW, EF_SCAN, END];
const ER_P25: [u8; 14] = [EF_NAME, EF_RX, EF_TX, EF_MODE, EF_NAC, EF_TNAC, EF_TG, EF_GRP, EF_RXG, EF_SEL, EF_ID, EF_POW, EF_SCAN, END];
const ER_NXDN: [u8; 14] = [EF_NAME, EF_RX, EF_TX, EF_MODE, EF_RAN, EF_TRAN, EF_TG, EF_GRP, EF_RXG, EF_SEL, EF_ID, EF_POW, EF_SCAN, END];
const ER_DPMR: [u8; 13] = [EF_NAME, EF_RX, EF_TX, EF_MODE, EF_DCC, EF_TG, EF_GRP, EF_RXG, EF_SEL, EF_ID, EF_POW, EF_SCAN, END];
const ER_YSF: [u8; 11] = [EF_NAME, EF_RX, EF_TX, EF_MODE, EF_YSFVW, EF_DGTX, EF_DGRX, EF_ROOM, EF_POW, EF_SCAN, END];
const ER_M17: [u8; 12] = [EF_NAME, EF_RX, EF_TX, EF_MODE, EF_CAN, EF_CANONLY, EF_M17TO, EF_M17REF, EF_M17MOD, EF_POW, EF_SCAN, END];
const ER_DS: [u8; 13] = [EF_NAME, EF_RX, EF_TX, EF_MODE, EF_DSROUTE, EF_DSRPT, EF_DSUR, EF_DSREF, EF_DSNUM, EF_DSMOD, EF_POW, EF_SCAN, END];

static mut ED_C: Chan = CHAN0;
static mut ED_O: Chan = CHAN0;
static mut ED_MZ: c_int = 0;
static mut ED_I: c_int = 0;
static mut ED_TYPING: bool = false;
static mut ED_BUF: [u8; 16] = [0; 16];
static mut ED_BACK_APP: c_int = 0;
static mut ED_ROWS: [u8; 20] = [0; 20];
static mut ED_NR: c_int = 0;
static mut ED_MSG: *const c_char = core::ptr::null();
static mut ED_DSK: c_int = 0;

unsafe fn ed_say(s: *const c_char) {
    unsafe { ED_MSG = s }
}
unsafe fn c() -> *mut Chan {
    (&raw mut ED_C).cast()
}
fn slen(s: &[u8]) -> usize {
    let mut n = 0;
    while n < s.len() && s[n] != 0 {
        n += 1;
    }
    n
}
fn mode_txt(m: c_int) -> *const c_char {
    if m == 100 {
        return z!("AM (RX)");
    }
    if m == 101 {
        return z!("SSB (RX)");
    }
    match m {
        1 => z!("DMR"),
        2 => z!("NXDN"),
        3 => z!("P25"),
        4 => z!("NXDN96"),
        5 => z!("dPMR"),
        6 => z!("YSF"),
        7 => z!("M17"),
        8 => z!("D-STAR"),
        _ => z!("FM"),
    }
}
fn mode_of(ch: &Chan) -> c_int {
    if ch.digital != 0 {
        ch.digital as c_int
    } else if ch.am == 1 {
        100
    } else if ch.am == 2 {
        101
    } else {
        0
    }
}
/// Off, the 50 CTCSS tones, then the 208 DCS codes (normal, inverted)
unsafe fn tone_step(t: u16, dir: c_int) -> u16 {
    unsafe {
        let mut i: c_int = 0;
        if t & 0x8000 != 0 {
            let mut k = 0;
            while k < 104 {
                if mod_dcs(k) == (t & 0x1FF) {
                    i = 51 + k + if t & 0x4000 != 0 { 104 } else { 0 };
                }
                k += 1;
            }
        } else {
            let mut k = 0;
            while k < 51 {
                if mod_ctcss(k) == t {
                    i = k;
                }
                k += 1;
            }
        }
        i = i + dir;
        if i < 0 {
            i += 259;
        }
        if i >= 259 {
            i -= 259;
        }
        if i < 51 {
            return mod_ctcss(i);
        }
        i -= 51;
        let inv = i >= 104;
        if inv {
            i -= 104;
        }
        0x8000 | if inv { 0x4000 } else { 0 } | mod_dcs(i)
    }
}
unsafe fn shown(f: u8) -> bool {
    unsafe {
        match f {
            EF_DSRPT => {
                let r = chm_ds_route(c());
                r >= 1 && r <= 26
            }
            EF_DSNUM | EF_DSMOD => ds_kind(chm_ds_refl(c())) != DSR_NONE || ED_DSK != 0,
            EF_M17MOD => {
                let mut nm = [0 as c_char; 8];
                chm_m17_refl(c(), nm.as_mut_ptr(), core::ptr::null_mut()) != 0
            }
            _ => true,
        }
    }
}
fn ds_kind(v: u32) -> c_int {
    ((v >> 10) & 3) as c_int
}
fn ds_num(v: u32) -> c_int {
    (v & 1023) as c_int
}
fn ds_mod(v: u32) -> c_int {
    ((v >> 12) & 31) as c_int
}
fn ds_refl(kind: c_int, num: c_int, md: c_int) -> u32 {
    (num as u32) | (kind as u32) << 10 | (md as u32) << 12
}
/// the mode's rows; the row in use stays the same field where it can
unsafe fn ed_build() {
    unsafe {
        let had = mod_list_n() > 0;
        let cur = if had && mod_list_sel() < ED_NR { ED_ROWS[mod_list_sel() as usize] } else { EF_NAME };
        let m = mode_of(&*c());
        let r: &[u8] = if m == 100 || m == 101 {
            &ER_RX
        } else if m == CHM_DMR as c_int {
            &ER_DMR
        } else if m == CHM_P25 as c_int {
            &ER_P25
        } else if m == CHM_NXDN as c_int || m == CHM_NXDN96 as c_int {
            &ER_NXDN
        } else if m == CHM_DPMR as c_int {
            &ER_DPMR
        } else if m == CHM_YSF as c_int {
            &ER_YSF
        } else if m == CHM_M17 as c_int {
            &ER_M17
        } else if m == CHM_DSTAR as c_int {
            &ER_DS
        } else {
            &ER_FM
        };
        ED_NR = 0;
        let mut j = 0;
        while r[j] != END {
            if shown(r[j]) {
                ED_ROWS[ED_NR as usize] = r[j];
                ED_NR += 1;
            }
            j += 1;
        }
        let mut sel = 0;
        let mut top = mod_list_top();
        let mut i = 0;
        while i < ED_NR {
            if ED_ROWS[i as usize] == cur {
                sel = i;
            }
            i += 1;
        }
        mod_list_set(ED_NR, sel, ed_row);
        if had {
            // the same view where it can be (a row that comes or goes moves only the rows below it)
            if top > ED_NR - mod_lrows() {
                top = ED_NR - mod_lrows();
            }
            if top < 0 {
                top = 0;
            }
            if sel >= top && sel < top + mod_lrows() {
                mod_list_set_top(top);
            }
        }
    }
}
/// the talk group names that go with the mode (chans.h)
unsafe fn ed_kind() -> c_int {
    unsafe {
        match (*c()).digital {
            CHM_DMR => TGN_DMR,
            CHM_P25 => TGN_P25,
            CHM_NXDN | CHM_NXDN96 => TGN_NXDN,
            CHM_DPMR => TGN_DPMR,
            _ => 0,
        }
    }
}
fn ed_dec(hz: u32) -> c_int {
    if hz % 100 == 0 {
        4
    } else if hz % 10 == 0 {
        5
    } else {
        6
    }
}
/// "3100 USA" (the saved name, if any)
unsafe fn put_named(p: *mut c_char, kind: c_int, n: u32) -> *mut c_char {
    unsafe {
        let mut q = if kind == TGN_DPMR { dpmr_id_put(p, n) } else { pu(p, n) };
        let nm = if kind != 0 { chans_tg_name(kind, n) } else { core::ptr::null() };
        if !nm.is_null() {
            *q = b' ' as c_char;
            q = q.add(1);
            q = ps(q, nm);
        }
        q
    }
}
unsafe fn field_f(i: c_int) -> u8 {
    unsafe { if i < ED_NR { ED_ROWS[i as usize] } else { EF_NAME } }
}
extern "C" fn ed_row(i: c_int, a: *mut c_char, b: *mut c_char) {
    unsafe {
        let f = field_f(i);
        let ch = &*c();
        let m = ch.digital;
        let mut lab = LABEL.0[f as usize];
        if f == EF_TG {
            lab = if m == CHM_DPMR {
                z!("Talk to")
            } else if ch.group != 0 {
                z!("Talk group")
            } else {
                z!("Private ID")
            };
        }
        ps(a, lab);
        if ED_TYPING && i == mod_list_sel() {
            let p = ps(b, (&raw const ED_BUF).cast());
            ps(p, z!("_"));
            return;
        }
        let mut nm = [0 as c_char; 8];
        if f == EF_ID && m == CHM_DPMR && chm_own_id(c()) != 0 {
            dpmr_id_put(b, chm_own_id(c()));
            return;
        }
        match f {
            EF_NAME => {
                ps(b, ch.name.as_ptr().cast());
            }
            EF_RX => {
                mod_put_freq(b, ch.rx, ed_dec(ch.rx));
            }
            EF_TX => {
                if ch.tx == 0 {
                    ps(b, z!("RX only"));
                } else if ch.tx == ch.rx {
                    ps(b, z!("Same"));
                } else {
                    mod_put_freq(b, ch.tx, ed_dec(ch.tx));
                }
            }
            EF_MODE => {
                ps(b, mode_txt(mode_of(ch)));
            }
            EF_WIDE => {
                ps(b, if ch.wide != 0 { z!("Wide") } else { z!("Narrow") });
            }
            EF_RXT => {
                mod_put_tone(b, ch.rx_tone);
            }
            EF_TXT => {
                mod_put_tone(b, ch.tx_tone);
            }
            EF_TG => {
                if ch.tg == 0 {
                    ps(b, if m == CHM_DMR { z!("-") } else { z!("Default") });
                } else if m == CHM_DPMR && ch.tg == 0xFF_FFFF {
                    ps(b, z!("All call"));
                } else if (m == CHM_P25 || m == CHM_NXDN || m == CHM_NXDN96) && ch.tg == 65535 && ch.group != 0 {
                    ps(b, z!("All call"));
                } else if ch.group != 0 || m == CHM_DPMR {
                    put_named(b, ed_kind(), ch.tg);
                } else {
                    pu(b, ch.tg);
                }
            }
            EF_CC => {
                pu(b, ch.cc as u32);
            }
            EF_TS => {
                ps(b, if ch.ts == 2 { z!("2") } else { z!("1") });
            }
            EF_GRP => {
                ps(b, if ch.group != 0 { z!("Group") } else { z!("Private") });
            }
            EF_RXG => {
                if ch.rxg == 0 {
                    ps(b, z!("None"));
                } else {
                    let mut n9 = [0 as c_char; 9];
                    let mut p = pu(b, ch.rxg as u32);
                    chans_rxg(ch.rxg as c_int, n9.as_mut_ptr(), core::ptr::null_mut());
                    if n9[0] != 0 {
                        *p = b' ' as c_char;
                        p = p.add(1);
                        ps(p, n9.as_ptr());
                    }
                }
            }
            EF_SQ => {
                if ch.sq == 0 {
                    ps(b, z!("Default"));
                } else {
                    pu(b, (ch.sq - 1) as u32);
                }
            }
            EF_POW => {
                ps(b, if ch.power == 1 { z!("Low") } else if ch.power == 2 { z!("Mid") } else if ch.power == 3 { z!("High") } else { z!("Default") });
            }
            EF_SCAN => {
                ps(b, if ch.skip != 0 { z!("Skip") } else { z!("On") });
            }
            EF_ID => {
                if chm_own_id(c()) == 0 {
                    ps(b, z!("Default"));
                } else {
                    pu(b, chm_own_id(c()));
                }
            }
            EF_NAC => {
                let v = chm_nac_rx(c());
                if v < 0 {
                    ps(b, z!("Default"));
                } else if v >= 0xF7E {
                    ps(b, z!("Any (F7E)"));
                } else {
                    mod_put_hex3(b, v);
                }
            }
            EF_TNAC => {
                let v = chm_nac_tx(c());
                if v < 0 {
                    ps(b, z!("Same"));
                } else {
                    mod_put_hex3(b, v);
                }
            }
            EF_SEL => {
                ps(b, if chm_selective(c()) != 0 { z!("My calls") } else { z!("Every call") });
            }
            EF_RAN => {
                let v = chm_ran_rx(c());
                if v < 0 {
                    ps(b, z!("Default"));
                } else if v == 0 {
                    ps(b, z!("Any (0)"));
                } else {
                    pu(b, v as u32);
                }
            }
            EF_TRAN => {
                let v = chm_ran_tx(c());
                if v < 0 {
                    ps(b, z!("Same"));
                } else {
                    pu(b, v as u32);
                }
            }
            EF_DCC => {
                let v = chm_dpmr_cc(c());
                if v < 0 {
                    ps(b, z!("Default"));
                } else {
                    pu(b, v as u32);
                }
            }
            EF_DGTX => {
                let v = chm_dgid_tx(c());
                if v < 0 {
                    ps(b, z!("Default"));
                } else {
                    mod_put_u(b, v as u32, 2, b'0' as c_char);
                }
            }
            EF_DGRX => {
                let v = chm_dgid_rx(c());
                if v == 0 {
                    ps(b, z!("Open (all)"));
                } else {
                    mod_put_u(b, v as u32, 2, b'0' as c_char);
                }
            }
            EF_ROOM => {
                if chm_room(c()) == 0 {
                    ps(b, z!("None"));
                } else {
                    put_named(b, TGN_YSF, chm_room(c()));
                }
            }
            EF_YSFVW => {
                let v = chm_ysf_vw(c());
                ps(
                    b,
                    if v < 0 {
                        if radio_ysf_vw_default() != 0 { z!("Default (VW)") } else { z!("Default (DN)") }
                    } else if v != 0 {
                        z!("VW")
                    } else {
                        z!("DN")
                    },
                );
            }
            EF_CAN => {
                let v = chm_can(c());
                if v < 0 {
                    ps(b, z!("Default"));
                } else {
                    pu(b, v as u32);
                }
            }
            EF_CANONLY => {
                ps(b, if chm_can_only(c()) != 0 { z!("This CAN") } else { z!("Every CAN") });
            }
            EF_M17TO => {
                let v = chm_m17_to(c());
                ps(b, if v == M17TO_ALL { z!("@ALL") } else if v == M17TO_ECHO { z!("ECHO") } else { z!("Default") });
            }
            EF_M17REF => {
                if chm_m17_refl(c(), nm.as_mut_ptr(), core::ptr::null_mut()) != 0 {
                    ps(b, nm.as_ptr());
                } else {
                    ps(b, z!("None"));
                }
            }
            EF_M17MOD => {
                let mut md: c_char = 0;
                chm_m17_refl(c(), nm.as_mut_ptr(), &mut md);
                *b = if md != 0 { md } else { b'-' as c_char };
                *b.add(1) = 0;
            }
            EF_DSROUTE => {
                let v = chm_ds_route(c());
                if v == 0 {
                    ps(b, z!("Default"));
                } else if v == DS_DIRECT {
                    ps(b, z!("Direct"));
                } else {
                    let p = ps(b, z!("Repeater "));
                    *p = (b'A' as c_int + v - 1) as c_char;
                    *p.add(1) = 0;
                }
            }
            EF_DSRPT => {
                if chm_ds_rpt(c(), nm.as_mut_ptr()) == 0 {
                    ps(b, z!("Default"));
                } else {
                    ps(b, nm.as_ptr());
                }
            }
            EF_DSUR => {
                let v = chm_ds_ur(c());
                ps(b, if v == DSUR_CQ { z!("CQCQCQ") } else if v == DSUR_ECHO { z!("Echo") } else { z!("Default") });
            }
            EF_DSREF => {
                let r = chm_ds_refl(c());
                let k = if r != 0 { ds_kind(r) } else { ED_DSK };
                ps(b, if k == DSR_REF { z!("REF") } else if k == DSR_XRF { z!("XRF") } else if k == DSR_DCS { z!("DCS") } else { z!("None") });
            }
            EF_DSNUM => {
                let r = chm_ds_refl(c());
                if r == 0 {
                    ps(b, z!("-"));
                } else {
                    mod_put_u(b, ds_num(r) as u32, 3, b'0' as c_char);
                }
            }
            EF_DSMOD => {
                let r = chm_ds_refl(c());
                *b = if r != 0 { (b'A' as c_int + ds_mod(r) - 1) as c_char } else { b'-' as c_char };
                *b.add(1) = 0;
            }
            _ => {}
        }
    }
}
/// the keys line follows the typing
unsafe fn ched_keys() -> *const c_char {
    unsafe {
        let f = field_f(mod_list_sel());
        if !ED_TYPING && f == EF_RXG {
            return z!("OK P1 P2: pick a list   Back: save   *: cancel   Lists: Contacts > RX lists");
        }
        if !ED_TYPING {
            return z!("OK P1 P2: change   0-9: type   Back: save   *: cancel");
        }
        if f == EF_TG && (*c()).digital == CHM_DPMR {
            return z!("OK: done   Back: delete   *: any digit from here (765432*)");
        }
        if f == EF_RX || f == EF_TX {
            return z!("OK: done   Back: delete   *: the point");
        }
        z!("OK: done   Back: delete")
    }
}
unsafe fn ched_draw() {
    unsafe { mod_list_draw(if ED_I < 0 { z!("New channel") } else { z!("Edit channel") }, ched_keys()) }
}
extern "C" fn draw(_full: c_int) {
    unsafe { ched_draw() }
}
/// i < 0: a new channel (src: what to start from; back: the place after which it goes)
#[unsafe(no_mangle)]
pub extern "C" fn ched_open(z: c_int, i: c_int, src: *const Chan, back: c_int) {
    unsafe {
        ED_BACK_APP = back;
        ED_MZ = zone_mine_index(z);
        ED_I = i;
        ED_TYPING = false;
        ED_DSK = 0;
        ED_C = *src;
        ED_O = ED_C;
        ED_MSG = core::ptr::null();
        if i < 0 {
            if ED_C.cc == 0 {
                ED_C.cc = 1;
            }
            if ED_C.ts == 0 {
                ED_C.ts = 1;
            }
            ED_C.group = 1;
        }
        mod_open_ched();
        mod_list_clear();
        ed_build();
        ched_draw();
    }
}
/// the typed text: letters for names and callsigns (multi-tap), hex for a NAC, digits otherwise
fn ed_letters(f: u8) -> bool {
    f == EF_NAME || f == EF_M17REF || f == EF_DSRPT
}
fn ed_typable(f: u8) -> bool {
    ed_letters(f)
        || f == EF_RX
        || f == EF_TX
        || f == EF_TG
        || f == EF_CC
        || f == EF_ID
        || f == EF_NAC
        || f == EF_TNAC
        || f == EF_RAN
        || f == EF_TRAN
        || f == EF_DCC
        || f == EF_DGTX
        || f == EF_DGRX
        || f == EF_ROOM
        || f == EF_CAN
        || f == EF_DSNUM
}
unsafe fn ed_num() -> u32 {
    unsafe {
        let b = &*(&raw const ED_BUF);
        let mut v: u32 = 0;
        let mut i = 0;
        while i < 16 && b[i] != 0 {
            if b[i] >= b'0' && b[i] <= b'9' {
                v = v.wrapping_mul(10).wrapping_add((b[i] - b'0') as u32);
            }
            i += 1;
        }
        v
    }
}
unsafe fn ed_hex() -> c_int {
    unsafe {
        let b = &*(&raw const ED_BUF);
        let mut v: c_int = 0;
        let mut i = 0;
        while i < 16 && b[i] != 0 {
            let ch = b[i];
            v = v * 16 + if ch >= b'A' { ch as c_int - b'A' as c_int + 10 } else { ch as c_int - b'0' as c_int };
            i += 1;
        }
        v
    }
}
fn clampi(v: u32, mx: u32) -> c_int {
    (if v > mx { mx } else { v }) as c_int
}
unsafe fn ched_commit_typing() {
    unsafe {
        if !ED_TYPING {
            return;
        }
        ED_TYPING = false;
        let f = field_f(mod_list_sel());
        let ch = c();
        let buf: *const c_char = (&raw const ED_BUF).cast();
        if f == EF_NAME {
            if ED_BUF[0] != 0 {
                let mut i = 0;
                while i < 17 {
                    (*ch).name[i] = 0;
                    i += 1;
                }
                i = 0;
                while i < 14 && ED_BUF[i] != 0 {
                    (*ch).name[i] = ED_BUF[i];
                    i += 1;
                }
            }
            return;
        }
        if f == EF_M17REF {
            if chm_set_m17_refl(ch, buf, 0) == 0 {
                ed_say(z!("Not a reflector name"));
            } else if ED_BUF[0] == 0 {
                ed_say(z!("No reflector"));
            }
            ed_build();
            return;
        }
        if f == EF_DSRPT {
            if chm_set_ds_rpt(ch, buf) == 0 {
                ed_say(z!("7 letters at most"));
            }
            return;
        }
        if ED_BUF[0] == 0 {
            if f == EF_TX {
                (*ch).tx = (*ch).rx;
            }
            return;
        }
        if f == EF_RX || f == EF_TX {
            let hz = mod_parse_mhz((&raw const ED_BUF).cast());
            if hz < 16_000_000 || hz > 1_300_000_000 {
                ed_say(z!("Not a frequency"));
                return;
            }
            if f == EF_RX {
                let same = (*ch).tx == (*ch).rx;
                (*ch).rx = hz;
                if same {
                    (*ch).tx = hz;
                }
            } else {
                (*ch).tx = hz;
            }
            return;
        }
        if f == EF_TG && (*ch).digital == CHM_DPMR {
            // 1.7: a dPMR ID as a dPMR radio has it: 7 digits, or '*' for the rest
            let id = dpmr_id_parse(buf);
            if id == 0xFFFF_FFFF {
                ed_say(z!("Not a dPMR ID: * can follow\n1 digit or 3 to 6"));
            } else {
                (*ch).tg = id;
                if id >= 10_000_000 {
                    (*ch).group = 1;
                }
            }
            return;
        }
        if f == EF_ID && (*ch).digital == CHM_DPMR && ed_num() > 9_999_999 {
            ed_say(z!("dPMR IDs have 7 digits"));
            return;
        }
        let v = ed_num();
        match f {
            EF_TG => {
                let mx: u32 = if (*ch).digital == CHM_DMR {
                    16_777_215
                } else if (*ch).digital == CHM_P25 && (*ch).group == 0 {
                    16_777_215
                } else {
                    65535
                };
                (*ch).tg = if v > mx { mx } else { v };
            }
            EF_CC => (*ch).cc = (if v > 15 { 15 } else { v }) as u8,
            EF_ID => {
                chm_set_own_id(ch, v);
                if v != 0 && chm_own_id(ch) == 0 {
                    ed_say(z!("NXDN unit IDs: 1 to 65519"));
                }
            }
            EF_NAC => chm_set_nac_rx(ch, ed_hex() & 0xFFF),
            EF_TNAC => chm_set_nac_tx(ch, ed_hex() & 0xFFF),
            EF_RAN => chm_set_ran_rx(ch, clampi(v, 63)),
            EF_TRAN => chm_set_ran_tx(ch, clampi(v, 63)),
            EF_DCC => chm_set_dpmr_cc(ch, clampi(v, 63)),
            EF_DGTX => chm_set_dgid_tx(ch, clampi(v, 99)),
            EF_DGRX => chm_set_dgid_rx(ch, clampi(v, 99)),
            EF_ROOM => chm_set_room(ch, if v > 99999 { 99999 } else { v }),
            EF_CAN => chm_set_can(ch, clampi(v, 15)),
            EF_DSNUM => {
                let r = chm_ds_refl(ch);
                let k = if r != 0 {
                    ds_kind(r)
                } else if ED_DSK != 0 {
                    ED_DSK
                } else {
                    DSR_REF
                };
                let md = if r != 0 { ds_mod(r) } else { 3 };
                if v < 1 || v > 999 {
                    ed_say(z!("001 to 999"));
                } else {
                    chm_set_ds_refl(ch, ds_refl(k, v as c_int, md));
                    ED_DSK = 0;
                }
            }
            _ => {}
        }
    }
}
/// a new mode: the old mode's own settings go (they mean something else in the new one)
unsafe fn ed_mode_set(nm: c_int) {
    unsafe {
        let ch = c();
        let was = (*ch).digital;
        (*ch).digital = if nm >= 100 { 0 } else { nm as u8 };
        (*ch).am = if nm == 100 {
            1
        } else if nm == 101 {
            2
        } else {
            0
        };
        if (*ch).digital == ED_O.digital && (*ch).am == ED_O.am {
            // back on the mode it had: its settings as they were
            (*ch).tg = ED_O.tg;
            (*ch).group = ED_O.group;
            (*ch).rxg = ED_O.rxg;
            (*ch).rx_tone = ED_O.rx_tone;
            (*ch).tx_tone = ED_O.tx_tone;
            (*ch).xt = ED_O.xt;
            (*ch).xb = ED_O.xb;
            (*ch).x28 = ED_O.x28;
            ED_DSK = 0;
        } else if (*ch).digital != was {
            chm_reset(ch);
            ED_DSK = 0;
            if !(chm_has_tg(was as c_int) != 0 && chm_has_tg((*ch).digital as c_int) != 0) {
                (*ch).tg = 0; // (YSF's DG-ID, a DMR talk group: not the same thing)
            }
            if chm_has_rxg((*ch).digital as c_int) == 0 {
                (*ch).rxg = 0;
            }
            if (*ch).digital != 0 {
                (*ch).rx_tone = 0;
                (*ch).tx_tone = 0;
            }
            if (*ch).tg == 0 {
                (*ch).group = 1;
            }
        }
        ed_build();
    }
}
/// a value that steps: -1 "the radio's" first, then lo..hi, round
fn step_r(v: c_int, dir: c_int, lo: c_int, hi: c_int) -> c_int {
    let v = v + dir;
    if v > hi {
        return -1;
    }
    if v < -1 {
        return hi;
    }
    if v >= 0 && v < lo {
        return if dir > 0 { lo } else { -1 };
    }
    v
}
fn wrap(v: c_int, n: c_int) -> c_int {
    let mut v = v;
    if v < 0 {
        v += n;
    }
    if v >= n {
        v -= n;
    }
    v
}
/// the first of a kind in dstar_refl.h
fn dref_first(k: c_int) -> c_int {
    if k == DSR_REF {
        0
    } else if k == DSR_XRF {
        DREF_N_REF
    } else {
        DREF_N_REF + DREF_N_XRF
    }
}
unsafe fn dref_num(i: c_int) -> c_int {
    unsafe {
        let s = mod_dstar_refl(i);
        (*s as c_int - b'0' as c_int) * 100 + (*s.add(1) as c_int - b'0' as c_int) * 10 + (*s.add(2) as c_int - b'0' as c_int)
    }
}
/// OK (dir 1) and P1 / P2 on a row that steps through its values
unsafe fn ed_change(f: u8, dir: c_int) {
    unsafe {
        let ch = c();
        let mut nm = [0 as c_char; 8];
        let mut md: c_char = 0;
        match f {
            EF_MODE => {
                let cur = mode_of(&*ch);
                let mut i: c_int = 0;
                let mut m = 0;
                while m < ED_NMODES {
                    if ED_MODES[m as usize] as c_int == cur {
                        i = m;
                    }
                    m += 1;
                }
                ed_mode_set(ED_MODES[wrap(i + dir, ED_NMODES) as usize] as c_int);
                return;
            }
            EF_RXG => (*ch).rxg = wrap((*ch).rxg as c_int + dir, CH_RXG + 1) as u8,
            EF_SQ => (*ch).sq = wrap((*ch).sq as c_int + dir, 11) as u8,
            EF_POW => (*ch).power = wrap((*ch).power as c_int + dir, 4) as u8,
            EF_SCAN => (*ch).skip = ((*ch).skip == 0) as u8,
            EF_WIDE => (*ch).wide = ((*ch).wide == 0) as u8,
            EF_RXT => (*ch).rx_tone = tone_step((*ch).rx_tone, dir),
            EF_TXT => (*ch).tx_tone = tone_step((*ch).tx_tone, dir),
            EF_CC => (*ch).cc = wrap((*ch).cc as c_int + dir, 16) as u8,
            EF_TS => (*ch).ts = if (*ch).ts == 2 { 1 } else { 2 },
            EF_GRP => (*ch).group = ((*ch).group == 0) as u8,
            EF_TG => {
                // the mode's saved talk groups (Contacts), in number order
                let n = chans_tg_step(ed_kind(), (*ch).tg, dir);
                if n != 0 {
                    (*ch).tg = n;
                    (*ch).group = 1;
                } else if (*ch).digital == CHM_DPMR {
                    (*ch).tg = if (*ch).tg == 0xFF_FFFF { 0 } else { 0xFF_FFFF }; // (dPMR: the all call)
                } else {
                    ed_say(z!("Type it, or save talk groups\nin Contacts"));
                }
            }
            EF_ID => {
                chm_set_own_id(ch, 0);
                ed_say(z!("Type an ID, or 0 for the radio's"));
            }
            EF_NAC => {
                let v = chm_nac_rx(ch);
                let to = if v < 0 {
                    if dir > 0 { 0xF7E } else { 0x293 }
                } else if v == 0xF7E || v == 0xF7F {
                    if dir > 0 { 0x293 } else { -1 }
                } else if v == 0x293 {
                    if dir > 0 { -1 } else { 0xF7E }
                } else {
                    -1
                };
                chm_set_nac_rx(ch, to);
            }
            EF_TNAC => {
                let v = chm_nac_tx(ch);
                chm_set_nac_tx(ch, if v < 0 { 0x293 } else { -1 });
            }
            EF_SEL => chm_set_selective(ch, (chm_selective(ch) == 0) as c_int),
            EF_RAN => chm_set_ran_rx(ch, step_r(chm_ran_rx(ch), dir, 0, 63)),
            EF_TRAN => chm_set_ran_tx(ch, step_r(chm_ran_tx(ch), dir, 0, 63)),
            EF_DCC => chm_set_dpmr_cc(ch, step_r(chm_dpmr_cc(ch), dir, 0, 63)),
            EF_DGTX => chm_set_dgid_tx(ch, step_r(chm_dgid_tx(ch), dir, 0, 99)),
            EF_DGRX => {
                let v = chm_dgid_rx(ch) + dir;
                chm_set_dgid_rx(ch, if v < 0 { 99 } else if v > 99 { 0 } else { v });
            }
            EF_ROOM => {
                let n = chans_tg_step(TGN_YSF, chm_room(ch), dir);
                if n != 0 {
                    chm_set_room(ch, n);
                } else {
                    ed_say(z!("Type a room number"));
                }
            }
            EF_YSFVW => {
                let v = chm_ysf_vw(ch) + 1 + dir; // Default, DN, VW
                chm_set_ysf_vw(ch, wrap(v, 3) - 1);
            }
            EF_CAN => chm_set_can(ch, step_r(chm_can(ch), dir, 0, 15)),
            EF_CANONLY => {
                chm_set_can_only(ch, (chm_can_only(ch) == 0) as c_int);
                if chm_can_only(ch) != 0 && chm_can(ch) < 0 {
                    ed_say(z!("Set the channel's CAN first"));
                }
            }
            EF_M17TO => chm_set_m17_to(ch, wrap(chm_m17_to(ch) + dir, 3)),
            EF_M17REF => {
                // the M17 Project's reflectors, in order (m17_refl.h); OK types one
                let mut i: c_int = -1;
                chm_m17_refl(ch, nm.as_mut_ptr(), &mut md);
                let mut k = 0;
                while k < M17REF_N && nm[0] != 0 && i < 0 {
                    let s = mod_m17_refl(k);
                    let mut same = true;
                    let mut j = 0;
                    while j < 8 {
                        let a = if j < 8 { *s.add(j) } else { 0 };
                        let b = nm[j];
                        if a != b {
                            same = false;
                            break;
                        }
                        if a == 0 {
                            break;
                        }
                        j += 1;
                    }
                    if same {
                        i = k;
                    }
                    k += 1;
                }
                i = i + dir + M17REF_N + 1; // (the step past the last: none; from none, the first or the last)
                if i >= M17REF_N + 1 {
                    i -= M17REF_N + 1;
                }
                if i == M17REF_N {
                    chm_set_m17_refl(ch, core::ptr::null(), 0);
                } else {
                    let mut s = [0 as c_char; 9];
                    let src = mod_m17_refl(i);
                    let mut j = 0;
                    while j < 8 {
                        s[j] = *src.add(j);
                        j += 1;
                    }
                    s[8] = 0;
                    chm_set_m17_refl(ch, s.as_ptr(), if md != 0 { md } else { b'A' as c_char });
                }
                ed_build();
                return;
            }
            EF_M17MOD => {
                chm_m17_refl(ch, nm.as_mut_ptr(), &mut md);
                let mut m = if md != 0 { md as c_int + dir } else { b'A' as c_int };
                if m > b'Z' as c_int {
                    m = b'A' as c_int;
                }
                if m < b'A' as c_int {
                    m = b'Z' as c_int;
                }
                chm_set_m17_refl(ch, nm.as_ptr(), m as c_char);
            }
            EF_DSROUTE => {
                // Default, Direct, then a repeater's module A..Z
                const ORDER: [u8; 28] = [0, 31, 2, 3, 1, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26]; // (B, C, A first: 70 cm, 2 m, 23 cm)
                let r = chm_ds_route(ch);
                let mut i: c_int = 0;
                let mut k = 0;
                while k < 28 {
                    if ORDER[k] as c_int == r {
                        i = k as c_int;
                    }
                    k += 1;
                }
                chm_set_ds_route(ch, ORDER[wrap(i + dir, 28) as usize] as c_int);
                ed_build();
                return;
            }
            EF_DSRPT => {
                chm_set_ds_rpt(ch, core::ptr::null());
                ed_say(z!("The gateway's callsign\n(OK types one)"));
            }
            EF_DSUR => chm_set_ds_ur(ch, wrap(chm_ds_ur(ch) + dir, 3)),
            EF_DSREF => {
                // None, REF, XRF, DCS: a reflector of that kind (the number and module stay)
                let r = chm_ds_refl(ch);
                let mut k = if r != 0 { ds_kind(r) } else { ED_DSK };
                k = (k + dir) & 3;
                if k == 0 {
                    chm_set_ds_refl(ch, 0);
                    ED_DSK = 0;
                } else if r != 0 {
                    chm_set_ds_refl(ch, ds_refl(k, ds_num(r), ds_mod(r)));
                } else {
                    let n = dref_num(dref_first(k));
                    chm_set_ds_refl(ch, ds_refl(k, if n != 0 { n } else { 1 }, 3));
                }
                ed_build();
                return;
            }
            EF_DSNUM => {
                // the gateways' list of that kind (dstar_refl.h), in order
                let r = chm_ds_refl(ch);
                if r == 0 {
                    return;
                }
                let k = ds_kind(r);
                let first = dref_first(k);
                let n = if k == DSR_REF {
                    DREF_N_REF
                } else if k == DSR_XRF {
                    DREF_N_XRF
                } else {
                    DREF_N_DCS
                };
                let mut i: c_int = 0;
                let cur = ds_num(r);
                let mut j = 0;
                while j < n {
                    if dref_num(first + j) == cur {
                        i = j;
                    }
                    j += 1;
                }
                let mut t = 0;
                while t < n {
                    i = wrap(i + dir, n);
                    let num = dref_num(first + i);
                    if num >= 1 {
                        chm_set_ds_refl(ch, ds_refl(k, num, ds_mod(r)));
                        break;
                    }
                    t += 1;
                }
            }
            EF_DSMOD => {
                let r = chm_ds_refl(ch);
                if r == 0 {
                    return;
                }
                let md = wrap(ds_mod(r) - 1 + dir, 26) + 1;
                chm_set_ds_refl(ch, ds_refl(ds_kind(r), ds_num(r), md));
            }
            _ => {}
        }
    }
}
unsafe fn ched_leave(save: bool) {
    unsafe {
        let mut save = save;
        ched_commit_typing();
        let mut ok = 1;
        let z = ED_MZ + 3;
        if save {
            if ED_C.rx == 0 {
                ED_MSG = z!("No receive frequency: not saved");
                save = false;
            } else {
                ok = if ED_I < 0 {
                    chans_add(ED_MZ, if mod_list_n() >= 0 { ED_BACK_APP } else { -1 }, c())
                } else {
                    chans_set(ED_MZ, ED_I, c())
                };
            }
        }
        channels_open(z);
        let r = mod_lrows();
        if save && ED_I >= 0 {
            mod_list_set_sel(ED_I);
            mod_list_set_top(if ED_I >= r { ED_I - r + 1 } else { 0 });
        }
        if save && ED_I < 0 && ok != 0 {
            let n = zone_len(z);
            let at = if ED_BACK_APP < 0 || ED_BACK_APP > n - 1 { n - 1 } else { ED_BACK_APP };
            mod_list_set_sel(at);
            mod_list_set_top(if at >= r { at - r + 1 } else { 0 });
        }
        mod_set_app_channels();
        channels_draw();
        if save {
            ui_toast(if ok == 0 {
                z!("Not saved: flash full or busy")
            } else if !ED_MSG.is_null() {
                ED_MSG
            } else {
                z!("Saved")
            });
        } else if !ED_MSG.is_null() {
            ui_toast(ED_MSG);
        }
        ED_MSG = core::ptr::null();
    }
}
/// the screen after a change: the rows (or only this one), then any message
unsafe fn ed_show(all: bool) {
    unsafe {
        if all {
            ched_draw();
        } else {
            mod_list_row(mod_list_sel());
            mod_list_hint(ched_keys());
        }
        if !ED_MSG.is_null() {
            ui_toast(ED_MSG);
            ED_MSG = core::ptr::null();
        }
    }
}
extern "C" fn key(k: c_int) {
    unsafe {
        let f = field_f(mod_list_sel());
        if k == K_BACK {
            if ED_TYPING {
                let n = slen(&*(&raw const ED_BUF));
                if n != 0 {
                    ED_BUF[n - 1] = 0;
                } else {
                    ED_TYPING = false;
                    mod_list_hint(ched_keys());
                }
                mod_list_row(mod_list_sel());
                return;
            }
            ched_leave(true);
            return;
        }
        if k == K_STAR && !ED_TYPING {
            ched_leave(false);
            ui_toast(z!("Not changed"));
            return;
        }
        if k == K_UP || k == K_DOWN {
            if ED_TYPING {
                let n = ED_NR;
                let was = ED_ROWS;
                ched_commit_typing();
                ed_build();
                if n != ED_NR || was != ED_ROWS {
                    ched_draw();
                } else {
                    mod_list_row(mod_list_sel());
                    mod_list_hint(ched_keys());
                }
            }
            {
                let h0 = ched_keys();
                mod_list_key(k);
                if ched_keys() != h0 {
                    mod_list_hint(ched_keys());
                }
            }
            if !ED_MSG.is_null() {
                ui_toast(ED_MSG);
                ED_MSG = core::ptr::null();
            }
            return;
        }
        if ED_TYPING && k == K_OK {
            ched_commit_typing();
            ed_build();
            ed_show(true);
            return;
        }
        if k >= K_0 && k <= K_9 && ed_typable(f) {
            if !ED_TYPING {
                ED_TYPING = true;
                ED_BUF[0] = 0;
                mod_tap_reset();
                mod_list_hint(ched_keys());
            }
            let n = slen(&*(&raw const ED_BUF));
            let d = k - K_0;
            if ed_letters(f) {
                mod_multitap((&raw mut ED_BUF).cast(), if f == EF_NAME { 13 } else { 7 }, k);
            } else if f == EF_NAC || f == EF_TNAC {
                // hex: 2 also A B C, 3 also D E F (pressed again in a second)
                const HX: [&[u8]; 10] = [b"0", b"1", b"2ABC", b"3DEF", b"4", b"5", b"6", b"7", b"8", b"9"];
                let s = HX[d as usize];
                if mod_mt_hit(d) != 0 && n != 0 && s.len() > 1 {
                    let mut j = 0;
                    while j < s.len() && s[j] != ED_BUF[n - 1] {
                        j += 1;
                    }
                    ED_BUF[n - 1] = s[if j < s.len() && j + 1 < s.len() { j + 1 } else { 0 }];
                } else if n < 3 {
                    ED_BUF[n] = b'0' + d as u8;
                    ED_BUF[n + 1] = 0;
                }
                mod_mt_note(d);
            } else if n < 11 {
                ED_BUF[n] = b'0' + d as u8;
                ED_BUF[n + 1] = 0;
            }
            mod_list_row(mod_list_sel());
            return;
        }
        if k == K_STAR && ED_TYPING && (f == EF_RX || f == EF_TX) {
            let n = slen(&*(&raw const ED_BUF));
            if n < 11 {
                ED_BUF[n] = b'.';
                ED_BUF[n + 1] = 0;
            }
            mod_list_row(mod_list_sel());
            return;
        }
        if k == K_STAR && ED_TYPING && f == EF_TG && ED_C.digital == CHM_DPMR {
            // 1.7: dPMR's '*', any digit from here on
            let n = slen(&*(&raw const ED_BUF));
            if n < 7 && (n == 0 || ED_BUF[n - 1] != b'*') {
                ED_BUF[n] = b'*';
                ED_BUF[n + 1] = 0;
            }
            mod_list_row(mod_list_sel());
            return;
        }
        if k == K_HASH && f == EF_TX {
            ED_C.tx = if ED_C.tx != 0 { 0 } else { ED_C.rx }; // #: receive only / back
            mod_list_row(mod_list_sel());
            return;
        }
        if k == K_OK || k == K_P1 || k == K_P2 {
            let dir = if k == K_P1 { -1 } else { 1 };
            if ED_TYPING {
                ched_commit_typing(); // (P1 / P2 while typing: what was typed first)
            }
            if k == K_OK
                && (f == EF_NAME || f == EF_RX || f == EF_TX || f == EF_TG || f == EF_ID || f == EF_ROOM || f == EF_M17REF || f == EF_DSRPT || f == EF_DSNUM)
            {
                ED_TYPING = true;
                ED_BUF[0] = 0;
                mod_tap_reset();
                mod_list_row(mod_list_sel());
                mod_list_hint(ched_keys());
                return; // OK types these (P1 / P2 step)
            }
            let n = ED_NR;
            let was = ED_ROWS;
            if f != EF_NAME && f != EF_RX && f != EF_TX {
                ed_change(f, dir);
            }
            ed_build();
            ed_show(n != ED_NR || was != ED_ROWS);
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
pub static chedit_module: Module = Module {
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
