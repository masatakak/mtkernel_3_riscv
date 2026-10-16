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
 *	wusec_rv32i.c
 *	Micro Wait using CLINT mtime counter (RV32I)
 */

#include <tk/tkernel.h>

/* ticks per microsecond = TMCLK / 1e6 = TMCLK_KHz / 1000 */
#define TICKS_PER_USEC	(TMCLK_KHz / 1000)

LOCAL void wait_us(UW usec)
{
	UW	start, now, elapsed, target;

	target = usec * TICKS_PER_USEC;

#ifdef IOTE_SWC1
	/* SWC1: use Free Run Counter low 32-bit word */
	start = in_w(SWC1_FRC_LO);
	for (;;) {
		now     = in_w(SWC1_FRC_LO);
		elapsed = now - start;
		if (elapsed >= target) break;
	}
#else
	/* QEMU/CLINT: use mtime low 32-bit word */
	start = in_w(CLINT_MTIME);
	for (;;) {
		now     = in_w(CLINT_MTIME);
		elapsed = now - start;
		if (elapsed >= target) break;
	}
#endif
}

#define WAIT_US_STEP	10000U

EXPORT void WaitUsec(UW usec)
{
	for (; usec >= WAIT_US_STEP; usec -= WAIT_US_STEP) {
		wait_us(WAIT_US_STEP);
	}
	wait_us(usec);
}

EXPORT void WaitNsec(UW nsec)
{
	for (; nsec >= WAIT_US_STEP * 1000U; nsec -= WAIT_US_STEP * 1000U) {
		wait_us(WAIT_US_STEP);
	}
	wait_us(nsec / 1000 + 1);
}

#endif /* CPU_CORE_RV32I */
