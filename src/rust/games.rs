// SPDX-License-Identifier: GPL-3.0-or-later
//! WaveX DM-32: Games in Rust: Snake, Tetris, Flappy and Pac-Man, the same four the UV-32 has. The menu lists them; OK or 1-4 starts one, Back goes back to the
//! menu. Times are in ms from the main loop's tick. Everything draws in place (only what moved), so nothing flickers. They are left out of the builds for
//! David's radio (-DWAVEX_NO_GAMES) but stay in the code and the computer tests. games_app.c is the twin (`make GAMES=c`); tests/games_app_test.sh draws both
//! and compares the pictures.
#![no_std]

use core::ffi::{c_char, c_int};

const SAFE_W: c_int = 220;
const SAFE_H: c_int = 310;
const CARD_X: c_int = 4;
const CARD_W: c_int = 212;

const K_0: c_int = 1;
const K_1: c_int = 2;
const K_2: c_int = 3;
const K_4: c_int = 5;
const K_5: c_int = 6;
const K_6: c_int = 7;
const K_8: c_int = 9;
const K_HASH: c_int = 12;
const K_OK: c_int = 13;
const K_UP: c_int = 15;
const K_DOWN: c_int = 16;
const K_P1: c_int = 17;
const K_P2: c_int = 18;

const fn rgb(r: u16, g: u16, b: u16) -> u16 {
    ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3)
}
const GREEN: u16 = rgb(48, 209, 88);
const PURPLE: u16 = rgb(191, 90, 242);
const YELLOW: u16 = rgb(255, 214, 10);
const RED: u16 = rgb(255, 69, 58);

#[repr(C)]
pub struct Font {
    _private: [u8; 0],
}
#[repr(C)]
pub struct Item {
    f: *const Font,
    x: i16,
    y: i16,
    fg: u16,
    s: *const c_char,
}
unsafe extern "C" {
    static gfx_pal: [u16; 9];
    static mod_tiny: *const Font;
    static mod_small: *const Font;
    static mod_med: *const Font;
    fn mod_app_title(s: *const c_char);
    fn mod_status_bar();
    fn mod_games_on() -> c_int;
    fn mod_put_s(p: *mut u8, s: *const c_char) -> *mut u8;
    fn mod_put_u(p: *mut u8, v: u32, digits: c_int, pad: c_char) -> *mut u8;
    fn board_ticks() -> u32;
    fn gfx_fill(x: c_int, y: c_int, w: c_int, h: c_int, c: u16);
    fn gfx_round(x: c_int, y: c_int, w: c_int, h: c_int, r: c_int, c: u16, bg: u16);
    fn gfx_text(f: *const Font, x: c_int, y: c_int, s: *const c_char, fg: u16, bg: u16) -> c_int;
    fn gfx_text_r(f: *const Font, rx: c_int, y: c_int, s: *const c_char, fg: u16, bg: u16) -> c_int;
    fn gfx_text_w(f: *const Font, s: *const c_char) -> c_int;
    fn gfx_text_c(f: *const Font, cx: c_int, y: c_int, s: *const c_char, fg: u16, bg: u16) -> c_int;
    fn gfx_round_row(row: *mut u16, w: c_int, r: c_int, i: c_int, c: u16, bg: u16);
    fn gfx_round_row_over(row: *mut u16, w: c_int, r: c_int, i: c_int, c: u16);
    fn gfx_text_row(row: *mut u16, x: c_int, y: c_int, w: c_int, it: *const Item, n: c_int);
    fn gfx_row(x: c_int, y: c_int, px: *const u16, w: c_int);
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
fn sel_tx(c: u16, sel: bool) -> u16 {
    if sel && pal(7) != pal(4) { pal(7) } else { c }
}
fn cp(a: &[u8]) -> *const c_char {
    a.as_ptr().cast()
}

/// a pointer to text that lives in the program: Sync, so it can sit in a const table
#[derive(Clone, Copy)]
struct Txt(*const c_char);
unsafe impl Sync for Txt {}

const GM_MENU: i32 = -1;
const GM_SNAKE: i32 = 0;
const GM_TETRIS: i32 = 1;
const GM_FLAPPY: i32 = 2;
const GM_N: usize = 4;
const GM_NAME: [Txt; 4] = [Txt(z!("Snake")), Txt(z!("Tetris")), Txt(z!("Flappy")), Txt(z!("Pac-Man"))];
const GM_COL: [u16; 4] = [GREEN, PURPLE, YELLOW, rgb(255, 204, 0)];
const GM_HELP_SNAKE: Txt = Txt(z!("Steer: Up Dn P1 P2 or 2 4 6 8"));

const SN_W: i32 = 20;
const SN_H: i32 = 20;
const SN_MAX: i32 = 400;
const SN_Y: i32 = 50;
const TR_X: i32 = 6;
const TR_Y: i32 = 50;
const FL_TOP: i32 = 48;
const FL_GND: i32 = 272;
const FL_SKY: u16 = rgb(78, 192, 202);
const FL_PIPE: u16 = rgb(94, 208, 80);
const FL_LIP: u16 = rgb(72, 160, 48);
const FL_DIRT: u16 = rgb(222, 214, 150);
const FL_GAP: i32 = 80;
const FL_BX: i32 = 44;
const PM_W: i32 = 19;
const PM_H: i32 = 21;
const PM_X: i32 = 5;
const PM_Y: i32 = 50;
const PM_WALL: u16 = rgb(33, 40, 190);
const PM_DOT: u16 = rgb(255, 184, 174);

const TR_SHAPE: [u16; 7] = [0x0F00, 0x0660, 0x0E40, 0x0C60, 0x06C0, 0x0E80, 0x0E20];
const TR_COL: [u16; 7] = [rgb(0, 220, 255), rgb(255, 214, 10), rgb(191, 90, 242), rgb(255, 69, 58), rgb(48, 209, 88), rgb(255, 159, 10), rgb(10, 132, 255)];
const PM_MAP: [&[u8; 10]; 21] = [
    b"##########", b"#........#", b"#o##.###.#", b"#.........", b"#.##.#.###", b"#....#...#", b"####.### #", b"   #.#    ", b"####.# ##-", b"    .  #  ", b"####.# ###",
    b"   #.#    ", b"####.# ###", b"#........#", b"#.##.###.#", b"#o.#......", b"##.#.#.###", b"#....#...#", b"#.######.#", b"#.........", b"##########",
];
const PM_COL: [u16; 4] = [rgb(255, 230, 0), rgb(255, 40, 40), rgb(255, 140, 200), rgb(0, 230, 255)];
const PM_DISC: [i32; 9] = [3, 7, 9, 9, 9, 9, 9, 7, 3];

struct G {
    cur: i32,
    sel: i32,
    dead: bool,
    seed: u32,
    acc: u32,
    acc2: u32,
    best: [u16; 4],
    // snake
    sn_body: [u16; 400],
    sn_head: i32,
    sn_len: i32,
    sn_dir: i32,
    sn_want: i32,
    sn_food: i32,
    sn_score: i32,
    // tetris
    tr_well: [u16; 20],
    tr_c: [[u8; 10]; 20],
    tr_p: i32,
    tr_r: i32,
    tr_x: i32,
    tr_y: i32,
    tr_nx: i32,
    tr_fast: bool,
    tr_score: u32,
    tr_lines: u32,
    // flappy
    fl_y: i32,
    fl_v: i32,
    fl_px: i32,
    fl_gap: i32,
    fl_score: i32,
    fl_go: bool,
    fl_passed: bool,
    // pac-man
    pm_dots: [u32; 21],
    pm_x: [i32; 4],
    pm_y: [i32; 4],
    pm_d: [i32; 4],
    pm_want: i32,
    pm_fright: i32,
    pm_lives: i32,
    pm_left: i32,
    pm_pace: i32,
    pm_tseed: i32,
    pm_score: u32,
}
static mut GAME: G = G {
    cur: GM_MENU,
    sel: 0,
    dead: false,
    seed: 12345,
    acc: 0,
    acc2: 0,
    best: [0; 4],
    sn_body: [0; 400],
    sn_head: 0,
    sn_len: 0,
    sn_dir: 0,
    sn_want: 0,
    sn_food: 0,
    sn_score: 0,
    tr_well: [0; 20],
    tr_c: [[0; 10]; 20],
    tr_p: 0,
    tr_r: 0,
    tr_x: 0,
    tr_y: 0,
    tr_nx: 0,
    tr_fast: false,
    tr_score: 0,
    tr_lines: 0,
    fl_y: 0,
    fl_v: 0,
    fl_px: 0,
    fl_gap: 0,
    fl_score: 0,
    fl_go: false,
    fl_passed: false,
    pm_dots: [0; 21],
    pm_x: [0; 4],
    pm_y: [0; 4],
    pm_d: [0; 4],
    pm_want: 0,
    pm_fright: 0,
    pm_lives: 0,
    pm_left: 0,
    pm_pace: 0,
    pm_tseed: 0,
    pm_score: 0,
};
fn g() -> &'static mut G {
    unsafe { &mut *(&raw mut GAME) }
}

