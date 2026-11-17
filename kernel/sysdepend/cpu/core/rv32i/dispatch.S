/*
 *----------------------------------------------------------------------
 *    micro T-Kernel 3.00.xx
 *
 *    Copyright (C) 2006-2024 by Ken Sakamura.
 *    This software is distributed under the T-License 2.2.
 *----------------------------------------------------------------------
 */

#include <sys/machine.h>
#ifdef CPU_CORE_RV32I

/*
 *  dispatch.S (RV32I)
 *  Dispatcher
 *
 *  ARM Cortex-M3 との対応関係:
 *    PendSV トリガ (SCB_ICSR書込み)    → Machine Software Interrupt (CLINT.msip[0]=1)
 *    ハードウェア自動保存 (R0-R3等)    → なし。全レジスタをソフトウェアで保存
 *    R4-R11, LR のみ手動保存           → x1(ra), x3-x31, mepc を全て手動保存
 *    bx lr (EXC_RETURN による例外復帰)  → mret
 *    basepri / PRIMASK                 → mstatus.MIE (bit3)
 *
 *  MSIP と ARM PendSV の対比:
 *    タスク文脈から knl_dispatch() を呼んだ場合:
 *      → msip=1 かつ MIE=1 のためその場で MSIP が発火
 *    タイマISR内から knl_dispatch() を呼んだ場合:
 *      → ISR中は MIE=0 のため msip=1 はペンディング状態になる
 *      → タイマISRが mret で復帰すると同時に MSIP が発火 (PendSV と同じ動作)
 */

#define _in_asm_source_

#include <sys/machine.h>
#include <config.h>
#include <sys/sysdef.h>
#include <sys/knldef.h>

#include "offset.h"

/*
 * コンテキストフレーム (タスクスタック上、低アドレスから高アドレスへ)
 *
 *  High Address  +------------+
 *                | x31 (t6)   |  +120
 *                | x30 (t5)   |  +116
 *                | x29 (t4)   |  +112
 *                | x28 (t3)   |  +108
 *                | x27 (s11)  |  +104
 *                | x26 (s10)  |  +100
 *                | x25 (s9)   |  +96
 *                | x24 (s8)   |  +92
 *                | x23 (s7)   |  +88
 *                | x22 (s6)   |  +84
 *                | x21 (s5)   |  +80
 *                | x20 (s4)   |  +76
 *                | x19 (s3)   |  +72
 *                | x18 (s2)   |  +68
 *                | x17 (a7)   |  +64
 *                | x16 (a6)   |  +60
 *                | x15 (a5)   |  +56
 *                | x14 (a4)   |  +52
 *                | x13 (a3)   |  +48
 *                | x12 (a2)   |  +44
 *                | x11 (a1)   |  +40  ← 新タスク初回実行時: exinf
 *                | x10 (a0)   |  +36  ← 新タスク初回実行時: stacd
 *                | x9  (s1)   |  +32
 *                | x8  (s0)   |  +28
 *                | x7  (t2)   |  +24
 *                | x6  (t1)   |  +20
 *                | x5  (t0)   |  +16
 *                | x4  (tp)   |  +12
 *                | x3  (gp)   |  +8
 *                | x1  (ra)   |  +4
 *  sp ->         | mepc       |  +0   ← mret の戻り先PC
 *  Low Address   +------------+
 *
 *  x2 (sp) はフレームに含まない → TCB.tskctxb.ssp に保存
 *  x0 (zero) は常に0のため保存不要
 *  ARM SStackFrame.pc 相当 = CTX_mepc (タスク関数アドレスまたは再開アドレス)
 *  ARM SStackFrame.r[0],[1] 相当 = CTX_x10(a0=stacd), CTX_x11(a1=exinf)
 */

#define CTX_SIZE    128         /* 32words (31regs + mepc)、16バイトアライメント */

