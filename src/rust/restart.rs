// SPDX-License-Identifier: GPL-3.0-or-later
//! WaveX DM-32: restarts the chip by itself, over the cable (port.c 'j'). The steps are the web installer's (tools/flasher-template.html), in its order:
//! the watchdog off, the program flash's controller as the boot ROM wants it (quad mode off, divider 4), then the soft reset.
//! It runs from RAM, because the firmware runs from the very flash whose controller changes here: from the first of those writes
//! nothing may be fetched from it. So: one function, in .ramfunc, that calls nothing and has no constants outside itself (rust.mk
//! stops the build if it refers to anything else). It never writes the flash. The caller (port.c) has saved the settings and
//! turned the interrupts off.
#![no_std]

use core::ptr::{read_volatile, write_volatile};

const WDT_LOCK: usize = 0x1401_0000;
const WDT_EN: usize = 0x1401_0010;
const WDT_KEY: u32 = 0x5ADA_7200;
const QUAD_ENABLE: usize = 0x1100_005C;
const LCSFC_BAUDR: usize = 0x1100_0030;
const SYS_SOFT_RSTN: usize = 0x1100_0000;
const TIMER1: usize = 0x1400_0004; // counts down, 84 to the microsecond (board.c)
const MS: u32 = 84_000;

#[inline(always)]
fn put(a: usize, v: u32) {
    // SAFETY: the chip's own registers, at fixed addresses
    unsafe { write_volatile(a as *mut u32, v) }
}

/// About a millisecond.
#[inline(always)]
fn pause() {
    // SAFETY: a timer's count, only read
    let now = || unsafe { read_volatile(TIMER1 as *const u32) };
    let t = now();
    while t.wrapping_sub(now()) < MS {}
}

#[unsafe(no_mangle)]
#[unsafe(link_section = ".ramfunc.restart")]
pub extern "C" fn restart_chip() -> ! {
    put(WDT_LOCK, WDT_KEY);
    put(WDT_EN, 0);
    put(WDT_LOCK, 0);
    pause();
    put(QUAD_ENABLE, 0);
    pause();
    put(LCSFC_BAUDR, 4);
    pause();
    loop {
        put(SYS_SOFT_RSTN, 0);
        pause(); // (the chip is gone by now)
    }
}
