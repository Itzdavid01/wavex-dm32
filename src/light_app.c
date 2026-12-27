// SPDX-License-Identifier: GPL-3.0-or-later
// ---- Flashlight (the C twin of src/rust/light.rs): the screen all white at full light. Any key ends it (that is ui.c's: it also has
// to know whether the light came from home). A module (mod.h) in its own file: the Rust one is the default, "make LIGHT=c" builds
// this one (after a make clean). tests/light_test.sh compares the two.
#include <stdint.h>
#include "mod.h"
#include "ui.h"

static void light_draw(int full) { (void)full; mod_clear(RGB(255, 255, 255)); mod_light_full(); }
const module_t light_module = { .draw = light_draw };
