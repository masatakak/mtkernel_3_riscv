/*
 *----------------------------------------------------------------------
 *    micro T-Kernel 3.00.07
 *
 *    Copyright (C) 2006-2024 by Ken Sakamura.
 *    This software is distributed under the T-License 2.2.
 *----------------------------------------------------------------------
 */

/*
 *	sysdepend.h (RV32I)
 *	CPU-dependent local definitions for kernel
 */

#ifndef _SYSDEPEND_CPU_CORE_SYSDEPEND_
#define _SYSDEPEND_CPU_CORE_SYSDEPEND_

#include <sys/machine.h>
#ifdef CPU_CORE_RV32I

#include <sys/sysdef.h>
#include <tk/typedef.h>

/*
 * Task context block
 *   ssp: system (task) stack pointer, saved on context switch
 */
typedef struct {
	void	*ssp;
} CTXB;

/* Temporary stack for dispatcher (defined in cpu_cntl.c) */
extern UB knl_tmp_stack[];

/* Dispatcher / trap entry points (defined in dispatch.S / reset_hdl.S) */
extern void knl_dispatch_entry(void);

/* Inline: read mstatus CSR */
Inline UW knl_get_mstatus(void)
{
	UW v;
	Asm("csrr %0, mstatus" : "=r"(v));
	return v;
}

/* Inline: read mcause CSR */
Inline UW knl_get_mcause(void)
{
	UW v;
	Asm("csrr %0, mcause" : "=r"(v));
	return v;
}

#endif /* CPU_CORE_RV32I */
#endif /* _SYSDEPEND_CPU_CORE_SYSDEPEND_ */
