/*
 *----------------------------------------------------------------------
 *    micro T-Kernel 3.00.07
 *
 *    Copyright (C) 2006-2024 by Ken Sakamura.
 *    This software is distributed under the T-License 2.2.
 *----------------------------------------------------------------------
 */

/*
 *	offset.h (RV32I)
 *	TCB/CTXB field offsets — must match struct layout in knl_task.h/sysdepend.h
 *	Used by assembler code (dispatch.S, reset_hdl.S).
 */

#ifndef _SYSDEPEND_CPU_CORE_OFFSET_
#define _SYSDEPEND_CPU_CORE_OFFSET_

/* TCB field offsets (bytes) */
#define TCB_tskid	8
#define TCB_tskatr	16
#define TCB_tskctxb	24	/* offset of tskctxb in TCB */
#define TCB_state	39

/* CTXB field offsets (bytes from start of CTXB) */
#define CTXB_ssp	0	/* void *ssp (system stack pointer) */

#endif /* _SYSDEPEND_CPU_CORE_OFFSET_ */
