/*
 *----------------------------------------------------------------------
 *    micro T-Kernel 3.00
 *
 *    Copyright (C) 2006-2023 by Ken Sakamura.
 *    This software is distributed under the T-License 2.2.
 *----------------------------------------------------------------------
 */

#include <sys/machine.h>
#ifdef CPU_RISCV_VIRT

/*
 *	cpu_clock.c (RISC-V virt)
 *	Clock Setting
 *
 *	The QEMU virt CLINT runs at a fixed timebase, so there is no
 *	clock generator to program here.
 */

#include <tk/tkernel.h>

#include "sysdepend.h"

EXPORT void startup_clock(void)
{
}

EXPORT void shutdown_clock(void)
{
}

#endif /* CPU_RISCV_VIRT */
