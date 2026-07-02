/*
 *----------------------------------------------------------------------
 *    micro T-Kernel 3.00
 *
 *    Copyright (C) 2006-2023 by Ken Sakamura.
 *    This software is distributed under the T-License 2.2.
 *----------------------------------------------------------------------
 */

#include <sys/machine.h>
#ifdef CPU_RISCV_VIRT

/*
 *	int_riscv_virt.c
 *
 *	Interrupt controller (PLIC : Platform Level Interrupt Controller)
 */

#include <tk/tkernel.h>

/*
 * Enable interrupt
 *	Set the PLIC source priority and unmask it for hart0 M-mode.
 */
EXPORT void EnableInt( UINT intno, INT level )
{
	UW	reg, bit;

	if ( intno == 0 || intno >= N_INTVEC ) return;		/* 0 is "no interrupt" */
	if ( level < INTPRI_LOWEST ) level = INTPRI_LOWEST;
	if ( level > INTPRI_HIGHEST ) level = INTPRI_HIGHEST;

	out_w(PLIC_PRIORITY(intno), (UW)level);

	bit = 1uL << (intno & 0x1F);
	reg = in_w(PLIC_MENABLE(intno));
	out_w(PLIC_MENABLE(intno), reg | bit);
}

/*
 * Disable interrupt
 */
EXPORT void DisableInt( UINT intno )
{
	UW	reg, bit;

	if ( intno == 0 || intno >= N_INTVEC ) return;

	bit = 1uL << (intno & 0x1F);
	reg = in_w(PLIC_MENABLE(intno));
	out_w(PLIC_MENABLE(intno), reg & ~bit);
}

/*
 * Clear Interrupt
 *	PLIC pending bits are cleared by claim/complete; nothing to do here.
 */
EXPORT void ClearInt( UINT intno )
{
	(void)intno;
}

/*
 * Issue EOI (complete) to Interrupt Controller
 */
EXPORT void EndOfInt( UINT intno )
{
	if ( intno == 0 || intno >= N_INTVEC ) return;

	out_w(PLIC_MCLAIM, intno);
}

/*
 * Check pending state for the associated interrupt
 */
EXPORT BOOL CheckInt( UINT intno )
{
	UW	data;

	if ( intno == 0 || intno >= N_INTVEC ) return FALSE;

	data = in_w(PLIC_PENDING(intno));
	return ( data & (1uL << (intno & 0x1F)) ) ? TRUE : FALSE;
}

#endif /* CPU_RISCV_VIRT */
