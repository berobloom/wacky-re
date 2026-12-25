/* ---- sprites */

extern char *wfont, *ajdata, *pufdata, *handledata, *lapdata, *hogdata, *sparkdata, *ofont, *ofont2, *ofont3, *genef, *crackdata, *icons;
extern char *pointer_left[], *sp6a538[], *sp6a548[], *sp6a778[], *sp6a878[], *sp6a888[], *sp7b210[], *sp7c0b0[], *sp7c1d8[], *sp6e410[], *sp6e440[], *sp7c800[], *sp7d6d8[];
extern char *ic7ea84, *hm7d740, *hm7d73c, *hm7d738, *hm7d734, *hm7d730, *hm7d72c, *hm7d724, *hm7d720, *hm7d71c, *hm7d728, *lp6e720, *lp6e724, *lp7d804, *gn7eb24, *gn7eb28, *gn7eb2c, *gn7eb40, *gn7eb44, *gn7eb48, *gn7c7f0, *gn7c7f4, *gn7c7f8, *gn7c7fc, *gn7eae8, *gn7c528, *gn7c52c, *gn7eae4;
extern short nsprattr;
extern char sprattr[];

void sprites_load(void)
{
    char *p;
    int i;

    ani_giggles();
    datfind("WFONT1.SP");
    readdat(wfont, 0x1FFE);
    datfind("AJ.SP");
    readdat(ajdata, 0x10A0);
    datfind("PUF.SP");
    readdat(pufdata, 0x10A0);
    datfind("HANDLE.SP");
    readdat(handledata, 0xE60);
    datfind("LAP.SP");
    readdat(lapdata, 0x4C56);
    datfind("HOGMIS.SP");
    readdat(hogdata, 0x17C4);
    datfind("SPARK.SP");
    readdat(sparkdata, 0x168);
    datfind("OFONT.SP");
    readdat(ofont, 0xF40);
    readdat(ofont2, 0xEBC);
    readdat(ofont3, 0x2240);
    datfind("GENEF.SP");
    readdat(genef, 0x3964);
    datfind("CRACK.SP");
    readdat(crackdata, 0x1458);
    datfind("ICONS.SP");
    readdat(icons, 0x15C6);
    p = ofont3;
    for (i = 0; i < 137; i++) {
        sp6a548[i] = p;
        p += 0x40;
    }
    p = anidata;
    for (i = 0; i < 7; i++) {
        sp7b210[i] = p;
        p += 0x1A20;
    }
    p = icons;
    for (i = 0; i < 6; i++) {
        sp7c0b0[i] = p;
        p += 0x222;
    }
    ic7ea84 = p;
    p += 0x31E;
    for (i = 0; i < 10; i++) {
        sp7c1d8[i] = p;
        p += 0x96;
    }
    p = hogdata;
    p += 0x2BE;
    hm7d740 = p;
    p += 0x2BE;
    hm7d73c = p;
    p += 0xEA;
    hm7d738 = p;
    p += 0xEA;
    hm7d734 = p;
    p += 0xEA;
    hm7d730 = p;
    p += 0xEA;
    hm7d72c = p;
    p += 0xEA;
    hm7d724 = p;
    p += 0x3A8;
    hm7d720 = p;
    p += 0x3A8;
    hm7d71c = p;
    p += 0x3A8;
    hm7d728 = p;
    p = lapdata;
    p += 0x13F0;
    for (i = 0; i < 10; i++) {
        sp6e410[i] = p;
        p += 0x27E;
    }
    lp6e720 = p;
    p += 0x550;
    lp6e724 = p;
    p += 0x550;
    img7d83c = p;
    p += 0x616;
    img7d814 = p;
    p += 0x4D3;
    img7d810 = p;
    p += 0x487;
    for (i = 0; i < 10; i++) {
        sp6e440[i] = p;
        p += 0x5A;
    }
    lp7d804 = p;
    datfind("SPRITE.ATR");
    readdat(&nsprattr, 2);
    readdat(sprattr, nsprattr * 40);
    p = wfont;
    for (i = 0; i < 42; i++) {
        sp6a888[i] = p;
        p += 0xC3;
    }
    p = ajdata;
    for (i = 0; i < 4; i++) {
        sp6a878[i] = p;
        p += 0x428;
    }
    p = pufdata;
    for (i = 0; i < 4; i++) {
        sp6a538[i] = p;
        p += 0x428;
    }
    p = handledata;
    for (i = 0; i < 8; i++) {
        pointer_left[i] = p;
        p += 0x1CC;
    }
    p = ofont;
    for (i = 0; i < 61; i++) {
        sp6a778[i] = p;
        p += 0x40;
    }
    p = genef;
    for (i = 0; i < 6; i++) {
        sp7c800[i] = p;
        p += 0x284;
    }
    gn7eb24 = p;
    p += 0xC3;
    gn7eb28 = p;
    p += 0xC3;
    gn7eb2c = p;
    p += 0xC3;
    gn7eb40 = p;
    p += 0x428;
    gn7eb44 = p;
    p += 0x428;
    gn7eb48 = p;
    p += 0x428;
    gn7c7f0 = p;
    p += 0x428;
    gn7c7f4 = p;
    p += 0x428;
    gn7c7f8 = p;
    p += 0x428;
    gn7c7fc = p;
    p += 0x428;
    gn7eae8 = p;
    p += 0x428;
    gn7c528 = p;
    p += 0x134;
    gn7c52c = p;
    p += 0x134;
    gn7eae4 = p;
    p += 0x9C;
    for (i = 0; i < 11; i++) {
        sp7d6d8[i] = p;
        p += 0x3F;
    }
    img7eb60 = p;
}

