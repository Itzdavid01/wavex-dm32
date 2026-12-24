// SPDX-License-Identifier: GPL-3.0-or-later
//! WaveX DM-32: the call sign ID's logic (callid.h) in Rust: which call sign, when, and the player. No hardware in here.
//! It is callid.c's twin behind the same callid.h, and the same tests run on both. The voice clips and the Codec 2 decoder stay
//! in C (callid_voice.c). `unsafe` is only in the last part, the border with C, and in `with()`.
//! A panic (an index out of range) is one trap instruction, as rust.mk builds it: on the radio board.c's trap_c then drops the
//! transmitter and shows the crash screen.
#![no_std]

use core::cell::UnsafeCell;
use core::ffi::{CStr, c_char, c_int, c_void};

// callid.h's numbers, under its names (tests/callid_rs_test.sh compares them)
const CID_CAP_MS: u32 = 8000;
const CID_GAP_MS: u32 = 80;
const CID_TAIL_MS: u32 = 500;
const CID_HAM_MS: u32 = 600000;
const CID_GMRS_MS: u32 = 900000;
const CID_MARGIN_MS: u32 = 60000;
const CID_LOW_PCT: c_int = 10;
const CID_CW_WPM: u32 = 20;
const CID_CW_TAIL_MS: u32 = 150;
const CID_CW_HZ: c_int = 700;
const CID_TONE_MIN: c_int = 400;
const CID_TONE_MAX: c_int = 1000;
const CID_TONE_STEP: c_int = 50;
const CID_CALL_MAX: usize = 8;
// its enums
const CID_OFF: c_int = 0;
const CID_EVERY: c_int = 2;
const CID_NONE: c_int = 0;
const CID_VOICE: c_int = 1;
const CID_CW: c_int = 2;
const CID_KEEP: c_int = 0;
const CID_UNKEY: c_int = 1;

const DOT_MS: u32 = CID_CW_DOT_MS;
const CID_CW_DOT_MS: u32 = 1200u32.div_ceil(CID_CW_WPM); // rounded up: never faster than CID_CW_WPM
const FRAME: usize = 160; // 20 ms at 8 kHz
const SEGS: usize = 160;

// ---- the characters: A-Z, 0-9 ----
/// The clip (and Morse) number of a character: 0-25 A-Z, 26-35 0-9.
fn index_of(c: u8) -> Option<u8> {
    match c.to_ascii_uppercase() {
        c @ b'A'..=b'Z' => Some(c - b'A'),
        c @ b'0'..=b'9' => Some(26 + c - b'0'),
        _ => None,
    }
}
static MORSE: [&[u8]; 36] = [
    b".-", b"-...", b"-.-.", b"-..", b".", b"..-.", b"--.", b"....", b"..", b".---", b"-.-", b".-..", b"--", b"-.", b"---", b".--.",
    b"--.-", b".-.", b"...", b"-", b"..-", b"...-", b".--", b"-..-", b"-.--", b"--..", b"-----", b".----", b"..---", b"...--",
    b"....-", b".....", b"-....", b"--...", b"---..", b"----.",
];

// ---- which call sign ----
fn is_gmrs(hz: u32) -> bool {
    matches!(hz, 462550000..=462725000 | 467550000..=467725000)
}
fn method_for(mode: c_int, hz: u32, ham_band: bool) -> Result<c_int, &'static CStr> {
    match mode {
        1..=7 => Ok(CID_VOICE),
        8 => Err(c"D-STAR: no voice ID yet"), // its coder holds the RAM the clips are decoded in
        0 if is_gmrs(hz) => Err(c"GMRS FM: no voice ID path yet"),
        0 if ham_band => Ok(CID_CW),
        0 => Err(c"FM ID: ham bands only"),
        _ => Err(c"No ID in this mode"),
    }
}

