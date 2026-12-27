// SPDX-License-Identifier: GPL-3.0-or-later
//! WaveX DM-32 1.7: Contacts as a whole app in Rust, its pages, cards and the DMR contact editor included: a page for each mode, P1 / P2 to
//! the next. Each page: that mode's settings (your IDs and the radio's own values, on a page of their own), "+ New", then what you keep for
//! the mode. OK on one uses it, # edits, * twice deletes. DMR: your contacts (contacts.h, David Arroyo, PR #151), "Last heard", "Channel's
//! TG", "PC talk groups"; P25, NXDN, dPMR: the talk groups you keep names for; YSF: WIRES-X rooms; FM: your MDC ID; the last page: the 16
//! receive lists. What the radio's own settings are and what OK does (the radio, the settings, the flash they are kept in) stay in C
//! (contacts_core.inc, through mod.h's services); this is the pages, the typing and the keys. It is contacts_ui.inc's twin
//! (`make CONTACTS=c`); tests/contacts_mod_test.sh draws both on the same keys and compares the pictures. No range slices (the build
//! leaves core's panic functions out), no `%` or `*` by a constant the chip can't do (it has no divide: wrap by hand).
#![no_std]

use core::ffi::{c_char, c_int};

const K_0: c_int = 1;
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
const CT_MAX: c_int = 255;
const CT_NAME: usize = 12;
const CT_ID_MAX: u32 = 16_777_215;
const CH_RXG: c_int = 16;
const CH_RXG_N: usize = 12;
const CH_TGN_MAX: c_int = 511;
const TGN_DMR: c_int = 1;
const TGN_P25: c_int = 2;
const TGN_NXDN: c_int = 3;
const TGN_DPMR: c_int = 4;
const TGN_YSF: c_int = 5;

const CT_DMR: usize = 0;
const CT_P25: usize = 1;
const CT_NXDN: usize = 2;
const CT_DPMR: usize = 3;
const CT_YSF: usize = 4;
const CT_FM: usize = 5;
const CT_RXL: usize = 6;
const CT_N: usize = 7;
const CR_DMRID: u8 = 0;
const CR_PKEY: u8 = 3;
const CR_P25NAC: u8 = 6;
const CR_DPMRID: u8 = 11;
const CR_DGID: u8 = 12;
const CR_N: usize = 15;
const CK_SET: u8 = 0;
const CK_NEW: u8 = 1;
const CK_PCTG: u8 = 2;
const CK_BACK: u8 = 3;
const CK_LAST: u8 = 4;
const CK_ONE: u8 = 5;
const CK_FIX: u8 = 6;
const CK_LIST: u8 = 7;
const CV_PAGE: u8 = 0;
const CV_VALUE: u8 = 1;
const CV_NUM: u8 = 2;
const CV_NAME: u8 = 3;
const CV_LIST: u8 = 4;
const CV_LNUM: u8 = 5;
const CV_LNAME: u8 = 6;
const CV_SET: u8 = 7;
const CV_EDIT: u8 = 8;
const CV_PCTG: u8 = 9;
const CV_ADDTO: u8 = 10;
const CF_NAME: c_int = 0;
const CF_ID: c_int = 1;
const CF_TYPE: c_int = 2;
const CF_N: c_int = 3;

/// contacts.h's contact_t (the test compares its size with the header's)
#[repr(C)]
#[derive(Clone, Copy)]
pub struct Contact {
    id: u32,
    privc: u8,
    name: [u8; 13],
}
const CONTACT_SIZE: usize = 20;
const _: () = assert!(core::mem::size_of::<Contact>() == CONTACT_SIZE);
const CONTACT0: Contact = Contact { id: 0, privc: 0, name: [0; 13] };

