/*
 *----------------------------------------------------------------------
 *    micro T-Kernel 3.00.07
 *
 *    Copyright (C) 2006-2024 by Ken Sakamura.
 *    This software is distributed under the T-License 2.2.
 *----------------------------------------------------------------------
 */

/*
 *	reset_hdl.S (RV32I / QEMU virt)
 *
 *	Boot sequence:
 *	  _start → initialize mtvec/stack/BSS → call main()
 *
 *	Vectored interrupt table (mtvec.BASE, MODE=1):
 *	  Interrupt cause N fires instruction at BASE + 4*N.
 *	  Cause 3 = Machine Software Interrupt (MSIP) → knl_dispatch_entry
 *	  Cause 7 = Machine Timer Interrupt (MTIP)    → _timer_entry
 *	  Cause 11= Machine External Interrupt (MEIP) → _ext_int_entry
 *
 *	ISR wrappers (_timer_entry, _ext_int_entry):
 *	  Save full context (same 128-byte frame as dispatch_entry).
 *	  Call C handler.
 *	  Check if context switch is needed; switch inline (avoids
 *	  double-dispatch overhead from a pending MSIP).
 *	  Restore context, mret.
 */

#include <sys/machine.h>
#ifdef CPU_CORE_RV32I

#define _in_asm_source_
#include <sys/machine.h>
#include <config.h>
#include <sys/sysdef.h>
#include "offset.h"

/* ====================================================================
 * Boot entry trampoline — MUST be at 0x80000000
 *
 *   QEMU 3.x virt boot ROM always jumps to DRAM base (0x80000000),
 *   ignoring the ELF e_entry.  This single instruction forwards
 *   control to _start so the vector table can live at 0x80000040.
 * ==================================================================== */
	.section .boot_entry, "ax", @progbits
	.align  2
	.globl  _boot_entry
_boot_entry:
	j	_start

/* ====================================================================
 * Vectored interrupt table
 *   Placed in .vector section (linker puts this at 0x80000040).
 *   Each slot must be exactly one 32-bit instruction (a J).
 *   Exceptions (mcause bit31=0) all arrive at slot 0.
 *   Interrupts (mcause bit31=1, cause in bits 30:0) arrive at slot N.
 * ==================================================================== */
	.section .vector, "ax", @progbits
	.align  6			/* 64-byte alignment for mtvec.BASE */
	.globl  _vector_table
_vector_table:
	j	_exception_handler	/* 0: exceptions (+ IRQ 0 = none) */
	j	_reserved_int		/* 1: supervisor software */
	j	_reserved_int		/* 2: reserved */
	j	knl_dispatch_entry	/* 3: machine software (MSIP) */
	j	_reserved_int		/* 4: user timer */
	j	_reserved_int		/* 5: supervisor timer */
	j	_reserved_int		/* 6: reserved */
	j	_timer_entry		/* 7: machine timer (MTIP) */
	j	_reserved_int		/* 8: user external */
	j	_reserved_int		/* 9: supervisor external */
	j	_reserved_int		/* 10: reserved */
	j	_ext_int_entry		/* 11: machine external (MEIP) */

/* ====================================================================
 * _start — CPU reset entry point
 * ==================================================================== */
	.text
	.align  2
	.globl  _start
_start:
#ifdef IOTE_SWC1
	/* SWC1: direct mode (MODE=0) — all traps to _exception_handler.
	 * SWC1 examples never use vectored mode; use direct to be safe. */
	la	t0, _exception_handler
	csrw	mtvec, t0
#else
	/* QEMU/CLINT: vectored mode (BASE = _vector_table, MODE = 1) */
	la	t0, _vector_table
	ori	t0, t0, 1
	csrw	mtvec, t0
#endif

	/* Set up initial stack */
	la	sp, _stack_top

	/* Clear mscratch (used as tmp register at trap entry) */
	csrw	mscratch, zero

	/* Disable all interrupts until kernel is ready */
	csrci	mstatus, 8		/* MIE = 0 */

	/* Zero .bss */
	la	t0, _bss_start
	la	t1, _bss_end
.Lbss_loop:
	bge	t0, t1, .Lbss_done
	sw	zero, 0(t0)
	addi	t0, t0, 4
	j	.Lbss_loop