fn gm_rand(n: u32) -> u32 {
    let s = g();
    s.seed = s.seed.wrapping_mul(1103515245).wrapping_add(12345).wrapping_add(unsafe { board_ticks() });
    (s.seed >> 16) % n
}
/// 0 up 1 right 2 down 3 left, -1 none
fn gm_dir(k: c_int) -> i32 {
    if k == K_UP || k == K_2 {
        0
    } else if k == K_P2 || k == K_6 {
        1
    } else if k == K_DOWN || k == K_8 {
        2
    } else if k == K_P1 || k == K_4 {
        3
    } else {
        -1
    }
}
/// the title on the left, the score on the right
unsafe fn gm_head(title: *const c_char, score: u32) {
    unsafe {
        let mut t = [0u8; 80];
        gfx_fill(0, 22, SAFE_W, 26, pal(0));
        gfx_text(mod_med, 4, 23, title, pal(4), pal(0));
        mod_put_u(t.as_mut_ptr(), score, 1, SP);
        gfx_text_r(mod_med, SAFE_W - 4, 23, cp(&t), GM_COL[g().cur as usize], pal(0));
    }
}
unsafe fn gm_page() {
    unsafe {
        gfx_fill(0, 0, SAFE_W, SAFE_H, pal(0));
        mod_status_bar();
    }
}
unsafe fn gm_over(score: u32) {
    unsafe {
        let s = g();
        let mut t = [0u8; 80];
        s.dead = true;
        if score > s.best[s.cur as usize] as u32 {
            s.best[s.cur as usize] = if score > 65535 { 65535 } else { score as u16 };
        }
        gfx_round(30, 120, 160, 70, 14, pal(2), pal(2));
        gfx_text_c(mod_med, SAFE_W / 2, 128, z!("Game over"), pal(4), pal(2));
        let p = mod_put_s(t.as_mut_ptr(), z!("Best "));
        mod_put_u(p, s.best[s.cur as usize] as u32, 1, SP);
        gfx_text_c(mod_tiny, SAFE_W / 2, 152, cp(&t), pal(5), pal(2));
        gfx_text_c(mod_tiny, SAFE_W / 2, 168, z!("OK to play again"), pal(5), pal(2));
    }
}

