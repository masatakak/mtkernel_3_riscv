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
 *	dispatch.S (RV32)
 *	Common trap entry, dispatcher and scheduler.
 *
 *	This is the single 'mtvec' target. It saves the full integer
 *	context onto the current stack (a task stack, or the temporary
 *	boot/idle stack) and demultiplexes on 'mcause':
 *
 *	  - interrupt (mcause MSB set) : machine timer / machine external.
 *	    Runs the handler at task-independent level, then dispatches on
 *	    return if required.
 *	  - environment call from M-mode : a dispatch request raised by
 *	    knl_dispatch() / knl_force_dispatch() (request code in a7).
 *	  - any other exception : fatal, reported by knl_exc_handler().
 *
 *	Task switching is a stack-pointer swap: each task's saved context
 *	frame lives on its own system stack; 'sp' at the base of that
 *	frame is stored in TCB.tskctxb.ssp.
 */

#define	_in_asm_source_
#include <config.h>
#include <sys/sysdef.h>
#include "offset.h"

	.text
	.balign 4
	.global	Csym(knl_trap_entry)
	.type	Csym(knl_trap_entry), @function

	.extern	Csym(knl_ctxtsk)
	.extern	Csym(knl_schedtsk)
	.extern	Csym(knl_dispatch_disabled)
	.extern	Csym(knl_taskindp)
	.extern	Csym(knl_timer_handler)
	.extern	Csym(knl_plic_dispatch)
	.extern	Csym(knl_exc_handler)

/* ------------------------------------------------------------------------ */
Csym(knl_trap_entry):
	addi	sp, sp, -CTX_SIZE
	/* Save integer context (all GPRs except x0/zero and x2/sp) */
	sw	ra,  CTX_ra(sp)
	sw	t0,  CTX_t0(sp)
	sw	t1,  CTX_t1(sp)
	sw	t2,  CTX_t2(sp)
	sw	s0,  CTX_s0(sp)
	sw	s1,  CTX_s1(sp)
	sw	a0,  CTX_a0(sp)
	sw	a1,  CTX_a1(sp)
	sw	a2,  CTX_a2(sp)
	sw	a3,  CTX_a3(sp)
	sw	a4,  CTX_a4(sp)
	sw	a5,  CTX_a5(sp)
	sw	a6,  CTX_a6(sp)
	sw	a7,  CTX_a7(sp)
	sw	s2,  CTX_s2(sp)
	sw	s3,  CTX_s3(sp)
	sw	s4,  CTX_s4(sp)
	sw	s5,  CTX_s5(sp)
	sw	s6,  CTX_s6(sp)
	sw	s7,  CTX_s7(sp)
	sw	s8,  CTX_s8(sp)
	sw	s9,  CTX_s9(sp)
	sw	s10, CTX_s10(sp)
	sw	s11, CTX_s11(sp)
	sw	t3,  CTX_t3(sp)
	sw	t4,  CTX_t4(sp)
	sw	t5,  CTX_t5(sp)
	sw	t6,  CTX_t6(sp)
	csrr	t0, mepc
	sw	t0, CTX_mepc(sp)
	csrr	t0, mstatus
	sw	t0, CTX_mstatus(sp)

	csrr	t0, mcause
	bltz	t0, trap_interrupt		/* MSB set => interrupt */

	/* ---- exception path ---- */
	li	t1, MCAUSE_EXC_ECALL_M
	beq	t0, t1, trap_ecall

	/* fatal exception : report and (usually) never return */
	mv	a0, t0				/* mcause */
	csrr	a1, mepc			/* faulting PC */
	mv	a2, sp				/* frame pointer */
	call	Csym(knl_exc_handler)
	j	trap_return

/* ------------------------------------------------------------------------
 * Environment-call (dispatch request) handling
 */
trap_ecall:
	/* advance mepc past the 'ecall' so the task resumes after it */
	lw	t0, CTX_mepc(sp)
	addi	t0, t0, 4
	sw	t0, CTX_mepc(sp)

	lw	t0, CTX_a7(sp)			/* request code */
	li	t1, SVC_DISPATCH
	beq	t0, t1, Csym(knl_dispatch_entry)
	li	t1, SVC_FORCE_DISPATCH
	beq	t0, t1, Csym(knl_dispatch_to_schedtsk)
	j	trap_return			/* unknown ecall : ignore */

/* ------------------------------------------------------------------------
 * Normal dispatch : save current context, then schedule.
 */
	.global	Csym(knl_dispatch_entry)
	.type	Csym(knl_dispatch_entry), @function
Csym(knl_dispatch_entry):
	la	t0, Csym(knl_dispatch_disabled)
	li	t1, 1
	sw	t1, 0(t0)			/* dispatch disable */

	la	t0, Csym(knl_ctxtsk)
	lw	t1, 0(t0)
	beqz	t1, scheduler			/* ctxtsk == NULL : nothing to save */
	sw	sp, TCB_tskctxb+CTXB_ssp(t1)	/* save sp into ctxtsk->ssp */
	sw	zero, 0(t0)			/* ctxtsk = NULL */
	j	scheduler

