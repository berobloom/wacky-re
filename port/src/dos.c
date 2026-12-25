/* dos.c: DOS, the BIOS and Watcom's C library, as far as the game calls them. */
#include "port.h"

#include <conio.h>
#include <dos.h>
#include <string.h>

/* ---- Watcom's C library */

#define SEED (*(volatile uint32_t *)0x64008u)   /* in the game's data, where WW.EXE has it (1 at the start) */

int wc_rand(void)                       /* 0x43088 */
{
    SEED = SEED * 0x41c64e6du + 0x3039u;
    return (int)(SEED >> 16 & 0x7fff);
}

void wc_srand(unsigned seed) { SEED = seed; }           /* 0x430ac */

char *port_itoa(int value, char *buffer, int radix)
{
    return SDL_itoa(value, buffer, radix);
}

char *port_strupr(char *s)
{
    for (char *p = s; *p; p++)
        if (*p >= 'a' && *p <= 'z')
            *p -= 'a' - 'A';
    return s;
}

void fill_ints(uint32_t *to, uint32_t value, int count)  /* 0x430f7: the inside of memset */
{
    while (count-- > 0)
        *to++ = value;
}

void port_signal(int number, void *handler) { (void)number; (void)handler; }

struct dosdate_t { uint8_t day, month; uint16_t year; uint8_t dayofweek; };

void dos_getdate(struct dosdate_t *date)                /* 0x43164: _dos_getdate, the stamp on a record */
{
    SDL_Time ticks;
    SDL_DateTime now = { 0 };

    SDL_GetCurrentTime(&ticks);
    SDL_TimeToDateTime(ticks, &now, true);
    date->day = (uint8_t)now.day;
    date->month = (uint8_t)now.month;
    date->year = (uint16_t)now.year;
    date->dayofweek = (uint8_t)now.day_of_week;
}

void sound(unsigned hertz) { (void)hertz; }             /* the PC's own speaker: silent */
void nosound(void) {}

/* `#pragma aux showlines value [ecx]` (src/game): showlines_ 0x2a268 returns nothing, and its callers take
 * their own fourth argument back out of ECX. */
void showlines_def(int n, int wait, int t);
int showlines(int n, int wait, int t, int ecx)
{
    showlines_def(n, wait, t);
    return ecx;
}

/* ---- ports: the sound library writes the OPL2. Nothing else is there; the serial ports are empty. */

unsigned inp(unsigned port)
{
    return port == 0x388 || port == 0x389 ? 0 : 0xff;
}

unsigned outp(unsigned port, unsigned value)
{
    if (port == 0x388 || port == 0x389)
        opl_write(port, value);
    return value;
}

/* ---- interrupts */

int int386x(int number, union REGS *in, union REGS *out, struct SREGS *segments)
{
    union REGS r = *in;

    r.x.cflag = 0;
    switch (number << 8 | r.h.ah) {
    case 0x1000:
        video_set_mode(r.h.al & 0x7f);
        break;
    case 0x100f:                        /* the mode it is in */
        r.w.ax = 0x2813;
        break;
    case 0x101a:                        /* a VGA with a colour screen */
        r.h.al = 0x1a;
        r.w.bx = 0x0008;
        break;
    case 0x1012:
        r.h.al = 0x12;
        break;
    case 0x2125:
        _dos_setvect(r.h.al, (isr_t)(uintptr_t)r.x.edx);
        break;
    case 0x2135:
        r.x.ebx = (unsigned)(uintptr_t)_dos_getvect(r.h.al);
        if (segments)
            segments->es = 0;
        break;
    case 0x212a: {
        struct dosdate_t d;

        dos_getdate(&d);
        r.w.cx = d.year;
        r.h.dh = d.month;
        r.h.dl = d.day;
        r.h.al = d.dayofweek;
        break;
    }
    case 0x212c: {
        SDL_Time ticks;
        SDL_DateTime now = { 0 };

        SDL_GetCurrentTime(&ticks);
        SDL_TimeToDateTime(ticks, &now, true);
        r.h.ch = (uint8_t)now.hour;
        r.h.cl = (uint8_t)now.minute;
        r.h.dh = (uint8_t)now.second;
        r.h.dl = (uint8_t)(now.nanosecond / 10000000);
        break;
    }
    default:
        if (number == 0x14)             /* the BIOS's serial port: it does not answer */
            r.h.ah = 0x80;
        else if (number != 0x10)
            die("The game calls interrupt %02x, function %02x, which the port doesn't have", number, r.h.ah);
    }
    *out = r;
    return (int)r.x.eax;
}

int int386(int number, union REGS *in, union REGS *out)
{
    return int386x(number, in, out, NULL);
}