#define CTX_mepc    (0  * 4)   /* 割込まれた PC (mret で使用) */
#define CTX_x1      (1  * 4)   /* ra  */
#define CTX_x3      (2  * 4)   /* gp  */
#define CTX_x4      (3  * 4)   /* tp  */
#define CTX_x5      (4  * 4)   /* t0  */
#define CTX_x6      (5  * 4)   /* t1  */
#define CTX_x7      (6  * 4)   /* t2  */
#define CTX_x8      (7  * 4)   /* s0/fp */
#define CTX_x9      (8  * 4)   /* s1  */
#define CTX_x10     (9  * 4)   /* a0  */
#define CTX_x11     (10 * 4)   /* a1  */
#define CTX_x12     (11 * 4)   /* a2  */
#define CTX_x13     (12 * 4)   /* a3  */
#define CTX_x14     (13 * 4)   /* a4  */
#define CTX_x15     (14 * 4)   /* a5  */
#define CTX_x16     (15 * 4)   /* a6  */
#define CTX_x17     (16 * 4)   /* a7  */
#define CTX_x18     (17 * 4)   /* s2  */
#define CTX_x19     (18 * 4)   /* s3  */
#define CTX_x20     (19 * 4)   /* s4  */
#define CTX_x21     (20 * 4)   /* s5  */
#define CTX_x22     (21 * 4)   /* s6  */
#define CTX_x23     (22 * 4)   /* s7  */
#define CTX_x24     (23 * 4)   /* s8  */
#define CTX_x25     (24 * 4)   /* s9  */
#define CTX_x26     (25 * 4)   /* s10 */
#define CTX_x27     (26 * 4)   /* s11 */
#define CTX_x28     (27 * 4)   /* t3  */
#define CTX_x29     (28 * 4)   /* t4  */
#define CTX_x30     (29 * 4)   /* t5  */
#define CTX_x31     (30 * 4)   /* t6  */
/* offset 124: パディング (CTX_SIZE=128 に合わせる) */

/*
 * mret 実行前に設定する mstatus 値
 *   bit 7  (MPIE) = 1  → mret で MIE が 1 に復元 (タスクは割込み許可)
 *   bit 12:11 (MPP) = 11 → M-mode で復帰
 *   bit 3  (MIE)  = 0  → mret 実行中は割込み禁止のまま
 *
 *   0x00001880 = bit12=1, bit11=1, bit7=1
 */
#define MSTATUS_MRET    0x00001880

    .text
    .align 2
    .globl knl_dispatch_entry
    .globl knl_dispatch_saved

/*------------------------------------------------------------------------
 * knl_dispatch_entry
 *
 *   Machine Software Interrupt (MSIP, mcause=3) のハンドラ。
 *   ARM Cortex-M3 の PendSV ハンドラに相当。
 *   vectored mtvec テーブルのエントリ [3] からジャンプされる。
 *
 *   入口条件:
 *     mstatus.MIE = 0  (ハードウェアが自動クリア)
 *     mepc           = 割込まれたタスクの PC
 *     全レジスタ       = 割込まれたタスクの値
 *     mscratch       = 0  (リセットハンドラで初期化済み)
 *
 *   重要: ARM と違い RISC-V はハードウェアがレジスタを自動保存しない。
 *         t0 を mscratch で退避してから全レジスタをフレームに保存する。
 *------------------------------------------------------------------------*/
knl_dispatch_entry:

/* ================================================================
 * [A] MSIP クリア (QEMU / CLINT のみ)
 *     ARM の "ICSR_PENDSVCLR" 書込みに相当。
 *     mret 後に再発火しないよう、最初にクリアする。
 *     SWC1 は CLINT を持たないためスキップ。
 *
 *     スクラッチレジスタがまだないため mscratch に t0 を退避して使用。
 * ================================================================ */
    csrw    mscratch, t0                /* t0 の元値を mscratch へ退避 */
#ifndef IOTE_SWC1
    lui     t0, %hi(CLINT_MSIP)        /* t0 = CLINT_MSIP の上位アドレス */
    sw      zero, %lo(CLINT_MSIP)(t0)  /* CLINT.msip[0] = 0 */
