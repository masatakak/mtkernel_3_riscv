/*
 *----------------------------------------------------------------------
 *    micro T-Kernel 3.00.07
 *
 *    Copyright (C) 2006-2024 by Ken Sakamura.
 *    This software is distributed under the T-License 2.2.
 *----------------------------------------------------------------------
 */

/*
 *	svc_hook.S (RV32I)
 *	System call hook (td_hok_svc)
 *
 *	micro T-Kernel system calls are plain function calls (no trap), so
 *	they are hooked at link time: linking with -Wl,--wrap=tk_xxx sends
 *	every call to tk_xxx from another object file to __wrap_tk_xxx below,
 *	which reaches the real function as __real_tk_xxx. The SVC_HOOK lines
 *	are the list of wrapped calls; the build derives the --wrap options
 *	from them. Calls inside the kernel's own source file are not hooked.
 *
 *	With no hook set, a wrapper is a tail call to the real function.
 *	With a hook set (cpu_cntl.c), it does
 *
 *	    exinf = enter(fncd, &calinf, arg1, ..., arg5);
 *	    ret   = tk_xxx(arg1, ..., arg5);
 *	    leave(fncd, ret, exinf);
 *
 *	fncd is TFN_xxx (sys/svc/tkfncd.h). No system call has more than
 *	five arguments, all 32-bit (TK_SUPPORT_USEC is FALSE), so a0-a5 are
 *	forwarded unchanged. leave() is called only if enter() was, and is
 *	never called for tk_ext_tsk / tk_exd_tsk, which do not return.
 *	The hooks run in the caller's context (task or handler, with its
 *	MIE setting) and must not call a hooked system call themselves.
 *
 *	__real_tk_xxx is weak, so calls missing from the configuration
 *	(e.g. under TK_SUPPORT_REGOPS) still link; they return E_NOSPT.
 */

#include <sys/machine.h>
#ifdef CPU_CORE_RV32I

#define _in_asm_source_
#include <config.h>
#include <tk/errno.h>
#include <sys/svc/tkfncd.h>

#if USE_DBGSPT

/* Frame of knl_svc_hook (48 bytes, keeps sp 16-byte aligned) */
#define HF_A0		0		/* a0..a5: arguments, a0 = ret later */
#define HF_FN		24		/* real function */
#define HF_FNCD		28		/* function code */
#define HF_CALINF	32		/* TD_CALINF: ssp, fp */
#define HF_EXINF	40		/* enter() return value */
#define HF_RA		44
#define HF_SIZE		48

/*
 * Common body of all wrappers
 *   t0 = real function (0 if not linked), t1 = fncd, a0-a5 = arguments
 */
	.text
	.align	2
	.globl	knl_svc_hook
	.type	knl_svc_hook, @function
knl_svc_hook:
	beqz	t0, .Lnospt
	la	t2, knl_hook_svc_enterfn
	lw	t2, 0(t2)
	bnez	t2, .Lhook
	jr	t0				/* no hook: tail call */

.Lhook:
	addi	sp, sp, -HF_SIZE
	sw	a0, HF_A0 + 0(sp)
	sw	a1, HF_A0 + 4(sp)
	sw	a2, HF_A0 + 8(sp)
	sw	a3, HF_A0 + 12(sp)
	sw	a4, HF_A0 + 16(sp)
	sw	a5, HF_A0 + 20(sp)
	sw	t0, HF_FN(sp)
	sw	t1, HF_FNCD(sp)
	sw	ra, HF_RA(sp)
	addi	t3, sp, HF_SIZE
	sw	t3, HF_CALINF + 0(sp)		/* calinf.ssp = caller's sp */
	sw	s0, HF_CALINF + 4(sp)		/* calinf.fp  = caller's s0 */

	/* exinf = enter(fncd, &calinf, a0, ..., a5) */
	mv	a7, a5
	mv	a6, a4
	mv	a5, a3
	mv	a4, a2
	mv	a3, a1
	mv	a2, a0
	mv	a0, t1
	addi	a1, sp, HF_CALINF
	jalr	t2
	sw	a0, HF_EXINF(sp)

	/* ret = tk_xxx(a0, ..., a5) */
	lw	a0, HF_A0 + 0(sp)
	lw	a1, HF_A0 + 4(sp)
	lw	a2, HF_A0 + 8(sp)
	lw	a3, HF_A0 + 12(sp)
	lw	a4, HF_A0 + 16(sp)
	lw	a5, HF_A0 + 20(sp)
	lw	t0, HF_FN(sp)
	jalr	t0

	/* leave(fncd, ret, exinf), if the hook is still set */
	la	t2, knl_hook_svc_leavefn
	lw	t2, 0(t2)
	beqz	t2, 1f
	sw	a0, HF_A0(sp)
	mv	a1, a0
	lw	a0, HF_FNCD(sp)
	lw	a2, HF_EXINF(sp)
	jalr	t2
	lw	a0, HF_A0(sp)
