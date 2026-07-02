/*
 *----------------------------------------------------------------------
 *    micro T-Kernel 3.00
 *
 *    Copyright (C) 2006-2023 by Ken Sakamura.
 *    This software is distributed under the T-License 2.2.
 *----------------------------------------------------------------------
 */

/*
 *	sysdef.h
 *
 *	System dependencies definition (RISC-V "virt" SoC depended)
 *	Included also from assembler program.
 */

#ifndef __TK_SYSDEF_DEPEND_CPU_H__
#define __TK_SYSDEF_DEPEND_CPU_H__


/* CPU Core-dependent definition */
#include "../core/rv32/sysdef.h"

/* ------------------------------------------------------------------------ */
/*
 * RAM Map (QEMU virt DRAM : 0x80000000 - , default 128MiB)
 *	The kernel image is loaded at the start of DRAM.
 *	The remaining area up to INTERNAL_RAM_END is used as the heap
 *	(system memory pool) by Imalloc.
 */
#define INTERNAL_RAM_START	0x80000000
#define INTERNAL_RAM_SIZE	0x08000000		/* 128 MiB */
#define INTERNAL_RAM_END	(INTERNAL_RAM_START + INTERNAL_RAM_SIZE)

/* ------------------------------------------------------------------------ */
/*
 * CLINT (Core Local Interruptor) : timer & software interrupt
 */
#define CLINT_BASE		0x02000000
#define CLINT_MSIP		(CLINT_BASE + 0x0000)		/* hart0 software interrupt */
#define CLINT_MTIMECMP		(CLINT_BASE + 0x4000)		/* hart0 mtimecmp (64bit) */
#define CLINT_MTIME		(CLINT_BASE + 0xBFF8)		/* mtime (64bit) */

/*
 * System Timer Clock
 *	QEMU virt CLINT runs at a fixed 10 MHz timebase.
 */
#define	COUNT_PER_SEC		10000000LL	/* count/sec (10 MHz) */
#define	NSEC_PER_COUNT		100		/* nsec/count */

/* Settable interval range (millisecond) */
#define MIN_TIMER_PERIOD	1
#define MAX_TIMER_PERIOD	50

/* ------------------------------------------------------------------------ */
/*
 * PLIC (Platform Level Interrupt Controller)
 *	Context 0 = hart0 M-mode.
 */
#define PLIC_BASE		0x0C000000
#define PLIC_PRIORITY(irq)	(PLIC_BASE + 0x000000 + (4 * (irq)))
#define PLIC_PENDING(irq)	(PLIC_BASE + 0x001000 + (4 * ((irq) / 32)))
#define PLIC_MENABLE(irq)	(PLIC_BASE + 0x002000 + (4 * ((irq) / 32)))	/* hart0 M-mode */
#define PLIC_MTHRESHOLD		(PLIC_BASE + 0x200000)				/* hart0 M-mode */
#define PLIC_MCLAIM		(PLIC_BASE + 0x200004)				/* hart0 M-mode */

/* ------------------------------------------------------------------------ */
/*
 * Number of Interrupt vectors (PLIC interrupt sources)
 */
#define N_INTVEC		(128)

/*
 * Interrupt Priority Levels (PLIC : 0 = disabled, higher = more urgent)
 */
#define INTPRI_HIGHEST		7	/* Highest interrupt level */
#define INTPRI_LOWEST		1	/* Lowest  interrupt level */

/*
 * Interrupt used by micro T-Kernel
 *	The system tick is the CLINT machine timer (not a PLIC source);
 *	INTNO_SYSTICK is a pseudo number handled directly by the trap entry.
 */
#define INTNO_SYSTICK		(N_INTVEC - 1)	/* pseudo number for system timer */
#define INTPRI_SYSTICK		1

/*
 * Peripheral interrupt sources on the "virt" machine
 */
#define INTNO_UART0		10		/* NS16550A UART0 -> PLIC source 10 */

/*
 * Time-event handler interrupt level
 */
#define TIMER_INTLEVEL		0

/* ------------------------------------------------------------------------ */
/*
 * UART0 (NS16550A compatible)
 */
#define UART0_BASE		0x10000000

/* ------------------------------------------------------------------------ */
/*
 * Physical timer  (not supported on this port)
 */
#define	CPU_HAS_PTMR		(0)

/* ------------------------------------------------------------------------ */
/*
 * Coprocessor
 */
#define CPU_HAS_FPU		0
#define CPU_HAS_DSP		0

#define NUM_COPROCESSOR		0

#endif /* __TK_SYSDEF_DEPEND_CPU_H__ */
