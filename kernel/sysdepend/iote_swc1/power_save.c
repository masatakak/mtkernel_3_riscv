/*
 *----------------------------------------------------------------------
 *    micro T-Kernel 3.00.07
 *
 *    Copyright (C) 2006-2024 by Ken Sakamura.
 *    This software is distributed under the T-License 2.2.
 *----------------------------------------------------------------------
 */

/*
 *	power_save.c (SWC1 / SWC1)
 *	Power management: low-power wait using WFI.
 */

#include <sys/machine.h>
#ifdef IOTE_SWC1

#include <tk/tkernel.h>
#include "kernel.h"

EXPORT void low_pow(void)
{
	Asm("wfi");
}

EXPORT void off_pow(void)
{
	while (1)
		Asm("wfi");
}

#endif /* IOTE_SWC1 */
