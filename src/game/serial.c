/* Wacky Wheels 1.1 (WW.EXE): the game's C, rebuilt to compile to the same bytes. It was one source file; tools/ww.py joins
 * the files of this folder in the order of files.txt before Watcom compiles them. src/check.sh compiles and compares.
 * The names are ours: analysis/ww_names.txt has their addresses and how sure they are.
 *
 * serial.c: the serial port. */
#include <conio.h>
#include <dos.h>
#include <i86.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>

#include "defs.h"
#include "structs.h"
#include "globals.h"

/* ---- the checksum of a message: the public-domain CRC with a table */

/* 0x10260 */
unsigned short crchware(unsigned short data, unsigned short genpoly, unsigned short accum)
{
    static short i;

    data <<= 8;
    for (i = 8; i > 0; i--) {
        if ((data ^ accum) & 0x8000)
            accum = (accum << 1) ^ genpoly;
        else
            accum <<= 1;
        data <<= 1;
    }
    return accum;
}

/* 0x10298 */
void mk_crctbl(unsigned short poly)
{
    unsigned short i;

    for (i = 0; i < 256; i++)
        crctbl[i] = crchware(i, poly, 0);
}

/* 0x102cc */
unsigned short crcupdate(unsigned short accum, unsigned short data)
{
    /* stays static: findings/matching-notes.md */
    static short comb_val;

    comb_val = (accum >> 8) ^ data;
    accum = (accum << 8) ^ crctbl[comb_val];
    return accum;
}

/* ---- the port */

extern void (__interrupt __far *oldcomvec)();

void __interrupt __far com_isr(void);
void __interrupt __far com_isr_fifo(void);
void disable_ints(void);
void enable_ints(void);
void TS_SetTaskRate(int, int);

/* 0x102f4: sets up the port: `baud` with 8 bits and no parity, the interrupts, and the FIFO of a 16550. 14400 becomes 19200 */
void com_open(short port, short irq, short baud, short comnum)
{
    unsigned rate;
    short iir;
    unsigned short mcr;

    mk_crctbl(0x1021);
    txcount = 0;
    txtail = 0;
    txhead = 0;
    rxcount = 0;
    rxtail = 0;
    rxhead = 0;
    comport = port;
    comirq = irq;
    comregs.w.ax = 0xf3;
    comregs.w.dx = comnum - 1;
    rate = baud;
    int386(0x14, &comregs, &comregs);
    if (rate == 14400)
        rate = 19200;
    rate = 1843200UL / (rate * 16);
    outp(comport + UART_LCR, 0x80);
    outp(comport + UART_IER, 0);
    {
        int divisor = (unsigned char)rate;

        outp(comport, divisor);
    }
    outp(comport + UART_LCR, 3);
    outp(comport + UART_FCR, 0x41);
    iir = inp(comport + UART_IIR) & 0xf8;
    if (iir == 0xc0) {
        uarttype = 1;
        hasfifo = 1;
    } else {
        uarttype = 2;
        hasfifo = 0;
        outp(comport + UART_FCR, 0);
    }
    outp(comport + UART_IER, 0);
    mcr = inp(comport + UART_MCR);
    mcr &= ~0x1b;
    iir = mcr | 0x0b;
    outp(comport + UART_MCR, iir);
    inp(comport);
    inp(comport + UART_IIR);
    comvec = comirq + 8;
    oldcomvec = _dos_getvect(comvec);
    if (!hasfifo)
        _dos_setvect(comvec, com_isr);
    else
        _dos_setvect(comvec, com_isr_fifo);
    {
        int mask = ~(1 << comirq);

        outp(PIC_MASK, inp(PIC_MASK) & mask);
    }
    disable_ints();
    outp(comport + UART_IER, 7);
    outp(PIC_COMMAND, 0xc2);
    enable_ints();
}

/* 0x104fc: the "terminal ready" line: off makes a modem hang up */
void com_dtr_off(void)
{
    outp(comport + UART_MCR, inp(comport + UART_MCR) & ~1);
}

/* 0x1051c */
void com_dtr_on(void)
{
    outp(comport + UART_MCR, inp(comport + UART_MCR) | 1);
}

/* 0x1053c */
void com_close(void)
{
    outp(comport + UART_IER, 0);
    outp(comport + UART_MCR, 0);
    outp(comport + UART_FCR, 0);
    outp(PIC_MASK, inp(PIC_MASK) | (1 << comirq));
    _dos_setvect(comvec, oldcomvec);
    if (comdelay)
        TS_SetTaskRate(comtask, 1);
}

/* 0x105b0: a byte that came in, or -1 */
short com_getc(void)
{
    short c;

    if (rxcount == 0)
        return -1;
    c = rxbuf[rxtail++];
    rxcount--;
    if (rxtail >= COM_BUF)
        rxtail = 0;
    return c;
}

short com_getc_x(void);               /* the same function, for the calls of it */
#pragma aux com_getc_x "com_getc_"