// ---- Snake: 20 x 20 cells of 11 pixels ----
unsafe fn sn_cell(c: i32, col: u16) {
    unsafe { gfx_fill((c % SN_W) * 11, SN_Y + (c / SN_W) * 11, 10, 10, col) }
}
fn sn_on(c: i32) -> bool {
    let s = g();
    for i in 0..s.sn_len {
        if s.sn_body[((s.sn_head + SN_MAX - i) % SN_MAX) as usize] as i32 == c {
            return true;
        }
    }
    false
}
unsafe fn sn_food_put() {
    unsafe {
        let s = g();
        loop {
            s.sn_food = gm_rand((SN_W * SN_H) as u32) as i32;
            if !sn_on(s.sn_food) {
                break;
            }
        }
        sn_cell(s.sn_food, RED);
    }
}
unsafe fn sn_new() {
    unsafe {
        gm_page();
        gfx_fill(0, SN_Y, SN_W * 11, SN_H * 11, pal(1));
        gfx_text_c(mod_tiny, SAFE_W / 2, 276, GM_HELP_SNAKE.0, pal(5), pal(0));
        let s = g();
        s.sn_len = 4;
        s.sn_head = 3;
        s.sn_dir = 1;
        s.sn_want = 1;
        s.sn_score = 0;
        s.dead = false;
        for i in 0..4 {
            s.sn_body[i] = (10 * SN_W + 6 + i as i32) as u16;
            sn_cell(s.sn_body[i] as i32, GREEN);
        }
        sn_cell(s.sn_body[3] as i32, rgb(140, 255, 160));
        sn_food_put();
        gm_head(z!("Snake"), 0);
    }
}
unsafe fn sn_step() {
    unsafe {
        let s = g();
        let h = s.sn_body[s.sn_head as usize] as i32;
        let x = h % SN_W;
        let y = h / SN_W;
        if ((s.sn_want + 2) & 3) != s.sn_dir {
            s.sn_dir = s.sn_want; // no turning straight back into itself
        }
        if (s.sn_dir == 0 && y == 0) || (s.sn_dir == 2 && y == SN_H - 1) || (s.sn_dir == 3 && x == 0) || (s.sn_dir == 1 && x == SN_W - 1) {
            gm_over(s.sn_score as u32);
            return;
        }
        let c = if s.sn_dir == 0 {
            h - SN_W
        } else if s.sn_dir == 2 {
            h + SN_W
        } else if s.sn_dir == 1 {
            h + 1
        } else {
            h - 1
        };
        if c != s.sn_food {
            // the tail moves on
            sn_cell(s.sn_body[((s.sn_head + SN_MAX - (s.sn_len - 1)) % SN_MAX) as usize] as i32, pal(1));
            s.sn_len -= 1;
        }
        if sn_on(c) {
            gm_over(s.sn_score as u32);
            return;
        }
        sn_cell(h, GREEN);
        s.sn_head = (s.sn_head + 1) % SN_MAX;
        s.sn_body[s.sn_head as usize] = c as u16;
        s.sn_len += 1;
        sn_cell(c, rgb(140, 255, 160)); // the head, lighter
        if c == s.sn_food {
            s.sn_score += 1;
            gm_head(z!("Snake"), s.sn_score as u32);
            if s.sn_len < SN_MAX - 1 {
                sn_food_put();
            }
        }
    }
}
unsafe fn sn_tick(ms: u32) {
    unsafe {
        let s = g();
        let pace: u32 = if s.sn_len < 44 { 150 - (s.sn_len as u32) * 2 } else { 62 };
        s.acc += ms;
        if s.acc >= pace {
            s.acc = 0;
            sn_step();
        }
    }
}
fn sn_key(k: c_int) {
    let d = gm_dir(k);
    if d >= 0 {
        g().sn_want = d;
    }
}

