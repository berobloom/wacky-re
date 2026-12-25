/* screen.c: a sprite at the lower edge, the end of a frame, and pictures of the screen */

void spr_draw_clip(void);
void page_show(void);
void screenshot(void);

/* 0x11404: draws the sprite without the part below the screen. `last` and `k` do nothing, but must stay (findings/matching-notes.md) */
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

/* 0x11480: the end of a frame: shows the page that was drawn; F10 saves the screen */
void frame_wait(void)
{
    page_show();
    if (key_f10) {
        screenshot();
        while (key_f10)
            ;
    }
}

/* 0x114a8: a palette of the VGA card (0..63) to that of a PCX file (0..252) */
void pal_shift(unsigned char *p)
{
    short i;
    short v;

    for (i = 1; i <= PALETTE; i++)
        {
        v = *p;
        v <<= 2;
        *p++ = v;
    }
}

void getpalette(void);
void spr_grab(void);

/* ---- 0x114c8: saves the screen in the first WACKnnn.PCX that does not exist yet, with a tone meanwhile */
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
    for (i = 1; i <= PALETTE; i++) {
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
    hdr.xmax = SCREEN_W - 1;
    hdr.ymax = SCREEN_H - 1;
    hdr.hres = SCREEN_W;
    hdr.vres = SCREEN_H;
    hdr.nplanes = 1;
    hdr.bytesperline = SCREEN_W;
    hdr.palinfo = 0;
    f = fopen(name, "wb");
    fwrite(&hdr, sizeof(hdr), 1, f);
    for (y = 0; y <= 199; y++) {
        spr_x = 0;
        spr_w = SCREEN_W;
        spr_h = 1;
        spr_y = y;
        sprptr = lineptr;
        spr_grab();
        x = 0;
        do {
            run = 0;
            while (line[x + run] == line[x + run + 1] && x + run < SCREEN_W && run < 63)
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
        } while (x < SCREEN_W);
    }
    fputc(12, f);
    fwrite(pal, PALETTE, 1, f);
    fclose(f);
    nosound();
}