/* 0x105fc: sends a byte, or puts it in the queue; comdelay: waits so many ticks after each */
void com_putc(char c)
{
    short out;

    txbuf[txhead++] = c;
    txcount++;
    if (txhead >= COM_BUF)
        txhead = 0;
    if ((inp(comport + UART_LSR) & 0x40) && txcount != 0) {
        out = txbuf[txtail++];
        txcount--;
        if (txtail >= COM_BUF)
            txtail = 0;
        outp(comport, out);
    }
    if (comdelay) {
        comticks = 0;
        while (comticks < comdelay)
            ;
    }
}

/* 0x106c8: the interrupt: a byte came in, one can go out, or the line has an error */
void __interrupt __far com_isr(void)
{
    short b;

    for (;;) {
        switch (inp(comport + UART_IIR) & 7) {
        case UART_RECEIVED:
            rxints++;
            b = inp(comport);
            rxbuf[rxhead++] = b;
            rxcount++;
            if (rxhead >= COM_BUF)
                rxhead = 0;
            break;
        case UART_CAN_SEND:
            txints++;
            if (txcount != 0) {
                b = txbuf[txtail++];
                txcount--;
                if (txtail >= COM_BUF)
                    txtail = 0;
                outp(comport, b);
            }
            break;
        case UART_LINE:
            lsr = inp(comport + UART_LSR);
            if (lsr & 2)
                overruns++;
            if (lsr & 4)
                parityerrs++;
            if (lsr & 8)
                framingerrs++;
            if (lsr & 0x10)
                breaks++;
            break;
        default:
            goto done;
        }
    }
done:
    outp(PIC_COMMAND, 0x20);
}

/* 0x10810: the same for a port with a FIFO: more bytes at a time */
void __interrupt __far com_isr_fifo(void)
{
    short b;
    short n;

    for (;;) {
        switch (inp(comport + UART_IIR) & 7) {
        case UART_RECEIVED:
            rxints++;
            do {
                b = inp(comport);
                rxbuf[rxhead++] = b;
                rxcount++;
                if (rxhead >= COM_BUF)
                    rxhead = 0;
            } while (inp(comport + UART_LSR) & 1);
            break;
        case UART_CAN_SEND:
            txints++;
            if (txcount != 0) {
                n = 16;
                do {
                    b = txbuf[txtail++];
                    txcount--;
                    if (txtail >= COM_BUF)
                        txtail = 0;
                    outp(comport, b);
                    if (--n == 0)
                        break;
                } while (txcount != 0);
            }
            break;
        case UART_LINE:
            lsr = inp(comport + UART_LSR);
            if (lsr & 2)
                overruns++;
            if (lsr & 4)
                parityerrs++;
            if (lsr & 8)
                framingerrs++;
            if (lsr & 0x10)
                breaks++;
            break;
        default:
            outp(PIC_COMMAND, 0x20);
            return;
        }
    }
}

/* 0x10988: sends the next byte of the queue */
void com_kick(void)
{
    short out;

    if (txcount != 0) {
        out = txbuf[txtail++];
        txcount--;
        if (txtail >= COM_BUF)
            txtail = 0;
        outp(comport, out);
    }
}

/* 0x109d8: a command for the modem, with the end of a line. Esc: sendfail */
void sendstr(char *s)
{
    unsigned i;

    sendfail = 0;
    for (i = 0; i < strlen(s); i++) {
        if (last_scan == KEY_ESC) {
            sendfail = 1;
            return;
        }
        com_putc(s[i]);
        ticks = 0;
        while (ticks < 10)
            ;
    }
    com_putc(13);
    ticks = 0;
    while (ticks < 10)
        ;
    com_putc(10);
    ticks = 0;
    while (ticks < 10)
        ;
}

/* 0x10a94: reads lines from the modem until one starts with s: 1. Esc: 0 and sendfail */
int com_waitfor(char *s)
{
    char line[80];
    int n;
    int c;

    sendfail = 0;
    for (;;) {
        n = 0;
        for (;;) {
            if (last_scan == KEY_ESC) {
                sendfail = 1;
                return 0;
            }
            c = com_getc();
            if (c != -1) {
                if (c == 10 || n == 79)
                    break;
                if (c >= ' ')
                    line[n++] = c;
            }
        }
        line[n] = 0;
        if (strncmp(line, s, strlen(s)) == 0)
            return 1;
    }
}

/* ---- 0x10b74: memory; engines; the end of a link */
int xalloc(void **p, int size)
{
    void *r;

    r = malloc(size);
    if (r == NULL)
        return -1;
    *p = r;
    return 0;
}

/* 0x10b90 */
int xfree(void *p)
{
    if (p == NULL)
        return -1;
    free(p);
    return 0;
}

/* 0x10ba4 */
void engine_keep(void)
{
    engine_kept = engine;
}

/* 0x10bb4 */
void engine_back(void)
{
    engine = engine_kept;
    race_engine = engine_kept;
}

/* 0x10bcc */
void com_shutdown(void)
{
    if (comopen) {
        com_close();
        comopen = 0;
    }
}

