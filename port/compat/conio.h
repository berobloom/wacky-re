/* Watcom's <conio.h>: ports and the BIOS keyboard (port/src/dos.c, input.c). */
#ifndef COMPAT_CONIO_H
#define COMPAT_CONIO_H
unsigned int inp(unsigned int port);
unsigned int outp(unsigned int port, unsigned int value);
int getch(void);
int kbhit(void);
#endif
