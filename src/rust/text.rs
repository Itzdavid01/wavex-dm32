// SPDX-License-Identifier: GPL-3.0-or-later
//! WaveX DM-32: Text as a whole app in Rust, its screen included: DMR texts in DMR, WaveX texts (UV-32 / AR-5RM) otherwise, the
//! texts as bubbles and the line being typed below (multi-tap). The line itself is the firmware's, the Chats use it too. It is
//! text_app.c's twin (`make TEXT=c`); tests/text_test.sh draws both and compares the pictures. No range slices (the build leaves
//! core's panic functions out). `unsafe` is only at the border with C. A panic is one trap instruction (rust.mk).
#![no_std]

use core::ffi::{c_char, c_int};

const K_0: c_int = 1;
const K_9: c_int = 10;
const K_STAR: c_int = 11;
const K_HASH: c_int = 12;
const K_OK: c_int = 13;
const K_P1: c_int = 17;
const K_P2: c_int = 18;
const SAFE_W: c_int = 220;
const IC_CHAT: c_int = 3;

#[repr(C)]
pub struct Font {
    _private: [u8; 0],
}
/// mod.h's mod_text_t
#[repr(C)]
struct Item {
    s: *const c_char,
    mine: c_int,
    st: c_int,
    from: u32,
}
unsafe extern "C" {
    static gfx_pal: [u16; 9];
    static mod_tiny: *const Font;
    fn mod_title(s: *const c_char);
    fn mod_rv_mode() -> c_int;
    fn mod_hz() -> u32;
    fn mod_dst_group() -> c_int;
    fn mod_put_freq(p: *mut c_char, hz: u32, decimals: c_int) -> *mut c_char;
    fn mod_put_s(p: *mut c_char, s: *const c_char) -> *mut c_char;
    fn mod_put_u(p: *mut c_char, v: u32, digits: c_int, pad: c_char) -> *mut c_char;
    fn mod_empty_card(y: c_int, icon: c_int, col: u16, l1: *const c_char, l2: *const c_char, l3: *const c_char);
    fn mod_text_syncs(syncs: *mut u32, good: *mut u32, bad: *mut u32) -> c_int;
    fn mod_text_n() -> c_int;
    fn mod_text_item(i: c_int, m: *mut Item);
    fn mod_text_wrap(s: *const c_char, out: *mut c_char) -> c_int;
    fn mod_comp_draw(empty: *const c_char);
    fn mod_comp_tap(d: c_int);
    fn mod_comp_untap();
    fn mod_comp_set(s: *const c_char);
    fn mod_comp_len() -> c_int;
    fn mod_comp_del();
    fn mod_text_send() -> c_int;
    fn mod_tx_why() -> *const c_char;
    fn ui_toast(s: *const c_char);
    fn mod_quick_pos() -> c_int;
    fn gfx_fill(x: c_int, y: c_int, w: c_int, h: c_int, c: u16);
    fn gfx_round(x: c_int, y: c_int, w: c_int, h: c_int, r: c_int, c: u16, bg: u16);
    fn gfx_text(f: *const Font, x: c_int, y: c_int, s: *const c_char, fg: u16, bg: u16) -> c_int;
    fn gfx_text_c(f: *const Font, cx: c_int, y: c_int, s: *const c_char, fg: u16, bg: u16) -> c_int;
    fn gfx_text_r(f: *const Font, rx: c_int, y: c_int, s: *const c_char, fg: u16, bg: u16) -> c_int;
    fn gfx_text_w(f: *const Font, s: *const c_char) -> c_int;
}
const fn rgb(r: u16, g: u16, b: u16) -> u16 {
    ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3)
}
macro_rules! z {
    ($s:expr) => {
        concat!($s, "\0").as_ptr().cast::<c_char>()
    };
}

