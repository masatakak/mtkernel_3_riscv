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
 *	exc_hdr.c (RV32I)
 *	Exception handler stubs
 *
 *	Default_Handler is defined in interrupt.c (shared by exc and int stubs).
 *	Additional named stubs may be added here for debugging.
 */

#include <tk/tkernel.h>

/* Default_Handler is defined in interrupt.c */
extern void Default_Handler(void);

/*
 * Instruction-address-misaligned fault stub
 */
WEAK_FUNC void InstructionMisaligned_Handler(void) { Default_Handler(); }

/*
 * Illegal instruction stub
 */
WEAK_FUNC void IllegalInstruction_Handler(void)    { Default_Handler(); }

/*
 * Load/store misaligned stub
 */
WEAK_FUNC void LoadMisaligned_Handler(void)        { Default_Handler(); }
WEAK_FUNC void StoreMisaligned_Handler(void)       { Default_Handler(); }

/*
 * Environment call (ecall) stub
 */
WEAK_FUNC void ECall_Handler(void)                 { Default_Handler(); }

#endif /* CPU_CORE_RV32I */
