/*
 *----------------------------------------------------------------------
 *    micro T-Kernel 3.00.07
 *
 *    Copyright (C) 2006-2024 by Ken Sakamura.
 *    This software is distributed under the T-License 2.2.
 *----------------------------------------------------------------------
 */

/*
 *	sys_timer.h (RV32I)
 *	Hardware timer (CLINT mtime/mtimecmp) control
 *
 *	CLINT timer fires when mtime >= mtimecmp.
 *	mtime counts at TMCLK Hz (10MHz on QEMU virt).
 *	Period in ticks = TMCLK_KHz * TIMER_PERIOD.
 */

#ifndef _SYSDEPEND_CPU_CORE_SYSTIMER_
#define _SYSDEPEND_CPU_CORE_SYSTIMER_

#include <sys/sysdef.h>

/* ticks per TIMER_PERIOD milliseconds */
#define TIMER_TICKS	((UW)(TMCLK_KHz) * (UW)(TIMER_PERIOD))

/*
 * Read 64-bit mtime safely (handle carry between lo/hi reads)
 */
Inline void knl_read_mtime(UW *lo, UW *hi)
{
	UW	h1, h2;
	do {
		h1 = in_w(CLINT_MTIME + 4);
		*lo = in_w(CLINT_MTIME);
		h2 = in_w(CLINT_MTIME + 4);
	} while (h1 != h2);
	*hi = h1;
}

/*
 * Write mtimecmp atomically (write 0xFFFFFFFF to hi first to avoid
 * a spurious interrupt if lo wraps before hi is updated).
 */
Inline void knl_write_mtimecmp(UW lo, UW hi)
{
	out_w(CLINT_MTIMECMP + 4, 0xFFFFFFFFUL);
	out_w(CLINT_MTIMECMP, lo);
	out_w(CLINT_MTIMECMP + 4, hi);
}

/*
 * Start hardware timer
 *   Set mtimecmp = mtime + TIMER_TICKS and enable MTIE.
 */
Inline void knl_start_hw_timer(void)
{
	UW	lo, hi, next_lo;

	knl_read_mtime(&lo, &hi);
	next_lo = lo + TIMER_TICKS;
	if (next_lo < lo) hi++;		/* carry */
	knl_write_mtimecmp(next_lo, hi);

	/* Enable machine timer interrupt (bit7 too large for csrsi imm5) */
	{ UW _v = MIE_MTIE; Asm("csrs mie, %0" :: "r"(_v)); }
}

/*
 * Clear timer interrupt (advance mtimecmp by one period)
 *   Called first thing in knl_timer_handler().
 */
Inline void knl_clear_hw_timer_interrupt(void)
{
	UW	lo, hi, next_lo;

	lo = in_w(CLINT_MTIMECMP);
	hi = in_w(CLINT_MTIMECMP + 4);
	next_lo = lo + TIMER_TICKS;
	if (next_lo < lo) hi++;
	knl_write_mtimecmp(next_lo, hi);
}

/*
 * End of timer interrupt processing — no-op for CLINT
 *   (timer is re-armed in knl_clear_hw_timer_interrupt)
 */
Inline void knl_end_of_hw_timer_interrupt(void)
{
}

/*
 * Stop hardware timer
 */
Inline void knl_terminate_hw_timer(void)
{
	/* Disable machine timer interrupt (bit7 too large for csrci imm5) */
	{ UW _v = MIE_MTIE; Asm("csrc mie, %0" :: "r"(_v)); }
	/* Set mtimecmp to max to prevent any more firings */
	knl_write_mtimecmp(0xFFFFFFFFUL, 0xFFFFFFFFUL);
}

/*
 * Get time elapsed since last tick (nanoseconds)
 *   elapsed = mtime - (mtimecmp - TIMER_TICKS)
 *   nanoseconds = elapsed * (1000000 / TMCLK_KHz)
 */
Inline UW knl_get_hw_timer_nsec(void)
{
	UW	mtime_lo    = in_w(CLINT_MTIME);
	UW	mtimecmp_lo = in_w(CLINT_MTIMECMP);
	UW	elapsed     = mtime_lo - (mtimecmp_lo - TIMER_TICKS);

	/* ns_per_tick = 1e9 / (TMCLK_KHz * 1000) = 1000000 / TMCLK_KHz */
	return elapsed * (1000000UL / TMCLK_KHz);
}

#endif /* _SYSDEPEND_CPU_CORE_SYSTIMER_ */
