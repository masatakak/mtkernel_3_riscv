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
 *	wusec_rv32.c
 *
 *	Micro Wait: Busy loop wait in micro-sec (RV32 core, CLINT mtime)
 */

#include <tk/tkernel.h>

LOCAL UD read_mtime( void )
{
	UW	hi, lo, hi2;
	do {
		hi  = in_w(CLINT_MTIME + 4);
		lo  = in_w(CLINT_MTIME + 0);
		hi2 = in_w(CLINT_MTIME + 4);
	} while ( hi != hi2 );
	return ( (UD)hi << 32 ) | (UD)lo;
}

EXPORT void WaitUsec( UW usec )
{
	UD	start, wait;

	start = read_mtime();
	wait  = ( (UD)usec * COUNT_PER_SEC ) / 1000000LL;
	while ( (read_mtime() - start) < wait ) {
		/* busy wait */
	}
}

EXPORT void WaitNsec( UW nsec )
{
	UD	start, wait;

	start = read_mtime();
	wait  = ( (UD)nsec * COUNT_PER_SEC ) / 1000000000LL;
	if ( wait == 0 ) {
		wait = 1;
	}
	while ( (read_mtime() - start) < wait ) {
		/* busy wait */
	}
}

#endif /* CPU_CORE_RV32 */