unsafe extern "C" {
    fn mod_put_s(p: *mut c_char, s: *const c_char) -> *mut c_char;
    fn mod_put_u(p: *mut c_char, v: u32, digits: c_int, pad: c_char) -> *mut c_char;
    fn mod_put_hex3(p: *mut c_char, v: c_int) -> *mut c_char;
    fn mod_multitap(s: *mut c_char, max: c_int, k: c_int);
    fn mod_tap_reset();
    fn mod_mt_hit(d: c_int) -> c_int;
    fn mod_mt_note(d: c_int);
    fn mod_list_set(n: c_int, sel: c_int, f: extern "C" fn(c_int, *mut c_char, *mut c_char));
    fn mod_list_draw(title: *const c_char, hint: *const c_char);
    fn mod_list_hint(h: *const c_char);
    fn mod_list_key(k: c_int) -> c_int;
    fn mod_list_sel() -> c_int;
    fn mod_list_set_sel(i: c_int);
    fn mod_list_row(i: c_int);
    fn mod_app_title(t: *const c_char);
    fn mod_ct_empty(l1: *const c_char, l2: *const c_char, l3: *const c_char);
    fn mod_ct_card(title: *const c_char, big: *const c_char, help: *const c_char, keys: *const c_char);
    fn ui_toast(s: *const c_char);
    fn mod_digital() -> c_int;
    fn mod_dst_active() -> c_int;
    fn mod_dst_group() -> c_int;
    fn mod_ct_last_caller() -> u32;
    fn mod_put_who(p: *mut c_char, id: u32) -> *mut c_char;
    fn mod_cr_row(r: c_int, a: *mut c_char, b: *mut c_char);
    fn mod_cr_toggle(r: c_int, msg: *mut *const c_char) -> c_int;
    fn mod_cr_pkey_is_id() -> c_int;
    fn mod_cr_dgid_clear();
    fn mod_cr_commit(r: c_int, v: u32);
    fn mod_ct_own_tg() -> u32;
    fn mod_ct_dst_tg() -> u32;
    fn mod_ct_use_dmr(id: u32, group: c_int, name: *const c_char);
    fn mod_ct_use(tab: c_int, n: u32);
    fn mod_ct_back_clear();
    fn mod_chat_with(id: u32, group: c_int);
    fn mod_rxg_hear(l: c_int) -> c_int;
    fn mod_rxg_toggle_hear(l: c_int) -> c_int;
    fn mod_ct_name(n: u32) -> *const c_char;
    fn mod_iddb_name(id: u32, out: *mut c_char) -> c_int;
    fn contacts_count() -> c_int;
    fn contacts_get(i: c_int, c: *mut Contact) -> c_int;
    fn contacts_put(i: c_int, c: *const Contact) -> c_int;
    fn contacts_del(i: c_int) -> c_int;
    fn chans_tg_count(kind: c_int) -> c_int;
    fn chans_tg_at(kind: c_int, i: c_int) -> u32;
    fn chans_tg_name(kind: c_int, n: u32) -> *const c_char;
    fn chans_tg_set(kind: c_int, n: u32, name: *const c_char) -> c_int;
    fn chans_tg_del(kind: c_int, n: u32) -> c_int;
    fn chans_tg_names() -> c_int;
    fn chans_rxg(n: c_int, name: *mut c_char, tg: *mut u32) -> c_int;
    fn chans_rxg_set(n: c_int, name: *const c_char, tg: *const u32, count: c_int) -> c_int;
    fn dpmr_id_put(p: *mut c_char, id: u32) -> *mut c_char;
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

struct Strs<const N: usize>([*const c_char; N]);
unsafe impl<const N: usize> Sync for Strs<N> {}
static CT_TITLE: Strs<CT_N> = Strs([z!("DMR contacts"), z!("P25 talk groups"), z!("NXDN talk groups"), z!("dPMR contacts"), z!("YSF rooms"), z!("FM IDs"), z!("RX lists")]);
static CT_NEWROW: Strs<CT_N> = Strs([z!("+ New contact"), z!("+ New talk group"), z!("+ New talk group"), z!("+ New contact"), z!("+ New room"), z!(""), z!("")]);
static CT_SETROW: Strs<CT_N> = Strs([z!("DMR settings"), z!("P25 settings"), z!("NXDN settings"), z!("dPMR settings"), z!("YSF settings"), z!(""), z!("")]);
const CT_KIND: [c_int; CT_N] = [0, TGN_P25, TGN_NXDN, TGN_DPMR, TGN_YSF, 0, 0];
const CT_MAXN: [u32; CT_N] = [CT_ID_MAX, 65535, 65535, 9_999_999, 99999, 0, 16_777_215];
static CR_CARD: Strs<CR_N> = Strs([
    z!("My DMR ID"), z!(""), z!(""), z!("Privacy key"), z!(""), z!("My P25 ID"), z!("P25 NAC"), z!("P25 talk group"), z!("My NXDN ID"),
    z!("NXDN talk group"), z!("NXDN RAN"), z!("My dPMR ID"), z!("DG-ID sent"), z!(""), z!("My MDC ID"),
]);
static CR_HELP: Strs<CR_N> = Strs([
    z!("Your radioid.net ID"), z!(""), z!(""), z!("Basic: 1-255. 16-bit: 0-65535. Others: key ID"), z!(""), z!("The same as your DMR ID"),
    z!("Press 2 or 3 again for A-F"), z!("1 to 65535"), z!("1 to 65519"), z!("1 to 65519"), z!("0 to 63"), z!("The same as your DMR ID"),
    z!("0 to 99   *: as heard"), z!(""), z!("1 to 65535 (sent as 4 hex digits)"),
]);
const CR_MAX: [u32; CR_N] = [16_777_215, 1, 0, 65535, 1, 16_777_215, 0xFFF, 65535, 65519, 65519, 63, 9_999_999, 99, 1, 65535];
const FIX_DMR: [u8; 5] = [0, 1, 2, 3, 4];
const FIX_P25: [u8; 3] = [5, 6, 7];
const FIX_NXDN: [u8; 3] = [8, 9, 10];
const FIX_DPMR: [u8; 1] = [11];
const FIX_YSF: [u8; 2] = [12, 13];
const FIX_FM: [u8; 1] = [14];
const FIX_NONE: [u8; 0] = [];
fn fix(tab: usize) -> &'static [u8] {
    match tab {
        CT_DMR => &FIX_DMR,
        CT_P25 => &FIX_P25,
        CT_NXDN => &FIX_NXDN,
        CT_DPMR => &FIX_DPMR,
        CT_YSF => &FIX_YSF,
        CT_FM => &FIX_FM,
        _ => &FIX_NONE,
    }
}

static mut TAB: usize = 0;
static mut V: u8 = CV_PAGE;
static mut WHAT: c_int = 0;
static mut N: c_int = 0;
static mut DBACK: c_int = 0;
static mut DPC: c_int = 0;
static mut DLAST: u32 = 0;
static mut VAL: u32 = 0;
static mut DIGITS: c_int = 0;
static mut NUM: u32 = 0;
static mut NAME: [u8; 13] = [0; 13];
static mut RX: [u32; CH_RXG_N] = [0; CH_RXG_N];
static mut RXN: c_int = 0;
static mut RXNAME: [u8; 9] = [0; 9];
static mut DEL_ROW: c_int = -1;
static mut DEL_MS: u32 = 0;
static mut ADD_NUM: u32 = 0;
static mut ADD_ROW: c_int = 0;
static mut ED_I: c_int = 0;
static mut TYPING: bool = false;
static mut CC: Contact = CONTACT0;
static mut BUF: [u8; 16] = [0; 16];

fn slen(s: &[u8]) -> usize {
    let mut n = 0;
    while n < s.len() && s[n] != 0 {
        n += 1;
    }
    n
}
unsafe fn cstrlen(p: *const c_char) -> usize {
    unsafe {
        let mut n = 0;
        while *p.add(n) != 0 {
            n += 1;
        }
        n
    }
}
/// strncpy: up to max bytes of src, zero padded to dst's end
unsafe fn cpy(dst: *mut u8, len: usize, src: *const c_char, max: usize) {
    unsafe {
        let mut i = 0;
        let mut end = false;
        while i < len {
            let c = if i < max && !end { *src.add(i) as u8 } else { 0 };
            if c == 0 {
                end = true;
            }
            *dst.add(i) = c;
            i += 1;
        }
    }
}
unsafe fn tab_kind() -> c_int {
    unsafe { CT_KIND[TAB] }
}
unsafe fn last_caller_row() -> bool {
    unsafe { DLAST != 0 }
}

