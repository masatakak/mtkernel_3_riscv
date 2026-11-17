/*
 *----------------------------------------------------------------------
 *    micro T-Kernel 3.00.07
 *
 *    Copyright (C) 2006-2024 by Ken Sakamura.
 *    This software is distributed under the T-License 2.2.
 *----------------------------------------------------------------------
 */

/*
 *	tkfncd.h
 *	System call function codes, passed as fncd to the td_hok_svc hooks
 *
 *	fncd = 0x80000000 | (number << 16) | (number of arguments << 8)
 *
 *	The layout follows T-Kernel 2.0, but the numbers are assigned in
 *	the order of include/tk/syscall.h and do not match T-Kernel 2.0.
 *	Usable from assembly (svc_hook.S).
 */

#ifndef __SYS_SVC_TKFNCD_H__
#define __SYS_SVC_TKFNCD_H__

#define TFN_NARGS(fncd)	(((fncd) >> 8) & 0xff)	/* number of arguments */

#define TFN_CRE_TSK     0x80010100
#define TFN_DEL_TSK     0x80020100
#define TFN_STA_TSK     0x80030200
#define TFN_EXT_TSK     0x80040000
#define TFN_EXD_TSK     0x80050000
#define TFN_TER_TSK     0x80060100
#define TFN_DIS_DSP     0x80070000
#define TFN_ENA_DSP     0x80080000
#define TFN_CHG_PRI     0x80090200
#define TFN_ROT_RDQ     0x800a0100
#define TFN_REL_WAI     0x800b0100
#define TFN_GET_TID     0x800c0000
#define TFN_REF_TSK     0x800d0200
#define TFN_SUS_TSK     0x800e0100
#define TFN_RSM_TSK     0x800f0100
#define TFN_FRSM_TSK    0x80100100
#define TFN_SLP_TSK     0x80110100
#define TFN_WUP_TSK     0x80120100
#define TFN_CAN_WUP     0x80130100
#define TFN_DLY_TSK     0x80140100
#define TFN_GET_REG     0x80150400
#define TFN_SET_REG     0x80160400
#define TFN_GET_CPR     0x80170300
#define TFN_SET_CPR     0x80180300
#define TFN_CRE_SEM     0x80190100
#define TFN_DEL_SEM     0x801a0100
#define TFN_SIG_SEM     0x801b0200
#define TFN_WAI_SEM     0x801c0300
#define TFN_REF_SEM     0x801d0200
#define TFN_CRE_MTX     0x801e0100
#define TFN_DEL_MTX     0x801f0100
#define TFN_LOC_MTX     0x80200200
#define TFN_UNL_MTX     0x80210100
#define TFN_REF_MTX     0x80220200
#define TFN_CRE_FLG     0x80230100
#define TFN_DEL_FLG     0x80240100
#define TFN_SET_FLG     0x80250200
#define TFN_CLR_FLG     0x80260200
#define TFN_WAI_FLG     0x80270500
#define TFN_REF_FLG     0x80280200
#define TFN_CRE_MBX     0x80290100
#define TFN_DEL_MBX     0x802a0100
#define TFN_SND_MBX     0x802b0200
#define TFN_RCV_MBX     0x802c0300
#define TFN_REF_MBX     0x802d0200
#define TFN_CRE_MBF     0x802e0100
#define TFN_DEL_MBF     0x802f0100
#define TFN_SND_MBF     0x80300400
#define TFN_RCV_MBF     0x80310300
#define TFN_REF_MBF     0x80320200
#define TFN_CRE_POR     0x80330100
#define TFN_DEL_POR     0x80340100
#define TFN_CAL_POR     0x80350500
#define TFN_ACP_POR     0x80360500
#define TFN_FWD_POR     0x80370500
#define TFN_RPL_RDV     0x80380300
#define TFN_REF_POR     0x80390200
#define TFN_DEF_INT     0x803a0200
#define TFN_RET_INT     0x803b0000
#define TFN_CRE_MPL     0x803c0100
#define TFN_DEL_MPL     0x803d0100
#define TFN_GET_MPL     0x803e0400
#define TFN_REL_MPL     0x803f0200
#define TFN_REF_MPL     0x80400200
#define TFN_CRE_MPF     0x80410100
#define TFN_DEL_MPF     0x80420100
#define TFN_GET_MPF     0x80430300
#define TFN_REL_MPF     0x80440200
#define TFN_REF_MPF     0x80450200
#define TFN_SET_UTC     0x80460100
#define TFN_GET_UTC     0x80470100
#define TFN_SET_TIM     0x80480100
#define TFN_GET_TIM     0x80490100
#define TFN_GET_OTM     0x804a0100
#define TFN_CRE_CYC     0x804b0100
#define TFN_DEL_CYC     0x804c0100
#define TFN_STA_CYC     0x804d0100
#define TFN_STP_CYC     0x804e0100
#define TFN_REF_CYC     0x804f0200
#define TFN_CRE_ALM     0x80500100
#define TFN_DEL_ALM     0x80510100
#define TFN_STA_ALM     0x80520200
#define TFN_STP_ALM     0x80530100
#define TFN_REF_ALM     0x80540200
#define TFN_REF_SYS     0x80550100
#define TFN_SET_POW     0x80560100
#define TFN_REF_VER     0x80570100
#define TFN_DEF_SSY     0x80580200
#define TFN_REF_SSY     0x80590200
#define TFN_OPN_DEV     0x805a0200
#define TFN_CLS_DEV     0x805b0200
#define TFN_REA_DEV     0x805c0500
#define TFN_SREA_DEV    0x805d0500
#define TFN_WRI_DEV     0x805e0500
#define TFN_SWRI_DEV    0x805f0500
#define TFN_WAI_DEV     0x80600500
#define TFN_SUS_DEV     0x80610100
#define TFN_GET_DEV     0x80620200
#define TFN_REF_DEV     0x80630200
#define TFN_OREF_DEV    0x80640200
#define TFN_LST_DEV     0x80650300
#define TFN_EVT_DEV     0x80660300
#define TFN_DEF_DEV     0x80670300
#define TFN_REF_IDV     0x80680100

#endif /* __SYS_SVC_TKFNCD_H__ */