// ---- Tetris: a 10 x 20 well of 12-pixel cells ----
fn tr_bits(p: i32, r: i32) -> u32 {
    let mut b = TR_SHAPE[p as usize] as u32;
    if p == 1 {
        return b;
    }
    let mut r = r;
    while r > 0 {
        r -= 1;
        let mut n: u32 = 0;
        for y in 0..4 {
            for x in 0..4 {
                if b & (0x8000u32 >> (y * 4 + x)) != 0 {
                    n |= 0x8000u32 >> (x * 4 + (3 - y));
                }
            }
        }
        b = n;
        while b & 0xF000 == 0 {
            b <<= 4;
        }
        while b & 0x8888 == 0 {
            b <<= 1;
        }
    }
    b
}
fn tr_fits(r: i32, px: i32, py: i32) -> bool {
    let s = g();
    let b = tr_bits(s.tr_p, r);
    for i in 0..16 {
        if b & (0x8000u32 >> i) != 0 {
            let x = px + (i & 3);
            let y = py + (i >> 2);
            if x < 0 || x >= 10 || y >= 20 || (y >= 0 && (s.tr_well[y as usize] >> x) & 1 != 0) {
                return false;
            }
        }
    }
    true
}
unsafe fn tr_cell(x: i32, y: i32, c: u16) {
    unsafe { gfx_fill(TR_X + x * 12, TR_Y + y * 12, 11, 11, c) }
}
unsafe fn tr_piece(on: bool) {
    unsafe {
        let s = g();
        let b = tr_bits(s.tr_p, s.tr_r);
        for i in 0..16 {
            if b & (0x8000u32 >> i) != 0 {
                let y = s.tr_y + (i >> 2);
                if y >= 0 {
                    tr_cell(s.tr_x + (i & 3), y, if on { TR_COL[s.tr_p as usize] } else { pal(1) });
                }
            }
        }
    }
}
unsafe fn tr_well_draw() {
    unsafe {
        let s = g();
        for y in 0..20 {
            for x in 0..10 {
                tr_cell(x, y, if (s.tr_well[y as usize] >> x) & 1 != 0 { TR_COL[s.tr_c[y as usize][x as usize] as usize] } else { pal(1) });
            }
        }
    }
}
unsafe fn tr_side() {
    unsafe {
        let s = g();
        let mut t = [0u8; 80];
        gfx_fill(136, 70, 84, 26, pal(0));
        mod_put_u(t.as_mut_ptr(), s.tr_lines, 1, SP);
        gfx_text(mod_med, 136, 70, cp(&t), pal(4), pal(0));
        gm_head(z!("Tetris"), s.tr_score);
    }
}
unsafe fn tr_next_show() {
    unsafe {
        let s = g();
        for i in 0..8 {
            if (TR_SHAPE[s.tr_nx as usize] as u32) & (0x8000u32 >> i) != 0 {
                gfx_fill(136 + (i & 3) * 12, 130 + (i >> 2) * 12, 11, 11, TR_COL[s.tr_nx as usize]);
            }
        }
    }
}
unsafe fn tr_next() {
    unsafe {
        let s = g();
        s.tr_p = s.tr_nx;
        s.tr_nx = gm_rand(7) as i32;
        gfx_fill(136, 130, 52, 28, pal(0));
        tr_next_show();
        s.tr_r = 0;
        s.tr_x = 3;
        s.tr_y = 0;
        s.tr_fast = false;
        if !tr_fits(0, 3, 0) {
            gm_over(s.tr_score);
        } else {
            tr_piece(true);
        }
    }
}
unsafe fn tr_labels() {
    unsafe {
        gfx_fill(TR_X - 2, TR_Y - 2, 124, 244, pal(2));
        gfx_text(mod_tiny, 136, 54, z!("LINES"), pal(5), pal(0));
        gfx_text(mod_tiny, 136, 112, z!("NEXT"), pal(5), pal(0));
        gfx_text(mod_tiny, 136, 200, z!("4 6  move"), pal(5), pal(0));
        gfx_text(mod_tiny, 136, 216, z!("2 OK  turn"), pal(5), pal(0));
        gfx_text(mod_tiny, 136, 232, z!("8  faster"), pal(5), pal(0));
        gfx_text(mod_tiny, 136, 248, z!("0  drop"), pal(5), pal(0));
    }
}
unsafe fn tr_new() {
    unsafe {
        gm_page();
        tr_labels();
        let s = g();
        s.tr_well = [0; 20];
        s.tr_score = 0;
        s.tr_lines = 0;
        s.dead = false;
        s.tr_nx = gm_rand(7) as i32;
        tr_well_draw();
        tr_side();
        tr_next();
    }
}
unsafe fn tr_land() {
    unsafe {
        let s = g();
        let b = tr_bits(s.tr_p, s.tr_r);
        let mut got: u32 = 0;
        for i in 0..16 {
            if b & (0x8000u32 >> i) != 0 && s.tr_y + (i >> 2) >= 0 {
                let yy = (s.tr_y + (i >> 2)) as usize;
                let xx = s.tr_x + (i & 3);
                s.tr_well[yy] |= (1u32 << xx) as u16;
                s.tr_c[yy][xx as usize] = s.tr_p as u8;
            }
        }
        let mut y: i32 = 19;
        while y >= 0 {
            if s.tr_well[y as usize] == 0x3FF {
                // a full line goes; everything above drops
                let mut k = y;
                while k > 0 {
                    s.tr_well[k as usize] = s.tr_well[(k - 1) as usize];
                    s.tr_c[k as usize] = s.tr_c[(k - 1) as usize];
                    k -= 1;
                }
                s.tr_well[0] = 0;
                got += 1;
                y += 1;
            }
            y -= 1;
        }
        if got != 0 {
            s.tr_lines += got;
            s.tr_score += got * got * 100;
            tr_well_draw();
        }
        s.tr_score += 1;
        tr_side();
        tr_next();
    }
}
unsafe fn tr_tick(ms: u32) {
    unsafe {
        let s = g();
        let pace: u32 = if s.tr_fast {
            20
        } else if s.tr_lines < 40 {
            600 - s.tr_lines * 12
        } else {
            120
        };
        s.acc += ms;
        if s.acc < pace {
            return;
        }
        s.acc = 0;
        if tr_fits(s.tr_r, s.tr_x, s.tr_y + 1) {
            tr_piece(false);
            s.tr_y += 1;
            tr_piece(true);
        } else {
            tr_land();
        }
    }
}
unsafe fn tr_key(k: c_int) {
    unsafe {
        let s = g();
        let nr = (s.tr_r + 1) & 3;
        if k == K_0 || k == K_HASH {
            tr_piece(false);
            while tr_fits(s.tr_r, s.tr_x, s.tr_y + 1) {
                s.tr_y += 1;
                s.tr_score += 1;
            }
            tr_piece(true);
            tr_land();
            return;
        }
        tr_piece(false);
        if (k == K_P1 || k == K_4) && tr_fits(s.tr_r, s.tr_x - 1, s.tr_y) {
            s.tr_x -= 1;
        } else if (k == K_P2 || k == K_6) && tr_fits(s.tr_r, s.tr_x + 1, s.tr_y) {
            s.tr_x += 1;
        } else if k == K_UP || k == K_OK || k == K_2 || k == K_5 {
            if tr_fits(nr, s.tr_x, s.tr_y) {
                s.tr_r = nr;
            } else if tr_fits(nr, s.tr_x - 1, s.tr_y) {
                s.tr_r = nr;
                s.tr_x -= 1; // off the wall
            } else if tr_fits(nr, s.tr_x + 1, s.tr_y) {
                s.tr_r = nr;
                s.tr_x += 1;
            }
        } else if k == K_DOWN || k == K_8 {
            s.tr_fast = true;
        }
        tr_piece(true);
    }
}

