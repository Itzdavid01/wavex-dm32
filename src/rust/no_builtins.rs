// SPDX-License-Identifier: GPL-3.0-or-later
//! rustc wants a crate of this name beside core. What it would hold (memcpy, 64-bit division) is in src/mini.c and libgcc.
#![no_std]
#![feature(compiler_builtins)]
#![compiler_builtins]
