/*
 *----------------------------------------------------------------------
 *    micro T-Kernel 3.00.07
 *
 *    Copyright (C) 2006-2024 by Ken Sakamura.
 *    This software is distributed under the T-License 2.2.
 *----------------------------------------------------------------------
 */

/*
 *	cpu_task.h (RV32I)
 *	CPU-dependent task context setup
 *
 *	Context frame layout (from bottom of stack, 128 bytes):
 *	  sp+0:   mepc    (trap return PC → task entry)
 *	  sp+4:   x1  (ra)
 *	  sp+8:   x3  (gp)
 *	  sp+12:  x4  (tp)
 *	  sp+16:  x5  (t0)
 *	  sp+20:  x6  (t1)
 *	  sp+24:  x7  (t2)
 *	  sp+28:  x8  (s0)
 *	  sp+32:  x9  (s1)
 *	  sp+36:  x10 (a0) ← stacd
 *	  sp+40:  x11 (a1) ← exinf
 *	  sp+44:  x12..x31 (19 more words)
 *	  sp+124: padding (16-byte alignment)
 *	  x2(sp) saved separately in TCB.tskctxb.ssp
 */

#ifndef _SYSDEPEND_CPU_CORE_CPUTASK_
#define _SYSDEPEND_CPU_CORE_CPUTASK_

/* Indices into the SStackFrame.frame[] array */
#define FRAME_mepc	0	/* mepc */
#define FRAME_x1	1	/* ra */
#define FRAME_a0	9	/* x10: stacd argument */
#define FRAME_a1	10	/* x11: exinf argument */

/*
 * Initial task context frame (128 bytes = 32 words)
 */
typedef struct {
	UW	frame[32];
} SStackFrame;

#define DORMANT_STACK_SIZE	( sizeof(UW) * 2 )	/* mepc + x1 minimum */

/*
 * Set up initial context for a new (dormant) task.
 * Called from make_dormant().
 */
Inline void knl_setup_context( TCB *tcb )
{
	SStackFrame	*ssp;

	ssp = (SStackFrame *)tcb->isstack - 1;

	/* Zero the frame without memset dependency */
	{ UW _i; for (_i = 0; _i < sizeof(*ssp)/sizeof(UW); _i++) ssp->frame[_i] = 0; }
	ssp->frame[FRAME_mepc] = (UW)((UB *)tcb->task);

	tcb->tskctxb.ssp = ssp;
}

/*
 * Set stacd/exinf into the already-allocated context frame.
 * Called by tk_sta_tsk() after knl_setup_context().
 */
Inline void knl_setup_stacd( TCB *tcb, INT stacd )
{
	SStackFrame	*ssp = (SStackFrame *)tcb->tskctxb.ssp;

	ssp->frame[FRAME_a0] = (UW)stacd;
	ssp->frame[FRAME_a1] = (UW)tcb->exinf;
}

/*
 * Clean up context on task termination.  No FPU on RV32I — nothing to do.
 */
Inline void knl_cleanup_context( TCB *tcb )
{
	(void)tcb;
}

#endif /* _SYSDEPEND_CPU_CORE_CPUTASK_ */
