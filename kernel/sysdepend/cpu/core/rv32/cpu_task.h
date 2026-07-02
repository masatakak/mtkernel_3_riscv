/*
 *----------------------------------------------------------------------
 *    micro T-Kernel 3.00
 *
 *    Copyright (C) 2006-2023 by Ken Sakamura.
 *    This software is distributed under the T-License 2.2.
 *----------------------------------------------------------------------
 */

/*
 *	cpu_task.h (RV32)
 *	CPU-Dependent Task Start Processing
 */

#ifndef _SYSDEPEND_CPU_CORE_CPUTASK_
#define _SYSDEPEND_CPU_CORE_CPUTASK_

#include "offset.h"

/*
 * System stack configuration at task startup (the trap frame).
 * The field order/offsets must match the CTX_* macros in offset.h
 * and the save/restore sequence in dispatch.S.
 */
typedef struct {
	UW	mepc;		/* return PC             (CTX_mepc)    */
	UW	mstatus;	/* machine status        (CTX_mstatus) */
	UW	ra;		/* x1                    (CTX_ra)      */
	UW	t0, t1, t2;	/* x5-x7                 (CTX_t0..)    */
	UW	s0, s1;		/* x8-x9                 (CTX_s0..)    */
	UW	a0, a1, a2, a3;	/* x10-x13               (CTX_a0..)    */
	UW	a4, a5, a6, a7;	/* x14-x17               (CTX_a4..)    */
	UW	s2, s3, s4, s5;	/* x18-x21               (CTX_s2..)    */
	UW	s6, s7, s8, s9;	/* x22-x25                             */
	UW	s10, s11;	/* x26-x27               (..CTX_s11)   */
	UW	t3, t4, t5, t6;	/* x28-x31               (CTX_t3..t6)  */
	UW	pad[2];		/* alignment to CTX_SIZE               */
} SStackFrame;

/*
 * Size of system stack area destroyed by 'make_dormant()'
 * (i.e. the area written by 'knl_setup_context()').
 */
#define DORMANT_STACK_SIZE	( sizeof(SStackFrame) + 0x10 )

/*
 * Create stack frame for task startup
 *	Call from 'make_dormant()'
 */
Inline void knl_setup_context( TCB *tcb )
{
	SStackFrame	*ssp;
	UW		*p;
	INT		i;

	ssp = (SStackFrame*)tcb->isstack;
	ssp--;

	/* Clear the whole frame */
	p = (UW*)ssp;
	for ( i = 0; i < (INT)(sizeof(SStackFrame) / sizeof(UW)); ++i ) {
		p[i] = 0;
	}

	/* CPU context initialization */
	ssp->mepc    = (UW)tcb->task;			/* Task startup address */
	ssp->mstatus = MSTATUS_MPP_M | MSTATUS_MPIE;	/* return to M-mode, IRQ enabled after mret */

	tcb->tskctxb.ssp = ssp;				/* System stack */
}

/*
 * Set task startup code
 *	Called by 'tk_sta_tsk()' processing.
 */
Inline void knl_setup_stacd( TCB *tcb, INT stacd )
{
	SStackFrame	*ssp = tcb->tskctxb.ssp;

	ssp->a0 = (UW)stacd;			/* 1st argument : start code   */
	ssp->a1 = (UW)tcb->exinf;		/* 2nd argument : extended info */
}

/*
 * Delete task contexts
 */
Inline void knl_cleanup_context( TCB *tcb )
{
	/* Nothing to do (no FPU/coprocessor state on this port). */
	(void)tcb;
}

#endif /* _SYSDEPEND_CPU_CORE_CPUTASK_ */