#endif

/* ================================================================
 * [B] コンテキストフレーム確保 & 全レジスタ保存
 *     ARM: "push {r4-r11}; push {lr}" 相当だが全レジスタ保存。
 *     ★ この段階では一切のレジスタ値を破壊してはいけない ★
 *        (Step[C] の dispatch_disabled 設定はここより後)
 * ================================================================ */
    addi    sp, sp, -CTX_SIZE          /* スタック上にフレームを確保 */

    /* mepc を保存 (mret の戻り先PC。ARM の SStackFrame.pc 相当) */
    csrr    t0, mepc                   /* t0 = mepc (t0は既に mscratch に退避済み) */
    sw      t0,  CTX_mepc(sp)

    /* 汎用レジスタを保存 */
    sw      x1,  CTX_x1(sp)           /* ra  */
    sw      x3,  CTX_x3(sp)           /* gp  */
    sw      x4,  CTX_x4(sp)           /* tp  */
    csrr    t0, mscratch               /* t0 の元値を mscratch から回収 */
    sw      t0,  CTX_x5(sp)           /* t0 (元値) を保存 */
    sw      x6,  CTX_x6(sp)           /* t1  */
    sw      x7,  CTX_x7(sp)           /* t2  */
    sw      x8,  CTX_x8(sp)           /* s0/fp */
    sw      x9,  CTX_x9(sp)           /* s1  */
    sw      x10, CTX_x10(sp)          /* a0  */
    sw      x11, CTX_x11(sp)          /* a1  */
    sw      x12, CTX_x12(sp)          /* a2  */
    sw      x13, CTX_x13(sp)          /* a3  */
    sw      x14, CTX_x14(sp)          /* a4  */
    sw      x15, CTX_x15(sp)          /* a5  */
    sw      x16, CTX_x16(sp)          /* a6  */
    sw      x17, CTX_x17(sp)          /* a7  */
    sw      x18, CTX_x18(sp)          /* s2  */
    sw      x19, CTX_x19(sp)          /* s3  */
    sw      x20, CTX_x20(sp)          /* s4  */
    sw      x21, CTX_x21(sp)          /* s5  */
    sw      x22, CTX_x22(sp)          /* s6  */
    sw      x23, CTX_x23(sp)          /* s7  */
    sw      x24, CTX_x24(sp)          /* s8  */
    sw      x25, CTX_x25(sp)          /* s9  */
    sw      x26, CTX_x26(sp)          /* s10 */
    sw      x27, CTX_x27(sp)          /* s11 */
    sw      x28, CTX_x28(sp)          /* t3  */
    sw      x29, CTX_x29(sp)          /* t4  */
    sw      x30, CTX_x30(sp)          /* t5  */
    sw      x31, CTX_x31(sp)          /* t6  */
    /* ここから t0,t1 (x5,x6) はスクラッチとして自由に使える */

/*
 * knl_swc1_force_dispatch  [SWC1 only]
 *   Called from knl_force_dispatch() when ctxtsk is already NULL and
 *   dispatch_disabled is already set.  Bypasses the ecall trigger entirely
 *   (SWC1 ecall does not reliably cause a trap to _exception_handler) and
 *   falls straight into dispatch_no_task / dispatch_wait.
 *   Never returns.
 *
 * knl_swc1_dispatch_asm  [SWC1 only]
 *   Called from knl_dispatch() in task context (knl_taskindp == 0).
 *   Saves the full GPR context on the task stack, sets CTX_mepc = ra so that
 *   mret "returns" to the instruction after the call in knl_dispatch(), saves
 *   sp to the current task TCB, then falls into dispatch_no_task / dispatch_wait.
 *   Returns (via mret inside dispatch_switch / [H]) to knl_dispatch()'s caller.
 */
#ifdef IOTE_SWC1
    .globl  knl_swc1_force_dispatch
knl_swc1_force_dispatch:
    csrci   mstatus, 0x8            /* MIE=0 while we manipulate state */
    j       dispatch_no_task        /* go directly to the wait loop */

    .globl  knl_swc1_dispatch_asm
