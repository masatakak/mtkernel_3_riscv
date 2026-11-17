/*
 *----------------------------------------------------------------------
 *    micro T-Kernel 3.00.07
 *
 *    Copyright (C) 2006-2024 by Ken Sakamura.
 *    This software is distributed under the T-License 2.2.
 *----------------------------------------------------------------------
 */

#include <sys/machine.h>
#ifdef CPU_CORE_RV32I

/*
 *	interrupt.c (RV32I)
 *	Interrupt control
 *
 *	Timer ISR and external interrupt dispatch.
 *	Assembly wrappers in reset_hdl.S call these C functions.
 */

#include "kernel.h"
#include "../../../sysdepend.h"

/* -------------------------------------------------------------------- */
/*
 * HLL interrupt handler table (per PLIC IRQ)
 */
Noinit(LOCAL FP knl_inthdr_tbl[N_INTVEC]);

/*
 * Software interrupt vector table
 *   exchdr_tbl[0..N_SYSVEC-1]:  internal/exception handlers
 *   exchdr_tbl[N_SYSVEC..]:     PLIC external interrupt handlers
 */
#if !USE_STATIC_IVT
EXPORT UW exchdr_tbl[N_SYSVEC + N_INTVEC] __attribute__((section(".data_vector")));
#endif

#if USE_DBGSPT
/* -------------------------------------------------------------------- */
/*
 * Interrupt handler hook (td_hok_int)
 *
 *   void enter( UINT dintno );   before the handler
 *   void leave( UINT dintno );   after the handler
 *
 * dintno is the PLIC IRQ number (as given to tk_def_int) for an external
 * interrupt handler, or INTNO_SYSTIM for the system timer handler.
 * The hooks run in the interrupt handler context: interrupts disabled
 * (MIE=0), task-independent part, on the interrupted task's stack.
 * They must not call any system call.
 */
LOCAL FP knl_hook_int_enterfn = NULL;
LOCAL FP knl_hook_int_leavefn = NULL;

#define HOOK_INT_ENTER(dintno) \
	if ( knl_hook_int_enterfn != NULL ) { \
		((void (*)(UINT))knl_hook_int_enterfn)(dintno); \
	}
#define HOOK_INT_LEAVE(dintno) \
	if ( knl_hook_int_leavefn != NULL ) { \
		((void (*)(UINT))knl_hook_int_leavefn)(dintno); \
	}

/*
 * Set (hint != NULL) or cancel (hint == NULL) the interrupt handler hook
 */
SYSCALL ER td_hok_int( CONST TD_HINT *hint )
{
	BEGIN_DISABLE_INTERRUPT;
	if ( hint == NULL ) {
		knl_hook_int_enterfn = NULL;
		knl_hook_int_leavefn = NULL;
	} else {
		knl_hook_int_enterfn = hint->enter;
		knl_hook_int_leavefn = hint->leave;
	}
	END_DISABLE_INTERRUPT;

	return E_OK;
}
#else
#define HOOK_INT_ENTER(dintno)
#define HOOK_INT_LEAVE(dintno)
#endif /* USE_DBGSPT */

/* -------------------------------------------------------------------- */
/*
 * System timer interrupt handler (C level)
 *   Called from _timer_entry assembly wrapper in reset_hdl.S.
 */
EXPORT void knl_systim_inthdr(void)
{
	//tm_printf((UB *)"[T]");

	ENTER_TASK_INDEPENDENT;

	HOOK_INT_ENTER(INTNO_SYSTIM);
	knl_timer_handler();
	HOOK_INT_LEAVE(INTNO_SYSTIM);

	LEAVE_TASK_INDEPENDENT;
}

/* -------------------------------------------------------------------- */
/*
 * External interrupt handler (C level)
 *   Called from _ext_int_entry assembly wrapper.
 *   Reads PLIC claim, dispatches to registered HLL handler, then completes.
 */
