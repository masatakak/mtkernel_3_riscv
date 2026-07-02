/*
 *----------------------------------------------------------------------
 *    micro T-Kernel 3.00
 *
 *    Copyright (C) 2006-2023 by Ken Sakamura.
 *    This software is distributed under the T-License 2.2.
 *----------------------------------------------------------------------
 */

/*
 *    tm_com.c
 *    T-Monitor Communication low-level device driver (QEMU RISC-V virt)
 *    NS16550A compatible UART at UART0_BASE.
 */

#include <tk/tkernel.h>

#if USE_TMONITOR
#include "../../libtm.h"

#ifdef QEMU_RISCV
#if TM_COM_SERIAL_DEV

/* NS16550A register offsets (byte access) */
#define UART_RBR	(UART0_BASE + 0x00)	/* Receiver Buffer  (read,  DLAB=0) */
#define UART_THR	(UART0_BASE + 0x00)	/* Transmit Holding (write, DLAB=0) */
#define UART_DLL	(UART0_BASE + 0x00)	/* Divisor Latch Low       (DLAB=1) */
#define UART_IER	(UART0_BASE + 0x01)	/* Interrupt Enable */
#define UART_DLM	(UART0_BASE + 0x01)	/* Divisor Latch High      (DLAB=1) */
#define UART_FCR	(UART0_BASE + 0x02)	/* FIFO Control (write) */
#define UART_LCR	(UART0_BASE + 0x03)	/* Line Control */
#define UART_MCR	(UART0_BASE + 0x04)	/* Modem Control */
#define UART_LSR	(UART0_BASE + 0x05)	/* Line Status */

#define LCR_DLAB	0x80			/* Divisor Latch Access Bit */
#define LCR_8N1		0x03			/* 8 data bits, no parity, 1 stop */

#define FCR_ENABLE	0x01			/* Enable FIFOs */
#define FCR_RX_RESET	0x02			/* Clear receive FIFO */
#define FCR_TX_RESET	0x04			/* Clear transmit FIFO */

#define LSR_DR		0x01			/* Data Ready */
#define LSR_THRE	0x20			/* Transmit Holding Register Empty */


EXPORT	void	tm_snd_dat( const UB* buf, INT size )
{
	while ( size-- > 0 ) {
		while ( (in_b(UART_LSR) & LSR_THRE) == 0 ) ;	/* wait for space */
		out_b(UART_THR, *buf++);
	}
}

EXPORT	void	tm_rcv_dat( UB* buf, INT size )
{
	while ( size-- > 0 ) {
		while ( (in_b(UART_LSR) & LSR_DR) == 0 ) ;	/* wait for data */
		*buf++ = in_b(UART_RBR);
	}
}

EXPORT	void	tm_com_init(void)
{
	out_b(UART_IER, 0x00);				/* disable UART interrupts */
	out_b(UART_LCR, LCR_DLAB);			/* enable divisor latch */
	out_b(UART_DLL, 0x01);				/* divisor (QEMU ignores the rate) */
	out_b(UART_DLM, 0x00);
	out_b(UART_LCR, LCR_8N1);			/* 8N1, DLAB=0 */
	out_b(UART_FCR, FCR_ENABLE | FCR_RX_RESET | FCR_TX_RESET);
	out_b(UART_MCR, 0x00);
}

#endif /* TM_COM_SERIAL_DEV */
#endif /* QEMU_RISCV */
#endif /* USE_TMONITOR */
