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
 *	interrupt.c  (RV32)
 *	Interrupt control
 */

#include <kernel.h>
#include "../../../sysdepend.h"

/* Interrupt vector table (PLIC source -> handler) */
Noinit(EXPORT FP knl_intvec_tbl[N_INTVEC]);

/* High level programming language interrupt handler table (kept for API compat) */
Noinit(EXPORT FP knl_hll_inthdr_tbl[N_INTVEC]);

/* ----------------------------------------------------------------------- */
/*
 * Set interrupt handler (Used in tk_def_int())
 *	On this port the common trap entry performs the task-independent
 *	bookkeeping for every interrupt, so both TA_HLNG and TA_ASM
 *	handlers are stored and called directly.
 */
EXPORT ER knl_define_inthdr( INT intno, ATR intatr, FP inthdr )
{
	if ( (inthdr != NULL) && ((intatr & TA_HLNG) != 0) ) {
		knl_hll_inthdr_tbl[intno] = inthdr;
	}
	knl_intvec_tbl[intno] = inthdr;

	return E_OK;
}

/* ----------------------------------------------------------------------- */
/*
 * PLIC external interrupt dispatcher (called from the trap entry)
 */
EXPORT void knl_plic_dispatch( void )
{
	UINT	irq;
	FP	hdr;

	irq = in_w(PLIC_MCLAIM);		/* claim the highest-priority pending IRQ */
	if ( irq != 0 ) {
		if ( irq < N_INTVEC ) {
			hdr = knl_intvec_tbl[irq];
			if ( hdr != NULL ) {
				(*hdr)();
			}
		}
		out_w(PLIC_MCLAIM, irq);	/* signal completion */
	}
}

/* ----------------------------------------------------------------------- */
/*
 * Return from interrupt handler (used by tk_ret_int() / TA_ASM handlers)
 *	Dispatch on return is handled uniformly by the trap entry epilogue,
 *	so there is nothing to do here.
 */
EXPORT void knl_return_inthdr( void )
{
}

/* ------------------------------------------------------------------------ */
/*
 * Interrupt initialize
 */
EXPORT ER knl_init_interrupt( void )
{
	INT	i;

	/* Initialization of interrupt handler tables */
	for ( i = 0; i < N_INTVEC; i++ ) {
		knl_intvec_tbl[i]    = (FP)NULL;
		knl_hll_inthdr_tbl[i] = (FP)NULL;
	}

	/* PLIC initialization : disable and de-prioritize every source */
	for ( i = 1; i < N_INTVEC; i++ ) {
		out_w(PLIC_PRIORITY(i), 0);
	}
	for ( i = 0; i < N_INTVEC; i += 32 ) {
		out_w(PLIC_MENABLE(i), 0);
	}
	out_w(PLIC_MTHRESHOLD, 0);		/* accept all priorities > 0 */

	/* Ensure the trap vector is installed (direct mode) */
	Asm("csrw mtvec, %0" :: "r"((UW)knl_trap_entry));

	/* Enable machine external interrupts (individual sources still masked) */
	Asm("csrs mie, %0" :: "r"((UW)MIE_MEIE));

	return E_OK;
}

#endif /* CPU_CORE_RV32 */
