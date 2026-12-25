/* Watcom's <conio.h>: ports and the BIOS keyboard (port/src/dos.c, input.c). */
#ifndef COMPAT_CONIO_H
#define COMPAT_CONIO_H
/* MinGW has functions of these names, with other types; include SDL before this */
#define inp port_inp
#define outp port_outp
unsigned int inp(unsigned int port);
unsigned int outp(unsigned int port, unsigned int value);
int getch(void);
int kbhit(void);
#endif