/* ---- the data file (readdat, datsize and seekdat are inlined into callers before and after them) */

int datopen(char *name)
{
    short n;

    datfile = fopen(name, "rb");
    if (datfile == NULL)
        return -1;
    datidx = 0;
    readdat(&n, 2);
    readdat(datdir, n * 22);
    return 1;
}

short datfind(char *name)
{
    short found;

    strupr(name);
    datidx = 0;
    for (;;) {
        if (datdir[datidx].name[0] == 0) {
            found = 0;
            break;
        }
        if (strcmp(name, datdir[datidx].name) == 0) {
            found = 1;
            break;
        }
        datidx++;
    }
    if (found)
        seekdat(datdir[datidx].offset + 2);
    return found;
}

void datclose(void)
{
    if (datfile)
        fclose(datfile);
}

void seekdat(long ofs)
{
    fseek(datfile, ofs, SEEK_SET);
}

long telldat(void)
{
    return ftell(datfile);
}

long datsize(void)
{
    return datdir[datidx].size;
}

void readdat(void *buf, int n)
{
    fread(buf, n, 1, datfile);
}

/* The game CALLS readdat (24 sites), seekdat, telldat and datsize (11-12 each) everywhere; defined
 * above, -oe would inline their bodies. Later sites call them under another name (same symbol), which
 * -oe cannot inline. */
void readdat_x(void *buf, int n);
#pragma aux readdat_x "readdat_"
#define readdat readdat_x
void seekdat_x(long ofs);
long telldat_x(void);
long datsize_x(void);
#pragma aux seekdat_x "seekdat_"
#pragma aux telldat_x "telldat_"
#pragma aux datsize_x "datsize_"
#define seekdat seekdat_x
#define telldat telldat_x
#define datsize datsize_x

/* ---- the menu pointers (0x73938) */

struct ent {
    short id;
    short f2;
    short x, y;
    short f8;
    short frame;
};

extern struct ent ents[9];      /* 0x73938; the 9th slot is the car-select box (cars_menu) */
extern short nents;

void ents_init(void)
{
    short i;

    nents = 4;
    for (i = 0; i < 4; i++) {
        ents[i].f2 = 0;
        ents[i].id = i;
        ents[i].f8 = 0;
    }
    ents[0].frame = 0;
    ents[0].x = 0x1B;
    ents[0].y = 0x10;
    ents[1].frame = 0;
    ents[1].x = 0x1B;
    ents[1].y = 0xB8;
    ents[2].frame = 7;
    ents[2].x = 0x126;
    ents[2].y = 0x10;
    ents[3].frame = 7;
    ents[3].x = 0x126;
    ents[3].y = 0xB8;
    for (i = 0; i <= 3; i++) {
        ents[i].x -= 0x13;
        ents[i].y -= 0xE;
    }
}

void ents_draw(int n)
{
    int i;

    for (i = 0; i < n; i++) {
        sprptr = sp6a538[ents[i].frame];
        spr_x = ents[i].x;
        spr_y = ents[i].y;
        spr_w = 0x26;
        spr_h = 0x1C;
        spr_draw();
    }
}

