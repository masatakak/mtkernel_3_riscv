/*
 *----------------------------------------------------------------------
 *    micro T-Kernel 3.00
 *
 *    Copyright (C) 2006-2023 by Ken Sakamura.
 *    This software is distributed under the T-License 2.2.
 *----------------------------------------------------------------------
 */

/*
 *	syslib.h
 *
 *	micro T-Kernel System Library  (RV32 core depended)
 */

#ifndef __TK_SYSLIB_DEPEND_CORE_H__
#define __TK_SYSLIB_DEPEND_CORE_H__

#include <tk/errno.h>
#include <sys/sysdef.h>

/*----------------------------------------------------------------------*/
/*
 * CPU interrupt control for RV32.
 *	'intsts' represents the interrupt-disabled state:
 *	  disint()  Disable interrupt (clear mstatus.MIE).
 *	            Returns nonzero if interrupts were ALREADY disabled.
 *	  enaint()  Restore the interrupt state saved by disint().
 */

IMPORT UW disint( void );
IMPORT void enaint( UW intsts );

#define DI(intsts)	( (intsts) = (UINT)disint() )
#define EI(intsts)	( enaint((UW)intsts) )
#define isDI(intsts)	( (intsts) != 0 )

#endif /* __TK_SYSLIB_DEPEND_CORE_H__ */
