/*
 *----------------------------------------------------------------------
 *    micro T-Kernel 3.00
 *
 *    Copyright (C) 2006-2023 by Ken Sakamura.
 *    This software is distributed under the T-License 2.2.
 *----------------------------------------------------------------------
 */

/*
 *	profile.h
 *
 *	Service Profile (QEMU RISC-V virt depended)
 */

#ifndef __SYS_DEPEND_PROFILE_H__
#define __SYS_DEPEND_PROFILE_H__

/*
 **** CPU-depeneded profile (RISC-V virt)
 */
#include "../cpu/riscv_virt/profile.h"

/*
 **** Target-depeneded profile (QEMU RISC-V virt)
 */

/*
 * Power management
 */
#define TK_SUPPORT_LOWPOWER	FALSE		/* Support of power management */


#endif /* __SYS_DEPEND_PROFILE_H__ */