.Lbss_done:

	/* Copy .data from LMA to VMA (ROM → RAM), if LMA != VMA */
	la	t0, _data_lma		/* load address (ROM) */
	la	t1, _data_start		/* virtual address (RAM) */
	la	t2, _data_end
	beq	t0, t1, .Ldata_done	/* already in place (QEMU direct load) */
.Ldata_loop:
	bge	t1, t2, .Ldata_done
	lw	t3, 0(t0)
	sw	t3, 0(t1)
	addi	t0, t0, 4
	addi	t1, t1, 4
	j	.Ldata_loop
.Ldata_done:

	/* Hardware startup (sets knl_lowmem_top/limit; must run after BSS clear) */
	call	knl_startup_hw

	/* Call main() */
	call	main

	/* Should not return */
.Lhalt:
	j	.Lhalt

/* ====================================================================
 * SAVE_CTX / RESTORE_CTX macros
 *   Save/restore all GPRs (except x0=zero, x2=sp) + mepc.
 *   On entry: mscratch holds original t0 (x5).
 *   sp must already point to the allocated frame base.
 * ==================================================================== */

.macro SAVE_CTX
	/* t0 was stashed in mscratch on trap entry; save it now */
	csrr	t0, mepc
	sw	t0,   CTX_mepc(sp)
	sw	x1,   CTX_x1(sp)
	sw	x3,   CTX_x3(sp)
	sw	x4,   CTX_x4(sp)
	csrr	t0, mscratch		/* recover original x5 */
	sw	t0,   CTX_x5(sp)
	sw	x6,   CTX_x6(sp)
	sw	x7,   CTX_x7(sp)
	sw	x8,   CTX_x8(sp)
	sw	x9,   CTX_x9(sp)
	sw	x10,  CTX_x10(sp)
	sw	x11,  CTX_x11(sp)
	sw	x12,  CTX_x12(sp)
	sw	x13,  CTX_x13(sp)
	sw	x14,  CTX_x14(sp)
	sw	x15,  CTX_x15(sp)
	sw	x16,  CTX_x16(sp)
	sw	x17,  CTX_x17(sp)
	sw	x18,  CTX_x18(sp)
	sw	x19,  CTX_x19(sp)
	sw	x20,  CTX_x20(sp)
	sw	x21,  CTX_x21(sp)
	sw	x22,  CTX_x22(sp)
	sw	x23,  CTX_x23(sp)
	sw	x24,  CTX_x24(sp)
	sw	x25,  CTX_x25(sp)
	sw	x26,  CTX_x26(sp)
	sw	x27,  CTX_x27(sp)
	sw	x28,  CTX_x28(sp)
	sw	x29,  CTX_x29(sp)
	sw	x30,  CTX_x30(sp)
	sw	x31,  CTX_x31(sp)
.endm

.macro RESTORE_CTX
	lw	t0,  CTX_mepc(sp)
	csrw	mepc, t0
	li	t0,  MSTATUS_MRET	/* MPIE=1, MPP=M → MIE=1 after mret */
	csrw	mstatus, t0
	lw	x1,  CTX_x1(sp)
	lw	x3,  CTX_x3(sp)
	lw	x4,  CTX_x4(sp)
	lw	x6,  CTX_x6(sp)
	lw	x7,  CTX_x7(sp)
	lw	x8,  CTX_x8(sp)
	lw	x9,  CTX_x9(sp)
	lw	x10, CTX_x10(sp)
	lw	x11, CTX_x11(sp)
	lw	x12, CTX_x12(sp)
	lw	x13, CTX_x13(sp)
	lw	x14, CTX_x14(sp)
	lw	x15, CTX_x15(sp)
	lw	x16, CTX_x16(sp)
	lw	x17, CTX_x17(sp)
	lw	x18, CTX_x18(sp)
	lw	x19, CTX_x19(sp)
	lw	x20, CTX_x20(sp)
	lw	x21, CTX_x21(sp)
	lw	x22, CTX_x22(sp)
	lw	x23, CTX_x23(sp)
	lw	x24, CTX_x24(sp)
	lw	x25, CTX_x25(sp)
	lw	x26, CTX_x26(sp)
	lw	x27, CTX_x27(sp)
	lw	x28, CTX_x28(sp)
	lw	x29, CTX_x29(sp)
	lw	x30, CTX_x30(sp)
	lw	x31, CTX_x31(sp)
	lw	x5,  CTX_x5(sp)	/* t0 last (used above for mepc/mstatus) */
