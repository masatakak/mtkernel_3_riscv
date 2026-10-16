/*
 *----------------------------------------------------------------------
 *    micro T-Kernel 3.00.07
 *
 *    Copyright (C) 2006-2024 by Ken Sakamura.
 *    This software is distributed under the T-License 2.2.
 *----------------------------------------------------------------------
 */

/*
 *	sys_timer.h (SWC1 / SWC1)
 *	Hardware timer using SWC1 Free Run Counter (FRC)
 *
 *	Register map (I/O base 0xC000_0000):
 *	  0xC000_F800  FRC counter low  32-bit (R/W)
 *	  0xC000_F804  FRC counter high 32-bit (R/W)
 *	  0xC000_F808  FRC compare  low  32-bit (R/W)
 *	  0xC000_F80C  FRC compare  high 32-bit (R/W)
 *	  0xC000_F810  FRC control  [0]=enable [1]=reset(WO) [2]=int(r)/clear(w0)
 *
 *	Interrupt fires when FRC >= compare value → machine timer interrupt.
 *	To advance the period: write new compare = old_compare + TIMER_TICKS.
 *	To clear interrupt: write CTL with bit[2]=0 (keep bit[0]=1 for enable).
 */

#ifndef _SYSDEPEND_TARGET_SYSTIMER_
#define _SYSDEPEND_TARGET_SYSTIMER_

#include <sys/sysdef.h>

/* Ticks per TIMER_PERIOD milliseconds at TMCLK_KHz */
#define TIMER_TICKS	((UW)(TMCLK_KHz) * (UW)(TIMER_PERIOD))

/*
 * Read 64-bit FRC counter safely.
 * Re-read if high word changes between reads (carry during read).
 */
Inline void knl_read_frc(UW *lo, UW *hi)
{
	UW	h1, h2;
	do {
		h1  = in_w(SWC1_FRC_HI);
		*lo = in_w(SWC1_FRC_LO);
		h2  = in_w(SWC1_FRC_HI);
	} while (h1 != h2);
	*hi = h1;
}

/*
 * Write 64-bit compare register atomically.
 * Write 0xFFFFFFFF to high word first to suppress any spurious interrupt
 * that would occur if low word wraps before high word is updated.
 */
Inline void knl_write_frc_compare(UW lo, UW hi)
{
	out_w(SWC1_FRC_CMP_HI, 0xFFFFFFFFUL);
	out_w(SWC1_FRC_CMP_LO, lo);
	out_w(SWC1_FRC_CMP_HI, hi);
}

/*
 * Start hardware timer.
 * Enable FRC, set compare = current_counter + TIMER_TICKS, enable MTIE.
 */
Inline void knl_start_hw_timer(void)
{
	UW	lo, hi, next_lo;

	/* Reset counter and enable FRC; clear any stale interrupt status */
	out_w(SWC1_FRC_CTL, SWC1_FRC_CTL_EN | SWC1_FRC_CTL_RST);
	out_w(SWC1_FRC_CTL, SWC1_FRC_CTL_EN);	/* RST=0, INT bit=0 (clear) */

	knl_read_frc(&lo, &hi);
	next_lo = lo + TIMER_TICKS;
	if (next_lo < lo) hi++;			/* carry */
	knl_write_frc_compare(next_lo, hi);

	/* Enable machine timer interrupt (bit7, too large for csrsi) */
	{ UW _v = MIE_MTIE; Asm("csrs mie, %0" :: "r"(_v)); }
}

/*
 * Clear timer interrupt and re-arm for the next period.
 * Called at the start of knl_timer_handler().
 */
Inline void knl_clear_hw_timer_interrupt(void)
{
	UW	lo, hi, next_lo;

	/* Advance compare by one period */
	lo = in_w(SWC1_FRC_CMP_LO);
	hi = in_w(SWC1_FRC_CMP_HI);
	next_lo = lo + TIMER_TICKS;
	if (next_lo < lo) hi++;
	knl_write_frc_compare(next_lo, hi);

	/* Clear interrupt status: keep enable (bit0=1), clear int bit (bit2=0) */
	out_w(SWC1_FRC_CTL, SWC1_FRC_CTL_EN);
}

/* No additional end-of-interrupt action needed */
Inline void knl_end_of_hw_timer_interrupt(void)
{
}

/*
 * Stop hardware timer.
 */
Inline void knl_terminate_hw_timer(void)
{
	/* Disable machine timer interrupt */
	{ UW _v = MIE_MTIE; Asm("csrc mie, %0" :: "r"(_v)); }
	/* Set compare to maximum to prevent any further fires */
	knl_write_frc_compare(0xFFFFFFFFUL, 0xFFFFFFFFUL);
	/* Disable FRC */
	out_w(SWC1_FRC_CTL, 0);
}

/*
 * Get nanoseconds elapsed since the last tick.
 * elapsed = FRC_lo - (compare_lo - TIMER_TICKS)
 */
Inline UW knl_get_hw_timer_nsec(void)
{
	UW	frc_lo = in_w(SWC1_FRC_LO);
	UW	cmp_lo = in_w(SWC1_FRC_CMP_LO);
	UW	elapsed = frc_lo - (cmp_lo - TIMER_TICKS);

	/* ns_per_tick = 1e9 / (TMCLK_KHz * 1000) = 1000000 / TMCLK_KHz */
	return elapsed * (1000000UL / TMCLK_KHz);
}

#endif /* _SYSDEPEND_TARGET_SYSTIMER_ */
