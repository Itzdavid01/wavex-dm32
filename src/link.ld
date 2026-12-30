/* SPDX-License-Identifier: GPL-3.0-or-later
 * WaveX DM-32: behind the Baofeng loader. Program flash is executed in place at 0x0300C000 (880 KB up to the codec
 * slot at 0x030E8000); main SRAM is 0x00010000-0x00057FFF, of which 0x43A00-0x57FFF is the voice codec's window (it runs
 * there, copied from the codec slot at start-up). WaveX's data, then its stack, end below the window. */
ENTRY(_start)
MEMORY {
	FLASH (rx)  : ORIGIN = 0x0300C000, LENGTH = 0xDC000
	RAM   (rwx) : ORIGIN = 0x00010000, LENGTH = 0x33A00
}
__stack_top = 0x00043A00;
__codec_window = 0x00043A00;
SECTIONS {
	.text : {
		KEEP(*(.text.start))
		*(.text .text.*)
		*(.rodata .rodata.*)
		. = ALIGN(4);
	} > FLASH
	.data : {
		__data_start = .;
		*(.data .data.*)
		*(.ramfunc .ramfunc.*)
		. = ALIGN(4);
		__data_end = .;
	} > RAM AT > FLASH
	__data_load = LOADADDR(.data);
	.bss (NOLOAD) : {
		__bss_start = .;
		*(.bss .bss.* COMMON)
		. = ALIGN(4);
		__bss_end = .;
	} > RAM
	.noinit (NOLOAD) : {		/* kept over a reset: the crash log (not zeroed at start-up) */
		*(.noinit .noinit.*)
		. = ALIGN(4);
		__noinit_end = .;	/* from here to the stack: spare (painted at start-up, main.c) */
	} > RAM
	/* The stack is all that is left between the data and __stack_top. The deepest calls need up to 5.6 KB of it with an interrupt
	 * (summed from the machine code, 2026-12-30), and past its end it writes over the crash log and the apps' data: 6 KB is the least */
	ASSERT(__stack_top - __noinit_end >= 6144, "WaveX: less than 6144 bytes left for the stack: take static memory (.bss, .data) out")
	/DISCARD/ : { *(.comment) *(.note*) }
}
