# SPDX-License-Identifier: GPL-3.0-or-later
# The Rust modules (src/rust/*.rs): for the radio and, for the simulator and the tests, for this PC. Needs rustc 1.90.0 and the
# source of its core library (the rust-src component of the same version: rustup's place is looked in, or say where with RUST_SRC=). Rust has no bare-metal
# C-SKY target, so core is built here, for the target file csky-ck803s.json; that needs rustc's unstable flags
# (RUSTC_BOOTSTRAP), hence the one version. A panic is a trap instruction (panic_immediate_abort): no messages in the image.
RUSTC    ?= rustc
RUST_VER  = 1.90.0
RUST_SRC ?= $(shell $(RUSTC) --print sysroot)/lib/rustlib/src/rust/library
RUSTRUN   = RUSTC_BOOTSTRAP=1 $(RUSTC) --edition 2024 --crate-type lib -Cpanic=abort -Ccodegen-units=1 --remap-path-prefix $(RUST_SRC)=core
RUST_csky = --target src/rust/csky-ck803s.json
RUST_pc   =

# (a change of the core library's own flags here needs a make clean)
build/rust/%/libcore.rlib: src/rust/csky-ck803s.json
	@$(RUSTC) -V | grep -qF "rustc $(RUST_VER) " || { echo "needs rustc $(RUST_VER)"; exit 1; }
	@mkdir -p $(dir $@)
	$(RUSTRUN) $(RUST_$*) --crate-name core -Copt-level=s -Zforce-unstable-if-unmarked --cfg 'feature="panic_immediate_abort"' --cap-lints allow -o $@ $(RUST_SRC)/core/src/lib.rs
build/rust/%/libcompiler_builtins.rlib: src/rust/no_builtins.rs build/rust/%/libcore.rlib
	$(RUSTRUN) $(RUST_$*) --crate-name compiler_builtins -Ainternal_features -Zforce-unstable-if-unmarked --sysroot /dev/null -L $(dir $@) -o $@ $<

# (the compiler's assembly, with instructions known to run on this chip only (ck803s.awk), through the C code's assembler)
build/rust/csky/%.o: src/rust/%.rs src/rust/ck803s.awk build/rust/csky/libcore.rlib build/rust/csky/libcompiler_builtins.rlib
	$(RUSTRUN) $(RUST_csky) -Copt-level=s -Zshare-generics=no --sysroot /dev/null -L $(dir $@) --emit asm=$(@:.o=.llvm.s) $<
	awk -f src/rust/ck803s.awk $(@:.o=.llvm.s) $(@:.o=.llvm.s) > $(@:.o=.s)
	$(CC) -mcpu=ck803s -c -o $@ $(@:.o=.s)
# the restart runs from RAM with the program flash out of reach: nothing in it may refer to anything outside it
build/rust/csky/restart.ok: build/rust/csky/restart.o
	@if $(TC)objdump -r -j .ramfunc.restart $< | grep R_CKCORE; then echo "restart.rs refers to something outside itself"; exit 1; fi
	@touch $@
build/rust/pc/%.o: src/rust/%.rs build/rust/pc/libcore.rlib build/rust/pc/libcompiler_builtins.rlib
	$(RUSTRUN) $(RUST_pc) -Copt-level=2 -Coverflow-checks=on --sysroot /dev/null -L $(dir $@) --emit obj=$@ $<
.PRECIOUS: build/rust/%/libcore.rlib build/rust/%/libcompiler_builtins.rlib
