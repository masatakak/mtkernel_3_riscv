/*
 *----------------------------------------------------------------------
 *    micro T-Kernel 3.00.07
 *
 *    Copyright (C) 2006-2024 by Ken Sakamura.
 *    This software is distributed under the T-License 2.2.
 *----------------------------------------------------------------------
 */

/*
 *	devinit.c (SWC1 / SWC1)
 *	Device initialization stubs.
 */

#include <sys/machine.h>
#ifdef IOTE_SWC1

#include <tk/tkernel.h>
#include "kernel.h"

EXPORT ER knl_init_device(void)
{
	return E_OK;
}

EXPORT ER knl_start_device(void)
{
	return E_OK;
}

#if USE_SHUTDOWN
EXPORT ER knl_finish_device(void)
{
	return E_OK;
}
#endif

#endif /* IOTE_SWC1 */
