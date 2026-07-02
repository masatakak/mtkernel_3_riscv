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
 *	cpu_cntl.c (RV32)
 *	CPU-Dependent Control
 */
#include "kernel.h"
#include "../../../sysdepend.h"

#include "cpu_task.h"
#include "offset.h"

#include <stddef.h>

/* Verify that the hand-maintained assembler offsets match the C structures */
_Static_assert( TCB_tskctxb == offsetof(TCB, tskctxb), "TCB_tskctxb offset mismatch" );
_Static_assert( CTXB_ssp    == offsetof(CTXB, ssp),    "CTXB_ssp offset mismatch" );
_Static_assert( CTX_SIZE    == sizeof(SStackFrame),    "CTX_SIZE mismatch" );
_Static_assert( CTX_mepc    == offsetof(SStackFrame, mepc),    "CTX_mepc mismatch" );
_Static_assert( CTX_mstatus == offsetof(SStackFrame, mstatus), "CTX_mstatus mismatch" );
_Static_assert( CTX_a0      == offsetof(SStackFrame, a0),      "CTX_a0 mismatch" );
_Static_assert( CTX_s11     == offsetof(SStackFrame, s11),     "CTX_s11 mismatch" );
_Static_assert( CTX_t6      == offsetof(SStackFrame, t6),      "CTX_t6 mismatch" );

/* Temporal stack used when 'dispatch_to_schedtsk' is called */
Noinit(EXPORT UB knl_tmp_stack[TMP_STACK_SIZE]);

/* Task independent status */
EXPORT	W	knl_taskindp = 0;

/* ------------------------------------------------------------------------ */
/*
 * Set task register contents (Used in tk_set_reg())
 */
EXPORT void knl_set_reg( TCB *tcb, CONST T_REGS *regs, CONST T_EIT *eit, CONST T_CREGS *cregs )
{
	SStackFrame	*ssp;

	if ( cregs != NULL ) {
		tcb->tskctxb.ssp = cregs->ssp;
	}

	ssp = tcb->tskctxb.ssp;

	if ( regs != NULL ) {
		ssp->ra = regs->ra;
		ssp->t0 = regs->t0; ssp->t1 = regs->t1; ssp->t2 = regs->t2;
		ssp->s0 = regs->s0; ssp->s1 = regs->s1;
		ssp->a0 = regs->a0; ssp->a1 = regs->a1; ssp->a2 = regs->a2; ssp->a3 = regs->a3;
		ssp->a4 = regs->a4; ssp->a5 = regs->a5; ssp->a6 = regs->a6; ssp->a7 = regs->a7;
		ssp->s2 = regs->s2; ssp->s3 = regs->s3; ssp->s4 = regs->s4; ssp->s5 = regs->s5;
		ssp->s6 = regs->s6; ssp->s7 = regs->s7; ssp->s8 = regs->s8; ssp->s9 = regs->s9;
		ssp->s10 = regs->s10; ssp->s11 = regs->s11;
		ssp->t3 = regs->t3; ssp->t4 = regs->t4; ssp->t5 = regs->t5; ssp->t6 = regs->t6;
	}

	if ( eit != NULL ) {
		ssp->mepc    = (UW)eit->pc;
		ssp->mstatus = eit->mstatus;
	}
}

/* ------------------------------------------------------------------------ */
/*
 * Get task register contents (Used in tk_get_reg())
 */
EXPORT void knl_get_reg( TCB *tcb, T_REGS *regs, T_EIT *eit, T_CREGS *cregs )
{
	SStackFrame	*ssp;

	ssp = tcb->tskctxb.ssp;

	if ( regs != NULL ) {
		regs->ra = ssp->ra;
		regs->t0 = ssp->t0; regs->t1 = ssp->t1; regs->t2 = ssp->t2;
		regs->s0 = ssp->s0; regs->s1 = ssp->s1;
		regs->a0 = ssp->a0; regs->a1 = ssp->a1; regs->a2 = ssp->a2; regs->a3 = ssp->a3;
		regs->a4 = ssp->a4; regs->a5 = ssp->a5; regs->a6 = ssp->a6; regs->a7 = ssp->a7;
		regs->s2 = ssp->s2; regs->s3 = ssp->s3; regs->s4 = ssp->s4; regs->s5 = ssp->s5;
		regs->s6 = ssp->s6; regs->s7 = ssp->s7; regs->s8 = ssp->s8; regs->s9 = ssp->s9;
		regs->s10 = ssp->s10; regs->s11 = ssp->s11;
		regs->t3 = ssp->t3; regs->t4 = ssp->t4; regs->t5 = ssp->t5; regs->t6 = ssp->t6;
	}

	if ( eit != NULL ) {
		eit->pc       = (void*)ssp->mepc;
		eit->mstatus  = ssp->mstatus;
		eit->taskmode = 0;
	}

	if ( cregs != NULL ) {
		cregs->ssp = tcb->tskctxb.ssp;
	}
}

#endif /* CPU_CORE_RV32 */
