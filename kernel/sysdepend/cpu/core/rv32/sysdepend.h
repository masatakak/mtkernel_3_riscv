/*
 *----------------------------------------------------------------------
 *    micro T-Kernel 3.00
 *
 *    Copyright (C) 2006-2023 by Ken Sakamura.
 *    This software is distributed under the T-License 2.2.
 *----------------------------------------------------------------------
 */

/*
 *	sysdepend.h (RV32)
 *	System-Dependent local defined
 */

#ifndef _SYSDEPEND_CPU_CORE_SYSDEPEND_
#define _SYSDEPEND_CPU_CORE_SYSDEPEND_

/*
 *    Reset Handler (reset_hdl.S)
 */
IMPORT void Reset_Handler(void);		/* Reset Handler */

/*
 *    Trap entry (dispatch.S)
 */
IMPORT void knl_trap_entry(void);		/* Common trap vector (mtvec) */

/*
 * Dispatcher (dispatch.S)
 *	These labels are reached from the trap entry on an 'ecall'
 *	dispatch request; they are declared for reference/completeness.
 */
IMPORT void knl_dispatch_entry(void);		/* dispatch entry */
IMPORT void knl_dispatch_to_schedtsk(void);	/* force dispatch */

/*
 * Exception Handler (exc_hdl.c)
 */
IMPORT void knl_exc_handler(UW mcause, UW mepc, void *sp);	/* Fatal exception handler */

/*
 * Interrupt Control (interrupt.c)
 */
IMPORT FP knl_intvec_tbl[N_INTVEC];		/* Interrupt vector table */
IMPORT FP knl_hll_inthdr_tbl[N_INTVEC];		/* High level language interrupt handler table */
IMPORT void knl_plic_dispatch(void);		/* PLIC external interrupt dispatcher */
IMPORT void knl_return_inthdr(void);		/* Return from (TA_ASM) interrupt handler */

/*
 * Task context block
 */
typedef struct {
	void	*ssp;		/* System stack pointer (saved trap frame) */
} CTXB;


#endif /* _SYSDEPEND_CPU_CORE_SYSDEPEND_ */
