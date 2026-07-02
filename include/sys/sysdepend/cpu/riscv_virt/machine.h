/*
 *----------------------------------------------------------------------
 *    micro T-Kernel 3.00
 *
 *    Copyright (C) 2006-2023 by Ken Sakamura.
 *    This software is distributed under the T-License 2.2.
 *----------------------------------------------------------------------
 */

/*
 *	machine.h
 *
 *	Machine type definition (RISC-V "virt" SoC depended)
 */

#ifndef __SYS_SYSDEPEND_MACHINE_CPU_H__
#define __SYS_SYSDEPEND_MACHINE_CPU_H__

/*
 **** CPU core-depeneded profile (RV32)
 */

#include "../core/rv32/machine.h"

/*
 **** CPU-depeneded profile (RISC-V virt)
 */

#define	TARGET_CPU_DIR		riscv_virt	/* Sysdepend-CPU-Directory name */


#endif /* __SYS_SYSDEPEND_MACHINE_CPU_H__ */