// ---- Flappy: any key flaps. Positions in 1/16 pixel, a frame every 20 ms ----
unsafe fn fl_bird(on: bool) {
    unsafe {
        let y = g().fl_y >> 4;
        if !on {
            gfx_fill(FL_BX, y, 22, 16, FL_SKY);
            return;
        }
        gfx_round(FL_BX, y, 18, 15, 6, rgb(255, 214, 0), FL_SKY);
        gfx_fill(FL_BX + 2, y + 7, 8, 5, rgb(255, 250, 200));
        gfx_fill(FL_BX + 11, y + 3, 4, 4, pal(4));
        gfx_fill(FL_BX + 13, y + 4, 2, 2, pal(0));
        gfx_fill(FL_BX + 16, y + 8, 6, 4, rgb(255, 80, 0));
    }
}
/// the pipe at x (44 wide: lips 44, body 40); only the 2-pixel edges unless full
unsafe fn fl_pipe(x: i32, full: bool) {
    unsafe {
        let gp = g().fl_gap;
        let t = gp - 14;
        let b = gp + FL_GAP;
        if full {
            gfx_fill(x + 44, FL_TOP, 4, FL_GND - FL_TOP, FL_SKY);
            gfx_fill(x + 2, FL_TOP, 40, t - FL_TOP, FL_PIPE);
            gfx_fill(x, t, 44, 14, FL_LIP);
            gfx_fill(x, b, 44, 14, FL_LIP);
            gfx_fill(x + 2, b + 14, 40, FL_GND - b - 14, FL_PIPE);
            return;
        }
        gfx_fill(x + 2, FL_TOP, 2, t - FL_TOP, FL_PIPE);
        gfx_fill(x + 42, FL_TOP, 2, t - FL_TOP, FL_SKY);
        gfx_fill(x, t, 2, 14, FL_LIP);
        gfx_fill(x + 44, t, 2, 14, FL_SKY);
        gfx_fill(x, b, 2, 14, FL_LIP);
        gfx_fill(x + 44, b, 2, 14, FL_SKY);
        gfx_fill(x + 2, b + 14, 2, FL_GND - b - 14, FL_PIPE);
        gfx_fill(x + 42, b + 14, 2, FL_GND - b - 14, FL_SKY);
    }
}
unsafe fn fl_show() {
    unsafe {
        let s = g();
        let mut t = [0u8; 80];
        gm_head(z!("Flappy"), s.fl_score as u32);
        let p = mod_put_s(t.as_mut_ptr(), z!("Best "));
        mod_put_u(p, s.best[2] as u32, 1, SP);
        gfx_fill(0, 286, SAFE_W, 18, FL_DIRT);
        gfx_text_c(mod_tiny, SAFE_W / 2, 288, cp(&t), rgb(138, 68, 16), FL_DIRT);
    }
}
unsafe fn fl_ground() {
    unsafe {
        gfx_fill(0, FL_TOP, SAFE_W, FL_GND - FL_TOP, FL_SKY);
        gfx_fill(0, FL_GND, SAFE_W, 5, FL_LIP);
        gfx_fill(0, FL_GND + 5, SAFE_W, SAFE_H - FL_GND - 5, FL_DIRT);
    }
}
unsafe fn fl_new() {
    unsafe {
        gm_page();
        fl_ground();
        let s = g();
        s.fl_y = 140 << 4;
        s.fl_v = 0;
        s.fl_px = 260;
        s.fl_gap = 120;
        s.fl_score = 0;
        s.fl_go = false;
        s.fl_passed = false;
        s.dead = false;
        fl_show();
        fl_bird(true);
        gfx_text_c(mod_small, SAFE_W / 2, 200, z!("Press any key"), pal(4), FL_SKY);
    }
}
unsafe fn fl_frame() {
    unsafe {
        let s = g();
        fl_bird(false);
        s.fl_v += 9;
        if s.fl_v > 110 {
            s.fl_v = 110; // gravity
        }
        s.fl_y += s.fl_v;
        s.fl_px -= 2;
        if s.fl_px < -46 {
            s.fl_px = SAFE_W;
            s.fl_gap = 64 + gm_rand(100) as i32;
            s.fl_passed = false;
        }
        if s.fl_px < SAFE_W {
            fl_pipe(s.fl_px, s.fl_px + 48 > SAFE_W);
        }
        if !s.fl_passed && s.fl_px + 44 < FL_BX {
            s.fl_passed = true;
            s.fl_score += 1;
            fl_show();
        }
        fl_bird(true);
        let y = s.fl_y >> 4;
        if s.fl_y < (FL_TOP << 4) || y + 15 > FL_GND || (s.fl_px < FL_BX + 22 && s.fl_px + 44 > FL_BX && (y < s.fl_gap || y + 15 > s.fl_gap + FL_GAP)) {
            gm_over(s.fl_score as u32);
        }
    }
}
unsafe fn fl_tick(ms: u32) {
    unsafe {
        let s = g();
        if !s.fl_go {
            return;
        }
        s.acc += ms;
        while s.acc >= 20 && !s.dead {
            s.acc -= 20;
            fl_frame();
        }
    }
}
unsafe fn fl_key() {
    unsafe {
        let s = g();
        if !s.fl_go {
            s.fl_go = true;
            s.acc = 0;
            gfx_fill(0, 196, SAFE_W, 24, FL_SKY);
        }
        s.fl_v = -95; // flap
    }
}

