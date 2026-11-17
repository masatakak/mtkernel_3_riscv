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
 *	cpu_cntl.c (RV32I)
 *	CPU-dependent control
 *
 *	Dispatch trigger: write 1 to CLINT_MSIP (machine software interrupt).
 *	This is equivalent to ARM Cortex-M PendSV.
 */

#include "kernel.h"
#include "../../../sysdepend.h"
#include "cpu_task.h"

/* Temporary stack used by dispatcher when no task runs */
Noinit(EXPORT UB knl_tmp_stack[TMP_STACK_SIZE]);

/* Task-independent (ISR) nesting counter */
EXPORT W knl_taskindp = 0;

#if USE_DBGSPT
/* -------------------------------------------------------------------- */
/*
 * Task dispatch hook (td_hok_dsp)
 *
 *   void exec( ID tskid );                 task starts running
 *   void stop( ID tskid, UINT tskstat );   task stops running
 *
 * (micro T-Kernel 3.0 spec; no lsid argument, unlike T-Kernel 2.0.)
 * tskstat is the stopping task's new state: TTS_RDY when preempted,
 * TTS_WAI, TTS_SUS, TTS_WAS, TTS_DMT, or 0 (non-existent, tk_exd_tsk).
 *
 * Call sites: dispatch.S (knl_dispatch_saved -> stop, dispatch_switch ->
 * exec), reset_hdl.S (inline switch in _timer_entry_saved/_ext_entry_saved
 * -> stop + exec) and knl_force_dispatch() below (stop for an exiting task).
 * The hooks run with interrupts disabled (MIE=0), on the stack of the task
 * being stopped / started, and must not call any system call.
 */
EXPORT W  knl_hook_dsp_on = 0;	/* tested by dispatch.S / reset_hdl.S */
LOCAL  FP knl_hook_execfn = NULL;
LOCAL  FP knl_hook_stopfn = NULL;

EXPORT void knl_hook_dsp_stop( TCB *tcb )
{
	if ( knl_hook_stopfn != NULL ) {
		((void (*)(ID, UINT))knl_hook_stopfn)(
				tcb->tskid, (UINT)tcb->state << 1);
	}
}

EXPORT void knl_hook_dsp_exec( TCB *tcb )
{
	if ( knl_hook_execfn != NULL ) {
		((void (*)(ID))knl_hook_execfn)(tcb->tskid);
	}
}

/*
 * Set (hdsp != NULL) or cancel (hdsp == NULL) the task dispatch hook
 */
SYSCALL ER td_hok_dsp( CONST TD_HDSP *hdsp )
{
	BEGIN_DISABLE_INTERRUPT;
	if ( hdsp == NULL ) {
		knl_hook_dsp_on = 0;
		knl_hook_execfn = NULL;
		knl_hook_stopfn = NULL;
	} else {
		knl_hook_execfn = hdsp->exec;
		knl_hook_stopfn = hdsp->stop;
		knl_hook_dsp_on = 1;
	}
	END_DISABLE_INTERRUPT;

	return E_OK;
}

/* -------------------------------------------------------------------- */
/*
 * System call hook (td_hok_svc)
 *
 *   void *enter( FN fncd, TD_CALINF *calinf, ... );   before the call
 *   void leave( FN fncd, INT ret, void *exinf );        after the call
 *
 * fncd is TFN_xxx (sys/svc/tkfncd.h); "..." are the call's arguments.
 * enter's return value is passed to leave as exinf.
 * The hooks are called by the wrappers in svc_hook.S, which read the
 * two pointers below. Only tk_xxx calls are hooked, not td_xxx.
 */
EXPORT FP knl_hook_svc_enterfn = NULL;	/* read by svc_hook.S */
EXPORT FP knl_hook_svc_leavefn = NULL;

/*
 * Set (hsvc != NULL) or cancel (hsvc == NULL) the system call hook
 */
SYSCALL ER td_hok_svc( CONST TD_HSVC *hsvc )
{
	BEGIN_DISABLE_INTERRUPT;
	if ( hsvc == NULL ) {
		knl_hook_svc_enterfn = NULL;
		knl_hook_svc_leavefn = NULL;
	} else {
		/* leave first: a wrapper that sees enter set also sees leave */
		knl_hook_svc_leavefn = hsvc->leave;
		knl_hook_svc_enterfn = hsvc->enter;
	}
	END_DISABLE_INTERRUPT;

	return E_OK;
}
#endif /* USE_DBGSPT */

/* -------------------------------------------------------------------- */
/*
 * Set task register contents (tk_set_reg)
 *
 * Context frame: frame[0]=mepc, frame[1]=x1, frame[2..30]=x3..x31
 *   T_REGS.r[0]=x1, r[1]=x3, ..., r[29]=x31
 */
