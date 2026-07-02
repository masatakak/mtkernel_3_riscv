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
 *	System dependencies definition (RV32 core depended)
 *	Included also from assembler program.
 */

#ifndef __SYS_SYSDEF_DEPEND_CORE_H__
#define __SYS_SYSDEF_DEPEND_CORE_H__

/* ------------------------------------------------------------------------ */
/*
 * Machine status register (mstatus) bits
 */
#define	MSTATUS_MIE	0x00000008	/* Machine Interrupt Enable */
#define	MSTATUS_MPIE	0x00000080	/* Machine Previous Interrupt Enable */
#define	MSTATUS_MPP_M	0x00001800	/* Previous privilege = Machine mode */

/*
 * Machine interrupt-enable register (mie) bits
 */
#define	MIE_MSIE	0x00000008	/* Machine Software Interrupt Enable */
#define	MIE_MTIE	0x00000080	/* Machine Timer    Interrupt Enable */
#define	MIE_MEIE	0x00000800	/* Machine External Interrupt Enable */

/*
 * mcause exception / interrupt codes (low bits, MSB = interrupt flag)
 */
#define	MCAUSE_INT_MSOFT	3	/* Machine software interrupt */
#define	MCAUSE_INT_MTIMER	7	/* Machine timer    interrupt */
#define	MCAUSE_INT_MEXT		11	/* Machine external interrupt */
#define	MCAUSE_EXC_ECALL_M	11	/* Environment call from M-mode */

/* ------------------------------------------------------------------------ */
/*
 * Parameter of the dispatch request (passed in a7 to 'ecall')
 */
#define	SVC_FORCE_DISPATCH	7	/* force dispatch */
#define	SVC_DISPATCH		8	/* task dispatcher */

/*
 * Number of SVC handlers (kept for source compatibility)
 */
#define	N_SVCHDR		(11)

/* ------------------------------------------------------------------------ */
/*
 * Task context (trap frame) layout on the system stack.
 * Must be kept in sync with 'SStackFrame' in cpu_task.h and with the
 * CTX_* offsets in the CPU-core sysdepend offset.h.
 */
#define	CTX_FRAME_SIZE		128	/* sizeof(SStackFrame) */

/* ------------------------------------------------------------------------ */
/*
 * Definition of minimum system stack size
 *	Minimum system stack size when setting the system stack size
 *	per task by 'tk_cre_tsk().'
 *	This size must be larger than the size of SStackFrame.
 */
#define MIN_SYS_STACK_SIZE	256

/*
 * Default task system stack
 */
#define DEFAULT_SYS_STKSZ	(MIN_SYS_STACK_SIZE)

/* ------------------------------------------------------------------------ */
/*
 * memory barrier instruction
 */
#ifndef _in_asm_source_
#define ISB()		Asm("fence.i")
#define DSB()		Asm("fence")
#define DMB()		Asm("fence")
#endif

#endif /* __SYS_SYSDEF_DEPEND_CORE_H__ */
