/*
 *----------------------------------------------------------------------
 *    micro T-Kernel 3.00.07
 *
 *    Copyright (C) 2006-2024 by Ken Sakamura.
 *    This software is distributed under the T-License 2.2.
 *----------------------------------------------------------------------
 */

/*
 *	cpu_clock.c (SWC1 / SWC1)
 *	CPU clock initialization — stub.
 *	SWC1 runs at the external crystal frequency; no PLL to configure.
 */

#include <sys/machine.h>
#ifdef IOTE_SWC1

#include <tk/tkernel.h>
#include "kernel.h"

EXPORT void knl_init_clock(void)
{
	/* Nothing to do: SWC1 uses external clock directly. */
}

#endif /* IOTE_SWC1 */