// ---- how long ----
fn clip_numbers(call: &[u8], out: &mut [u8]) -> Option<usize> {
    for (i, &c) in call.iter().enumerate() {
        *out.get_mut(i)? = index_of(c)?;
    }
    Some(call.len())
}
/// Morse: the lengths of its tones and silences in ms, tone first. Gives how many, and the whole time.
fn morse_plan(call: &[u8], seg: &mut [u16; SEGS], lead: u32) -> Option<(usize, u32)> {
    let (mut n, mut ms) = (0, lead);
    for &c in call {
        let code = *MORSE.get(index_of(c)? as usize)?;
        if n > 0 {
            *seg.get_mut(n - 1)? += (DOT_MS * 2) as u16; // the gap after a letter: 3 dots, one is there
            ms += DOT_MS * 2;
        }
        for &e in code {
            let on = if e == b'-' { DOT_MS * 3 } else { DOT_MS };
            *seg.get_mut(n)? = on as u16;
            *seg.get_mut(n + 1)? = DOT_MS as u16;
            n += 2;
            ms += on + DOT_MS;
        }
    }
    if n > 0 { Some((n, ms + CID_CW_TAIL_MS)) } else { None }
}
/// Voice: the frame each of the n words starts on, after `lead` ms of silence. Gives how many frames in all.
fn voice_plan(clip: &[u8; CID_CALL_MAX], n: usize, lead: u32, start: &mut [u32; CID_CALL_MAX]) -> u32 {
    let mut f = lead / 20;
    for i in 0..n.min(CID_CALL_MAX) {
        if i > 0 {
            f += CID_GAP_MS / 20;
        }
        start[i] = f;
        f += clip_frames(clip[i]);
    }
    f + CID_TAIL_MS / 20
}

// ---- when: a clock for each of the two call signs (0 ham, 1 GMRS), from the first over after an ID ----
struct Clock([Option<u32>; 2]);
impl Clock {
    fn left(&self, now: u32, gmrs: bool) -> u32 {
        let due = if gmrs { CID_GMRS_MS } else { CID_HAM_MS } - CID_MARGIN_MS;
        self.0[gmrs as usize].map_or(0, |since| due.saturating_sub(now.wrapping_sub(since)))
    }
    fn is_due(&self, now: u32, gmrs: bool, when: c_int) -> bool {
        // (nothing sent since the last ID: nothing to say)
        when != CID_OFF && self.0[gmrs as usize].is_some() && (when == CID_EVERY || self.left(now, gmrs) == 0)
    }
}

// ---- the player ----
#[repr(C)]
pub struct CidIn {
    tx: u8,
    key: u8,
    ptt: u8,
    mode: u8,
    hz: u32,
    battery: i8,
}
struct Player {
    run: bool,
    ok: bool,      // the last one was said whole
    preview: bool, // played here through the speaker, the radio never keyed
    fin: bool,     // voice: the last sample is out
    morse: bool,
    mode: u8,
    hz: u32,
    t0: u32,
    deadline: u32,
    planned: u32,
    lead: u32,
    why: *const c_char, // null: nothing yet
    // Morse
    tone: u16,
    next_tone: u16, // the pitch setting, taken at the start; 0: never set
    segs: usize,
    seg: [u16; SEGS],
    // voice
    dec: *mut c_void,
    level: i32,
    clips: usize,
    clip: [u8; CID_CALL_MAX],
    start: [u32; CID_CALL_MAX],
    frame: u32,
    frames: u32,
    pos: usize,
    buf: [i16; FRAME],
}
impl Player {
    #[allow(clippy::too_many_arguments)] // (callid.h's cid_start)
    fn start(&mut self, now: u32, call: &[u8], method: c_int, hz: u32, mode: c_int, battery: c_int, dec: *mut c_void, level: c_int, lead: u32) -> Result<(), &'static CStr> {
        self.run = false;
        self.ok = false;
        self.preview = false;
        self.fin = false;
        if call.is_empty() {
            return Err(c"No call sign set");
        }
        if (0..=CID_LOW_PCT).contains(&battery) {
            return Err(c"Battery low: no ID");
        }
        match method {
            CID_VOICE => {
                let n = clip_numbers(call, &mut self.clip).ok_or(c"Call sign can't be said")?;
                if dec.is_null() {
                    return Err(c"No room for the voice");
                }
                self.clips = n;
                self.frames = voice_plan(&self.clip, n, lead, &mut self.start);
                self.planned = self.frames * 20;
                self.dec = dec;
                decoder_init(dec);
            }
            CID_CW => (self.segs, self.planned) = morse_plan(call, &mut self.seg, lead).ok_or(c"Call sign can't be sent")?,
            _ => return Err(c"No ID here"),
        }
        if self.planned > CID_CAP_MS {
            return Err(c"Call sign too long to say in time");
        }
        self.morse = method == CID_CW;
        self.mode = mode as u8;
        self.hz = hz;
        self.level = level;
        self.tone = if self.next_tone != 0 { self.next_tone } else { CID_CW_HZ as u16 };
        self.t0 = now;
        self.deadline = now.wrapping_add(CID_CAP_MS);
        self.lead = lead;
        self.frame = 0;
        self.pos = FRAME;
        self.run = true;
        Ok(())
    }
    /// Why it has to end now, "" when it was said whole; None: it runs on.
    fn ending(&self, now: u32, i: Option<&CidIn>) -> Option<&'static CStr> {
        if now.wrapping_sub(self.deadline) as i32 >= 0 {
            return Some(c"Time limit");
        }
        let i = match i {
            Some(i) if (i.tx != 0) != self.preview => i, // on air the radio must be keyed, for a preview it must not
            _ => return Some(if self.preview { c"Transmitting" } else { c"Transmission ended" }),
        };
        if i.key != 0 || i.ptt != 0 {
            Some(c"Stopped")
        } else if i.hz != self.hz || i.mode != self.mode {
            Some(c"Channel changed")
        } else if !self.preview && (0..=CID_LOW_PCT).contains(&(i.battery as c_int)) {
            Some(c"Battery low")
        } else if if self.morse { now.wrapping_sub(self.t0) >= self.planned } else { self.fin } {
            Some(c"")
        } else {
            None
        }
    }
    fn stop(&mut self, why: *const c_char) {
        self.run = false;
        self.fin = false;
        self.why = why;
    }
    fn tone_at(&self, now: u32) -> u16 {
        let Some(mut t) = now.wrapping_sub(self.t0).checked_sub(self.lead) else { return 0 };
        for (i, &s) in self.seg.iter().take(self.segs).enumerate() {
            if t < s as u32 {
                return if i % 2 == 0 { self.tone } else { 0 };
            }
            t -= s as u32;
        }
        0
    }
    /// The next 20 ms: silence (lead, gaps, tail) or a word's frame, decoded.
    fn next_frame(&mut self) {
        let f = self.frame;
        self.frame += 1;
        self.pos = 0;
        self.buf.fill(0);
        for i in 0..self.clips.min(CID_CALL_MAX) {
            let (k, a) = (self.clip[i], self.start[i]);
            if f >= a && f - a < clip_frames(k) {
                clip_pcm(self.dec, k, f - a, &mut self.buf);
                for s in &mut self.buf {
                    *s = (*s as i32 * self.level / 20000) as i16;
                }
            }
        }
    }
    fn fill(&mut self, out: &mut [i16]) {
        for x in out {
            *x = 0;
            if !self.run || self.morse || self.fin {
                continue;
            }
            if self.pos >= FRAME {
                self.next_frame();
            }
            if let Some(&s) = self.buf.get(self.pos) {
                *x = s;
            }
            self.pos += 1;
            self.fin = self.pos >= FRAME && self.frame >= self.frames; // the last sample of the tail is out
        }
    }
}