/// the page's length (and which of DMR's extra rows it has)
unsafe fn ct_rows() -> c_int {
    unsafe {
        if TAB == CT_RXL {
            return CH_RXG;
        }
        if TAB == CT_FM {
            return fix(CT_FM).len() as c_int;
        }
        if TAB == CT_DMR {
            DPC = chans_tg_count(TGN_DMR);
            DBACK = mod_dst_active();
            DLAST = mod_ct_last_caller();
            N = contacts_count();
            return 2 + (DPC > 0) as c_int + DBACK + last_caller_row() as c_int + N;
        }
        N = chans_tg_count(tab_kind());
        2 + N
    }
}
unsafe fn ct_first() -> c_int {
    unsafe {
        if TAB == CT_DMR {
            2 + (DPC > 0) as c_int + DBACK + last_caller_row() as c_int
        } else {
            2
        }
    }
}
/// what row i is (k: which one)
unsafe fn ct_kind_of(i: c_int, k: &mut c_int) -> u8 {
    unsafe {
        *k = i;
        if TAB == CT_RXL {
            return CK_LIST;
        }
        if TAB == CT_FM {
            return CK_FIX;
        }
        if i == 0 {
            return CK_SET;
        }
        if i == 1 {
            return CK_NEW;
        }
        let mut i = i - 2;
        if TAB == CT_DMR {
            if DPC > 0 {
                if i == 0 {
                    return CK_PCTG;
                }
                i -= 1;
            }
            if DBACK != 0 {
                if i == 0 {
                    return CK_BACK;
                }
                i -= 1;
            }
            if last_caller_row() {
                if i == 0 {
                    return CK_LAST;
                }
                i -= 1;
            }
        }
        *k = i;
        CK_ONE
    }
}
unsafe fn rxl_name(n: u32) -> *const c_char {
    unsafe { mod_ct_name(n) }
}
extern "C" fn ct_row(i: c_int, a: *mut c_char, b: *mut c_char) {
    unsafe {
        let mut k: c_int = 0;
        if V == CV_SET {
            mod_cr_row(fix(TAB)[i as usize] as c_int, a, b);
            return;
        }
        if V == CV_LIST || V == CV_LNUM || V == CV_LNAME {
            let nm = rxl_name(RX[i as usize]);
            pu(a, RX[i as usize]);
            if !nm.is_null() {
                ps(b, nm);
            }
            return;
        }
        if V == CV_ADDTO {
            // the 16 receive lists: its name and how many it holds
            let mut nm = [0 as c_char; 9];
            let mut tg = [0u32; CH_RXG_N];
            let mut n = 0u32;
            if chans_rxg(i + 1, nm.as_mut_ptr(), tg.as_mut_ptr()) != 0 {
                let mut j = 0;
                while j < CH_RXG_N {
                    if tg[j] != 0 && tg[j] != 0xFFFF_FFFF {
                        n += 1;
                    }
                    j += 1;
                }
            }
            let mut p = ps(a, z!("List "));
            p = pu(p, (i + 1) as u32);
            if nm[0] != 0 {
                p = ps(p, z!("  "));
                ps(p, nm.as_ptr());
            }
            p = pu(b, n);
            ps(p, z!(" of 12"));
            return;
        }
        if V == CV_PCTG {
            let n = chans_tg_at(TGN_DMR, i);
            let nm = chans_tg_name(TGN_DMR, n);
            pu(a, n);
            if !nm.is_null() {
                ps(b, nm);
            }
            return;
        }
        if V == CV_EDIT {
            let lab = [z!("Name"), z!("DMR ID / TG"), z!("Call")];
            ps(a, lab[i as usize]);
            if TYPING && i == mod_list_sel() {
                ps(ps(b, (&raw const BUF).cast()), z!("_"));
                return;
            }
            if i == CF_NAME {
                ps(b, if CC.name[0] != 0 { (&raw const CC.name).cast() } else { z!("-") });
            } else if i == CF_ID {
                if CC.id != 0 {
                    pu(b, CC.id);
                } else {
                    ps(b, z!("-"));
                }
            } else {
                ps(b, if CC.privc != 0 { z!("Private (a person)") } else { z!("Group (a TG)") });
            }
            return;
        }
        let kind = ct_kind_of(i, &mut k);
        match kind {
            CK_LIST => {
                let mut nm = [0 as c_char; 9];
                let n = chans_rxg(i + 1, nm.as_mut_ptr(), core::ptr::null_mut());
                let mut p = pu(a, (i + 1) as u32);
                if nm[0] != 0 {
                    *p = b' ' as c_char;
                    p = p.add(1);
                    *p = b' ' as c_char;
                    p = p.add(1);
                    ps(p, nm.as_ptr());
                }
                if n == 0 {
                    ps(b, z!("Empty"));
                } else {
                    p = pu(b, n as u32);
                    ps(p, if n == 1 { z!(" group") } else { z!(" groups") });
                }
                return;
            }
            CK_FIX => {
                mod_cr_row(fix(TAB)[i as usize] as c_int, a, b);
                return;
            }
            CK_SET => {
                ps(a, CT_SETROW.0[TAB]);
                ps(b, z!(">"));
                return;
            }
            CK_NEW => {
                ps(a, CT_NEWROW.0[TAB]);
                let mut p = pu(b, N as u32);
                if TAB == CT_DMR {
                    *p = b'/' as c_char;
                    p = p.add(1);
                    pu(p, CT_MAX as u32);
                }
                return;
            }
            CK_PCTG => {
                ps(a, z!("PC talk groups"));
                pu(b, DPC as u32);
                return;
            }
            CK_BACK => {
                ps(a, z!("Channel's TG"));
                pu(b, mod_ct_own_tg());
                return;
            }
            CK_LAST => {
                ps(a, z!("Last heard"));
                mod_put_who(b, DLAST);
                return;
            }
            _ => {}
        }
        if TAB == CT_DMR {
            let mut c = CONTACT0;
            if contacts_get(k, &mut c) == 0 {
                return;
            }
            if c.name[0] != 0 {
                ps(a, c.name.as_ptr().cast());
            } else {
                pu(a, c.id);
            }
            pu(ps(b, if c.privc != 0 { z!("ID ") } else { z!("TG ") }), c.id);
            return;
        }
        let n = chans_tg_at(tab_kind(), k);
        if TAB == CT_DPMR {
            dpmr_id_put(a, n);
        } else {
            mod_put_u(a, n, if TAB == CT_YSF { 5 } else { 1 }, b'0' as c_char);
        }
        let nm = chans_tg_name(tab_kind(), n);
        if !nm.is_null() {
            ps(b, nm);
        }
    }
}
/// the number on row i of a names page (0: not one)
unsafe fn ct_num_at(i: c_int) -> u32 {
    unsafe {
        let mut k = 0;
        if TAB == CT_DMR || ct_kind_of(i, &mut k) != CK_ONE {
            return 0;
        }
        chans_tg_at(tab_kind(), k)
    }
}
/// the screen's rows (sel: the row to be on)
unsafe fn ct_set(sel: c_int) {
    unsafe {
        let n = match V {
            CV_SET => fix(TAB).len() as c_int,
            CV_LIST => RXN,
            CV_EDIT => CF_N,
            CV_PCTG => chans_tg_count(TGN_DMR),
            CV_ADDTO => CH_RXG,
            _ => ct_rows(),
        };
        mod_list_set(n, if sel < n { sel } else { n - 1 }, ct_row);
        if mod_list_sel() < 0 {
            mod_list_set_sel(0);
        }
    }
}
extern "C" fn open() {
    unsafe {
        let d = mod_digital();
        TAB = if d == 3 {
            CT_P25
        } else if d == 2 || d == 4 {
            CT_NXDN
        } else if d == 5 {
            CT_DPMR
        } else if d == 6 {
            CT_YSF
        } else {
            CT_DMR
        };
        V = CV_PAGE;
        DEL_ROW = -1;
        ct_set(1); // on "+ New" (the settings above it)
    }
}
unsafe fn ct_edit_keys() -> *const c_char {
    unsafe {
        if TYPING {
            z!("OK: done   Back: delete")
        } else {
            z!("OK: change  Back: save  *: cancel")
        }
    }
}
/// the keys under a page; on the DMR page a contact or the last caller has its own, with 0: their chat
unsafe fn ct_page_hint() -> *const c_char {
    unsafe {
        if TAB == CT_RXL {
            return z!("P1 P2: page   OK: open (an empty one starts a list)");
        }
        if TAB == CT_FM {
            return z!("P1 P2: page   OK: change");
        }
        if TAB == CT_DMR {
            let mut kk = 0;
            let kind = ct_kind_of(mod_list_sel(), &mut kk);
            if kind == CK_ONE {
                return z!("OK: use  0: text  7: list  #: edit  *: del  P1 P2: page");
            }
            if kind == CK_LAST {
                return z!("OK: use  0: text  7: list  #: keep  P1 P2: page");
            }
        }
        z!("OK: use  7: list  #: edit  *: delete  P1 P2: page")
    }
}
unsafe fn draw_now() {
    unsafe {
        let mut t = [0 as c_char; 40];
        let tp = t.as_mut_ptr();
        match V {
            CV_VALUE => {
                if DIGITS == 0 {
                    ps(tp, z!("-"));
                } else if WHAT == CR_P25NAC as c_int {
                    mod_put_hex3(tp, VAL as c_int);
                } else {
                    mod_put_u(tp, VAL, if WHAT == CR_DPMRID as c_int { DIGITS } else { 1 }, b'0' as c_char);
                }
                let title = if WHAT == CR_PKEY as c_int && mod_cr_pkey_is_id() != 0 { z!("Key ID") } else { CR_CARD.0[WHAT as usize] };
                mod_ct_card(title, tp, CR_HELP.0[WHAT as usize], z!("Back: delete    OK: save"));
                return;
            }
            CV_NUM | CV_LNUM => {
                if DIGITS == 0 {
                    ps(tp, z!("-"));
                } else {
                    mod_put_u(tp, VAL, if TAB == CT_DPMR { DIGITS } else { 1 }, b'0' as c_char);
                }
                mod_ct_card(
                    if V == CV_LNUM { z!("Add a talk group") } else { CT_NEWROW.0[TAB].add(2) },
                    tp,
                    if TAB == CT_YSF && V == CV_NUM { z!("The room's 5 digits") } else { z!("Its number") },
                    z!("Back: delete    OK: next"),
                );
                return;
            }
            CV_NAME | CV_LNAME => {
                let p = ps(tp, if V == CV_LNAME { (&raw const RXNAME).cast() } else { (&raw const NAME).cast() });
                ps(p, z!("_"));
                mod_ct_card(
                    if V == CV_LNAME { z!("List name") } else { z!("Name") },
                    tp,
                    if V == CV_LNAME { z!("0-9: letters (8 at most)") } else { z!("0-9: letters (12 at most)") },
                    z!("Back: delete    OK: save"),
                );
                return;
            }
            CV_LIST => {
                let mut p = ps(tp, z!("List "));
                p = pu(p, WHAT as u32);
                if RXNAME[0] != 0 {
                    p = ps(p, z!(": "));
                    ps(p, (&raw const RXNAME).cast());
                }
                let hear = mod_rxg_hear(WHAT) != 0;
                let h = if hear {
                    z!("Hear only: On  (8: switch)  #: add  *: delete  0: name")
                } else {
                    z!("Hear only: Off  (8: switch)  #: add  *: delete  0: name")
                };
                if RXN == 0 {
                    mod_app_title(tp);
                    mod_ct_empty(z!("No talk groups yet"), z!("#: add one   0: name the list"), core::ptr::null());
                    mod_list_hint(if hear { z!("Hear only: On  (8: switch)") } else { z!("Hear only: Off  (8: switch)") });
                    return;
                }
                mod_list_draw(tp, h);
                return;
            }
            CV_ADDTO => {
                mod_list_draw(z!("Add to which list"), z!("OK: add it   Back: cancel"));
                return;
            }
            CV_SET => {
                mod_list_draw(CT_SETROW.0[TAB], z!("OK: change   Back: contacts"));
                return;
            }
            CV_EDIT => {
                mod_list_draw(if ED_I < 0 { z!("New contact") } else { z!("Edit contact") }, ct_edit_keys());
                return;
            }
            CV_PCTG => {
                if chans_tg_count(TGN_DMR) == 0 {
                    mod_app_title(z!("PC talk groups"));
                    mod_ct_empty(z!("None left"), z!(""), z!(""));
                    return;
                }
                mod_list_draw(z!("PC talk groups"), z!("OK: use   #: keep as contact   *: delete"));
                return;
            }
            _ => {}
        }
        mod_list_draw(CT_TITLE.0[TAB], ct_page_hint());
    }
}
extern "C" fn draw(_full: c_int) {
    unsafe { draw_now() }
}
unsafe fn back_to(v: u8, sel: c_int) {
    unsafe {
        V = v;
        ct_set(sel);
        draw_now();
    }
}
extern "C" fn back() -> c_int {
    unsafe {
        match V {
            CV_VALUE | CV_NUM | CV_LNUM => {
                if DIGITS != 0 {
                    VAL = if WHAT == CR_P25NAC as c_int && V == CV_VALUE { VAL >> 4 } else { VAL / 10 };
                    DIGITS -= 1;
                    draw_now();
                    return 1;
                }
                if V == CV_VALUE {
                    back_to(if TAB == CT_FM { CV_PAGE } else { CV_SET }, 0);
                } else if V == CV_LNUM {
                    back_to(CV_LIST, 0);
                } else {
                    back_to(CV_PAGE, 1);
                }
                1
            }
            CV_NAME | CV_LNAME => {
                let s: &mut [u8] = if V == CV_LNAME { &mut *(&raw mut RXNAME) } else { &mut *(&raw mut NAME) };
                let n = slen(s);
                if n != 0 {
                    s[n - 1] = 0;
                    mod_tap_reset();
                    draw_now();
                    return 1;
                }
                if V == CV_LNAME {
                    back_to(CV_LIST, 0);
                } else {
                    back_to(CV_PAGE, 1);
                }
                1
            }
            CV_LIST => {
                back_to(CV_PAGE, WHAT - 1);
                1
            }
            CV_SET => {
                back_to(CV_PAGE, 0);
                1
            }
            CV_PCTG => {
                back_to(CV_PAGE, 2);
                1
            }
            CV_ADDTO => {
                back_to(CV_PAGE, ADD_ROW);
                1
            }
            CV_EDIT => {
                edit_key(K_BACK);
                1
            }
            _ => 0,
        }
    }
}
// ---- the DMR contact editor: Up/Down field, digits type, OK changes, Back saves, * cancels ----
unsafe fn edit_open(i: c_int, from: &Contact) {
    unsafe {
        V = CV_EDIT;
        ED_I = i;
        TYPING = false;
        DEL_ROW = -1;
        CC = *from;
        ct_set(CF_NAME);
        draw_now();
    }
}
unsafe fn dec_buf() -> u32 {
    unsafe {
        let b = &*(&raw const BUF);
        let mut v: u32 = 0;
        let mut i = 0;
        while i < 16 && b[i] != 0 {
            v = v.wrapping_mul(10).wrapping_add((b[i] - b'0') as u32);
            i += 1;
        }
        v
    }
}
unsafe fn edit_commit() {
    unsafe {
        if !TYPING {
            return;
        }
        TYPING = false;
        let sel = mod_list_sel();
        if sel == CF_NAME {
            CC.name = [0; 13];
            cpy((&raw mut CC.name).cast(), 13, (&raw const BUF).cast(), CT_NAME);
            return;
        }
        if sel == CF_ID && BUF[0] != 0 {
            let v = dec_buf();
            CC.id = if v <= CT_ID_MAX { v } else { 0 }; // (typing stops at the limit)
            if v >= 1_000_000 {
                CC.privc = 1; // a 7-digit number is a person's ID (talk groups are shorter)
            }
        }
    }
}
unsafe fn edit_leave(save: bool) {
    unsafe {
        edit_commit();
        let mut save = save;
        let mut at: c_int = -1;
        let mut noid = false;
        if save {
            if CC.id == 0 {
                noid = true;
                save = false;
            } else {
                if CC.name[0] == 0 {
                    let mut nm = [0 as c_char; 13];
                    if mod_iddb_name(CC.id, nm.as_mut_ptr()) != 0 {
                        cpy((&raw mut CC.name).cast(), 13, nm.as_ptr(), CT_NAME);
                        CC.name[CT_NAME] = 0;
                    }
                }
                at = contacts_put(ED_I, &raw const CC); // (no name: the database's)
            }
        }
        V = CV_PAGE;
        ct_rows();
        ct_set(if at >= 0 { ct_first() + at } else { 1 }); // on it, or on "+ New contact"
        draw_now();
        if save {
            toast(if at >= 0 {
                z!("Saved")
            } else if contacts_count() >= CT_MAX {
                z!("Not saved: list full")
            } else {
                z!("Not saved: flash busy")
            });
        } else {
            toast(if noid { z!("No DMR ID: not saved") } else { z!("Not changed") });
        }
    }
}
unsafe fn edit_key(k: c_int) {
    unsafe {
        let f = mod_list_sel();
        let was = TYPING;
        if k == K_BACK {
            if TYPING {
                let n = slen(&*(&raw const BUF));
                if n != 0 {
                    BUF[n - 1] = 0;
                } else {
                    TYPING = false;
                }
                mod_list_row(f);
            } else {
                edit_leave(true);
                return;
            }
        } else if k == K_STAR && !TYPING {
            edit_leave(false);
            return;
        } else if k == K_UP || k == K_DOWN {
            edit_commit();
            mod_list_key(k);
            mod_list_row(CF_TYPE); // (list_key redraws the two rows)
        } else if TYPING && k == K_OK {
            edit_commit();
            mod_list_row(f);
            mod_list_row(CF_TYPE); // (7 digits turn Call to Private)
        } else if k >= K_0 && k <= K_9 && (f == CF_NAME || f == CF_ID) {
            if !TYPING {
                TYPING = true;
                BUF[0] = 0;
                mod_tap_reset();
            }
            if f == CF_NAME {
                mod_multitap((&raw mut BUF).cast(), CT_NAME as c_int, k);
            } else {
                // DMR carries 24-bit IDs: a digit that would go past 16777215 is refused
                let v = dec_buf();
                if v.wrapping_mul(10).wrapping_add((k - K_0) as u32) > CT_ID_MAX {
                    toast(z!("DMR IDs go up to 16777215"));
                    return;
                }
                let n = slen(&*(&raw const BUF));
                BUF[n] = b'0' + (k - K_0) as u8;
                BUF[n + 1] = 0;
            }
            mod_list_row(f);
        } else if k == K_OK || k == K_P1 || k == K_P2 {
            if f == CF_TYPE {
                CC.privc = (CC.privc == 0) as u8;
                mod_list_row(f);
            } else if k == K_OK {
                TYPING = true;
                BUF[0] = 0;
                mod_tap_reset();
                mod_list_row(f);
            }
        }
        if V == CV_EDIT && was != TYPING {
            mod_list_hint(ct_edit_keys());
        }
    }
}
unsafe fn save_rx() {
    unsafe {
        if chans_rxg_set(WHAT, (&raw const RXNAME).cast(), (&raw const RX).cast(), RXN) == 0 {
            toast(z!("Not saved: flash busy"));
        }
    }
}
unsafe fn value_open(r: u8) {
    unsafe {
        let mut msg: *const c_char = core::ptr::null();
        let h = mod_cr_toggle(r as c_int, &mut msg);
        if h == 2 {
            toast(msg);
            return;
        }
        if h == 1 {
            ct_set(mod_list_sel());
            draw_now();
            if !msg.is_null() {
                toast(msg);
            }
            return;
        }
        WHAT = r as c_int;
        V = CV_VALUE;
        VAL = 0;
        DIGITS = 0;
        mod_tap_reset();
        draw_now(); // typed fresh
    }
}
unsafe fn value_key(k: c_int) {
    unsafe {
        let dig = if k >= K_0 && k <= K_9 { k - K_0 } else { -1 };
        if WHAT == CR_P25NAC as c_int {
            // hex: 2 again within a second A B C, 3 again D E F
            if dig >= 0 {
                let hx: &[u8] = match dig {
                    2 => b"2ABC",
                    3 => b"3DEF",
                    _ => b"0",
                };
                if mod_mt_hit(dig) != 0 && DIGITS != 0 && hx.len() > 1 {
                    let cur = (VAL & 15) as c_int;
                    let mut j = 0;
                    while j < hx.len() && (if hx[j] >= b'A' { hx[j] as c_int - b'A' as c_int + 10 } else { hx[j] as c_int - b'0' as c_int }) != cur {
                        j += 1;
                    }
                    let nj = if j + 1 < hx.len() { j + 1 } else { 0 };
                    let c = hx[nj];
                    VAL = (VAL & !15u32) | (if c >= b'A' { c as u32 - b'A' as u32 + 10 } else { c as u32 - b'0' as u32 });
                } else if DIGITS < 3 {
                    VAL = VAL << 4 | dig as u32;
                    DIGITS += 1;
                }
                mod_mt_note(dig);
                draw_now();
                return;
            }
        } else if dig >= 0 {
            if VAL.wrapping_mul(10).wrapping_add(dig as u32) <= CR_MAX[WHAT as usize] && DIGITS < 8 {
                VAL = VAL * 10 + dig as u32;
                DIGITS += 1;
            }
            draw_now();
            return;
        }
        let bk = if TAB == CT_FM { CV_PAGE } else { CV_SET };
        let mut row = 0;
        let f = fix(TAB);
        let mut i = 0;
        while i < f.len() {
            if f[i] as c_int == WHAT {
                row = i as c_int;
            }
            i += 1;
        }
        if k == K_STAR && WHAT == CR_DGID as c_int {
            mod_cr_dgid_clear();
            back_to(bk, row);
            return;
        }
        if k != K_OK {
            return;
        }
        let v = VAL;
        let r = WHAT;
        if DIGITS == 0 && r != CR_DMRID as c_int {
            back_to(bk, row); // nothing typed: unchanged
            return;
        }
        mod_cr_commit(r, v);
        back_to(bk, row);
    }
}
/// a name for a number of a names page (the one it has, to change)
unsafe fn name_open(n: u32) {
    unsafe {
        NUM = n;
        NAME[0] = 0;
        mod_tap_reset();
        let nm = chans_tg_name(tab_kind(), n);
        if !nm.is_null() {
            cpy((&raw mut NAME).cast(), 13, nm, 12);
            NAME[12] = 0;
        }
        V = CV_NAME;
        draw_now();
    }
}
/// 1 on the second * (within 3 s, on the same row)
unsafe fn del_twice(what: *const c_char) -> bool {
    unsafe {
        if DEL_ROW != mod_list_sel() || DEL_MS > 3000 {
            DEL_ROW = mod_list_sel();
            DEL_MS = 0;
            toast(what);
            return false;
        }
        DEL_ROW = -1;
        true
    }
}
extern "C" fn tick(ms: u32) {
    unsafe {
        if DEL_MS < 100_000 {
            DEL_MS += ms;
        }
    }
}
unsafe fn num_start() {
    unsafe {
        V = CV_NUM;
        VAL = 0;
        DIGITS = 0;
        draw_now();
    }
}
extern "C" fn key(k: c_int) {
    unsafe {
        let dig = if k >= K_0 && k <= K_9 { k - K_0 } else { -1 };
        match V {
            CV_EDIT => {
                edit_key(k);
                return;
            }
            CV_VALUE => {
                value_key(k);
                return;
            }
            CV_SET => {
                if k == K_OK {
                    value_open(fix(TAB)[mod_list_sel() as usize]);
                    return;
                }
                mod_list_key(k);
                return;
            }
            CV_NUM | CV_LNUM => {
                // a number typed
                if dig >= 0 {
                    if VAL.wrapping_mul(10).wrapping_add(dig as u32) <= CT_MAXN[TAB] && DIGITS < 8 {
                        VAL = VAL * 10 + dig as u32;
                        DIGITS += 1;
                    }
                    draw_now();
                    return;
                }
                if k != K_OK {
                    return;
                }
                if DIGITS == 0 || VAL == 0 {
                    toast(z!("Type a number"));
                    return;
                }
                if V == CV_LNUM {
                    // into the receive list
                    let mut i = 0;
                    while i < RXN {
                        if RX[i as usize] == VAL {
                            toast(z!("Already in the list"));
                            return;
                        }
                        i += 1;
                    }
                    RX[RXN as usize] = VAL;
                    RXN += 1;
                    save_rx();
                    back_to(CV_LIST, RXN - 1);
                    return;
                }
                name_open(VAL);
                return;
            }
            CV_NAME | CV_LNAME => {
                // a name typed
                let s: *mut u8 = if V == CV_LNAME { (&raw mut RXNAME).cast() } else { (&raw mut NAME).cast() };
                if dig >= 0 {
                    mod_multitap(s.cast(), if V == CV_LNAME { 8 } else { 12 }, k);
                    draw_now();
                    return;
                }
                if k != K_OK {
                    return;
                }
                let mut n = cstrlen(s.cast()) as isize;
                while n > 0 && *s.offset(n - 1) == b' ' {
                    n -= 1;
                    *s.offset(n) = 0; // (spaces at the end)
                }
                if V == CV_LNAME {
                    save_rx();
                    back_to(CV_LIST, 0);
                    return;
                }
                if n == 0 {
                    toast(z!("Type a name"));
                    return;
                }
                if chans_tg_set(tab_kind(), NUM, s.cast()) == 0 {
                    toast(if chans_tg_names() >= CH_TGN_MAX { z!("Full: 511 names at most") } else { z!("Not saved: flash busy") });
                    return;
                }
                V = CV_PAGE;
                ct_rows();
                let mut at = 1;
                let mut i = ct_first();
                while i < ct_first() + N {
                    if ct_num_at(i) == NUM {
                        at = i;
                        break;
                    }
                    i += 1;
                }
                ct_set(at);
                draw_now();
                toast(z!("Saved"));
                return;
            }
            CV_PCTG => {
                // the PC's talk groups
                let n = chans_tg_at(TGN_DMR, mod_list_sel());
                if n == 0 {
                    mod_list_key(k);
                    return;
                }
                if k == K_OK {
                    mod_ct_use_dmr(n, 1, chans_tg_name(TGN_DMR, n));
                    return;
                }
                if k == K_HASH {
                    // kept as a contact (its name with it)
                    let mut c = CONTACT0;
                    c.id = n;
                    c.privc = 0;
                    let nm = chans_tg_name(TGN_DMR, n);
                    if !nm.is_null() {
                        cpy((&raw mut c.name).cast(), 13, nm, CT_NAME);
                    }
                    edit_open(-1, &c);
                    return;
                }
                if k == K_STAR {
                    if !del_twice(z!("Press * again to delete it")) {
                        return;
                    }
                    let ok = chans_tg_del(TGN_DMR, n);
                    ct_set(mod_list_sel());
                    draw_now();
                    toast(if ok != 0 { z!("Deleted") } else { z!("Not deleted: flash busy") });
                    return;
                }
                if mod_list_key(k) != 0 {
                    DEL_ROW = -1;
                }
                return;
            }
            CV_ADDTO => {
                // which receive list a contact goes into
                if k == K_OK {
                    let mut nm = [0 as c_char; 9];
                    let mut tg = [0u32; CH_RXG_N];
                    let mut n = 0usize;
                    let l = mod_list_sel() + 1;
                    chans_rxg(l, nm.as_mut_ptr(), tg.as_mut_ptr());
                    let mut j = 0;
                    while j < CH_RXG_N {
                        if tg[j] != 0 && tg[j] != 0xFFFF_FFFF {
                            tg[n] = tg[j];
                            n += 1;
                        }
                        j += 1;
                    }
                    j = 0;
                    while j < n {
                        if tg[j] == ADD_NUM {
                            toast(z!("Already in that list"));
                            return;
                        }
                        j += 1;
                    }
                    if n >= CH_RXG_N {
                        toast(z!("That list is full (12)"));
                        return;
                    }
                    tg[n] = ADD_NUM;
                    n += 1;
                    if chans_rxg_set(l, nm.as_ptr(), tg.as_ptr(), n as c_int) == 0 {
                        toast(z!("Not saved: flash busy"));
                        return;
                    }
                    back_to(CV_PAGE, ADD_ROW);
                    toast(z!("Added to the list"));
                    return;
                }
                mod_list_key(k);
                return;
            }
            CV_LIST => {
                // a receive list
                if k == K_HASH {
                    if RXN >= CH_RXG_N as c_int {
                        toast(z!("12 talk groups at most"));
                        return;
                    }
                    V = CV_LNUM;
                    VAL = 0;
                    DIGITS = 0;
                    draw_now();
                    return;
                }
                if k == K_0 {
                    V = CV_LNAME;
                    mod_tap_reset();
                    draw_now();
                    return;
                }
                if k == K_8 {
                    // Hear only (default: a channel with this list plays only its groups) or only for cycling
                    let on = mod_rxg_toggle_hear(WHAT);
                    draw_now();
                    toast(if on != 0 { z!("Hear only: On\nthe channel plays this list") } else { z!("Hear only: Off\nthe channel plays its own TG") });
                    return;
                }
                if k == K_STAR && RXN != 0 {
                    if !del_twice(z!("Press * again to take it out")) {
                        return;
                    }
                    let mut i = mod_list_sel();
                    while i + 1 < RXN {
                        RX[i as usize] = RX[(i + 1) as usize];
                        i += 1;
                    }
                    RXN -= 1;
                    save_rx();
                    back_to(CV_LIST, if mod_list_sel() < RXN { mod_list_sel() } else { RXN - 1 });
                    return;
                }
                if mod_list_key(k) != 0 {
                    DEL_ROW = -1;
                }
                return;
            }
            _ => {}
        }
        // a page
        if k == K_P1 || k == K_P2 {
            if k == K_P2 {
                TAB += 1;
                if TAB >= CT_N {
                    TAB = 0;
                }
            } else if TAB == 0 {
                TAB = CT_N - 1;
            } else {
                TAB -= 1;
            }
            DEL_ROW = -1;
            ct_set(if TAB == CT_RXL || TAB == CT_FM { 0 } else { 1 });
            draw_now();
            return;
        }
        let mut kk = 0;
        let kind = ct_kind_of(mod_list_sel(), &mut kk);
        let mut c = CONTACT0;
        if k != K_STAR {
            DEL_ROW = -1;
        }
        if kind == CK_LIST {
            if k == K_OK {
                WHAT = mod_list_sel() + 1;
                RXN = chans_rxg(WHAT, (&raw mut RXNAME).cast(), (&raw mut RX).cast());
                back_to(CV_LIST, 0);
                return;
            }
            mod_list_key(k);
            return;
        }
        if kind == CK_FIX {
            if k == K_OK {
                value_open(fix(TAB)[mod_list_sel() as usize]);
                return;
            }
            mod_list_key(k);
            return;
        }
        if k == K_OK {
            match kind {
                CK_SET => {
                    back_to(CV_SET, 0);
                    return;
                }
                CK_PCTG => {
                    back_to(CV_PCTG, 0);
                    return;
                }
                CK_NEW => {
                    if TAB == CT_DMR {
                        edit_open(-1, &c);
                    } else {
                        num_start();
                    }
                    return;
                }
                CK_BACK => {
                    mod_ct_back_clear();
                    return;
                }
                CK_LAST => {
                    let mut nm = [0 as c_char; 24];
                    mod_put_who(nm.as_mut_ptr(), DLAST);
                    mod_ct_use_dmr(DLAST, 0, nm.as_ptr());
                    return;
                }
                _ => {}
            }
            if TAB == CT_DMR {
                if contacts_get(kk, &mut c) != 0 {
                    mod_ct_use_dmr(c.id, (c.privc == 0) as c_int, c.name.as_ptr().cast());
                }
                return;
            }
            mod_ct_use(TAB as c_int, ct_num_at(mod_list_sel()));
            return;
        }
        if k == K_HASH {
            // edit (or keep the last caller / the talk group in use as a contact); elsewhere: a new one
            if TAB == CT_DMR {
                if kind == CK_ONE && contacts_get(kk, &mut c) != 0 {
                    edit_open(kk, &c);
                    return;
                }
                if kind == CK_LAST {
                    c.id = DLAST;
                    c.privc = 1;
                    edit_open(-1, &c);
                    return;
                }
                if kind == CK_BACK && mod_dst_active() != 0 {
                    c.id = mod_ct_dst_tg();
                    c.privc = (mod_dst_group() == 0) as u8;
                    edit_open(-1, &c);
                    return;
                }
                edit_open(-1, &c);
                return;
            }
            if kind == CK_ONE {
                name_open(ct_num_at(mod_list_sel()));
                return;
            }
            num_start();
            return;
        }
        if k == K_0 && TAB == CT_DMR && (kind == CK_ONE || kind == CK_LAST) {
            // a text to them: their chat
            if kind == CK_LAST {
                c.id = DLAST;
                c.privc = 1;
            } else if contacts_get(kk, &mut c) == 0 {
                return;
            }
            mod_chat_with(c.id, (c.privc == 0) as c_int);
            return;
        }
        if k == K_7 && (kind == CK_ONE || kind == CK_LAST) && TAB != CT_RXL && TAB != CT_FM {
            // into a receive list (it is what a channel hears, or cycles through)
            let mut id: u32 = 0;
            if kind == CK_LAST {
                id = DLAST;
            } else if TAB == CT_DMR {
                if contacts_get(kk, &mut c) != 0 {
                    id = c.id;
                }
            } else {
                id = ct_num_at(mod_list_sel());
            }
            if id == 0 {
                return;
            }
            ADD_NUM = id;
            ADD_ROW = mod_list_sel();
            V = CV_ADDTO;
            ct_set(0);
            draw_now();
            return;
        }
        if k == K_STAR && kind == CK_ONE {
            if !del_twice(z!("Press * again to delete it")) {
                return;
            }
            let ok = if TAB == CT_DMR { contacts_del(kk) } else { chans_tg_del(tab_kind(), ct_num_at(mod_list_sel())) };
            ct_set(mod_list_sel());
            draw_now();
            toast(if ok != 0 { z!("Deleted") } else { z!("Not deleted: flash busy") });
            return;
        }
        if mod_list_key(k) != 0 {
            DEL_ROW = -1;
            if TAB == CT_DMR {
                mod_list_hint(ct_page_hint());
            }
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
pub static contacts_module: Module = Module {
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
