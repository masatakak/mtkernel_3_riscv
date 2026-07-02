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
 *	int_rv32.c
 *
 *	CPU interrupt control (RV32 core)
 */

#include <tk/tkernel.h>

/*
 * Disable interrupt
 *	Clear mstatus.MIE and return the previous *disabled* state:
 *	  1 : interrupts were already disabled
 *	  0 : interrupts were enabled
 */
EXPORT UW disint(void)
{
	UW	prev;

	Asm("csrrci %0, mstatus, %1" : "=r"(prev) : "i"(MSTATUS_MIE));

	return (prev & MSTATUS_MIE) ? 0 : 1;
}

/*
 * Enable interrupt
 *	Restore the state saved by disint():
 *	  intsts != 0 : leave interrupts disabled
 *	  intsts == 0 : re-enable interrupts
 */
EXPORT void enaint( UW intsts )
{
	if ( intsts ) {
		Asm("csrci mstatus, %0" :: "i"(MSTATUS_MIE));
	} else {
		Asm("csrsi mstatus, %0" :: "i"(MSTATUS_MIE));
	}
}

#endif /* CPU_CORE_RV32 */
