/*
 *----------------------------------------------------------------------
 *    micro T-Kernel 3.00.07
 *
 *    Copyright (C) 2006-2024 by Ken Sakamura.
 *    This software is distributed under the T-License 2.2.
 *----------------------------------------------------------------------
 */

/*
 *	machine.h
 *	Machine type definition (RV32I CPU core)
 */

#ifndef __SYS_SYSDEPEND_MACHINE_CORE_H__
#define __SYS_SYSDEPEND_MACHINE_CORE_H__

#define CPU_CORE_RV32I		1		/* CPU core: RISC-V RV32I */

#define ALLOW_MISALIGN		0		/* Disallow misaligned access */
#define BIGENDIAN		0		/* Little endian */
#define INT_BITWIDTH		32		/* INT bit width */

#endif /* __SYS_SYSDEPEND_MACHINE_CORE_H__ */