EXPORT void knl_set_reg( TCB *tcb, CONST T_REGS *regs, CONST T_EIT *eit, CONST T_CREGS *cregs )
{
	SStackFrame	*ssp;
	INT		i;

	ssp = (SStackFrame *)((cregs != NULL) ? cregs->ssp : tcb->tskctxb.ssp);

	if (regs != NULL) {
		ssp->frame[1] = regs->r[0];		/* x1 */
		for (i = 1; i < 30; i++) {
			ssp->frame[i + 1] = regs->r[i];/* x3..x31 */
		}
	}

	if (eit != NULL) {
		ssp->frame[FRAME_mepc] = (UW)eit->pc;
	}

	if (cregs != NULL) {
		tcb->tskctxb.ssp = cregs->ssp;
	}
}

/* -------------------------------------------------------------------- */
/*
 * Get task register contents (tk_get_reg)
 */
EXPORT void knl_get_reg( TCB *tcb, T_REGS *regs, T_EIT *eit, T_CREGS *cregs )
{
	SStackFrame	*ssp;
	INT		i;

	ssp = (SStackFrame *)tcb->tskctxb.ssp;

	if (regs != NULL) {
		regs->r[0] = ssp->frame[1];		/* x1 */
		for (i = 1; i < 30; i++) {
			regs->r[i] = ssp->frame[i + 1];/* x3..x31 */
		}
	}

	if (eit != NULL) {
		eit->pc       = (void *)ssp->frame[FRAME_mepc];
		eit->mstatus  = 0;
		eit->taskmode = 0;
	}

	if (cregs != NULL) {
		cregs->ssp = tcb->tskctxb.ssp;
	}
}

/* -------------------------------------------------------------------- */
/*
 * Trigger dispatch.
 *
 * QEMU / CLINT: Write 1 to CLINT MSIP.  The machine software interrupt
 *   fires immediately when MIE=1 (task context), or stays pending until
 *   mret when MIE=0 (ISR context).  ISR wrappers in reset_hdl.S clear
 *   MSIP and handle dispatch inline, so the deferred firing never occurs.
 *
 * SWC1 (no CLINT): Use ecall (M-mode environment call), which is a
 *   synchronous exception that fires regardless of MIE.
 *   - From task context: fires immediately → dispatch handler takes over.
 *   - From ISR context: ecall would nest inside the ISR, so we do nothing
 *     here; the ISR wrapper already performs an inline dispatch check after
 *     the C handler returns (see _timer_entry / _ext_int_entry in reset_hdl.S).
 */
/* SWC1: assembly dispatch helpers defined in dispatch.S */
#ifdef IOTE_SWC1
IMPORT void knl_swc1_force_dispatch(void);
IMPORT void knl_swc1_dispatch_asm(void);
#endif

EXPORT void knl_dispatch(void)
{
#ifdef IOTE_SWC1
	if (knl_taskindp == 0) {
		/* SWC1: ecall only traps when MIE=1 (non-standard behaviour).
		 * Tasks normally run with MIE=1, but set it explicitly to be safe. */
		Asm("csrsi mstatus, 8");	/* MIE=1 */
		Asm("ecall");
	}
	/* ISR context: inline dispatch in the timer ISR wrapper handles this. */
#else
	out_w(CLINT_MSIP, 1);
#endif
}

/* -------------------------------------------------------------------- */
/*
 * Force dispatch: mark no current task and trigger dispatch.
 * Called during kernel startup and when the running task terminates.
 * Always invoked from task (non-ISR) context.
 */
EXPORT void knl_force_dispatch(void)
{
#if USE_DBGSPT
	/* tk_ext_tsk / tk_exd_tsk: the dispatcher never sees the exiting
	 * task (ctxtsk is cleared below), so report its stop here. */
	if ( knl_hook_dsp_on && knl_ctxtsk != NULL ) {
		knl_hook_dsp_stop(knl_ctxtsk);
	}
#endif
	knl_dispatch_disabled = DDS_DISABLE_IMPLICIT;
	knl_ctxtsk = NULL;
#ifdef IOTE_SWC1
	/* SWC1: ecall only traps when MIE=1. Set MIE=1 before ecall.
	 * The dispatch handler re-enables interrupts via MSTATUS_MRET on mret. */
	Asm("csrsi mstatus, 8");	/* MIE=1 */
	Asm("ecall");
	for (;;) Asm("wfi");	/* unreachable */
#else
	out_w(CLINT_MSIP, 1);
	/* Enable interrupts so the pending MSIP can fire */
	Asm("csrsi mstatus, 8");
#endif
}

#endif /* CPU_CORE_RV32I */
