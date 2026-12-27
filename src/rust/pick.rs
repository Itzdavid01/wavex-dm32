// SPDX-License-Identifier: GPL-3.0-or-later
//! WaveX DM-32: Next / Previous / Pick contact and Pick time slot / color code / RAN as whole apps in Rust. WaveX Custom's contact
//! keys on 1.7's own contacts and receive lists: on a channel with a receive list its talk groups come first, then this mode's
//! contacts (DMR your contacts, P25 / NXDN / dPMR the named talk groups). The one chosen is the channel's destination until another
//! channel is chosen. The Pick time slot / color code / RAN lists are a temporary override for the channel in use. It is pick_app.c's
//! twin (`make PICK=c`); tests/pick_test.sh draws both and compares the pictures. No range slices (the build leaves core's panic
//! functions out). `unsafe` is only at the border with C. A panic is one trap instruction (rust.mk).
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
const CH_RXG_N: usize = 12;
const PK_TS: c_int = 0;
const PK_CC: c_int = 1;
const PK_RAN: c_int = 2;

unsafe extern "C" {
    fn mod_digital() -> c_int;
    fn mod_is_vfo() -> c_int;
    fn mod_rxg() -> c_int;
    fn mod_rxg_tgs(l: c_int, tg: *mut u32) -> c_int;
    fn mod_contacts_count() -> c_int;
    fn mod_contact(i: c_int, id: *mut u32, prv: *mut c_int, name: *mut c_char) -> c_int;
    fn mod_tg_at(kind: c_int, k: c_int) -> u32;
    fn mod_tg_name(kind: c_int, v: u32) -> *const c_char;
    fn mod_ct_name(n: u32) -> *const c_char;
    fn mod_dst_active() -> c_int;
    fn mod_dst_group() -> c_int;
    fn mod_dst_set(id: u32, grp: c_int);
    fn mod_dst_clear();
    fn mod_quick_tg() -> u32;
    fn mod_chan_call(id: u32, grp: c_int);
    fn mod_quick_ran_get() -> c_int;
    fn mod_quick_ran(r: c_int);
    fn mod_quick_tscc(ts: c_int, cc: c_int);
    fn mod_quick_tscc_active() -> c_int;
    fn mod_quick_clear();
    fn mod_ts() -> c_int;
    fn mod_cc() -> c_int;
    fn mod_open_app(which: c_int);
    fn mod_home();
    fn mod_home_if();
    fn mod_list_set(n: c_int, sel: c_int, f: extern "C" fn(c_int, *mut c_char, *mut c_char));
    fn mod_list_draw(title: *const c_char, hint: *const c_char);
    fn mod_list_hint(h: *const c_char);
    fn mod_list_key(k: c_int) -> c_int;
    fn mod_list_sel() -> c_int;
    fn mod_put_s(p: *mut c_char, s: *const c_char) -> *mut c_char;
    fn mod_put_u(p: *mut c_char, v: u32, digits: c_int, pad: c_char) -> *mut c_char;
    fn ui_toast(s: *const c_char);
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

/// one of the cycle: a number, group or private, a name
#[derive(Clone, Copy)]
struct Cy {
    num: u32,
    grp: u8,
    name: [u8; 13],
}
const CY0: Cy = Cy { num: 0, grp: 0, name: [0; 13] };

static mut VFO_OWN: u32 = 0;
static mut VFO_GRP: u8 = 0;
static mut VFO_SET: bool = false;
static mut CY_TYP: [u8; 9] = [0; 9];
static mut CY_PRIV: bool = false;
static mut PK_WHAT: c_int = 0;
static mut PK_TYP: [u8; 3] = [0; 3];
static mut HINT: [u8; 48] = [0; 48];
static mut POS: [u8; 16] = [0; 16];

fn cy_mode() -> c_int {
    let d = unsafe { mod_digital() };
    if d >= 1 && d <= 5 { d } else { 0 }
}
fn cy_kind(d: c_int) -> c_int {
    if d == 3 {
        2
    } else if d == 2 || d == 4 {
        3
    } else if d == 5 {
        4
    } else {
        1
    }
}
unsafe fn cy_name(e: *mut Cy, s: *const c_char) {
    unsafe {
        for i in 0..13 {
            (*e).name[i] = 0;
        }
        if !s.is_null() {
            let mut i = 0;
            while i < 12 && *s.add(i) != 0 {
                (*e).name[i] = *s.add(i) as u8;
                i += 1;
            }
        }
    }
}
/// the channel's receive list, packed: how many talk groups
fn cy_rx(tg: &mut [u32; CH_RXG_N]) -> usize {
    unsafe {
        for k in 0..CH_RXG_N {
            tg[k] = 0;
        }
        let l = mod_rxg();
        if l == 0 || mod_rxg_tgs(l, tg.as_mut_ptr()) == 0 {
            return 0;
        }
        let mut n = 0;
        for k in 0..CH_RXG_N {
            if tg[k] != 0 && tg[k] != 0xFFFF_FFFF {
                tg[n] = tg[k];
                n += 1;
            }
        }
        n
    }
}
/// this mode's contacts (from 1): 1 if there is one; i 0: how many
fn cy_mode_get(i: c_int, e: *mut Cy) -> c_int {
    unsafe {
        let d = cy_mode();
        if d == 1 {
            let cn = mod_contacts_count();
            if i == 0 {
                return cn;
            }
            let mut id = 0u32;
            let mut prv = 0 as c_int;
            let mut nm = [0u8; 13];
            if i > cn || mod_contact(i - 1, &mut id, &mut prv, nm.as_mut_ptr().cast()) == 0 {
                return 0;
            }
            (*e).num = id;
            (*e).grp = (prv == 0) as u8;
            cy_name(e, nm.as_ptr().cast());
            return 1;
        }
        let kind = cy_kind(d);
        let mut n = 0;
        let mut k = 0;
        loop {
            let v = mod_tg_at(kind, k);
            if v == 0 {
                break;
            }
            n += 1;
            if n == i {
                (*e).num = v;
                (*e).grp = 1;
                cy_name(e, mod_tg_name(kind, v));
                return 1;
            }
            k += 1;
        }
        if i != 0 { 0 } else { n }
    }
}
/// the i-th of the cycle (from 1): 1 if there is one; i 0: how many there are. The channel's receive list first, then this
/// mode's contacts (a group already in the list once only)
fn cy_get(i: c_int, e: *mut Cy) -> c_int {
    unsafe {
        if cy_mode() == 0 {
            return 0;
        }
        let mut tg = [0u32; CH_RXG_N];
        let nr = cy_rx(&mut tg) as c_int;
        let mut n = nr;
        let m = cy_mode_get(0, core::ptr::null_mut());
        if i >= 1 && i <= nr {
            (*e).num = tg[(i - 1) as usize];
            (*e).grp = 1;
            cy_name(e, mod_ct_name(tg[(i - 1) as usize]));
            return 1;
        }
        let mut c = CY0;
        for k in 1..=m {
            if cy_mode_get(k, &mut c) == 0 {
                continue;
            }
            let mut dup = false;
            let mut j = 0;
            while j < nr && !dup {
                dup = c.grp != 0 && c.num == tg[j as usize];
                j += 1;
            }
            if dup {
                continue;
            }
            n += 1;
            if n == i {
                *e = c;
                return 1;
            }
        }
        if i != 0 { 0 } else { n }
    }
}
/// the one of the cycle in use now: its place (0: the channel's own)
fn cy_on() -> c_int {
    unsafe {
        let off = if mod_is_vfo() != 0 { !VFO_SET } else { mod_dst_active() == 0 };
        if off {
            return 0;
        }
        let now = mod_quick_tg();
        let g = mod_dst_group();
        let n = cy_get(0, core::ptr::null_mut());
        let mut e = CY0;
        for i in 1..=n {
            if cy_get(i, &mut e) != 0 && e.num == now && e.grp as c_int == g {
                return i;
            }
        }
        0
    }
}
/// "  2/5" on the home screen while a contact of the cycle is the channel's destination (Next / Previous / Pick contact)
#[unsafe(no_mangle)]
pub extern "C" fn cy_pos() -> *const c_char {
    unsafe {
        let t = (&raw mut POS).cast::<c_char>();
        let p = cy_on();
        if p == 0 {
            *t = 0;
            return t;
        }
        let mut q = ps(t, z!("  "));
        q = pu(q, p as u32);
        *q = b'/' as c_char;
        q = pu(q.add(1), cy_get(0, core::ptr::null_mut()) as u32);
        *q = 0;
        t
    }
}
/// e in place of the channel's own; null: back to it
unsafe fn cy_use(e: *const Cy) {
    unsafe {
        if mod_is_vfo() != 0 {
            if !e.is_null() && !VFO_SET {
                VFO_OWN = mod_quick_tg();
                VFO_GRP = mod_dst_group() as u8;
                VFO_SET = true;
            }
            if !e.is_null() {
                mod_chan_call((*e).num, (*e).grp as c_int);
            } else if VFO_SET {
                mod_chan_call(VFO_OWN, VFO_GRP as c_int);
                VFO_SET = false;
            }
            return;
        }
        if !e.is_null() {
            mod_dst_set((*e).num, (*e).grp as c_int);
        } else {
            mod_dst_clear();
        }
    }
}
/// "2/5 LOCAL\nTG 9", or the channel's own
unsafe fn cy_say(p: c_int, n: c_int, e: *const Cy) {
    unsafe {
        let mut t = [0 as c_char; 64];
        let mut q = t.as_mut_ptr();
        if p != 0 {
            q = pu(q, p as u32);
            *q = b'/' as c_char;
            q = pu(q.add(1), n as u32);
            *q = b' ' as c_char;
            q = q.add(1);
            q = ps(q, if (*e).name[0] != 0 { (*e).name.as_ptr().cast() } else { z!("Contact") });
        } else {
            q = ps(
                q,
                if n == 0 && !e.is_null() {
                    z!("Typed")
                } else if mod_is_vfo() != 0 {
                    z!("The VFO's own")
                } else {
                    z!("The channel's own")
                },
            );
        }
        q = ps(q, z!("\n"));
        q = ps(q, if mod_dst_group() != 0 { z!("TG ") } else { z!("ID ") });
        pu(q, mod_quick_tg());
        ui_toast(t.as_ptr());
    }
}
/// on a mode with talk groups, with some to go through; else says why
unsafe fn cy_ready() -> bool {
    unsafe {
        if cy_mode() == 0 {
            ui_toast(z!("Contacts: on DMR, P25,\nNXDN or dPMR"));
            return false;
        }
        if cy_get(0, core::ptr::null_mut()) == 0 {
            ui_toast(z!("No contacts of this mode"));
            return false;
        }
        true
    }
}
/// Next contact (1) / Previous contact (-1)
#[unsafe(no_mangle)]
pub extern "C" fn cy_step(dir: c_int) {
    unsafe {
        if !cy_ready() {
            return;
        }
        let n = cy_get(0, core::ptr::null_mut());
        let mut p = (cy_on() + if dir > 0 { 1 } else { n }) % (n + 1);
        let mut e = CY0;
        if p != 0 && cy_get(p, &mut e) != 0 {
            cy_use(&e);
        } else {
            cy_use(core::ptr::null());
            p = 0;
        }
        mod_home_if();
        cy_say(p, n, &e);
    }
}
extern "C" fn cy_pick_row(i: c_int, a: *mut c_char, b: *mut c_char) {
    unsafe {
        let mut e = CY0;
        if i == 0 {
            ps(a, if mod_is_vfo() != 0 { z!("The VFO's own") } else { z!("The channel's own") });
            return;
        }
        if cy_get(i, &mut e) == 0 {
            return;
        }
        ps(a, if e.name[0] != 0 { e.name.as_ptr().cast() } else if e.grp != 0 { z!("Talk group") } else { z!("Private") });
        pu(ps(b, if e.grp != 0 { z!("TG ") } else { z!("ID ") }), e.num);
    }
}
fn slen(s: &[u8]) -> usize {
    let mut n = 0;
    while n < s.len() && s[n] != 0 {
        n += 1;
    }
    n
}
unsafe fn cy_pick_hint() -> *const c_char {
    unsafe {
        let t = (&raw mut HINT).cast::<c_char>();
        if CY_TYP[0] == 0 {
            return z!("OK: talk to it   0-9: a number");
        }
        let mut p = ps(t, if CY_PRIV { z!("ID ") } else { z!("TG ") });
        p = ps(p, (&raw const CY_TYP).cast());
        p = ps(p, z!("_  OK: use it"));
        if mod_digital() == 1 {
            ps(p, if CY_PRIV { z!("  *: group") } else { z!("  *: private") });
        }
        t
    }
}
extern "C" fn cy_pick_draw(_full: c_int) {
    unsafe { mod_list_draw(z!("Pick contact"), cy_pick_hint()) }
}
/// Pick contact (the key action)
#[unsafe(no_mangle)]
pub extern "C" fn cy_pick_open() {
    unsafe {
        if !cy_ready() {
            return;
        }
        mod_open_app(0);
        CY_TYP[0] = 0;
        CY_PRIV = false;
        mod_list_set(1 + cy_get(0, core::ptr::null_mut()), cy_on(), cy_pick_row);
        cy_pick_draw(1);
    }
}
extern "C" fn cy_pick_key(k: c_int) {
    unsafe {
        let tn = slen(&*(&raw const CY_TYP));
        if k >= K_0 && k <= K_9 {
            if tn < 8 && (tn != 0 || k != K_0) {
                CY_TYP[tn] = b'0' + (k - K_0) as u8;
                CY_TYP[tn + 1] = 0;
            }
            mod_list_hint(cy_pick_hint());
            return;
        }
        if tn != 0 && k == K_BACK {
            CY_TYP[tn - 1] = 0;
            mod_list_hint(cy_pick_hint());
            return;
        }
        if tn != 0 && k == K_STAR && mod_digital() == 1 {
            CY_PRIV = !CY_PRIV;
            mod_list_hint(cy_pick_hint());
            return;
        }
        if tn != 0 && k == K_OK {
            let mut v: u32 = 0;
            let mx: u32 = if mod_digital() == 1 { 16777215 } else { 65535 };
            let mut i = 0;
            while CY_TYP[i] != 0 {
                v = v.wrapping_mul(10).wrapping_add((CY_TYP[i] - b'0') as u32);
                i += 1;
            }
            if v > mx {
                ui_toast(if mx == 65535 { z!("Talk group 1-65535") } else { z!("Too big") });
                return;
            }
            let mut e = CY0;
            e.num = v;
            e.grp = (!CY_PRIV) as u8;
            cy_use(&e);
            CY_TYP[0] = 0;
            mod_home();
            cy_say(0, 0, &e);
            return;
        }
        if tn != 0 && (k == K_UP || k == K_DOWN) {
            CY_TYP[0] = 0;
            mod_list_hint(cy_pick_hint());
        }
        if k == K_BACK {
            mod_home();
            return;
        }
        if k != K_OK {
            mod_list_key(k);
            return;
        }
        let n = cy_get(0, core::ptr::null_mut());
        let mut p = mod_list_sel();
        let mut e = CY0;
        if p != 0 && cy_get(p, &mut e) != 0 {
            cy_use(&e);
        } else {
            cy_use(core::ptr::null());
            p = 0;
        }
        mod_home();
        cy_say(p, n, &e);
    }
}

// ---- Pick time slot, Pick color code, Pick RAN (key actions 23-25, also in the quick menu)
unsafe fn pk_ok_here() -> bool {
    unsafe {
        let d = mod_digital();
        if mod_is_vfo() != 0 {
            ui_toast(z!("Pick: on a channel, not the VFO"));
            return false;
        }
        let bad = if PK_WHAT == PK_RAN { !(d == 2 || d == 4) } else { d != 1 };
        if bad {
            ui_toast(if PK_WHAT == PK_RAN {
                z!("Pick RAN: on an NXDN channel")
            } else if PK_WHAT == PK_TS {
                z!("Pick time slot: on a DMR channel")
            } else {
                z!("Pick color code: on a DMR channel")
            });
            return false;
        }
        true
    }
}
/// the row in use: 0 the channel's own, else the one picked
unsafe fn pk_cur() -> c_int {
    unsafe {
        if PK_WHAT == PK_RAN {
            let r = mod_quick_ran_get();
            return if r < 0 { 0 } else { r + 1 };
        }
        if mod_quick_tscc_active() == 0 {
            return 0;
        }
        if PK_WHAT == PK_TS { mod_ts() } else { mod_cc() + 1 }
    }
}
extern "C" fn pk_row(i: c_int, a: *mut c_char, b: *mut c_char) {
    unsafe {
        if i == 0 {
            ps(a, z!("The channel's own"));
            return;
        }
        if PK_WHAT == PK_TS {
            pu(ps(a, z!("Time slot ")), i as u32);
            return;
        }
        if PK_WHAT == PK_CC {
            pu(ps(a, z!("Color code ")), (i - 1) as u32);
            return;
        }
        if i == 1 {
            ps(a, z!("RAN 0"));
            ps(b, z!("every RAN is heard"));
            return;
        }
        pu(ps(a, z!("RAN ")), (i - 1) as u32);
    }
}
unsafe fn pk_hint() -> *const c_char {
    unsafe {
        let t = (&raw mut HINT).cast::<c_char>();
        if PK_WHAT == PK_TS {
            return z!("OK: use it   #: the channel's own");
        }
        if PK_TYP[0] == 0 {
            return z!("OK: use it   0-9: type one   #: own");
        }
        let mut p = ps(t, if PK_WHAT == PK_CC { z!("Color code ") } else { z!("RAN ") });
        p = ps(p, (&raw const PK_TYP).cast());
        ps(p, z!("_  OK: use it"));
        t
    }
}
extern "C" fn pk_draw(_full: c_int) {
    unsafe {
        mod_list_draw(
            if PK_WHAT == PK_TS {
                z!("Pick time slot")
            } else if PK_WHAT == PK_CC {
                z!("Pick color code")
            } else {
                z!("Pick RAN")
            },
            pk_hint(),
        )
    }
}
#[unsafe(no_mangle)]
pub extern "C" fn pk_open(what: c_int) {
    unsafe {
        PK_WHAT = what;
        if !pk_ok_here() {
            return;
        }
        mod_open_app(1);
        PK_TYP[0] = 0;
        mod_list_set(1 + if what == PK_TS { 2 } else if what == PK_CC { 16 } else { 64 }, pk_cur(), pk_row);
        pk_draw(1);
    }
}
/// row 0: the channel's own again
unsafe fn pk_apply(row: c_int) {
    unsafe {
        let mut t = [0 as c_char; 64];
        let p0 = t.as_mut_ptr();
        let mut p;
        if row == 0 {
            mod_quick_clear();
            p = ps(p0, z!("The channel's own"));
        } else if PK_WHAT == PK_TS {
            mod_quick_tscc(row, mod_cc());
            p = pu(ps(p0, z!("Time slot ")), row as u32);
        } else if PK_WHAT == PK_CC {
            mod_quick_tscc(mod_ts(), row - 1);
            p = pu(ps(p0, z!("Color code ")), (row - 1) as u32);
        } else {
            mod_quick_ran(row - 1);
            p = pu(ps(p0, z!("RAN ")), (row - 1) as u32);
        }
        if row != 0 {
            p = ps(p, z!("\n(until you change channel)"));
        }
        let _ = p;
        mod_home();
        ui_toast(t.as_ptr());
    }
}
extern "C" fn pk_key(k: c_int) {
    unsafe {
        let tn = slen(&*(&raw const PK_TYP));
        if k >= K_0 && k <= K_9 && PK_WHAT != PK_TS {
            if tn < 2 {
                PK_TYP[tn] = b'0' + (k - K_0) as u8;
                PK_TYP[tn + 1] = 0;
            }
            mod_list_hint(pk_hint());
            return;
        }
        if tn != 0 && k == K_BACK {
            PK_TYP[tn - 1] = 0;
            mod_list_hint(pk_hint());
            return;
        }
        if k == K_HASH {
            pk_apply(0);
            return;
        }
        if tn != 0 && k == K_OK {
            let v = (PK_TYP[0] - b'0') as c_int * if tn > 1 { 10 } else { 1 } + if tn > 1 { (PK_TYP[1] - b'0') as c_int } else { 0 };
            let mx = if PK_WHAT == PK_CC { 15 } else { 63 };
            if v > mx {
                ui_toast(if PK_WHAT == PK_CC { z!("Color code 0-15") } else { z!("RAN 0-63") });
                return;
            }
            pk_apply(v + 1);
            return;
        }
        if tn != 0 && (k == K_UP || k == K_DOWN) {
            PK_TYP[0] = 0;
            mod_list_hint(pk_hint());
        }
        if k == K_BACK {
            mod_home();
            return;
        }
        if k == K_OK {
            pk_apply(mod_list_sel());
            return;
        }
        mod_list_key(k);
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
const fn module(draw: extern "C" fn(c_int), key: extern "C" fn(c_int)) -> Module {
    Module {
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
    }
}
#[unsafe(no_mangle)]
pub static pickct_module: Module = module(cy_pick_draw, cy_pick_key);
#[unsafe(no_mangle)]
pub static pickq_module: Module = module(pk_draw, pk_key);
