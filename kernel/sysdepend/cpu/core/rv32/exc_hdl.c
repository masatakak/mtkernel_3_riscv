/*
 *----------------------------------------------------------------------
 *    micro T-Kernel 3.00
 *
 *    Copyright (C) 2006-2023 by Ken Sakamura.
 *    This software is distributed under the T-License 2.2.
 *----------------------------------------------------------------------
 */

#include <sys/machine.h>
#ifdef CPU_CORE_RV32

/*
 *	exc_hdl.c (RV32)
 *	Fatal exception handler (called from the trap entry)
 */

#include <tk/tkernel.h>
#include <tm/tmonitor.h>
#include <kernel.h>
#include "../../../sysdepend.h"

#if USE_EXCEPTION_DBG_MSG
#define EXCEPTION_DBG_MSG(...)	tm_printf((UB*)__VA_ARGS__)
#else
#define EXCEPTION_DBG_MSG(...)
#endif

/*
 * Fatal (non-interrupt, non-ecall) exception handler.
 *	mcause : the machine cause register value
 *	mepc   : the faulting instruction address
 *	sp     : pointer to the saved trap frame (SStackFrame)
 */
WEAK_FUNC EXPORT void knl_exc_handler( UW mcause, UW mepc, void *sp )
{
	(void)sp;
	EXCEPTION_DBG_MSG((UB*)"\n!! RISC-V EXCEPTION !! mcause=0x%08x mepc=0x%08x\n",
			  mcause, mepc);
	while(1);
}

#endif	/* CPU_CORE_RV32 */