/* ------------------------------------------------------------------------
 * Forced dispatch : abandon current context, use the temporary stack.
 */
	.global	Csym(knl_dispatch_to_schedtsk)
	.type	Csym(knl_dispatch_to_schedtsk), @function
Csym(knl_dispatch_to_schedtsk):
	la	t0, Csym(knl_dispatch_disabled)
	li	t1, 1
	sw	t1, 0(t0)			/* dispatch disable */
	la	t0, Csym(knl_ctxtsk)
	sw	zero, 0(t0)			/* ctxtsk = NULL */
	la	sp, __tmp_stack_start		/* discard current context */
	j	scheduler

/* ------------------------------------------------------------------------
 * Scheduler : pick knl_schedtsk, or idle until one becomes ready.
 */
scheduler:
	csrci	mstatus, MSTATUS_MIE		/* disable interrupts */
	la	t0, Csym(knl_schedtsk)
	lw	t1, 0(t0)
	beqz	t1, sched_idle

	la	t0, Csym(knl_ctxtsk)
	sw	t1, 0(t0)			/* ctxtsk = schedtsk */
	lw	sp, TCB_tskctxb+CTXB_ssp(t1)	/* sp = schedtsk->ssp */

	la	t0, Csym(knl_dispatch_disabled)
	sw	zero, 0(t0)			/* dispatch enable */
	j	trap_return

sched_idle:
	csrsi	mstatus, MSTATUS_MIE		/* enable interrupts and wait */
	wfi
	j	scheduler

/* ------------------------------------------------------------------------
 * Interrupt handling
 */
trap_interrupt:
	/* enter task-independent part : knl_taskindp++ */
	la	t1, Csym(knl_taskindp)
	lw	t2, 0(t1)
	addi	t2, t2, 1
	sw	t2, 0(t1)

	andi	t0, t0, 0xff			/* exception code (low bits) */
	li	t1, MCAUSE_INT_MTIMER
	beq	t0, t1, int_timer
	li	t1, MCAUSE_INT_MEXT
	beq	t0, t1, int_ext
	j	int_epilogue			/* unknown : ignore */

int_timer:
	call	Csym(knl_timer_handler)
	j	int_epilogue

int_ext:
	call	Csym(knl_plic_dispatch)
	j	int_epilogue

int_epilogue:
	/* leave task-independent part : knl_taskindp-- */
	la	t1, Csym(knl_taskindp)
	lw	t2, 0(t1)
	addi	t2, t2, -1
	sw	t2, 0(t1)
	bnez	t2, trap_return			/* still nested */

	la	t1, Csym(knl_dispatch_disabled)
	lw	t2, 0(t1)
	bnez	t2, trap_return			/* dispatch disabled */

	la	t1, Csym(knl_ctxtsk)
	lw	t2, 0(t1)			/* ctxtsk  */
	la	t3, Csym(knl_schedtsk)
	lw	t4, 0(t3)			/* schedtsk */
	beq	t2, t4, trap_return		/* no switch needed */

	/* dispatch required */
	la	t1, Csym(knl_dispatch_disabled)
	li	t3, 1
	sw	t3, 0(t1)			/* dispatch disable */
	beqz	t2, scheduler			/* ctxtsk NULL (idle) : just pick */
	sw	sp, TCB_tskctxb+CTXB_ssp(t2)	/* save interrupted context */
	la	t1, Csym(knl_ctxtsk)
	sw	zero, 0(t1)			/* ctxtsk = NULL */
	j	scheduler

/* ------------------------------------------------------------------------
 * Restore context and return from trap.
 */
trap_return:
	lw	t0, CTX_mepc(sp)
	csrw	mepc, t0
	lw	t0, CTX_mstatus(sp)
	csrw	mstatus, t0
	lw	ra,  CTX_ra(sp)
	lw	t1,  CTX_t1(sp)
	lw	t2,  CTX_t2(sp)
	lw	s0,  CTX_s0(sp)
	lw	s1,  CTX_s1(sp)
	lw	a0,  CTX_a0(sp)
	lw	a1,  CTX_a1(sp)
	lw	a2,  CTX_a2(sp)
	lw	a3,  CTX_a3(sp)
	lw	a4,  CTX_a4(sp)
	lw	a5,  CTX_a5(sp)
	lw	a6,  CTX_a6(sp)
	lw	a7,  CTX_a7(sp)
	lw	s2,  CTX_s2(sp)
	lw	s3,  CTX_s3(sp)
	lw	s4,  CTX_s4(sp)
	lw	s5,  CTX_s5(sp)
	lw	s6,  CTX_s6(sp)
	lw	s7,  CTX_s7(sp)
	lw	s8,  CTX_s8(sp)
	lw	s9,  CTX_s9(sp)
	lw	s10, CTX_s10(sp)
	lw	s11, CTX_s11(sp)
	lw	t3,  CTX_t3(sp)
	lw	t4,  CTX_t4(sp)
	lw	t5,  CTX_t5(sp)
	lw	t6,  CTX_t6(sp)
	lw	t0,  CTX_t0(sp)			/* scratch : restore last */
	addi	sp, sp, CTX_SIZE
	mret

#endif	/* CPU_CORE_RV32 */
