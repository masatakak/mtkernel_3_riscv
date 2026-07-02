/*
 *----------------------------------------------------------------------
 *    micro T-Kernel 3.00
 *
 *    Copyright (C) 2006-2023 by Ken Sakamura.
 *    This software is distributed under the T-License 2.2.
 *----------------------------------------------------------------------
 */


/*
 *	cpudef.h
 *
 *	CPU dependent definition  (RV32 core depended)
 */

#ifndef __TK_CPUDEF_CORE_H__
#define __TK_CPUDEF_CORE_H__

/*
 * Using FPU (depend on CPU)
 *   No FPU support on this port.
 */
#define	TA_COPS		0
#define TA_FPU		TA_COP0		/* dummy. An error occurs when checking API calls. */

/*
 * General purpose register		tk_get_reg tk_set_reg
 *	Saved caller-/callee-saved registers, in the order they appear
 *	in 'SStackFrame' after 'mepc'/'mstatus'.
 */
typedef struct t_regs {
	VW	ra;			/* x1  return address */
	VW	t0, t1, t2;		/* x5-x7   temporaries */
	VW	s0, s1;			/* x8-x9   saved */
	VW	a0, a1, a2, a3;		/* x10-x13 arguments */
	VW	a4, a5, a6, a7;		/* x14-x17 arguments */
	VW	s2, s3, s4, s5, s6;	/* x18-x22 saved */
	VW	s7, s8, s9, s10, s11;	/* x23-x27 saved */
	VW	t3, t4, t5, t6;		/* x28-x31 temporaries */
} T_REGS;

/*
 * Exception-related register		tk_get_reg tk_set_reg
 */
typedef struct t_eit {
	void	*pc;		/* Program counter (mepc) */
	UW	mstatus;	/* Machine status register */
	UW	taskmode;	/* Task mode flag */
} T_EIT;

/*
 * Control register			tk_get_reg tk_set_reg
 */
typedef struct t_cregs {
	void	*ssp;		/* System stack pointer */
} T_CREGS;

#endif /* __TK_CPUDEF_CORE_H__ */