extern "C" fn draw(full: c_int) {
    unsafe {
        let pal = gfx_pal;
        let (bg, group, text, dim) = (pal[0], pal[2], pal[4], pal[5]);
        let white = rgb(255, 255, 255);
        let blue = rgb(10, 132, 255);
        let green = rgb(48, 209, 88);
        let red = rgb(255, 69, 58);
        let mut t = [0 as c_char; 80];
        let dmr = mod_rv_mode() == 1;
        if full != 0 {
            let mut tt = [0 as c_char; 80];
            let tp = mod_put_freq(tt.as_mut_ptr(), mod_hz(), 3);
            mod_put_s(tp, if dmr { z!(" DMR") } else { z!(" MHz") });
            mod_title(tt.as_ptr());
            gfx_text_c(
                mod_tiny,
                SAFE_W / 2,
                294,
                if dmr {
                    if mod_dst_group() != 0 {
                        z!("OK: send to the talk group   *: delete")
                    } else {
                        z!("OK: send to the private ID   *: delete")
                    }
                } else {
                    z!("OK send   * # delete   P1 P2 quick texts")
                },
                dim,
                bg,
            );
        }
        gfx_fill(0, 50, SAFE_W, 200, bg);
        let (mut syncs, mut good, mut bad) = (0u32, 0u32, 0u32);
        if !dmr && mod_text_syncs(&mut syncs, &mut good, &mut bad) != 0 {
            let mut p = mod_put_s(t.as_mut_ptr(), z!("Heard "));
            p = mod_put_u(p, syncs, 1, b' ' as c_char);
            p = mod_put_s(p, z!("   good "));
            p = mod_put_u(p, good, 1, b' ' as c_char);
            p = mod_put_s(p, z!("   bad "));
            mod_put_u(p, bad, 1, b' ' as c_char);
            gfx_text_c(mod_tiny, SAFE_W / 2, 50, t.as_ptr(), dim, bg);
        }
        let mut y: c_int = 246;
        let n = mod_text_n();
        if n == 0 {
            mod_empty_card(
                60,
                IC_CHAT,
                green,
                z!("No texts yet"),
                if dmr { z!("Texts to and from this talk group") } else { z!("Texts with WaveX UV-32 and") },
                if dmr { z!("show up here") } else { z!("AR-5RM radios on this frequency") },
            );
        }
        let mut i = n - 1;
        while i >= 0 && y > 60 {
            let mut m = Item { s: core::ptr::null(), mine: 0, st: 0, from: 0 };
            mod_text_item(i, &mut m);
            let mut ln = [0 as c_char; 156]; // 3 lines of 52
            let lines = mod_text_wrap(m.s, ln.as_mut_ptr());
            let mut w = 0;
            let mut l = 0;
            while l < lines {
                let lw = gfx_text_w(mod_tiny, ln.as_ptr().add((l * 52) as usize));
                if lw > w {
                    w = lw;
                }
                l += 1;
            }
            w += 16;
            let h = lines * 16 + 8;
            let mine = m.mine != 0;
            if mine && !dmr {
                let cap = if m.st == 3 {
                    z!("Delivered")
                } else if m.st == 4 {
                    z!("Not delivered")
                } else {
                    z!("Sending...")
                };
                gfx_text_r(mod_tiny, 214, y - 12, cap, if m.st == 4 { red } else { dim }, bg);
                y -= 14;
            } else if !mine {
                let p = mod_put_s(t.as_mut_ptr(), z!("From "));
                mod_put_u(p, m.from, 1, b' ' as c_char);
                gfx_text(mod_tiny, 10, y - 12, t.as_ptr(), dim, bg);
                y -= 14;
            }
            y -= h;
            if y < 68 {
                break;
            }
            let x = if mine { 214 - w } else { 6 };
            let fill = if mine { blue } else { group };
            gfx_round(x, y, w, h, 10, fill, bg);
            l = 0;
            while l < lines {
                gfx_text(mod_tiny, x + 8, y + 4 + l * 16, ln.as_ptr().add((l * 52) as usize), if mine { white } else { text }, fill);
                l += 1;
            }
            y -= 6;
            i -= 1;
        }
        mod_comp_draw(if dmr { z!("Type a DMR text") } else { z!("Type a text") });
    }
}
static mut QI: c_int = -1;
extern "C" fn key(k: c_int) {
    unsafe {
        if k >= K_0 && k <= K_9 {
            mod_comp_tap(k - K_0);
            mod_comp_draw(z!(""));
            return;
        }
        mod_comp_untap();
        if k == K_P1 || k == K_P2 {
            // 1.8 (PR #233): the common replies and the Q codes; after them (#189) "MY POSITION" from the GPS
            const QUICK: [*const c_char; 17] = [
                z!("OK"), z!("YES"), z!("NO"), z!("73"), z!("ON MY WAY"), z!("CALL ME"), z!("WHERE ARE YOU?"), z!("BE RIGHT BACK"),
                z!("ALL GOOD"), z!("QRZ?"), z!("QRL?"), z!("QSY"), z!("QRX"), z!("QRT"), z!("QRV"), z!("THANKS"), z!("URGENT"),
            ];
            const NQ: c_int = 18;
            let mut q = QI;
            if k == K_P2 {
                q += 1;
                if q >= NQ {
                    q = 0;
                }
            } else {
                q -= 1;
                if q < 0 {
                    q += NQ;
                }
            }
            QI = q;
            if q == NQ - 1 {
                if mod_quick_pos() == 0 {
                    mod_comp_draw(z!(""));
                    ui_toast(z!("My position: needs a GPS fix"));
                    return;
                }
            } else {
                mod_comp_set(QUICK[q as usize]);
            }
            mod_comp_draw(z!(""));
            return;
        }
        if (k == K_STAR || k == K_HASH) && mod_comp_len() != 0 {
            mod_comp_del();
            mod_comp_draw(if mod_rv_mode() == 1 { z!("Type a DMR text") } else { z!("Type a text") });
            return;
        }
        if k == K_OK && mod_comp_len() != 0 {
            if mod_text_send() != 0 {
                draw(0);
            } else {
                let w = mod_tx_why();
                ui_toast(if *w != 0 { w } else { z!("Still sending the last one") });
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
pub static text_module: Module = Module {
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
