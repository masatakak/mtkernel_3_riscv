/*
 *----------------------------------------------------------------------
 *    micro T-Kernel 3.00
 *
 *    Copyright (C) 2006-2023 by Ken Sakamura.
 *    This software is distributed under the T-License 2.2.
 *----------------------------------------------------------------------
 */

#include <sys/machine.h>
#ifdef QEMU_RISCV

/*
 *	hw_setting.c (QEMU RISC-V virt)
 *		hardware settings
 *
 *	startup / shutdown processing for hardware
 */

#include "kernel.h"
#include <tm/tmonitor.h>

#include "sysdepend.h"

/* SiFive Test device (QEMU virt) : used for poweroff/reset */
#define SIFIVE_TEST_BASE	0x00100000
#define SIFIVE_TEST_FINISHER_PASS	0x5555
#define SIFIVE_TEST_FINISHER_RESET	0x7777

/*
 * Startup hardware
 */
EXPORT void knl_startup_hw(void)
{
	/* Startup System Clock (nothing to configure on QEMU virt) */
	startup_clock();
}

#if USE_SHUTDOWN
/*
 * Shutdown hardware
 *	Power off the QEMU machine via the SiFive test finisher.
 */
EXPORT void knl_shutdown_hw( void )
{
	(void)disint();
	shutdown_clock();

	out_w(SIFIVE_TEST_BASE, SIFIVE_TEST_FINISHER_PASS);

	while(1);
}
#endif /* USE_SHUTDOWN */

/*
 * Re-start hardware
 *	mode = -1		reset and re-start	(Reset -> Boot -> Start)
 *	mode = -2		fast re-start		(Start)
 *	mode = -3		Normal re-start		(Boot -> Start)
 */
EXPORT ER knl_restart_hw( W mode )
{
	switch(mode) {
	case -1: /* Reset and re-start */
		SYSTEM_MESSAGE("\n<< SYSTEM RESET & RESTART >>\n");
		out_w(SIFIVE_TEST_BASE, SIFIVE_TEST_FINISHER_RESET);
		return E_NOSPT;
	case -2: /* fast re-start */
		SYSTEM_MESSAGE("\n<< SYSTEM FAST RESTART >>\n");
		return E_NOSPT;
	case -3: /* Normal re-start */
		SYSTEM_MESSAGE("\n<< SYSTEM RESTART >>\n");
		return E_NOSPT;
	default:
		return E_PAR;
	}
}

#endif	/* QEMU_RISCV */
