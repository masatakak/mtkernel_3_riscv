/*
 *----------------------------------------------------------------------
 *    micro T-Kernel 3.00.07
 *
 *    Copyright (C) 2006-2024 by Ken Sakamura.
 *    This software is distributed under the T-License 2.2.
 *----------------------------------------------------------------------
 */

/*
 *	sysdef.h
 *	System definition (RV32I CPU core)
 *	Included also from assembler source.
 */

#ifndef __SYS_SYSDEPEND_SYSDEF_CORE_H__
#define __SYS_SYSDEPEND_SYSDEF_CORE_H__

/* ====================== CLINT ======================================= */
#define CLINT_BASE		0x02000000UL
#define CLINT_MSIP		0x02000000UL	/* Machine Software Interrupt Pending */
#define CLINT_MTIMECMP		0x02004000UL	/* Timer Compare (64-bit, lo=+0 hi=+4) */
#define CLINT_MTIME		0x0200BFF8UL	/* Timer Counter (64-bit, lo=+0 hi=+4) */

/* ====================== PLIC ======================================== */
#define PLIC_BASE		0x0C000000UL
#define PLIC_PRIORITY(n)	(PLIC_BASE + 0x000000 + (n)*4)
#define PLIC_PENDING		(PLIC_BASE + 0x001000)
#define PLIC_ENABLE(ctx)	(PLIC_BASE + 0x002000 + (ctx)*0x80)
#define PLIC_THRESHOLD(ctx)	(PLIC_BASE + 0x200000 + (ctx)*0x1000)
#define PLIC_CLAIM(ctx)		(PLIC_BASE + 0x200004 + (ctx)*0x1000)
#define PLIC_CTX_M		0		/* M-mode context for hart 0 */

/* ====================== mstatus bits ================================ */
#define MSTATUS_MIE		(1 << 3)	/* Machine interrupt enable */
#define MSTATUS_MPIE		(1 << 7)	/* Machine previous interrupt enable */
#define MSTATUS_MPP_M		(3 << 11)	/* Machine previous privilege: M-mode */

/* mstatus value for mret: MPIE=1, MPP=M → MIE becomes 1 after mret */
#define MSTATUS_MRET		0x00001880

/* ====================== mie bits ==================================== */
#define MIE_MSIE		(1 << 3)	/* Machine software interrupt enable */
#define MIE_MTIE		(1 << 7)	/* Machine timer interrupt enable */
#define MIE_MEIE		(1 << 11)	/* Machine external interrupt enable */

/* ====================== mcause values =============================== */
#define MCAUSE_MSI		0x80000003UL	/* Machine software interrupt */
#define MCAUSE_MTI		0x80000007UL	/* Machine timer interrupt */
#define MCAUSE_MEI		0x8000000BUL	/* Machine external interrupt */

/* ====================== Context frame =============================== */
/* Layout: [mepc][x1][x3][x4]...[x31][pad] = 32 words = 128 bytes */
#define CTX_SIZE		128
#define CTX_mepc		(0  * 4)
#define CTX_x1			(1  * 4)
#define CTX_x3			(2  * 4)
#define CTX_x4			(3  * 4)
#define CTX_x5			(4  * 4)
#define CTX_x6			(5  * 4)
#define CTX_x7			(6  * 4)
#define CTX_x8			(7  * 4)
#define CTX_x9			(8  * 4)
#define CTX_x10			(9  * 4)
#define CTX_x11			(10 * 4)
#define CTX_x12			(11 * 4)
#define CTX_x13			(12 * 4)
#define CTX_x14			(13 * 4)
#define CTX_x15			(14 * 4)
#define CTX_x16			(15 * 4)
#define CTX_x17			(16 * 4)
#define CTX_x18			(17 * 4)
#define CTX_x19			(18 * 4)
#define CTX_x20			(19 * 4)
#define CTX_x21			(20 * 4)
#define CTX_x22			(21 * 4)
#define CTX_x23			(22 * 4)
#define CTX_x24			(23 * 4)
#define CTX_x25			(24 * 4)
#define CTX_x26			(25 * 4)
#define CTX_x27			(26 * 4)
#define CTX_x28			(27 * 4)
#define CTX_x29			(28 * 4)
#define CTX_x30			(29 * 4)
#define CTX_x31			(30 * 4)
/* word 31 (sp+124) is padding for 16-byte alignment */

/* ====================== Timer config ================================ */
#define MIN_TIMER_PERIOD	1		/* Minimum TIMER_PERIOD (ms) */
#define MAX_TIMER_PERIOD	50		/* Maximum TIMER_PERIOD (ms) */

/* ====================== CPU capability flags ======================== */
#define CPU_HAS_FPU		0		/* No FPU in RV32I base */
#define CPU_HAS_DSP		0		/* No DSP */
#define CPU_HAS_PTMR		0		/* No physical timer (use CLINT) */

/* ====================== Interrupt vectors =========================== */
#define N_SYSVEC		12		/* RISC-V trap causes 0-11 */
#define N_INTVEC		128		/* PLIC external interrupt sources */
#define INTNO_SYSTIM		0x80000007	/* td_hok_int dintno of the system
						   timer (its mcause value) */

/* ====================== System stack sizes ========================== */
#define MIN_SYS_STACK_SIZE	256
#define DEFAULT_SYS_STKSZ	MIN_SYS_STACK_SIZE

#endif /* __SYS_SYSDEPEND_SYSDEF_CORE_H__ */