.endm

/* ====================================================================
 * _timer_entry — Machine Timer Interrupt (MTIP, cause 7)
 *
 *   Saves full context, calls knl_systim_inthdr(), then checks whether
 *   a context switch is needed.  If so, switches inline rather than
 *   relying on a deferred MSIP (avoids the extra trap overhead).
 * ==================================================================== */
	.text
	.align  2
_timer_entry:
	/* Stash t0 so we have a scratch register */
	csrw	mscratch, t0

	/* Allocate context frame on task stack */
	addi	sp, sp, -CTX_SIZE
	SAVE_CTX

	/* Entry point for SWC1 direct-mode path (context already saved) */
	.globl _timer_entry_saved
_timer_entry_saved:
	/* Call C-level timer handler */
	call	knl_systim_inthdr

	/* CLINT MSIP clear (QEMU only; SWC1 has no CLINT) */
#ifndef IOTE_SWC1
	lui	t0, %hi(CLINT_MSIP)
	sw	zero, %lo(CLINT_MSIP)(t0)
#endif

	/* Inline dispatch check (both QEMU and SWC1).
	 * SWC1 ecall does not trap, so ISR-driven dispatch is the only
	 * preemption mechanism available. */
	la	t0, knl_dispatch_disabled
	lw	t0, 0(t0)
	bnez	t0, _timer_ret

	la	t1, knl_ctxtsk
	lw	t2, 0(t1)
	beqz	t2, _timer_ret

	la	t3, knl_schedtsk
	lw	t3, 0(t3)
	beq	t2, t3, _timer_ret
	beqz	t3, _timer_ret

#if USE_DBGSPT
	/* Switch with td_hok_dsp hooks (cpu_cntl.c), done in the same order
	 * as dispatch.S so td_ref_tsk()/td_ref_sys() inside a hook see a
	 * consistent state: stop runs with ctxtsk = NULL, exec with
	 * ctxtsk = new task. Both run on the interrupted task's stack.
	 * s1/s2 are free here: SAVE_CTX saved them and RESTORE_CTX reloads
	 * them from the new task's frame. */
	la	t0, knl_hook_dsp_on
	lw	t0, 0(t0)
	beqz	t0, .Ltimer_nohook
	mv	s1, t2				/* s1 = old TCB */
	mv	s2, t3				/* s2 = new TCB */
	sw	sp, TCB_tskctxb + CTXB_ssp(s1)
	sw	zero, 0(t1)			/* ctxtsk = NULL */
	mv	a0, s1
	call	knl_hook_dsp_stop
	la	t1, knl_ctxtsk
	sw	s2, 0(t1)			/* ctxtsk = schedtsk */
	mv	a0, s2
	call	knl_hook_dsp_exec
	lw	sp, TCB_tskctxb + CTXB_ssp(s2)
	j	_timer_ret
.Ltimer_nohook:
#endif

	sw	sp, TCB_tskctxb + CTXB_ssp(t2)
	sw	t3, 0(t1)
	lw	sp, TCB_tskctxb + CTXB_ssp(t3)

_timer_ret:
	RESTORE_CTX
	addi	sp, sp, CTX_SIZE
	mret

/* ====================================================================
 * _ext_int_entry — Machine External Interrupt (MEIP, cause 11)
 *
 *   Saves full context, calls knl_hll_inthdr() (which claims/completes
 *   the PLIC interrupt internally), then checks dispatch.
 * ==================================================================== */
	.align  2
_ext_int_entry:
	csrw	mscratch, t0
	addi	sp, sp, -CTX_SIZE
	SAVE_CTX

	/* Entry point for SWC1 direct-mode path (context already saved) */
	.globl _ext_entry_saved
_ext_entry_saved:
	call	knl_hll_inthdr

#ifndef IOTE_SWC1
	lui	t0, %hi(CLINT_MSIP)
	sw	zero, %lo(CLINT_MSIP)(t0)
