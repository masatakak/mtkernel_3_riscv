/*
 *----------------------------------------------------------------------
 *    micro T-Kernel 3.00.07
 *
 *    Copyright (C) 2006-2024 by Ken Sakamura.
 *    This software is distributed under the T-License 2.2.
 *----------------------------------------------------------------------
 */

#include <sys/machine.h>
#ifdef CPU_CORE_RV32I

/*
 *	int_rv32i.c
 *	Interrupt controller (RV32I / PLIC)
 */

#include <tk/tkernel.h>

/*
 * Disable interrupts — clears mstatus.MIE, returns old mstatus
 * Called by DI() macro in syslib.h.
 */
EXPORT UW disint(void)
{
	UW	msts;
	Asm("csrrci %0, mstatus, 8" : "=r"(msts));
	return msts;
}

/*
 * Restore interrupt state from value returned by disint()
 * Called by EI() macro in syslib.h.
 */
EXPORT void enaint(UW msts)
{
	Asm("csrw mstatus, %0" :: "r"(msts));
}

/*
 * Set CPU interrupt mask level (simplified: 0=enable, -1=disable)
 */
EXPORT void SetCpuIntLevel(INT level)
{
	if (level < 0) {
		Asm("csrci mstatus, 8");
	} else {
		Asm("csrsi mstatus, 8");
	}
}

/*
 * Get CPU interrupt mask level
 */
EXPORT INT GetCpuIntLevel(void)
{
	UW	msts;
	Asm("csrr %0, mstatus" : "=r"(msts));
	return (msts & MSTATUS_MIE) ? INTLEVEL_EI : INTLEVEL_DI;
}

/*
 * Enable external interrupt (PLIC)
 */
EXPORT void EnableInt(UINT intno, INT level)
{
	UW	mask;
	UW	imask;

	if (intno == 0 || intno >= (UINT)N_INTVEC) return;

	DI(imask);

	/* Set priority (1 = lowest non-zero) */
	out_w(PLIC_PRIORITY(intno), (UW)(level > 0 ? level : 1));

	/* Enable in M-mode context 0 */
	mask = in_w(PLIC_ENABLE(PLIC_CTX_M) + (intno / 32) * 4);
	mask |= (1U << (intno % 32));
	out_w(PLIC_ENABLE(PLIC_CTX_M) + (intno / 32) * 4, mask);

	/* Threshold = 0 (allow all priorities) */
	out_w(PLIC_THRESHOLD(PLIC_CTX_M), 0);

	EI(imask);
}

/*
 * Disable external interrupt (PLIC)
 */
EXPORT void DisableInt(UINT intno)
{
	UW	mask;
	UW	imask;

	if (intno == 0 || intno >= (UINT)N_INTVEC) return;

	DI(imask);
	mask = in_w(PLIC_ENABLE(PLIC_CTX_M) + (intno / 32) * 4);
	mask &= ~(1U << (intno % 32));
	out_w(PLIC_ENABLE(PLIC_CTX_M) + (intno / 32) * 4, mask);
	EI(imask);
}

/*
 * Clear pending external interrupt (not applicable for PLIC — cleared via claim)
 */
EXPORT void ClearInt(UINT intno)
{
	(void)intno;
}

/*
 * Check if interrupt is pending in PLIC
 */
EXPORT BOOL CheckInt(UINT intno)
{
	if (intno == 0 || intno >= (UINT)N_INTVEC) return FALSE;
	return (in_w(PLIC_PENDING + (intno / 32) * 4) >> (intno % 32)) & 1;
}

#endif /* CPU_CORE_RV32I */
