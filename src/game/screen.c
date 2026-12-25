/* ---- drawing helpers */

extern int clipy;
extern volatile char shotkey;
void spr_draw_clip(void);
void page_show(void);
void screenshot(void);

/* MATCH (iter 115, wcperm.py): `last`/`k` are declared but never stored - the volatile declaration
 * alone gives the game's `sub esp,4` frame, and with no `last = h` store there is no slot reload to
 * pair against spr_y: the compare reads `(h - 1)` inline and the clip amount goes through `new_var`
 * (`c = (new_var = (short)(((h - 1) + spr_y) - 199))`). The iter 112 savings-ordered tie (tieforce
 * `id!SAV` scrambled 3 -> 23 rows) is bypassed by changing the IR, not the allocation order.
 * Was differs: 3 rows (iter 95 vbatch 8 spellings, no-k-last best at 3; deleting `k` and folding the
 * -1 into the compare cost 8 and lost the frame). */
void drawsprite_clip(void)
{
    short h;
    short new_var;
    volatile int last;
    int k;
    short c;

    h = spr_h;
    clipy = 0;
    if ((spr_y + (h - 1)) > 199) {
        c = (new_var = (short)(((h - 1) + spr_y) - 199));
        clipy = c;
        spr_h = h - c;
    }
    if (spr_h > 0)
        spr_draw_clip();
    clipy = 0;
    spr_h = h;
}

void frame_wait(void)
{
    page_show();
    if (shotkey) {
        screenshot();
        while (shotkey)
            ;
    }
}

void pal_shift(unsigned char *p)
{
    short i;
    short v;

    for (i = 1; i <= 768; i++)
        {
        v = *p;
        v <<= 2;
        *p++ = v;
    }
}

/* ---- screenshot (WACKnnn.PCX) */

struct pcxhdr {
    char manufacturer;
    char version;
    char encoding;
    char bpp;
    short xmin, ymin, xmax, ymax;
    short hres, vres;
    char pal16[48];
    char reserved;
    char nplanes;
    short bytesperline;
    short palinfo;
    char filler[58];
};

extern unsigned char *palptr;
void getpalette(void);
void spr_grab(void);

/* MATCH (iter 118, wcperm.py): the decls in the order line, hdr, name, lineptr, pal, digits, q, n,
   len, j, i, v, x, run, palbuf, y, hp, f (len/j and x/run split) put pal/lineptr in the game's
   slots; body unchanged. Iter 102's decl-swap tied because it swapped only the pair - the whole
   declaration order + palbuf late is what binds. Was differs: 6 rows, all the pal/lineptr slot pair
   (game lineptr [esp+0x508], pal [esp+0x50c]; ours the reverse). Iter 102
   vbatch 11 variants (.work/vbatch/screenshot.py: assign-swap 8, decl-swap, both-swap 8,
   decl-init-lineptr 8, pal-late 8, n-first 11, hp-first, decl-lineptr-after-n, pal-comma-q,
   drop-lineptr 27): the slot BINDING does not move - swapping the declarations leaves the bytes
   identical, swapping the assignments only swaps the emission order - so no spelling of these two
   locals reaches the game's slot order (GOTCHAS "which frame slot two spilled pointer locals get",
   findings/formats.md). Fixed in iter 37 (51 -> 6): int n read back as
   (short)n for itoa (the game's dword slot + movsx word reload), hp = &hdr with the other pointer
   inits (ebp from the prologue), the palette shift through its own pointer q in the pal_shift form
   (pal itself never moves, so `pal = palptr` went), and fputc(line[x++], f) (inc before the call).
   Iter 54: `volatile unsigned char *pl[2]` (pl[0] = line, pl[1] = palbuf) - 11 rows: the two elements
   are still coloured as separate pseudos and land on [esp+0x508]/[esp+0x510], with n pushed to
   0x50c; adding `volatile int n` made it worse (23, size 840). The volatile-array lever (wtext) only
   works when the permuted locals are the function's ONLY spilled ones. */
void screenshot(void)
{
    unsigned char line[324];
    struct pcxhdr hdr;
    char name[20];
    unsigned char *lineptr;
    unsigned char *pal;
    char digits[16];
    unsigned char *q;
    int n;
    short len;
    short j;
    short i;
    short v;
    short x;
    short run;
    unsigned char palbuf[800];
    short y;
    char *hp;
    FILE *f;

    pal = palbuf;
    lineptr = line;
    hp = (char *)&hdr;
    n = 1;
    sound(40);
    for (;;) {
        strcpy(name, "WACK");
        itoa((short)n, line, 10);
        strcpy(digits, "");
        strcpy(digits, "000");
        j = 2;
        for (len = strlen(line); len >= 1; len--)
            digits[j--] = line[len - 1];
        strcat(name, digits);
        strcat(name, ".PCX");
        f = fopen(name, "rb");
        if (f == NULL)
            break;
        fclose(f);
        n++;
    }
    palptr = pal;
    getpalette();
    q = pal;
    for (i = 1; i <= 768; i++) {
        v = *q;
        v <<= 2;
        *q++ = v;
    }
    for (i = 1; i <= sizeof(hdr); i++)
        *hp++ = 0;
    hdr.manufacturer = 10;
    hdr.version = 5;
    hdr.encoding = 1;
    hdr.bpp = 8;
    hdr.xmin = 0;
    hdr.ymin = 0;
    hdr.xmax = 319;
    hdr.ymax = 199;
    hdr.hres = 320;
    hdr.vres = 200;
    hdr.nplanes = 1;
    hdr.bytesperline = 320;
    hdr.palinfo = 0;
    f = fopen(name, "wb");
    fwrite(&hdr, sizeof(hdr), 1, f);
    for (y = 0; y <= 199; y++) {
        spr_x = 0;
        spr_w = 320;
        spr_h = 1;
        spr_y = y;
        sprptr = lineptr;
        spr_grab();
        x = 0;
        do {
            run = 0;
            while (line[x + run] == line[x + run + 1] && x + run < 320 && run < 63)
                run++;
            if (run > 0) {
                fputc(run | 0xc0, f);
                fputc(line[x], f);
                x += run;
            } else {
                if ((line[x] & 0xc0) == 0xc0)
                    fputc(0xc1, f);
                fputc(line[x++], f);
            }
        } while (x < 320);
    }
    fputc(12, f);
    fwrite(pal, 768, 1, f);
    fclose(f);
    nosound();
}