struct attr {                   /* SPRITE.ATR, 36 records of 40 bytes: layout and evidence in
                                 * findings/formats.md "SPRITE.ATR"; the game reads only these offsets */
    short kind;                 /* 0 the 12 OB sets, 1 OB1, 2 the 18 H sets, 3..7 one set each
                                 * (3 = id 0, in every .SPW); see ents_flags / ent_sprites_load */
    short f02;                  /* 10 in all 36 records, never read */
    short w, h;                 /* payload w * h * nframes == the DAT entry's size (census of 36) */
    char f08[0x0C - 8];         /* a copy of w,h in all 36 records, never read */
    short f0c;                  /* size class: tab6e470[f0c * 20 + step] (ents_project 0x25c73);
                                 * 3 = 32x24, 2 = 14x28, 1 = 28x28 */
    short nframes;
    char f10[8];                /* the WACKY.DAT entry to load: H1..H25.SP (no H3/H13) then OB1..OB13.SP */
    char f18[0x24 - 0x18];      /* zero in the file, never read */
    char *data;                 /* filled by ent_sprites_load 0x2136f */
};

extern short *p7d838, *p7d764;
extern int v7d878;
extern short *tab6e470[], *tab6e560[];
extern int v7d338[];
extern short v88c68;
void spr_draw_scaled(void);

/* MATCH (2026-11-27, 7 rows -> 0). Three things did it:
   - `int m = n; int a = animate;` - the two spilled parameters read through local copies, in that
     declaration order. Parameters spilled in place sat n [esp+8], animate [esp], w temp [esp+4];
     the copies get the game's n [esp+4], animate [esp+8], temp [esp]. `int a ..; int m ..;` is 5 rows,
     one copy alone grows the frame 12 bytes (.work/vbatch/ents_show3.py).
   - `continue;` after spr_draw_scaled(): the game's `jmp 0x146bd` 0x145c3 to the loop tail. It was
     read as the compiler skipping two dead `sel == -1` blocks; it is a statement (9.5b never
     derived it - the else arm stays, the game re-tests sel at 0x14623/0x1468d).
   - `w * h * frame`, not `frame * (w * h)`: with the continue in, the product's operand order
     picks `imul ebx,edi` 0x14409 (.work/vbatch/ents_show4.py; `(w * h) * frame` is the same bytes).
   Whether the game's source had the two copies or something else that orders the slots, the bytes
   cannot say. What did not move the slots: declaration order, `volatile int sl[]` (frame +12), an
   explicit local for the temp, parameter renames, dead early references to n/animate.
   The braced `if (..) { two = 1; } else { two = 0; }` gives `mov ebx,1`/`xor ebx,ebx` and the loop
   shape (jmp to the bottom test, one epilogue). */
void ents_show(short sel, int n, int animate, int custom, int skip)
{
    short i;
    short id;
    int two;
    int m = n;
    int a = animate;

    for (i = 0; i < m; i++) {
        if (skip && (i == 1 || i == 3))
            continue;
        if (!custom) {
            sprptr = faces[ents[i].id].img[ents[i].frame];
        } else {
            id = ents[i].id;
            sprptr = ((struct attr *)sprattr)[id].data
                + ((struct attr *)sprattr)[id].w * ((struct attr *)sprattr)[id].h * ents[i].frame;
        }
        if (a) {
            if (++ents[i].f8 > 1) {
                if (!custom) {
                    if (i < 2 || sel == -1) {
                        if (++ents[i].frame > 7)
                            ents[i].frame = 0;
                    } else {
                        if (--ents[i].frame < 0)
                            ents[i].frame = 7;
                    }
                } else {
                    if (++ents[i].frame == ((struct attr *)sprattr)[id].nframes)
                        ents[i].frame = 0;
                }
                ents[i].f8 = 0;
            }
        }
        spr_x = ents[i].x;
        spr_y = ents[i].y;
        if (sel != -1) {
            if (!custom)
                p7d838 = tab6e470[sel];
            else
                p7d838 = tab6e560[sel];
            p7d764 = p7d838;
            v7d878 = 0;
            p7d838 += 2;
            spr_w = *p7d764++;
            spr_h = *p7d764;
            if (!custom) {
                spr_x += 0x13;
                spr_y += 0xE;
            } else {
                spr_x += ((struct attr *)sprattr)[id].w >> 1;
                spr_y += ((struct attr *)sprattr)[id].h >> 1;
            }
            spr_y -= spr_h >> 1;
            spr_x -= spr_w >> 1;
            spr_draw_scaled();
            continue;
        } else {
            if (!custom) {
                spr_w = 0x26;
                spr_h = 0x1C;
            } else {
                spr_w = ((struct attr *)sprattr)[id].w;
                spr_h = ((struct attr *)sprattr)[id].h;
            }
            spr_draw();
        }
        if (twoplayer || splitscreen) {
            two = 1;
        } else {
            two = 0;
        }
        if (sel == -1 && v7d338[i]) {
            spr_w = 0x36;
            spr_h = 9;
            sprptr = lp7d804;
            spr_x -= 0xB;
            spr_y += 0x12;
            spr_draw();
            spr_w = 0x26;
            spr_h = 0x1C;
            spr_x += 0xB;
            spr_y -= 0x12;
        }
        if (sel == -1 && two && v88b7e == 1 && i == v88c68) {
            sprptr = gn7eae8;
            spr_draw();
        }
    }
}

