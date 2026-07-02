/*
 * Temporary test usermain for QEMU RISC-V virt bring-up verification.
 * (restore the weak stub after testing)
 */

#include <tk/tkernel.h>
#include <tm/tmonitor.h>

LOCAL ID	tskA, tskB;

LOCAL void task_a( INT stacd, void *exinf )
{
	INT	i;
	for ( i = 0; i < 3; i++ ) {
		tm_printf((UB*)"  [A] tick %d, waking B\n", i);
		tk_wup_tsk(tskB);		/* wake task B */
		tk_dly_tsk(200);		/* delay 200 ms (tests timer) */
	}
	tm_printf((UB*)"  [A] done\n");
	tk_exd_tsk();
}

LOCAL void task_b( INT stacd, void *exinf )
{
	INT	i;
	for ( i = 0; i < 3; i++ ) {
		tk_slp_tsk(TMO_FEVR);		/* sleep until woken by A */
		tm_printf((UB*)"  [B] woken %d\n", i);
	}
	tm_printf((UB*)"  [B] done\n");
	tk_exd_tsk();
}

EXPORT INT usermain( void )
{
	T_CTSK	ctsk;

	tm_putstring((UB*)"\n=== uT-Kernel 3.0 : QEMU RISC-V virt bring-up test ===\n");

	ctsk.exinf   = NULL;
	ctsk.tskatr  = TA_HLNG | TA_RNG0;
	ctsk.itskpri = 20;
	ctsk.stksz   = 1024;

	ctsk.task = (FP)task_b;
	tskB = tk_cre_tsk(&ctsk);

	ctsk.itskpri = 10;			/* higher priority than B */
	ctsk.task = (FP)task_a;
	tskA = tk_cre_tsk(&ctsk);

	tm_printf((UB*)"usermain: tskA=%d tskB=%d, starting...\n", tskA, tskB);

	tk_sta_tsk(tskB, 0);
	tk_sta_tsk(tskA, 0);

	tk_dly_tsk(2000);			/* let the tasks run */

	tm_putstring((UB*)"usermain: test complete\n");
	return 0;
}
