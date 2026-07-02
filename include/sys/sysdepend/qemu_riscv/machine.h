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
 *	Machine type definition (QEMU RISC-V virt depended)
 */

#ifndef __SYS_SYSDEPEND_MACHINE_H__
#define __SYS_SYSDEPEND_MACHINE_H__

/*
 * [TYPE]_[CPU]		TARGET SYSTEM
 * CPU_xxxx		CPU type
 * CPU_CORE_xxx		CPU core type
 */

/* ----- QEMU RISC-V virt (CPU: generic RV32) definition ----- */

#define QEMU_RISCV		1			/* Target system : QEMU RISC-V virt */
#define CPU_RISCV_VIRT		1			/* Target CPU : RISC-V virt SoC */
#define	CPU_CORE_RV32		1			/* Target CPU-Core type : RV32 */

#define TARGET_DIR		qemu_riscv		/* Sysdepend-Directory name */
#define KNL_SYSDEP_PATH		qemu_riscv		/* Kernel sysdepend path */

/*
 **** CPU-depeneded profile (RISC-V virt)
 */
#include "../cpu/riscv_virt/machine.h"


#endif /* __SYS_SYSDEPEND_MACHINE_H__ */