/* ---- text */

extern short v88c2e, v88c10;

void wtext(int x, int y, char *s, int scaled)
{
    int i, ok, c, xv;
    volatile int sl[4];       /* volatile: keep it a real array, the game's slots 0/4/8/0xc */
    short sx, sy;

    sl[0] = x;
    sl[1] = scaled;
    i = 0;
    if (strlen(s) == 0)
        return;
    if (sl[1]) {
        spr_w = v88c2e;
        spr_h = v88c10;
        sl[2] = spr_w >> 1;
        sl[3] = spr_h >> 1;
    } else {
        spr_w = 0xF;
        spr_h = 0xD;
    }
    xv = sl[0];
    spr_y = y;
    spr_x = xv;
    for (; s[i] != 0; i++) {
        if (s[i] >= 'A' && s[i] <= 'Z') {
            c = s[i] - 'A';
            ok = 1;
        } else if (s[i] >= '0' && s[i] <= '9') {
            c = s[i] - '0' + 26;
            ok = 1;
        } else {
            ok = 1;
            switch (s[i]) {
            case '!':
                c = 0x28;
                break;
            case '?':
            case '~':
                c = 0x29;
                break;
            case ' ':
                c = 0x24;
                break;
            case '.':
                c = 0x25;
                break;
            case '<':
                c = 0x26;
                break;
            case '>':
            case '#':
                c = 0x27;
                break;
            default:
                ok = 0;
            }
        }
        if (!ok)
            c = 0x24;
        sprptr = sp6a888[c];
        if (sl[1]) {
            sx = spr_x;
            sy = spr_y;
            spr_x += 7;
            spr_y += 6;
            spr_x -= sl[2];
            spr_y -= sl[3];
            spr_draw_scaled();
            spr_x = sx;
            spr_y = sy;
        } else {
            spr_draw();
        }
        spr_x += 0xB;
    }
}

extern char *sfont[];
extern char border, ink;
void spr_draw_opaque(void);
void box_draw(void);

void stext(int x, int y, char *s)
{
    int i, n;

    spr_w = 8;
    spr_h = 8;
    spr_x = x;
    spr_y = y;
    n = strlen(s);
    for (i = 1; i <= n; i++) {
        sprptr = sfont[(unsigned char)s[i - 1]];
        spr_draw_opaque();
        spr_x += 8;
    }
}

void print_at(short x, int y, char *s, short mode)
{
    int i, ok, c;

    i = 0;
    if (strlen(s) == 0)
        return;
    if (mode != 0) {
        if (mode != 2) {
            spr_x = x - 4;
            spr_y = y - 4;
            spr_w = strlen(s) * 8 + 8;
            spr_h = 0x10;
            ink = 0x2C;
            border = 0x26;
        } else {
            spr_x = x;
            border = 0x2C;
            ink = 0x2C;
            spr_y = y;
            spr_w = strlen(s) * 8;
            spr_h = 8;
        }
        box_draw();
    }
    spr_x = x;
    spr_w = 8;
    spr_h = 8;
    spr_y = y;
    for (; s[i] != 0; i++) {
        ok = 0;
        if (s[i] >= 'A' && s[i] <= 'Z') {
            c = s[i] - 'A';
            ok = 1;
        } else if (s[i] >= '0' && s[i] <= '9') {
            c = s[i] - '0' + 26;
            ok = 1;
        } else {
            switch (s[i]) {
            case '!':
                c = 0x24;
                ok = 1;
                break;
            case '.':
            case ':':
                c = 0x35;
                ok = 1;
                break;
            case '#':
                c = 0x26;
                ok = 1;
                break;
            case ',':
                c = 0x36;
                ok = 1;
                break;
            case '-':
                c = 0x37;
                ok = 1;
                break;
            case '\'':
                c = 0x39;
                ok = 1;
                break;
            case '@':
                c = 0x38;
                ok = 1;
                break;
            case '(':
                c = 0x2C;
                ok = 1;
                break;
            case ')':
                c = 0x2D;
                ok = 1;
                break;
            case '?':
                c = 0x34;
                ok = 1;
                break;
            case '&':
                c = 0x2A;
                ok = 1;
                break;
            }
        }
        if (ok) {
            sprptr = sp6a778[c];
            spr_draw();
        }
        spr_x += 8;
    }
}

