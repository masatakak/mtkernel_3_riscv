/*
 *----------------------------------------------------------------------
 *    micro T-Kernel 3.00.07
 *
 *    Copyright (C) 2006-2024 by Ken Sakamura.
 *    This software is distributed under the T-License 2.2.
 *----------------------------------------------------------------------
 */

/*
 *	cpudef.h
 *	CPU dependent definition (RV32I core)
 */

#ifndef __TK_CPUDEF_DEPEND_CORE_H__
#define __TK_CPUDEF_DEPEND_CORE_H__

/*
 * Supported co-processors: none on RV32I base ISA
 */
#define TA_COPS		0

/*
 * General-purpose registers saved in context frame:
 *   x1(ra), x3(gp)..x31(t6) — 30 registers (x0=zero, x2=sp excluded)
 * r[0]=x1, r[1]=x3, r[2]=x4, ..., r[29]=x31
 */
typedef struct t_regs {
	VW	r[30];		/* x1, x3-x31 */
} T_REGS;

typedef struct t_eit {
	void	*pc;		/* mepc: exception/trap return address */
	UW	mstatus;	/* mstatus at trap entry */
	UW	taskmode;	/* task mode */
} T_EIT;

typedef struct t_cregs {
	void	*ssp;		/* System (task) stack pointer */
} T_CREGS;

#endif /* __TK_CPUDEF_DEPEND_CORE_H__ */