knl_swc1_dispatch_asm:
    /* Allocate context frame on the TASK stack */
    addi    sp, sp, -CTX_SIZE

    /* CTX_mepc = ra (return address inside knl_dispatch, i.e. after this call).
     * mret will resume execution there so knl_dispatch() returns to its caller. */
    sw      x1,  CTX_mepc(sp)

    /* Save all GPRs */
    sw      x1,  CTX_x1(sp)
    sw      x3,  CTX_x3(sp)
    sw      x4,  CTX_x4(sp)
    sw      x5,  CTX_x5(sp)
    sw      x6,  CTX_x6(sp)
    sw      x7,  CTX_x7(sp)
    sw      x8,  CTX_x8(sp)
    sw      x9,  CTX_x9(sp)
    sw      x10, CTX_x10(sp)
    sw      x11, CTX_x11(sp)
    sw      x12, CTX_x12(sp)
    sw      x13, CTX_x13(sp)
    sw      x14, CTX_x14(sp)
    sw      x15, CTX_x15(sp)
    sw      x16, CTX_x16(sp)
    sw      x17, CTX_x17(sp)
    sw      x18, CTX_x18(sp)
    sw      x19, CTX_x19(sp)
    sw      x20, CTX_x20(sp)
    sw      x21, CTX_x21(sp)
    sw      x22, CTX_x22(sp)
    sw      x23, CTX_x23(sp)
    sw      x24, CTX_x24(sp)
    sw      x25, CTX_x25(sp)
    sw      x26, CTX_x26(sp)
    sw      x27, CTX_x27(sp)
    sw      x28, CTX_x28(sp)
    sw      x29, CTX_x29(sp)
    sw      x30, CTX_x30(sp)
    sw      x31, CTX_x31(sp)

    /* dispatch_disabled = 1 */
    la      t0, knl_dispatch_disabled
    li      t1, 1
    sw      t1, 0(t0)

    /* Save sp to current task TCB, clear ctxtsk */
    la      t0, knl_ctxtsk
    lw      t1, 0(t0)
    beqz    t1, dispatch_no_task    /* ctxtsk already NULL, skip save */
    sw      sp, TCB_tskctxb + CTXB_ssp(t1)
    sw      zero, 0(t0)             /* ctxtsk = NULL */
    j       dispatch_no_task        /* switch to tmp_stack and wait */
#endif /* IOTE_SWC1 */

/*
 * knl_dispatch_saved:
 *   SWC1 ecall パスの合流点。
 *   _exception_handler が SAVE_CTX + mepc+=4 を済ませてここにジャンプする。
 *   MSIP パスも[B]の保存完了後ここに落ちてくる。
 */
knl_dispatch_saved:

/* ================================================================
 * [C] ディスパッチ禁止フラグをセット
 *     ARM: "str r1, [r0]  // dispatch_disabled = 1" 相当
 *     全レジスタ保存後に行うことで [B] でのレジスタ破壊を防ぐ
 * ================================================================ */
    la      t0, knl_dispatch_disabled
    li      t1, 1
    sw      t1, 0(t0)                  /* dispatch_disabled = 1 */

/* ================================================================
 * [D] 現タスク(ctxtsk)の sp を TCB に保存
 *     ARM: "str sp, [r1, #TCB_tskctxb + CTXB_ssp]" 相当
 * ================================================================ */
    la      t0, knl_ctxtsk
    lw      t1, 0(t0)                  /* t1 = ctxtsk */
    beqz    t1, dispatch_no_task       /* ctxtsk == NULL なら保存不要 */

    sw      sp, TCB_tskctxb + CTXB_ssp(t1)  /* TCB[ctxtsk].ssp = sp */
    sw      zero, 0(t0)                /* ctxtsk = NULL */