// ---- Pac-Man: a 19 x 21 maze of 11-pixel tiles, three ghosts ----
fn pm_at(x: i32, y: i32) -> u8 {
    PM_MAP[y as usize][(if x < 10 { x } else { 18 - x }) as usize]
}
fn pm_wall(x: i32, y: i32, ghost: bool) -> bool {
    let c = pm_at(x, y);
    c == b'#' || (c == b'-' && !ghost)
}
unsafe fn pm_cell(x: i32, y: i32) {
    unsafe {
        let s = g();
        let px = PM_X + x * 11;
        let py = PM_Y + y * 11;
        let c = pm_at(x, y);
        if c == b'#' {
            // walls as rounded outlines: fill, then cut the inside where the neighbours are walls too
            gfx_fill(px, py, 11, 11, pal(0));
            let up = y > 0 && pm_at(x, y - 1) == b'#';
            let dn = y < PM_H - 1 && pm_at(x, y + 1) == b'#';
            let lf = x > 0 && pm_at(x - 1, y) == b'#';
            let rt = x < PM_W - 1 && pm_at(x + 1, y) == b'#';
            gfx_fill(px + if lf { 0 } else { 3 }, py + 3, 11 - (if lf { 0 } else { 3 }) - (if rt { 0 } else { 3 }), 5, PM_WALL);
            gfx_fill(px + 3, py + if up { 0 } else { 3 }, 5, 11 - (if up { 0 } else { 3 }) - (if dn { 0 } else { 3 }), PM_WALL);
            return;
        }
        gfx_fill(px, py, 11, 11, pal(0));
        if c == b'-' {
            gfx_fill(px, py + 5, 11, 2, rgb(255, 140, 200));
        }
        if (s.pm_dots[y as usize] >> x) & 1 != 0 {
            if c == b'o' {
                gfx_round(px + 1, py + 1, 9, 9, 4, PM_DOT, pal(0));
            } else {
                gfx_fill(px + 4, py + 4, 3, 3, PM_DOT);
            }
        }
    }
}
unsafe fn pm_actor(i: usize) {
    unsafe {
        let s = g();
        let px = PM_X + 1 + s.pm_x[i] * 11;
        let py = PM_Y + 1 + s.pm_y[i] * 11;
        let c = if i != 0 && s.pm_fright != 0 { rgb(33, 33, 255) } else { PM_COL[i] };
        for r in 0..9usize {
            let w = if i != 0 && r > 3 { 9 } else { PM_DISC[r] };
            gfx_fill(px + ((9 - w) >> 1), py + r as i32, w, 1, c);
        }
        if i == 0 {
            // the mouth, towards where it is going
            let d = s.pm_d[0];
            gfx_fill(
                if d == 1 { px + 5 } else if d == 3 { px } else { px + 3 },
                if d == 0 { py } else if d == 2 { py + 5 } else { py + 3 },
                if d & 1 != 0 { 4 } else { 3 },
                if d & 1 != 0 { 3 } else { 4 },
                pal(0),
            );
        } else {
            gfx_fill(px + 1, py + 8, 2, 1, pal(0));
            gfx_fill(px + 6, py + 8, 2, 1, pal(0));
            gfx_fill(px + 1, py + 2, 3, 3, pal(4));
            gfx_fill(px + 5, py + 2, 3, 3, pal(4));
            gfx_fill(px + 2, py + 3, 1, 2, rgb(0, 0, 160));
            gfx_fill(px + 6, py + 3, 1, 2, rgb(0, 0, 160));
        }
    }
}
unsafe fn pm_show() {
    unsafe {
        let s = g();
        gm_head(z!("Pac-Man"), s.pm_score);
        gfx_fill(0, 284, SAFE_W, 14, pal(0));
        for i in 0..s.pm_lives {
            let x = 8 + i * 16;
            for r in 0..9usize {
                gfx_fill(x + ((9 - PM_DISC[r]) >> 1), 286 + r as i32, PM_DISC[r], 1, PM_COL[0]);
            }
            gfx_fill(x + 5, 289, 4, 3, pal(0));
        }
    }
}
unsafe fn pm_home() {
    unsafe {
        let s = g();
        const SX: [i32; 4] = [9, 9, 8, 10];
        const SY: [i32; 4] = [15, 7, 9, 9];
        for i in 0..4usize {
            pm_cell(s.pm_x[i], s.pm_y[i]);
            s.pm_x[i] = SX[i];
            s.pm_y[i] = SY[i];
            s.pm_d[i] = if i != 0 { 0 } else { 3 };
        }
        s.pm_want = 3;
        s.pm_fright = 0;
        for i in 0..4usize {
            pm_actor(i);
        }
    }
}
unsafe fn pm_level() {
    unsafe {
        let s = g();
        s.pm_left = 0;
        for y in 0..PM_H {
            s.pm_dots[y as usize] = 0;
            for x in 0..PM_W {
                let c = pm_at(x, y);
                if c == b'.' || c == b'o' {
                    s.pm_dots[y as usize] |= 1u32 << x;
                    s.pm_left += 1;
                }
                pm_cell(x, y);
            }
        }
        pm_home();
    }
}
unsafe fn pm_new() {
    unsafe {
        gm_page();
        let s = g();
        s.pm_score = 0;
        s.pm_lives = 3;
        s.pm_pace = 150;
        s.dead = false;
        s.acc2 = 0;
        pm_level();
        pm_show();
    }
}
/// where ghost / Pac-Man i would go in direction d: (x, y, open)
fn pm_next(i: usize, d: i32) -> (i32, i32, bool) {
    let s = g();
    let mut x = s.pm_x[i];
    let mut y = s.pm_y[i];
    if d == 1 {
        x = if x == PM_W - 1 { 0 } else { x + 1 };
    } else if d == 3 {
        x = if x != 0 { x - 1 } else { PM_W - 1 };
    } else if d == 0 {
        y -= 1;
    } else {
        y += 1;
    }
    (x, y, y >= 0 && y < PM_H && !pm_wall(x, y, i != 0))
}
unsafe fn pm_hit() {
    unsafe {
        let s = g();
        for gh in 1..4usize {
            if s.pm_x[gh] != s.pm_x[0] || s.pm_y[gh] != s.pm_y[0] {
                continue;
            }
            if s.pm_fright != 0 {
                pm_cell(s.pm_x[gh], s.pm_y[gh]);
                s.pm_x[gh] = 9;
                s.pm_y[gh] = 9;
                s.pm_score += 200;
                pm_show();
                pm_actor(0);
                pm_actor(gh);
            } else {
                if s.pm_lives != 0 {
                    s.pm_lives -= 1;
                }
                pm_show();
                if s.pm_lives == 0 {
                    gm_over(s.pm_score);
                    return;
                }
                pm_home();
                return;
            }
        }
    }
}
unsafe fn pm_move_pac() {
    unsafe {
        let s = g();
        let (_, _, ok) = pm_next(0, s.pm_want);
        if ok {
            s.pm_d[0] = s.pm_want;
        }
        let (nx, ny, ok) = pm_next(0, s.pm_d[0]);
        if ok {
            pm_cell(s.pm_x[0], s.pm_y[0]);
            s.pm_x[0] = nx;
            s.pm_y[0] = ny;
            if (s.pm_dots[ny as usize] >> nx) & 1 != 0 {
                s.pm_dots[ny as usize] ^= 1u32 << nx; // it was set (no andn on the chip)
                s.pm_left -= 1;
                if pm_at(nx, ny) == b'o' {
                    s.pm_score += 50;
                    s.pm_fright = 40;
                } else {
                    s.pm_score += 10;
                }
                gm_head(z!("Pac-Man"), s.pm_score);
                if s.pm_left == 0 {
                    if s.pm_pace > 100 {
                        s.pm_pace -= 10;
                    }
                    pm_level();
                    return;
                }
            }
        }
        pm_actor(0);
        pm_hit();
    }
}
unsafe fn pm_move_ghosts() {
    unsafe {
        let s = g();
        if s.pm_fright != 0 {
            s.pm_fright -= 1;
        }
        for gh in 1..4usize {
            let mut best: i32 = 9;
            let mut tx = s.pm_x[0];
            let mut ty = s.pm_y[0];
            let mut bd: u32 = 0xFFFF_FFFF;
            if s.pm_y[gh] == 9 && s.pm_x[gh] >= 8 && s.pm_x[gh] <= 10 {
                tx = 9;
                ty = 7; // leave the house
            } else if gh == 2 {
                tx = s.pm_x[0] + (if s.pm_d[0] == 1 { 4 } else if s.pm_d[0] == 3 { -4 } else { 0 });
                ty = s.pm_y[0] + (if s.pm_d[0] == 2 { 4 } else if s.pm_d[0] == 0 { -4 } else { 0 });
            } else if gh == 3 {
                s.pm_tseed += 1;
                if (s.pm_tseed & 3) == 0 {
                    tx = 18 - s.pm_x[0];
                    ty = 20 - s.pm_y[0];
                }
            }
            for d in 0..4i32 {
                let (nx, ny, ok) = pm_next(gh, d);
                if ((d + 2) & 3) == s.pm_d[gh] || !ok {
                    continue;
                }
                let dist: u32 = if s.pm_fright != 0 {
                    gm_rand(1000)
                } else {
                    let dx = nx - tx;
                    let dy = ny - ty;
                    (dx * dx + dy * dy) as u32
                };
                if dist < bd {
                    bd = dist;
                    best = d;
                }
            }
            if best == 9 {
                best = (s.pm_d[gh] + 2) & 3;
            }
            let (nx, ny, ok) = pm_next(gh, best);
            if ok {
                pm_cell(s.pm_x[gh], s.pm_y[gh]);
                s.pm_x[gh] = nx;
                s.pm_y[gh] = ny;
                s.pm_d[gh] = best;
            }
        }
        for i in 0..4usize {
            pm_actor(i);
        }
        pm_hit();
    }
}
unsafe fn pm_tick(ms: u32) {
    unsafe {
        let s = g();
        s.acc += ms;
        if s.acc >= s.pm_pace as u32 {
            s.acc = 0;
            pm_move_pac();
        }
        if !s.dead {
            s.acc2 += ms;
            if s.acc2 >= (s.pm_pace + 20 + if s.pm_fright != 0 { 100 } else { 0 }) as u32 {
                s.acc2 = 0;
                pm_move_ghosts();
            }
        }
    }
}
fn pm_key(k: c_int) {
    let d = gm_dir(k);
    if d >= 0 {
        g().pm_want = d;
    }
}

