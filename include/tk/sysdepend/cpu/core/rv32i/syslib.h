/*
 *----------------------------------------------------------------------
 *    micro T-Kernel 3.00.07
 *
 *    Copyright (C) 2006-2024 by Ken Sakamura.
 *    This software is distributed under the T-License 2.2.
 *----------------------------------------------------------------------
 */

/*
 *	syslib.h
 *	micro T-Kernel System Library (RV32I core)
 *
 *	Interrupt control uses mstatus.MIE (bit 3).
 *	disint/enaint are defined in lib/libtk/sysdepend/cpu/core/rv32i/int_rv32i.c.
 */

#ifndef __TK_SYSLIB_DEPEND_CORE_H__
#define __TK_SYSLIB_DEPEND_CORE_H__

#include <tk/errno.h>
#include <sys/sysdef.h>

/*
 * Interrupt enable/disable via mstatus.MIE
 *   disint() clears MIE and returns old mstatus
 *   enaint() restores mstatus
 */
IMPORT UW  disint(void);
IMPORT void enaint(UW msts);

Inline BOOL isDI(UW msts)
{
	return (msts & MSTATUS_MIE) == 0;
}

#define DI(x)		( (x) = disint() )
#define EI(x)		( enaint(x) )
#define isDI(x)		isDI(x)

#define INTLEVEL_EI	0
#define INTLEVEL_DI	(-1)

/*
 * Memory-mapped I/O access
 */
Inline void out_w(UW port, UW data)	{ *(_UW *)port = data; }
Inline UW   in_w(UW port)		{ return *(_UW *)port; }
Inline void out_h(UW port, UH data)	{ *(_UH *)port = data; }
Inline UH   in_h(UW port)		{ return *(_UH *)port; }
Inline void out_b(UW port, UB data)	{ *(_UB *)port = data; }
Inline UB   in_b(UW port)		{ return *(_UB *)port; }

#endif /* __TK_SYSLIB_DEPEND_CORE_H__ */