// ---- the state ----
struct State {
    clock: Clock,
    p: Player,
}
struct Global(UnsafeCell<State>);
// SAFETY: one thread. Everything in callid.h is called from the main loop only, never from an interrupt (the voice coders ask
// for samples from their polls), and the C functions called from here don't call back.
unsafe impl Sync for Global {}
// (all zero at the start: it takes no program memory)
static STATE: Global = Global(UnsafeCell::new(State {
    clock: Clock([None; 2]),
    p: Player {
        run: false, ok: false, preview: false, fin: false, morse: false, mode: 0, hz: 0, t0: 0, deadline: 0, planned: 0, lead: 0,
        why: core::ptr::null(), tone: 0, next_tone: 0, segs: 0, seg: [0; SEGS], dec: core::ptr::null_mut(), level: 0, clips: 0,
        clip: [0; CID_CALL_MAX], start: [0; CID_CALL_MAX], frame: 0, frames: 0, pos: 0, buf: [0; FRAME],
    },
}));
fn with<R>(f: impl FnOnce(&mut State) -> R) -> R {
    // SAFETY: see Global: never entered twice
    f(unsafe { &mut *STATE.0.get() })
}

// ---------------------------------------------------------------- the border with C
// callid_voice.c
unsafe extern "C" {
    safe fn cid_clip_frames(k: c_int) -> u32; // a clip's length in 20 ms frames, 0 for a number that isn't one
    fn cid_clip_init(dec: *mut c_void);
    fn cid_clip_pcm(dec: *mut c_void, k: c_int, frame: u32, pcm: *mut i16); // 160 samples; nothing for a frame that isn't one
}
fn clip_frames(k: u8) -> u32 {
    cid_clip_frames(k as c_int)
}
fn decoder_init(dec: *mut c_void) {
    // SAFETY: cid_start's caller gives CID_DEC_BYTES at dec, not null (checked), 8-aligned
    unsafe { cid_clip_init(dec) }
}
fn clip_pcm(dec: *mut c_void, k: u8, frame: u32, pcm: &mut [i16; FRAME]) {
    // SAFETY: as decoder_init, which ran at the start; pcm has the 160 samples
    unsafe { cid_clip_pcm(dec, k as c_int, frame, pcm.as_mut_ptr()) }
}
/// The characters of a C string, none for a null one.
/// # Safety
/// p is null or a C string that stays as it is during the call.
unsafe fn text<'a>(p: *const c_char) -> &'a [u8] {
    if p.is_null() { &[] } else { unsafe { CStr::from_ptr(p) }.to_bytes() }
}