// ---- the menu, and the glue ----
/// a game's card, painted line by line once (no clear first: moving the pick doesn't blink)
unsafe fn gm_card(i: usize) {
    unsafe {
        let s = g();
        let d = [b'1' + i as u8, 0u8];
        let mut t = [0u8; 24];
        let y: c_int = 62 + (i as c_int) * 52;
        let sel = i as i32 == s.sel;
        let bg = if sel { if pal(7) != pal(4) { pal(6) } else { pal(2) } } else { pal(1) };
        let mut row = [0u16; 212];
        let p = mod_put_s(t.as_mut_ptr(), z!("Best "));
        mod_put_u(p, s.best[i] as u32, 1, SP);
        let it = [
            Item { f: mod_med, x: (CARD_X + 24 - gfx_text_w(mod_med, cp(&d)) / 2) as i16, y: (y + 11) as i16, fg: pal(0), s: cp(&d) },
            Item { f: mod_med, x: (CARD_X + 50) as i16, y: (y + 5) as i16, fg: sel_tx(pal(4), sel), s: GM_NAME[i].0 },
            Item { f: mod_tiny, x: (CARD_X + 50) as i16, y: (y + 27) as i16, fg: sel_tx(pal(5), sel), s: cp(&t) },
        ];
        for line in 0..46 {
            let e = if line < 12 { line } else if 45 - line < 12 { 45 - line } else { 12 };
            let sl = line - 7;
            gfx_round_row(row.as_mut_ptr(), CARD_W, 12, e, bg, pal(0));
            if sl >= 0 && sl < 32 {
                gfx_round_row_over(row.as_mut_ptr().add(8), 32, 8, if sl < 8 { sl } else if 31 - sl < 8 { 31 - sl } else { 8 }, GM_COL[i]); // the number's tile
            }
            gfx_text_row(row.as_mut_ptr(), CARD_X, y + line, CARD_W, it.as_ptr(), 3);
            gfx_row(CARD_X, y + line, row.as_ptr(), CARD_W);
        }
    }
}
unsafe fn games_menu() {
    unsafe {
        mod_app_title(z!("Games"));
        for i in 0..GM_N {
            gm_card(i);
        }
        gfx_text_c(mod_tiny, SAFE_W / 2, 284, z!("OK or 1-4 to play"), pal(5), pal(0));
    }
}
unsafe fn game_start(gm: i32) {
    unsafe {
        let s = g();
        s.cur = gm;
        s.acc = 0;
        s.acc2 = 0;
        if gm == GM_SNAKE {
            sn_new();
        } else if gm == GM_TETRIS {
            tr_new();
        } else if gm == GM_FLAPPY {
            fl_new();
        } else {
            pm_new();
        }
    }
}
extern "C" fn games_open() {
    g().cur = GM_MENU;
}
/// the whole screen again (after a toast), the game as it stands
extern "C" fn games_draw(_full: c_int) {
    unsafe {
        let s = g();
        if s.cur == GM_MENU {
            games_menu();
            return;
        }
        gm_page();
        if s.cur == GM_SNAKE {
            gfx_fill(0, SN_Y, SN_W * 11, SN_H * 11, pal(1));
            gfx_text_c(mod_tiny, SAFE_W / 2, 276, GM_HELP_SNAKE.0, pal(5), pal(0));
            for i in 0..s.sn_len {
                sn_cell(s.sn_body[((s.sn_head + SN_MAX - i) % SN_MAX) as usize] as i32, if i != 0 { GREEN } else { rgb(140, 255, 160) });
            }
            sn_cell(s.sn_food, RED);
            gm_head(z!("Snake"), s.sn_score as u32);
        } else if s.cur == GM_TETRIS {
            tr_labels();
            tr_well_draw();
            tr_side();
            tr_next_show();
            if !s.dead {
                tr_piece(true);
            }
        } else if s.cur == GM_FLAPPY {
            fl_ground();
            if s.fl_px < SAFE_W {
                fl_pipe(s.fl_px, true);
            }
            fl_show();
            fl_bird(true);
        } else {
            for y in 0..PM_H {
                for x in 0..PM_W {
                    pm_cell(x, y);
                }
            }
            for i in 0..4usize {
                pm_actor(i);
            }
            pm_show();
        }
        if s.dead {
            s.dead = false;
            gm_over(0); // the box again (the best score is kept)
        }
    }
}
extern "C" fn games_back() -> c_int {
    unsafe {
        let s = g();
        if s.cur == GM_MENU {
            return 0;
        }
        s.cur = GM_MENU;
        games_menu();
        1
    }
}
extern "C" fn games_key(k: c_int) {
    unsafe {
        let s = g();
        if s.cur == GM_MENU {
            if k == K_UP || k == K_DOWN {
                let was = s.sel;
                s.sel = (s.sel + if k == K_UP { GM_N as i32 - 1 } else { 1 }) % GM_N as i32;
                gm_card(was as usize);
                gm_card(s.sel as usize); // (the two cards that change)
            } else if k >= K_1 && k <= K_1 + 3 {
                game_start(k - K_1);
            } else if k == K_OK {
                game_start(s.sel);
            }
            return;
        }
        if s.dead {
            if k == K_OK {
                game_start(s.cur);
            }
            return;
        }
        if s.cur == GM_SNAKE {
            sn_key(k);
        } else if s.cur == GM_TETRIS {
            tr_key(k);
        } else if s.cur == GM_FLAPPY {
            fl_key();
        } else {
            pm_key(k);
        }
    }
}
extern "C" fn games_tick(ms: u32) {
    unsafe {
        if mod_games_on() == 0 {
            return;
        }
        let s = g();
        if s.cur == GM_MENU || s.dead {
            return;
        }
        if s.cur == GM_SNAKE {
            sn_tick(ms);
        } else if s.cur == GM_TETRIS {
            tr_tick(ms);
        } else if s.cur == GM_FLAPPY {
            fl_tick(ms);
        } else {
            pm_tick(ms);
        }
    }
}
#[unsafe(no_mangle)]
pub extern "C" fn mod_game_playing() -> c_int {
    (g().cur != GM_MENU) as c_int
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
pub static games_module: Module = Module {
    open: Some(games_open),
    draw: Some(games_draw),
    key: Some(games_key),
    back: Some(games_back),
    action: None,
    tick: Some(games_tick),
    key_raw: None,
    key_first: None,
    ptt: None,
    tx_begin: None,
    tx_end: None,
};