1:
	lw	ra, HF_RA(sp)
	addi	sp, sp, HF_SIZE
	ret

.Lnospt:
	li	a0, E_NOSPT
	ret
	.size	knl_svc_hook, . - knl_svc_hook

/*
 * Wrapper for one system call
 */
.macro SVC_HOOK name, fncd
	.globl	__wrap_\name
	.weak	__real_\name
	.type	__wrap_\name, @function
__wrap_\name:
	lui	t0, %hi(__real_\name)
	addi	t0, t0, %lo(__real_\name)
	li	t1, \fncd
	j	knl_svc_hook
	.size	__wrap_\name, . - __wrap_\name
.endm

	SVC_HOOK tk_cre_tsk  TFN_CRE_TSK
	SVC_HOOK tk_del_tsk  TFN_DEL_TSK
	SVC_HOOK tk_sta_tsk  TFN_STA_TSK
	SVC_HOOK tk_ext_tsk  TFN_EXT_TSK
	SVC_HOOK tk_exd_tsk  TFN_EXD_TSK
	SVC_HOOK tk_ter_tsk  TFN_TER_TSK
	SVC_HOOK tk_dis_dsp  TFN_DIS_DSP
	SVC_HOOK tk_ena_dsp  TFN_ENA_DSP
	SVC_HOOK tk_chg_pri  TFN_CHG_PRI
	SVC_HOOK tk_rot_rdq  TFN_ROT_RDQ
	SVC_HOOK tk_rel_wai  TFN_REL_WAI
	SVC_HOOK tk_get_tid  TFN_GET_TID
	SVC_HOOK tk_ref_tsk  TFN_REF_TSK
	SVC_HOOK tk_sus_tsk  TFN_SUS_TSK
	SVC_HOOK tk_rsm_tsk  TFN_RSM_TSK
	SVC_HOOK tk_frsm_tsk TFN_FRSM_TSK
	SVC_HOOK tk_slp_tsk  TFN_SLP_TSK
	SVC_HOOK tk_wup_tsk  TFN_WUP_TSK
	SVC_HOOK tk_can_wup  TFN_CAN_WUP
	SVC_HOOK tk_dly_tsk  TFN_DLY_TSK
	SVC_HOOK tk_get_reg  TFN_GET_REG
	SVC_HOOK tk_set_reg  TFN_SET_REG
	SVC_HOOK tk_get_cpr  TFN_GET_CPR
	SVC_HOOK tk_set_cpr  TFN_SET_CPR
	SVC_HOOK tk_cre_sem  TFN_CRE_SEM
	SVC_HOOK tk_del_sem  TFN_DEL_SEM
	SVC_HOOK tk_sig_sem  TFN_SIG_SEM
	SVC_HOOK tk_wai_sem  TFN_WAI_SEM
	SVC_HOOK tk_ref_sem  TFN_REF_SEM
	SVC_HOOK tk_cre_mtx  TFN_CRE_MTX
	SVC_HOOK tk_del_mtx  TFN_DEL_MTX
	SVC_HOOK tk_loc_mtx  TFN_LOC_MTX
	SVC_HOOK tk_unl_mtx  TFN_UNL_MTX
	SVC_HOOK tk_ref_mtx  TFN_REF_MTX
	SVC_HOOK tk_cre_flg  TFN_CRE_FLG
	SVC_HOOK tk_del_flg  TFN_DEL_FLG
	SVC_HOOK tk_set_flg  TFN_SET_FLG
	SVC_HOOK tk_clr_flg  TFN_CLR_FLG
	SVC_HOOK tk_wai_flg  TFN_WAI_FLG
	SVC_HOOK tk_ref_flg  TFN_REF_FLG
	SVC_HOOK tk_cre_mbx  TFN_CRE_MBX
	SVC_HOOK tk_del_mbx  TFN_DEL_MBX
	SVC_HOOK tk_snd_mbx  TFN_SND_MBX
	SVC_HOOK tk_rcv_mbx  TFN_RCV_MBX
	SVC_HOOK tk_ref_mbx  TFN_REF_MBX
	SVC_HOOK tk_cre_mbf  TFN_CRE_MBF
	SVC_HOOK tk_del_mbf  TFN_DEL_MBF
	SVC_HOOK tk_snd_mbf  TFN_SND_MBF
	SVC_HOOK tk_rcv_mbf  TFN_RCV_MBF
	SVC_HOOK tk_ref_mbf  TFN_REF_MBF
	SVC_HOOK tk_cre_por  TFN_CRE_POR
	SVC_HOOK tk_del_por  TFN_DEL_POR
	SVC_HOOK tk_cal_por  TFN_CAL_POR
	SVC_HOOK tk_acp_por  TFN_ACP_POR
	SVC_HOOK tk_fwd_por  TFN_FWD_POR
	SVC_HOOK tk_rpl_rdv  TFN_RPL_RDV
	SVC_HOOK tk_ref_por  TFN_REF_POR
	SVC_HOOK tk_def_int  TFN_DEF_INT
	SVC_HOOK tk_ret_int  TFN_RET_INT
	SVC_HOOK tk_cre_mpl  TFN_CRE_MPL
	SVC_HOOK tk_del_mpl  TFN_DEL_MPL
	SVC_HOOK tk_get_mpl  TFN_GET_MPL
	SVC_HOOK tk_rel_mpl  TFN_REL_MPL
	SVC_HOOK tk_ref_mpl  TFN_REF_MPL
	SVC_HOOK tk_cre_mpf  TFN_CRE_MPF
	SVC_HOOK tk_del_mpf  TFN_DEL_MPF
	SVC_HOOK tk_get_mpf  TFN_GET_MPF
	SVC_HOOK tk_rel_mpf  TFN_REL_MPF
	SVC_HOOK tk_ref_mpf  TFN_REF_MPF
	SVC_HOOK tk_set_utc  TFN_SET_UTC
	SVC_HOOK tk_get_utc  TFN_GET_UTC
	SVC_HOOK tk_set_tim  TFN_SET_TIM
	SVC_HOOK tk_get_tim  TFN_GET_TIM
	SVC_HOOK tk_get_otm  TFN_GET_OTM
	SVC_HOOK tk_cre_cyc  TFN_CRE_CYC
	SVC_HOOK tk_del_cyc  TFN_DEL_CYC
	SVC_HOOK tk_sta_cyc  TFN_STA_CYC
	SVC_HOOK tk_stp_cyc  TFN_STP_CYC
	SVC_HOOK tk_ref_cyc  TFN_REF_CYC
	SVC_HOOK tk_cre_alm  TFN_CRE_ALM
	SVC_HOOK tk_del_alm  TFN_DEL_ALM
	SVC_HOOK tk_sta_alm  TFN_STA_ALM
	SVC_HOOK tk_stp_alm  TFN_STP_ALM
	SVC_HOOK tk_ref_alm  TFN_REF_ALM
	SVC_HOOK tk_ref_sys  TFN_REF_SYS
	SVC_HOOK tk_set_pow  TFN_SET_POW
	SVC_HOOK tk_ref_ver  TFN_REF_VER
	SVC_HOOK tk_def_ssy  TFN_DEF_SSY
	SVC_HOOK tk_ref_ssy  TFN_REF_SSY
	SVC_HOOK tk_opn_dev  TFN_OPN_DEV
	SVC_HOOK tk_cls_dev  TFN_CLS_DEV
	SVC_HOOK tk_rea_dev  TFN_REA_DEV
	SVC_HOOK tk_srea_dev TFN_SREA_DEV
	SVC_HOOK tk_wri_dev  TFN_WRI_DEV
	SVC_HOOK tk_swri_dev TFN_SWRI_DEV
	SVC_HOOK tk_wai_dev  TFN_WAI_DEV
	SVC_HOOK tk_sus_dev  TFN_SUS_DEV
	SVC_HOOK tk_get_dev  TFN_GET_DEV
	SVC_HOOK tk_ref_dev  TFN_REF_DEV
	SVC_HOOK tk_oref_dev TFN_OREF_DEV
	SVC_HOOK tk_lst_dev  TFN_LST_DEV
	SVC_HOOK tk_evt_dev  TFN_EVT_DEV
	SVC_HOOK tk_def_dev  TFN_DEF_DEV
	SVC_HOOK tk_ref_idv  TFN_REF_IDV

#endif /* USE_DBGSPT */
#endif /* CPU_CORE_RV32I */
