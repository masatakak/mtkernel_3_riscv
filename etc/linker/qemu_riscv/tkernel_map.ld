/*
 *----------------------------------------------------------------------
 *    micro T-Kernel 3.00
 *
 *    Copyright (C) 2006-2023 by Ken Sakamura.
 *    This software is distributed under the T-License 2.2.
 *----------------------------------------------------------------------
 */

/*
 *      tkernel_map.ld
 *	micro T-Kernel linker script for QEMU RISC-V "virt" (RV32)
 */

OUTPUT_ARCH( "riscv" )
ENTRY( Reset_Handler )

MEMORY {
	RAM (rwx)  : ORIGIN = 0x80000000, LENGTH = 128M
}

SECTIONS
{
	.text : ALIGN(0x10) {
		KEEP(*(.reset))			/* Reset_Handler must come first */
		*(.text .text.*)
		*(.rodata .rodata.*)
		*(.srodata .srodata.*)
		. = ALIGN(0x10);
	} > RAM

	.data : ALIGN(0x10) {
		*(.data .data.*)
		. = ALIGN(0x08);
		PROVIDE( __global_pointer$ = . + 0x800 );
		*(.sdata .sdata.*)
		. = ALIGN(0x10);
	} > RAM

	.noload (NOLOAD) : ALIGN(0x10) {
		*(.noinit)
	} > RAM

	.bss (NOLOAD) : ALIGN(0x10) {
		_bss_start = .;
		*(.sbss .sbss.*)
		*(.bss .bss.*)
		*(COMMON)
		. = ALIGN(0x10);
		_bss_end = .;
	} > RAM

	.stack (NOLOAD) : ALIGN(0x10) {
		__tmp_stack_end = .;
		*(.tmp_stack_section)
		. = ALIGN(0x10);
		__tmp_stack_start = .;

		_HeapStart = .;			/* start of heap area */
	} > RAM
	_HeapEnd = ORIGIN(RAM) + LENGTH(RAM);	/* end of heap area */

	_text_start	= ABSOLUTE( ADDR(.text) );
	_text_end	= _text_start + SIZEOF(.text);

	_data_org	= ABSOLUTE( LOADADDR(.data) );	/* load address of .data */
	_data_start	= ABSOLUTE( ADDR(.data) );	/* exec address of .data */
	_data_end	= _data_start + SIZEOF(.data);
}