EXPORT void knl_hll_inthdr(void)
{
	UW	irq;
	FP	inthdr;

	ENTER_TASK_INDEPENDENT;

	/* Claim interrupt from PLIC (M-mode, hart 0 = context 0) */
	irq = in_w(PLIC_CLAIM(PLIC_CTX_M));

	tm_printf((UB *)"[E%u]", irq);

	if (irq != 0 && irq < N_INTVEC) {
		inthdr = knl_inthdr_tbl[irq];
		if (inthdr != NULL) {
			HOOK_INT_ENTER(irq);
			(*inthdr)((INT)irq);
			HOOK_INT_LEAVE(irq);
		}
		/* Complete the interrupt */
		out_w(PLIC_CLAIM(PLIC_CTX_M), irq);
	}

	LEAVE_TASK_INDEPENDENT;
}

/* -------------------------------------------------------------------- */
/*
 * Default exception handler stub (called for unhandled traps)
 */
EXPORT void Default_Handler(void)
{
	uint32_t mstatus, mcause, mepc, mtval;

	__asm__ volatile("csrr %0, mstatus" : "=r"(mstatus));
	__asm__ volatile("csrr %0, mcause" : "=r"(mcause));
	__asm__ volatile("csrr %0, mepc" : "=r"(mepc));
	__asm__ volatile("csrr %0, mtval" : "=r"(mtval));

	tm_printf("*** Unhandled exception! ***\n");
	tm_printf("mstatus: %08x\n", mstatus);
	tm_printf("mcause : %08x\n", mcause);
	tm_printf("mepc   : %08x\n", mepc);
	tm_printf("mtval  : %08x\n", mtval);

	while (1);
}

/* -------------------------------------------------------------------- */
/*
 * Register interrupt handler (tk_def_int)
 */
EXPORT ER knl_define_inthdr( INT intno, ATR intatr, FP inthdr )
{
	if (intno < 0 || intno >= N_INTVEC) {
		return E_PAR;
	}

	if (inthdr != NULL) {
		if ((intatr & TA_HLNG) != 0) {
			knl_inthdr_tbl[intno] = inthdr;
			inthdr = knl_hll_inthdr;
		}
	} else {
		inthdr = Default_Handler;
	}

	/* Store in software vector table */
#if !USE_STATIC_IVT
	exchdr_tbl[N_SYSVEC + intno] = (UW)inthdr;
#endif

	/* Enable interrupt in PLIC */
	{
		UW	reg = in_w(PLIC_ENABLE(PLIC_CTX_M) + (intno / 32) * 4);
		reg |= (1U << (intno % 32));
		out_w(PLIC_ENABLE(PLIC_CTX_M) + (intno / 32) * 4, reg);
	}

	return E_OK;
}

/* -------------------------------------------------------------------- */
/*
 * Return from interrupt handler (tk_ret_int) — no-op on RV32I
 */
EXPORT void knl_return_inthdr(void)
{
}

/* -------------------------------------------------------------------- */
/*
 * Initialize interrupt controller
 */
EXPORT ER knl_init_interrupt(void)
{
	INT	i;

	/* Clear HLL handler table */
	for (i = 0; i < N_INTVEC; i++) {
		knl_inthdr_tbl[i] = NULL;
	}

	/* Disable all PLIC interrupts; set priority 0 (disable) for all */
	/* (PLIC state is irrelevant for minimum config — no external ints) */

#ifndef IOTE_SWC1
	/* QEMU/CLINT: Enable machine software interrupt (dispatch via MSIP) */
	Asm("csrsi mie, 8");			/* MIE_MSIE = 1<<3 = 8 */
#endif
	/* SWC1: No MSIP/CLINT; dispatch uses ecall (synchronous exception). */

	/* Enable machine external interrupt (bit11 too large for csrsi imm5) */
	{ UW _v = MIE_MEIE; Asm("csrs mie, %0" :: "r"(_v)); }

	return E_OK;
}

#endif /* CPU_CORE_RV32I */