#if USE_DBGSPT
    /* td_hok_dsp stop hook (cpu_cntl.c). Runs on the old task's stack,
     * below its saved frame; all registers are already saved. */
    la      t0, knl_hook_dsp_on
    lw      t0, 0(t0)
    beqz    t0, dispatch_no_task
    mv      a0, t1                     /* a0 = old TCB */
    call    knl_hook_dsp_stop
#endif

/* ================================================================
 * [E] テンポラリスタックへ切り替え
 *     ARM: "ldr sp, =(knl_tmp_stack + TMP_STACK_SIZE)" 相当
 *     実行タスクがない間はこのスタックで動作する
 * ================================================================ */
dispatch_no_task:
    la      t0, knl_tmp_stack
    li      t1, TMP_STACK_SIZE
    add     sp, t0, t1                 /* sp = &knl_tmp_stack[TMP_STACK_SIZE] */

/* ================================================================
 * [F] schedtsk が設定されるまでの待機ループ
 *     ARM: dispatch_110 ラベルのループ相当
 *
 *     s0-s2 は [B] でフレームに保存済みなのでスクラッチとして使える。
 *
 *     割込み制御の方針:
 *       MIE=0: schedtsk チェックをアトミックに行う
 *       MIE=1: wfi で割込みを待つ / スピン中に割込みを受け付ける
 *       wfi 中に MSIP が再発火しないよう mie.MSIE を一時無効にする
 * ================================================================ */
    la      s0, knl_ctxtsk             /* s0 = &knl_ctxtsk  (ループ中は不変) */
    la      s1, knl_schedtsk           /* s1 = &knl_schedtsk */
    la      s2, knl_lowpow_discnt      /* s2 = &knl_lowpow_discnt */

dispatch_wait:
    csrci   mstatus, 0x8               /* MIE=0: schedtsk チェックをアトミックに */

    lw      t1, 0(s1)                  /* t1 = schedtsk */
    bnez    t1, dispatch_switch        /* schedtsk != NULL → コンテキスト切替へ */

    /* 実行可能なタスクなし */
    lw      t2, 0(s2)                  /* t2 = lowpow_discnt */
    bnez    t2, dispatch_spin          /* 省電力禁止中はスピン */

    /* 省電力待機 (ARM の "bleq Csym(low_pow)" 相当)
     *   QEMU/CLINT: wfi 中にタイマISRが msip=1 をセットしても MSIE=0 なら再入しない。
     *   SWC1: CLINT/MSIP なし。MSIE の操作は不要 (MSIP は存在しない)。 */
#ifndef IOTE_SWC1
    csrci   mie, (1 << 3)             /* mie.MSIE=0 (再入防止) */
#endif
    csrsi   mstatus, 0x8               /* MIE=1 (タイマ割込みを受け付ける) */
    call    low_pow                    /* wfi 実行。タイマ割込みで復帰 */
#ifndef IOTE_SWC1
    csrsi   mie, (1 << 3)             /* mie.MSIE=1 (再入許可を戻す) */
#endif
    j       dispatch_wait              /* ループ先頭で MIE を 0 にしてチェック */

dispatch_spin:
    csrsi   mstatus, 0x8               /* MIE=1 でスピン */
    j       dispatch_wait

/* ================================================================
 * [G] コンテキストスイッチ: schedtsk へ切り替え
 *     ARM: dispatch_120 ラベル相当
 *     t1 = schedtsk (dispatch_wait で取得済み、MIE=0のため有効)
 * ================================================================ */
dispatch_switch:
    sw      t1, 0(s0)                  /* ctxtsk = schedtsk */

    /* 新タスクのスタックポインタを TCB から復元
     *   ARM: "ldr sp, [r8, #TCB_tskctxb + CTXB_ssp]" 相当 */
    lw      sp, TCB_tskctxb + CTXB_ssp(t1)

#if USE_DBGSPT
    /* td_hok_dsp exec hook (cpu_cntl.c). Runs on the new task's stack,
     * below its saved frame (not on the 256-byte knl_tmp_stack); MIE=0.
     * Nothing below depends on the t/a registers it clobbers. */
    la      t0, knl_hook_dsp_on
    lw      t0, 0(t0)
    beqz    t0, 1f
    mv      a0, t1                     /* a0 = new TCB */
    call    knl_hook_dsp_exec
