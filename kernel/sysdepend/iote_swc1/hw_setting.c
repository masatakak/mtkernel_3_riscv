/*
 *----------------------------------------------------------------------
 *    micro T-Kernel 3.00.07
 *
 *    Copyright (C) 2006-2024 by Ken Sakamura.
 *    This software is distributed under the T-License 2.2.
 *----------------------------------------------------------------------
 */

/*
 *	hw_setting.c (SWC1 / SWC1)
 *	Hardware startup / shutdown
 */

#include <sys/machine.h>
#ifdef IOTE_SWC1

#include <tk/tkernel.h>
#include "kernel.h"
#include "../sysdepend.h"

/* Defined in linker script: first byte after .bss */
extern UB _end[];

/* Kernel memory pool bounds */
EXPORT void *knl_lowmem_top;
EXPORT void *knl_lowmem_limit;

/*
 * Startup hardware.
 * Called from reset_hdl.S after BSS clear.
 */
EXPORT void knl_startup_hw(void)
{
	/* Kernel memory pool: from end of static data to end of PSRAM */
	knl_lowmem_top   = (void *)_end;
	knl_lowmem_limit = (void *)(RAM_START + RAM_SIZE);
}

/*
 * Shutdown hardware.
 * SWC1 has no power-off register; halt the CPU.
 *
 * Diagnostic: save caller return address to 0x000FF000 so the SWC1
 * monitor command "m 000ff000" reveals who triggered the shutdown.
 */
EXPORT void knl_shutdown_hw(void)
{
	UW caller;
	Asm("mv %0, ra" : "=r"(caller));
	*(volatile UW *)0x010FF000 = caller;

	while (1)
		Asm("wfi");
}

/*
 * Re-start hardware (reset).
 * SWC1 has no software reset; halt.
 */
EXPORT ER knl_restart_hw(W mode)
{
	(void)mode;
	while (1)
		Asm("wfi");
	return E_OK;	/* unreachable */
}

#endif /* IOTE_SWC1 */
