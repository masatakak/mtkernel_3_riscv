/*
 *----------------------------------------------------------------------
 *    micro T-Kernel 3.00
 *
 *    Copyright (C) 2006-2023 by Ken Sakamura.
 *    This software is distributed under the T-License 2.2.
 *----------------------------------------------------------------------
 */

#include <sys/machine.h>
#ifdef CPU_CORE_RV32

/*
 *	reset_hdl.S  (RV32)
 *	Reset handler
 *
 *	Entry state (QEMU virt, -bios none -kernel <elf>):
 *		M-mode, MMU off, a0 = hartid, a1 = device-tree blob.
 */

#define	_in_asm_source_
#include <config.h>
#include <sys/sysdef.h>
#include <sys/knldef.h>

	.section	.reset, "ax"
	.global		Csym(Reset_Handler)
	.extern		Csym(reset_main)

	.balign 4
Csym(Reset_Handler):
	/* Only hart 0 runs the kernel; park the others. */
	csrr	t0, mhartid
	bnez	t0, park_hart

	/* Disable and clear all interrupts */
	csrw	mstatus, zero		/* MIE = 0 */
	csrw	mie, zero		/* mask all interrupt sources */
	csrw	mip, zero

	/* Set the global pointer (linker-relaxation base) */
	.option push
	.option norelax
	la	gp, __global_pointer$
	.option pop

	/* Set up the boot / temporary stack */
	la	sp, __tmp_stack_start

	/* Install the common trap vector (direct mode : mode bits = 00) */
	la	t0, Csym(knl_trap_entry)
	csrw	mtvec, t0

	/* Jump to the reset main routine (no return) */
	call	Csym(reset_main)

terminate:
	wfi
	j	terminate

park_hart:
	wfi
	j	park_hart

/* ---------------------------------------------------------------------------------
 *	Temporary (boot) Stack Area
 */
	.section	.tmp_stack_section, "aw", %nobits
	.global		__tmp_stack
	.balign 16
__tmp_stack:
	.space	TMP_STACK_SIZE

#endif	/* CPU_CORE_RV32 */
