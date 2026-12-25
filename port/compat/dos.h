/* Watcom's <dos.h>: the interrupt vectors (port/src/dos.c). */
#ifndef COMPAT_DOS_H
#define COMPAT_DOS_H
#include <i86.h>
#define __interrupt
#define __far
#define __near
#define _interrupt
#define _far
typedef void (*isr_t)();
isr_t _dos_getvect(unsigned int number);
void _dos_setvect(unsigned int number, isr_t handler);
#endif
