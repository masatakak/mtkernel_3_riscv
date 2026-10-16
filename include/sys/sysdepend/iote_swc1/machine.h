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
 *	Machine type definition (SWC1 RV32I)
 */

#ifndef __SYS_SYSDEPEND_MACHINE_H__
#define __SYS_SYSDEPEND_MACHINE_H__

#define IOTE_SWC1		1		/* Target: (SWC1) */
#define CPU_RV32		1		/* CPU: generic RV32 */

#define TARGET_DIR		iote_swc1	/* Sysdepend-Directory name */
#define KNL_SYSDEP_PATH		iote_swc1	/* Kernel sysdepend path */

#include "../cpu/core/rv32i/machine.h"

#endif /* __SYS_SYSDEPEND_MACHINE_H__ */
