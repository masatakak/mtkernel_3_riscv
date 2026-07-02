/*
 *----------------------------------------------------------------------
 *    micro T-Kernel 3.00
 *
 *    Copyright (C) 2006-2023 by Ken Sakamura.
 *    This software is distributed under the T-License 2.2.
 *----------------------------------------------------------------------
 */

/*
 *	sys_timer.h (RV32)
 *	Hardware-Dependent System Timer (CLINT mtime/mtimecmp) Processing
 */

#ifndef _SYSDEPEND_CPU_CORE_SYSTIMER_
#define _SYSDEPEND_CPU_CORE_SYSTIMER_

/* Number of CLINT counts per system-timer period */
#define TIMER_PERIOD_COUNT	( ((UD)TIMER_PERIOD * COUNT_PER_SEC) / 1000LL )

/*
 * CLINT mtime / mtimecmp access (64-bit registers on a 32-bit core)
 */
Inline UD knl_clint_mtime( void )
{
	UW	hi, lo, hi2;
	do {
		hi  = in_w(CLINT_MTIME + 4);
		lo  = in_w(CLINT_MTIME + 0);
		hi2 = in_w(CLINT_MTIME + 4);
	} while ( hi != hi2 );
	return ( (UD)hi << 32 ) | (UD)lo;
}

Inline UD knl_clint_mtimecmp( void )
{
	UW	hi, lo;
	hi = in_w(CLINT_MTIMECMP + 4);
	lo = in_w(CLINT_MTIMECMP + 0);
	return ( (UD)hi << 32 ) | (UD)lo;
}

Inline void knl_clint_set_mtimecmp( UD val )
{
	/* Write high word to "never" first to avoid a spurious interrupt */
	out_w(CLINT_MTIMECMP + 4, 0xFFFFFFFFuL);
	out_w(CLINT_MTIMECMP + 0, (UW)(val & 0xFFFFFFFFuL));
	out_w(CLINT_MTIMECMP + 4, (UW)(val >> 32));
}

/*
 * Timer start processing
 *	Initialize the timer and start the periodical timer interrupt.
 */
Inline void knl_start_hw_timer( void )
{
	UINT	imask;

	DI(imask);
	knl_clint_set_mtimecmp( knl_clint_mtime() + TIMER_PERIOD_COUNT );
	Asm("csrs mie, %0" :: "r"((UW)MIE_MTIE));	/* enable machine timer int */
	EI(imask);
}

/*
 * Clear timer interrupt
 *	Called at the beginning of the timer interrupt handler.
 *	Writing mtimecmp clears the pending machine-timer interrupt.
 */
Inline void knl_clear_hw_timer_interrupt( void )
{
	UD	now, next;

	now  = knl_clint_mtime();
	next = knl_clint_mtimecmp() + TIMER_PERIOD_COUNT;
	if ( next <= now ) {
		next = now + TIMER_PERIOD_COUNT;	/* fell behind : resync */
	}
	knl_clint_set_mtimecmp( next );
}

Inline void knl_end_of_hw_timer_interrupt( void )
{
}

/*
 * Timer stop processing
 */
Inline void knl_terminate_hw_timer( void )
{
	Asm("csrc mie, %0" :: "r"((UW)MIE_MTIE));	/* disable machine timer int */
}

/*
 * Get processing time from the previous timer interrupt to the current (nanosecond)
 */
Inline UW knl_get_hw_timer_nsec( void )
{
	UD	now, cmp, remain, elapsed;

	now = knl_clint_mtime();
	cmp = knl_clint_mtimecmp();

	remain  = ( cmp > now ) ? ( cmp - now ) : 0;
	elapsed = ( remain < TIMER_PERIOD_COUNT ) ? ( TIMER_PERIOD_COUNT - remain ) : 0;

	return (UW)( elapsed * NSEC_PER_COUNT );
}

#endif /* _SYSDEPEND_CPU_CORE_SYSTIMER_ */
