/*
 *----------------------------------------------------------------------
 *    micro T-Kernel 3.00.07
 *
 *    Copyright (C) 2006-2024 by Ken Sakamura.
 *    This software is distributed under the T-License 2.2.
 *----------------------------------------------------------------------
 */

/*
 *	cpu_status.h (RV32I)
 *	CPU-dependent status definitions
 *
 *	Interrupt control uses mstatus.MIE (bit 3) instead of ARM basepri.
 */

#ifndef _SYSDEPEND_CPU_CORE_STATUS_
#define _SYSDEPEND_CPU_CORE_STATUS_

#include <tk/syslib.h>
#include <sys/sysdef.h>

#include "sysdepend.h"

/*
 * Critical section: disable interrupts, re-enable on exit.
 * On exit, dispatch if ctxtsk != schedtsk and dispatch not suppressed.
 */
#define BEGIN_CRITICAL_SECTION	{ UW _msts_ = disint();
#define END_CRITICAL_SECTION	if ( !isDI(_msts_)			\
				  && knl_ctxtsk != knl_schedtsk		\
				  && !knl_dispatch_disabled ) {		\
					knl_dispatch();			\
				}					\
				enaint(_msts_); }

/*
 * Interrupt disable section (no dispatch on exit)
 */
#define BEGIN_DISABLE_INTERRUPT	{ UW _msts_ = disint();
#define END_DISABLE_INTERRUPT	enaint(_msts_); }

#define ENABLE_INTERRUPT	{ Asm("csrsi mstatus, 8"); }
#define DISABLE_INTERRUPT	{ Asm("csrci mstatus, 8"); }

#define ENABLE_INTERRUPT_UPTO(level) { Asm("csrsi mstatus, 8"); }

/*
 * Task-independent status (ISR nesting counter)
 */
IMPORT W knl_taskindp;

Inline BOOL knl_isTaskIndependent(void)
{
	return (knl_taskindp > 0) ? TRUE : FALSE;
}
Inline void knl_EnterTaskIndependent(void)
{
	knl_taskindp++;
}
Inline void knl_LeaveTaskIndependent(void)
{
	knl_taskindp--;
}

#define ENTER_TASK_INDEPENDENT	{ knl_EnterTaskIndependent(); }
#define LEAVE_TASK_INDEPENDENT	{ knl_LeaveTaskIndependent(); }

/*
 * System state checks
 */

/* TRUE if called from task-independent (ISR) context */
#define in_indp()	( knl_isTaskIndependent() || knl_ctxtsk == NULL )

/* TRUE if dispatch is currently suppressed */
#define in_ddsp()	( knl_dispatch_disabled		\
			|| in_indp()			\
			|| isDI(knl_get_mstatus()) )

/* TRUE if CPU interrupt lock is active */
#define in_loc()	( isDI(knl_get_mstatus()) || in_indp() )

/* TRUE if in quasi-task context */
#define in_qtsk()	( knl_ctxtsk->sysmode > knl_ctxtsk->isysmode )

#endif /* _SYSDEPEND_CPU_CORE_STATUS_ */
