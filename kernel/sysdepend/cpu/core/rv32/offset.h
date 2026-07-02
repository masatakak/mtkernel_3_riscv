/*
 *----------------------------------------------------------------------
 *    micro T-Kernel 3.00
 *
 *    Copyright (C) 2006-2023 by Ken Sakamura.
 *    This software is distributed under the T-License 2.2.
 *----------------------------------------------------------------------
 */

/*
 *	offset.h (RV32)
 *	TCB offset & task context (trap frame) layout definition.
 *
 *	Shared between the assembler dispatcher/trap-entry (dispatch.S)
 *	and the C context code (cpu_task.h, cpu_cntl.c).
 *	The TCB offsets and the frame size are verified against the C
 *	structures with _Static_assert() in cpu_cntl.c.
 */

#ifndef _OFFSET_
#define _OFFSET_

/*----------------------------------------------------------------------*/
/*	offset data in TCB (RV32 / ILP32)				*/
/*----------------------------------------------------------------------*/

#define TCB_tskctxb	24	/* offsetof(TCB, tskctxb) */

#define CTXB_ssp	0	/* offsetof(CTXB, ssp)    */

/*----------------------------------------------------------------------*/
/*	Task context (trap frame) field offsets (bytes)			*/
/*----------------------------------------------------------------------*/

#define CTX_mepc	0
#define CTX_mstatus	4
#define CTX_ra		8	/* x1  */
#define CTX_t0		12	/* x5  */
#define CTX_t1		16	/* x6  */
#define CTX_t2		20	/* x7  */
#define CTX_s0		24	/* x8  */
#define CTX_s1		28	/* x9  */
#define CTX_a0		32	/* x10 */
#define CTX_a1		36	/* x11 */
#define CTX_a2		40	/* x12 */
#define CTX_a3		44	/* x13 */
#define CTX_a4		48	/* x14 */
#define CTX_a5		52	/* x15 */
#define CTX_a6		56	/* x16 */
#define CTX_a7		60	/* x17 */
#define CTX_s2		64	/* x18 */
#define CTX_s3		68	/* x19 */
#define CTX_s4		72	/* x20 */
#define CTX_s5		76	/* x21 */
#define CTX_s6		80	/* x22 */
#define CTX_s7		84	/* x23 */
#define CTX_s8		88	/* x24 */
#define CTX_s9		92	/* x25 */
#define CTX_s10		96	/* x26 */
#define CTX_s11		100	/* x27 */
#define CTX_t3		104	/* x28 */
#define CTX_t4		108	/* x29 */
#define CTX_t5		112	/* x30 */
#define CTX_t6		116	/* x31 */

#define CTX_SIZE	128	/* 120 bytes used, padded to 16-byte alignment */

#endif /* _OFFSET_ */
