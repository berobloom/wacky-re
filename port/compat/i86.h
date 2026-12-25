/* Watcom's <i86.h>, as far as src/ww.c and src/ass use it: the register unions in Watcom's layout. */
#ifndef COMPAT_I86_H
#define COMPAT_I86_H
struct DWORDREGS { unsigned int eax, ebx, ecx, edx, esi, edi, cflag; };
struct WORDREGS { unsigned short ax, _1, bx, _2, cx, _3, dx, _4, si, _5, di, _6; unsigned int cflag; };
struct BYTEREGS {
    unsigned char al, ah; unsigned short _1;
    unsigned char bl, bh; unsigned short _2;
    unsigned char cl, ch; unsigned short _3;
    unsigned char dl, dh; unsigned short _4;
};
union REGS { struct DWORDREGS x; struct WORDREGS w; struct BYTEREGS h; };
struct SREGS { unsigned short es, cs, ss, ds, fs, gs; };

int int386(int number, union REGS *in, union REGS *out);
int int386x(int number, union REGS *in, union REGS *out, struct SREGS *segments);

/* the flat model: one segment */
#define FP_OFF(p) ((unsigned int)(p))
#define FP_SEG(p) ((unsigned short)0)
#define MK_FP(s, o) ((void *)(o))
#endif