#[unsafe(no_mangle)]
pub extern "C" fn cid_gmrs_hz(hz: u32) -> c_int {
    is_gmrs(hz) as c_int
}
/// # Safety
/// Each is null or a C string.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn cid_pick(hz: u32, radio: *const c_char, ham: *const c_char, gmrs: *const c_char, temp: *const c_char, temp_gmrs: c_int) -> *const c_char {
    let given = |p: *const c_char| !p.is_null() && unsafe { *p } != 0;
    let g = is_gmrs(hz);
    if given(temp) && (temp_gmrs != 0) == g {
        temp // (a temporary one is for the kind of frequency it was set on)
    } else if g {
        if given(gmrs) { gmrs } else { c"".as_ptr() } // GMRS: its own call sign or none, never the ham one
    } else if given(ham) {
        ham
    } else if !radio.is_null() {
        radio
    } else {
        c"".as_ptr()
    }
}
/// # Safety
/// why is null or can be written.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn cid_method(mode: c_int, hz: u32, ham_band: c_int, why: *mut *const c_char) -> c_int {
    let (m, w) = match method_for(mode, hz, ham_band != 0) {
        Ok(m) => (m, c""),
        Err(w) => (CID_NONE, w),
    };
    if !why.is_null() {
        unsafe { *why = w.as_ptr() }
    }
    m
}
/// # Safety
/// s is null or a C string.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn cid_text_ok(s: *const c_char) -> c_int {
    let t = unsafe { text(s) };
    (!t.is_empty() && t.len() <= CID_CALL_MAX && t.iter().all(|&c| index_of(c).is_some())) as c_int
}
/// Base 40: 0 end, 1-36 the characters.
/// # Safety
/// s is null or a C string; out has `bytes` bytes.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn cid_pack(s: *const c_char, n: c_int, out: *mut u8, bytes: c_int) {
    let t = unsafe { text(s) };
    let t = t.get(..n as usize).unwrap_or(t);
    let v = t.iter().rev().fold(0u64, |v, &c| v * 40 + index_of(c).map_or(0, |i| i as u64 + 1));
    for i in 0..bytes as usize {
        unsafe { *out.add(i) = (v >> (8 * i)) as u8 }
    }
}
/// # Safety
/// input has `bytes` bytes (8 at most), out room for n + 1.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn cid_unpack(input: *const u8, bytes: c_int, out: *mut c_char, n: c_int) {
    let mut v = (0..bytes as usize).rev().fold(0u64, |v, i| v << 8 | unsafe { *input.add(i) } as u64);
    let mut k = 0;
    while k < n as usize {
        let c = match (v % 40) as u8 {
            c @ 1..=26 => b'A' + c - 1,
            c @ 27..=36 => b'0' + c - 27,
            _ => break,
        };
        unsafe { *out.add(k) = c as c_char }
        v /= 40;
        k += 1;
    }
    unsafe { *out.add(k) = 0 }
}

#[unsafe(no_mangle)]
pub extern "C" fn cid_tone_hz(b: u8) -> c_int {
    let steps = ((b << 4) as i8 >> 4) as c_int; // the low nibble, signed
    let hz = CID_CW_HZ + steps * CID_TONE_STEP;
    if (CID_TONE_MIN..=CID_TONE_MAX).contains(&hz) { hz } else { CID_CW_HZ }
}
#[unsafe(no_mangle)]
pub extern "C" fn cid_tone_byte(old: u8, hz: c_int) -> u8 {
    let d = hz.clamp(CID_TONE_MIN, CID_TONE_MAX) - CID_CW_HZ;
    let steps = (d + if d >= 0 { CID_TONE_STEP / 2 } else { -CID_TONE_STEP / 2 }) / CID_TONE_STEP; // to the nearest step
    old & 0xF0 | steps as u8 & 15
}
#[unsafe(no_mangle)]
pub extern "C" fn cid_set_tone(hz: c_int) {
    let hz = if (CID_TONE_MIN..=CID_TONE_MAX).contains(&hz) { hz } else { CID_CW_HZ };
    with(|s| s.p.next_tone = hz as u16)
}
#[unsafe(no_mangle)]
pub extern "C" fn cid_clock_reset() {
    with(|s| s.clock.0 = [None; 2])
}
#[unsafe(no_mangle)]
pub extern "C" fn cid_over_start(now: u32, gmrs: c_int) {
    with(|s| {
        s.clock.0[(gmrs != 0) as usize].get_or_insert(now);
    })
}
#[unsafe(no_mangle)]
pub extern "C" fn cid_clock_left(now: u32, gmrs: c_int) -> u32 {
    with(|s| s.clock.left(now, gmrs != 0))
}
#[unsafe(no_mangle)]
pub extern "C" fn cid_is_due(now: u32, gmrs: c_int, when: c_int) -> c_int {
    with(|s| s.clock.is_due(now, gmrs != 0, when)) as c_int
}

