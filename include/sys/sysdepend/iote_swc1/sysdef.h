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
 *	System definition (SWC1 RV32I)
 *	Included also from assembler source.
 *
 *	SWC1 memory map:
 *	  0x00000000-0x00FFFFFF  Region 0  (QSPI Flash ROM / ce_n[0])
 *	  0x01000000-0x01FFFFFF  Region 1  (QSPI PSRAM    / ce_n[1])
 *	  0x02000000-0x02FFFFFF  Region 2  (QSPI PSRAM    / ce_n[2])
 *	  0xC0000000-0xC000FFFF  I/O registers
 */

#ifndef __SYS_SYSDEPEND_SYSDEF_H__
#define __SYS_SYSDEPEND_SYSDEF_H__

#include "../cpu/core/rv32i/sysdef.h"

/* ====================== SWC1 memory (cs1-only, 1 MB) =============== */
/*
 * Only Region 1 QSPI PSRAM (0x01000000-0x010FFFFF, 1 MB) is used.
 * Must match MEM in etc/linker/iote_swc1/tkernel_map.ld.
 * Unified memory: code, data, stack, and heap all share this 1 MB region.
 * LMA == VMA for all sections; no ROM->RAM copy is needed at startup.
 */
#define ROM_START		0x01000000UL
#define ROM_SIZE		0x00100000UL	/* 1 MB (same as MEM region) */
#define RAM_START		0x01000000UL
#define RAM_SIZE		0x00100000UL	/* 1 MB -- heap limit = 0x01100000 */

/* ====================== SWC1 I/O base ============================== */
#define SWC1_IO_BASE		0xC0000000UL

/* ====================== Free Run Counter (FRC / timer) ============== */
#define SWC1_FRC_LO		0xC000F800UL	/* Counter low  32-bit (R/W) */
#define SWC1_FRC_HI		0xC000F804UL	/* Counter high 32-bit (R/W) */
#define SWC1_FRC_CMP_LO	0xC000F808UL	/* Compare  low  32-bit (R/W) */
#define SWC1_FRC_CMP_HI	0xC000F80CUL	/* Compare  high 32-bit (R/W) */
#define SWC1_FRC_CTL		0xC000F810UL	/* Control register (R/W) */

/* FRC control register bits */
#define SWC1_FRC_CTL_EN	(1U << 0)	/* Enable  (1=run 0=stop) */
#define SWC1_FRC_CTL_RST	(1U << 1)	/* Counter reset (WO, self-clearing) */
#define SWC1_FRC_CTL_INT	(1U << 2)	/* Int status: read=pending, write-0=clear */

/* ====================== UART ======================================== */
#define SWC1_UART_TX		0xC000FC00UL	/* TX char write / last-written read */
#define SWC1_UART_TXFUL	0xC000FC04UL	/* TX FIFO full: bit[0]=1 full */
/* 0xC000_FC08 UART baud divisor — DO NOT WRITE; set by mode pins at reset */
#define SWC1_UART_RX		0xC000FC0CUL	/* RX: [7:0]=char [8]=new [9]=overrun */
#define SWC1_UART_ECHO		0xC000FC10UL	/* RX echo suppress: 0=echo 1=no-echo */

/* UART bit masks */
#define SWC1_UART_TX_FULL	(1U << 0)	/* TX FIFO full */
#define SWC1_UART_RX_NEW	(1U << 8)	/* New RX byte available */
#define SWC1_UART_RX_OVR	(1U << 9)	/* RX overrun before read */

/* ====================== External interrupt ========================== */
#define SWC1_EXTINT_EN		0xC000FA00UL	/* [0]=UART-RX [1]=EXT pin */
#define SWC1_EXTINT_ST		0xC000FA04UL	/* [0]=UART-RX [1]=EXT pin (w0=clear) */

/* ====================== Timer clock ================================= */
/* SWC1 CPU target: 50 MHz; FRC increments at CPU clock speed */
#define TMCLK			50000000UL	/* Timer clock (Hz) */
#define TMCLK_KHz		50000		/* Timer clock (kHz) */

/* ====================== Interrupt priority ========================== */
#define INTPRI_BITWIDTH		4
#define INTPRI_MAX_EXTINT_PRI	1

/* ====================== Physical timer override ===================== */
#ifdef USE_PTMR
#undef USE_PTMR
#endif
#define USE_PTMR	0

#endif /* __SYS_SYSDEPEND_SYSDEF_H__ */