1:
#endif

/* ================================================================
 * [H] 新タスクのコンテキストを復元して復帰
 *     ARM: "pop {r4-r11}; pop {lr}; msr basepri,r1; bx lr" 相当
 *
 *     復元順序の制約:
 *       1. dispatch_disabled=0 と mepc/mstatus 設定は t0 使用前に行う
 *       2. addi sp, sp, CTX_SIZE は全 lw 完了後 (sp を介したアクセスが終わるまで待つ)
 *       3. t0(x5) は最後に復元する (直前まで一時レジスタとして使うため)
 * ================================================================ */

    /* ディスパッチ禁止フラグをクリア (t0 がまだ使える段階で実施) */
    la      t0, knl_dispatch_disabled
    sw      zero, 0(t0)                /* dispatch_disabled = 0 */

    /* mret 用に mepc と mstatus を設定 */
    lw      t0, CTX_mepc(sp)
    csrw    mepc, t0                   /* mepc = 新タスクの再開アドレス */

    li      t0, MSTATUS_MRET           /* MPIE=1, MPP=M-mode */
    csrw    mstatus, t0                /* mret で MIE=1 になる */

    /* 汎用レジスタを復元 (t0=x5 は最後) */
    lw      x1,  CTX_x1(sp)           /* ra  */
    lw      x3,  CTX_x3(sp)           /* gp  */
    lw      x4,  CTX_x4(sp)           /* tp  */
    lw      x6,  CTX_x6(sp)           /* t1  */
    lw      x7,  CTX_x7(sp)           /* t2  */
    lw      x8,  CTX_x8(sp)           /* s0/fp */
    lw      x9,  CTX_x9(sp)           /* s1  */
    lw      x10, CTX_x10(sp)          /* a0  */
    lw      x11, CTX_x11(sp)          /* a1  */
    lw      x12, CTX_x12(sp)          /* a2  */
    lw      x13, CTX_x13(sp)          /* a3  */
    lw      x14, CTX_x14(sp)          /* a4  */
    lw      x15, CTX_x15(sp)          /* a5  */
    lw      x16, CTX_x16(sp)          /* a6  */
    lw      x17, CTX_x17(sp)          /* a7  */
    lw      x18, CTX_x18(sp)          /* s2  */
    lw      x19, CTX_x19(sp)          /* s3  */
    lw      x20, CTX_x20(sp)          /* s4  */
    lw      x21, CTX_x21(sp)          /* s5  */
    lw      x22, CTX_x22(sp)          /* s6  */
    lw      x23, CTX_x23(sp)          /* s7  */
    lw      x24, CTX_x24(sp)          /* s8  */
    lw      x25, CTX_x25(sp)          /* s9  */
    lw      x26, CTX_x26(sp)          /* s10 */
    lw      x27, CTX_x27(sp)          /* s11 */
    lw      x28, CTX_x28(sp)          /* t3  */
    lw      x29, CTX_x29(sp)          /* t4  */
    lw      x30, CTX_x30(sp)          /* t5  */
    lw      x31, CTX_x31(sp)          /* t6  */
    lw      x5,  CTX_x5(sp)           /* t0  ← 最後に復元 */

    addi    sp, sp, CTX_SIZE           /* フレーム解放 (全 lw 完了後に実施) */

    /* 新タスクへ復帰
     *   mret 動作:
     *     MIE  ← MPIE = 1   (タスクは割込み許可で再開)
     *     MPIE ← 1 (固定)
     *     PC   ← mepc        (タスクの再開アドレス or 新タスクの関数エントリ)
     *     権限 ← MPP = M-mode
     *   新規タスク初回実行時:
     *     mepc = タスク関数アドレス、a0 = stacd、a1 = exinf */
    mret

#endif /* CPU_CORE_RV32I */