/// # Safety
/// call is null or a C string; clips has room for max.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn cid_speak(call: *const c_char, clips: *mut u8, max: c_int) -> c_int {
    let t = unsafe { text(call) };
    for (i, &c) in t.iter().enumerate() {
        match index_of(c) {
            Some(k) if (i as c_int) < max => unsafe { *clips.add(i) = k },
            _ => return -1,
        }
    }
    t.len() as c_int
}
/// # Safety
/// call is null or a C string.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn cid_voice_ms(call: *const c_char, lead: u32) -> u32 {
    let mut clip = [0; CID_CALL_MAX];
    match clip_numbers(unsafe { text(call) }, &mut clip) {
        Some(n) if n > 0 => voice_plan(&clip, n, lead, &mut [0; CID_CALL_MAX]) * 20,
        _ => 0,
    }
}
/// # Safety
/// call is null or a C string.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn cid_cw_ms(call: *const c_char, lead: u32) -> u32 {
    morse_plan(unsafe { text(call) }, &mut [0; SEGS], lead).map_or(0, |(_, ms)| ms)
}
#[unsafe(no_mangle)]
pub extern "C" fn cid_planned_ms() -> u32 {
    with(|s| s.p.planned)
}
#[unsafe(no_mangle)]
pub extern "C" fn cid_why() -> *const c_char {
    let w = with(|s| s.p.why);
    if w.is_null() { c"".as_ptr() } else { w }
}
#[unsafe(no_mangle)]
pub extern "C" fn cid_active() -> c_int {
    with(|s| s.p.run) as c_int
}
#[unsafe(no_mangle)]
pub extern "C" fn cid_done_ok() -> c_int {
    with(|s| s.p.ok) as c_int
}
/// # Safety
/// why is a C string that lives on (cid_why gives it back).
#[unsafe(no_mangle)]
pub unsafe extern "C" fn cid_abort(why: *const c_char) {
    with(|s| {
        if s.p.run {
            s.p.stop(why)
        }
    })
}
/// # Safety
/// call is null or a C string; dec is null or CID_DEC_BYTES, 8-aligned, the player's until it ends.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn cid_start(now: u32, call: *const c_char, method: c_int, hz: u32, mode: c_int, battery: c_int, dec: *mut c_void, level: c_int, lead: u32) -> c_int {
    let call = unsafe { text(call) };
    with(|s| {
        let r = s.p.start(now, call, method, hz, mode, battery, dec, level, lead);
        s.p.why = r.err().unwrap_or(c"").as_ptr();
        r.is_ok() as c_int
    })
}
#[unsafe(no_mangle)]
pub extern "C" fn cid_set_preview() {
    with(|s| s.p.preview = s.p.run)
}
/// # Safety
/// input is null or a cid_in_t.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn cid_tick(now: u32, input: *const CidIn) -> c_int {
    let i = unsafe { input.as_ref() };
    with(|s| {
        if !s.p.run {
            return CID_UNKEY; // nothing running: never keep the radio keyed
        }
        let Some(why) = s.p.ending(now, i) else { return CID_KEEP };
        s.p.stop(why.as_ptr());
        if why.is_empty() && !s.p.preview {
            s.p.ok = true; // said whole: that call sign's clock starts again (a preview touches neither)
            s.clock.0[is_gmrs(s.p.hz) as usize] = None;
        }
        CID_UNKEY
    })
}
#[unsafe(no_mangle)]
pub extern "C" fn cid_tone(now: u32) -> c_int {
    with(|s| if s.p.run && s.p.morse { s.p.tone_at(now) as c_int } else { 0 })
}
/// # Safety
/// x has room for n samples.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn cid_fill(x: *mut i16, n: c_int) {
    if n > 0 {
        let out = unsafe { core::slice::from_raw_parts_mut(x, n as usize) };
        with(|s| s.p.fill(out))
    }
}
