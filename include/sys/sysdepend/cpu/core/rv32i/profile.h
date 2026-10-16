/*
 *----------------------------------------------------------------------
 *    micro T-Kernel 3.00.07
 *
 *    Copyright (C) 2006-2024 by Ken Sakamura.
 *    This software is distributed under the T-License 2.2.
 *----------------------------------------------------------------------
 */

/*
 *	profile.h
 *	Service profile (RV32I CPU core)
 */

#ifndef __SYS_SYSDEPEND_PROFILE_CORE_H__
#define __SYS_SYSDEPEND_PROFILE_CORE_H__

#define TK_ALLOW_MISALIGN	(ALLOW_MISALIGN)	/* Misaligned access (FALSE) */
#define TK_BIGENDIAN		(BIGENDIAN)		/* Endian (FALSE = little) */

/* FPU / co-processors */
#define TK_SUPPORT_FPU		FALSE
#define TK_SUPPORT_COP0		FALSE
#define TK_SUPPORT_COP1		FALSE
#define TK_SUPPORT_COP2		FALSE
#define TK_SUPPORT_COP3		FALSE

/* Low-level functions */
#define TK_SUPPORT_REGOPS	TRUE			/* tk_get_reg / tk_set_reg */
#define TK_SUPPORT_ASM		FALSE

/* Interrupt control */
#define TK_SUPPORT_INTCTRL	TRUE			/* EnableInt/DisableInt available */
#define TK_HAS_ENAINTLEVEL	TRUE			/* EnableInt takes a priority level */
#define TK_SUPPORT_CPUINTLEVEL	TRUE			/* SetCpuIntLevel/GetCpuIntLevel */
#define TK_SUPPORT_CTRLINTLEVEL	FALSE			/* No PLIC mask level API */
#define TK_SUPPORT_INTMODE	FALSE			/* No edge/level mode setting */

/* Cache control */
#define TK_SUPPORT_CACHECTRL	FALSE
#define TK_SUPPORT_SETCACHEMODE	FALSE
#define TK_SUPPORT_WBCACHE	FALSE
#define TK_SUPPORT_WTCACHE	FALSE

/* Memory protection */
#define TK_MEM_RNG0		0
#define TK_MEM_RNG1		0
#define TK_MEM_RNG2		0
#define TK_MEM_RNG3		0

/* Device support */
#define TK_SUPPORT_MICROWAIT	TRUE			/* WaitUsec/WaitNsec available */

#endif /* __SYS_SYSDEPEND_PROFILE_CORE_H__ */
