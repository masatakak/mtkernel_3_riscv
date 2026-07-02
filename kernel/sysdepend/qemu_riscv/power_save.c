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

#include <tk/tkernel.h>
#include <kernel.h>

/*
 *	power_save.c (QEMU RISC-V virt)
 *	Power-Saving Function
 */

#include "sysdepend.h"

/*
 * Switch to power-saving mode
 *	Called from the scheduler idle path (with interrupts enabled).
 */
EXPORT void low_pow( void )
{
	Asm("wfi");
}

/*
 * Move to suspend mode
 */
EXPORT void off_pow( void )
{
	Asm("wfi");
}

#endif /* QEMU_RISCV */