#endif

	la	t0, knl_dispatch_disabled
	lw	t0, 0(t0)
	bnez	t0, _ext_ret

	la	t1, knl_ctxtsk
	lw	t2, 0(t1)
	beqz	t2, _ext_ret

	la	t3, knl_schedtsk
	lw	t3, 0(t3)
	beq	t2, t3, _ext_ret
	beqz	t3, _ext_ret

#if USE_DBGSPT
	/* Switch with td_hok_dsp hooks (cpu_cntl.c), done in the same order
	 * as dispatch.S so td_ref_tsk()/td_ref_sys() inside a hook see a
	 * consistent state: stop runs with ctxtsk = NULL, exec with
	 * ctxtsk = new task. Both run on the interrupted task's stack.
	 * s1/s2 are free here: SAVE_CTX saved them and RESTORE_CTX reloads
	 * them from the new task's frame. */
	la	t0, knl_hook_dsp_on
	lw	t0, 0(t0)
	beqz	t0, .Lext_nohook
	mv	s1, t2				/* s1 = old TCB */
	mv	s2, t3				/* s2 = new TCB */
	sw	sp, TCB_tskctxb + CTXB_ssp(s1)
	sw	zero, 0(t1)			/* ctxtsk = NULL */
	mv	a0, s1
	call	knl_hook_dsp_stop
	la	t1, knl_ctxtsk
	sw	s2, 0(t1)			/* ctxtsk = schedtsk */
	mv	a0, s2
	call	knl_hook_dsp_exec
	lw	sp, TCB_tskctxb + CTXB_ssp(s2)
	j	_ext_ret
.Lext_nohook:
#endif

	sw	sp, TCB_tskctxb + CTXB_ssp(t2)
	sw	t3, 0(t1)
	lw	sp, TCB_tskctxb + CTXB_ssp(t3)

_ext_ret:
	RESTORE_CTX
	addi	sp, sp, CTX_SIZE
	mret

/* ====================================================================
 * _exception_handler — All synchronous exceptions (and IRQ 0 slot)
 *
 * On SWC1, knl_dispatch() issues an "ecall" instruction (M-mode
 * environment call, mcause=11) as a synchronous dispatch trigger because
 * SWC1 has no CLINT MSIP.  We detect that here and jump to the shared
 * dispatch body (knl_dispatch_saved in dispatch.S), after advancing mepc
 * past the ecall instruction so mret returns to the instruction after it.
 * ==================================================================== */
	.align  2
_exception_handler:
	csrw	mscratch, t0
	addi	sp, sp, -CTX_SIZE
	SAVE_CTX

#ifdef IOTE_SWC1
	/* SWC1 uses direct mode: all traps arrive here.
	 * Dispatch based on mcause. */
	csrr	t0, mcause

	/* M-mode ecall (dispatch trigger): mcause = 11 (bit31=0) */
	li	t1, 11
	beq	t0, t1, .Lswc1_ecall

	/* Machine timer interrupt (MTIP): mcause = 0x80000007 */
	li	t1, 0x80000007
	beq	t0, t1, _timer_entry_saved

	/* Machine external interrupt (MEIP): mcause = 0x8000000B */
	li	t1, 0x8000000B
	beq	t0, t1, _ext_entry_saved

	/* Unknown trap: call Default_Handler. */
	call	Default_Handler
	RESTORE_CTX
	addi	sp, sp, CTX_SIZE
	mret

.Lswc1_ecall:
	/* SWC1 ecall: mepc = ecall address (standard). Advance +4 so mret
	 * returns to the instruction after ecall.
	 * (Interrupts on SWC1 already set mepc = interrupted_PC+4, so the
	 *  timer/ext paths need no adjustment.) */
	lw	t0, CTX_mepc(sp)
	addi	t0, t0, 4
	sw	t0, CTX_mepc(sp)
	j	knl_dispatch_saved

#else
	/* QEMU vectored mode: slot 0 receives only synchronous exceptions.
	 * No legitimate exception should reach here in normal operation. */
	call	Default_Handler

	RESTORE_CTX
	addi	sp, sp, CTX_SIZE
	mret
#endif

/* ====================================================================
 * _reserved_int — Unused interrupt cause slot
 * ==================================================================== */
	.align  2
_reserved_int:
	j	_reserved_int		/* spin — should never fire */

#endif /* CPU_CORE_RV32I */
