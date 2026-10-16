/*
 *----------------------------------------------------------------------
 *    micro T-Kernel 3.00.07
 *
 *    Copyright (C) 2006-2024 by Ken Sakamura.
 *    This software is distributed under the T-License 2.2.
 *----------------------------------------------------------------------
 */

/*
 *	tm_com.c
 *	T-Monitor Communication driver (SWC1 / SWC1 UART)
 *
 *	SWC1 UART register map (I/O base 0xC000_0000):
 *	  0xC000_FC00  TX char (W: enqueue; R: last written)
 *	  0xC000_FC04  TX FIFO full: bit[0]=1 → full (4-entry FIFO)
 *	  0xC000_FC08  Baud divisor = CPU_CLK / BAUD_RATE (R/W)
 *	  0xC000_FC0C  RX: [7:0]=char [8]=new [9]=overrun (RO)
 *	  0xC000_FC10  Echo suppress: 0=echo 1=no-echo (R/W)
 *
 *	All registers are 32-bit word accesses.
 */

#include <tk/tkernel.h>

#if USE_TMONITOR
#include "../../libtm.h"

#ifdef IOTE_SWC1
#if TM_COM_SERIAL_DEV

/* Typed register accessors (DIV must never be written) */
#define UART_TX()	(*((volatile UW *)SWC1_UART_TX))
#define UART_TXFUL()	(*((volatile UW *)SWC1_UART_TXFUL))
#define UART_RX()	(*((volatile UW *)SWC1_UART_RX))
#define UART_ECHO()	(*((volatile UW *)SWC1_UART_ECHO))

EXPORT void tm_snd_dat(const UB *buf, INT size)
{
	const UB *p;

	for (p = buf; size > 0; size--, p++) {
		/* Wait until TX FIFO has room */
		while (UART_TXFUL() & SWC1_UART_TX_FULL)
			;
		UART_TX() = (UW)*p;
	}
}

EXPORT void tm_rcv_dat(UB *buf, INT size)
{
	for (; size > 0; size--, buf++) {
		UW	val;

		/* Poll until a new byte is available */
		do {
			val = UART_RX();
		} while (!(val & SWC1_UART_RX_NEW));

		*buf = (UB)(val & 0xFFU);
	}
}

EXPORT void tm_com_init(void)
{
	/* Suppress RX echo so user keystrokes do not appear in TX printf output.
	 * Baud divisor (0xFC08) is never touched; mode pins control it. */
	UART_ECHO() = 1;
}

#endif /* TM_COM_SERIAL_DEV */
#endif /* IOTE_SWC1 */
#endif /* USE_TMONITOR */
