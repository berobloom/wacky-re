/* sprites.c: the pictures, the data file WACKY.DAT, and text */

/* ---- sprites */

/* 0x13a74: loads the pictures that are always in memory, and sets where each one starts */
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
        font3_pics[i] = p;
        p += 0x40;
    }
    p = anidata;
    for (i = 0; i < 7; i++) {
        giggle_pics[i] = p;
        p += 0x1A20;
    }
    p = icons;
    for (i = 0; i < 6; i++) {
        icon_pics[i] = p;
        p += 0x222;
    }
    ic7ea84 = p;
    p += 0x31E;
    for (i = 0; i < 10; i++) {
        icon2_pics[i] = p;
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
        lap_pics[i] = p;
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
        lives_pics[i] = p;
        p += 0x5A;
    }
    lp7d804 = p;
    datfind("SPRITE.ATR");
    readdat(&nsprattr, 2);
    readdat(((char *)attrs), nsprattr * 40);
    p = wfont;
    for (i = 0; i < 42; i++) {
        wfont_pics[i] = p;
        p += 0xC3;
    }
    p = ajdata;
    for (i = 0; i < 4; i++) {
        aj_pics[i] = p;
        p += 0x428;
    }
    p = pufdata;
    for (i = 0; i < 4; i++) {
        puff_pics[i] = p;
        p += 0x428;
    }
    p = handledata;
    for (i = 0; i < 8; i++) {
        pointer_left[i] = p;
        p += 0x1CC;
    }
    p = ofont;
    for (i = 0; i < 61; i++) {
        font_pics[i] = p;
        p += 0x40;
    }
    p = genef;
    for (i = 0; i < 6; i++) {
        cup_pics[i] = p;
        p += 0x284;
    }
    flags7eb24[0] = p;
    p += 0xC3;
    gn7eb28 = p;
    p += 0xC3;
    gn7eb2c = p;
    p += 0xC3;
    lights[0] = p;
    p += 0x428;
    gn7eb44 = p;
    p += 0x428;
    gn7eb48 = p;
    p += 0x428;
    gnspr[0] = p;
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
        genef_pics[i] = p;
        p += 0x3F;
    }
    img7eb60 = p;
}

/* 0x14128: opens the data file and reads its list of files. -1: failed */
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

/* 0x1418c: looks up a file in the data file and goes to its start. 0: not there */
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

/* 0x14204: closes the data file */
void datclose(void)
{
    if (datfile)
        fclose(datfile);
}

/* 0x14218: goes to a place in the data file */
void seekdat(long ofs)
{
    fseek(datfile, ofs, SEEK_SET);
}

/* 0x1422c: the place in the data file */
long telldat(void)
{
    return ftell(datfile);
}

/* 0x14238: the size of the file that datfind found */
long datsize(void)
{
    return datdir[datidx].size;
}

/* 0x1424c: reads n bytes */
void readdat(void *buf, int n)
{
    fread(buf, n, 1, datfile);
}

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

/* 0x14264: the four things in the corners of a menu */
void ents_init(void)
{
    short i;

    nents = 4;
    for (i = 0; i < 4; i++) {
        ents[i].touched = 0;
        ents[i].id = i;
        ents[i].shown = 0;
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

/* 0x14324: draws them as smoke */
void ents_draw(int n)
{
    int i;

    for (i = 0; i < n; i++) {
        sprptr = puff_pics[ents[i].frame];
        spr_x = ents[i].x;
        spr_y = ents[i].y;
        spr_w = 0x26;
        spr_h = 0x1C;
        spr_draw();
    }
}

void spr_draw_scaled(void);

/* 0x14380: draws the faces (or, with custom, things of a track) of a menu and moves them; sel: their size, -1 is the real one */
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
            sprptr = ((struct attr *)((char *)attrs))[id].data
                + ((struct attr *)((char *)attrs))[id].w * ((struct attr *)((char *)attrs))[id].h * ents[i].frame;
        }
        if (a) {
            if (++ents[i].shown > 1) {
                if (!custom) {
                    if (i < 2 || sel == -1) {
                        if (++ents[i].frame > 7)
                            ents[i].frame = 0;
                    } else {
                        if (--ents[i].frame < 0)
                            ents[i].frame = 7;
                    }
                } else {
                    if (++ents[i].frame == ((struct attr *)((char *)attrs))[id].nframes)
                        ents[i].frame = 0;
                }
                ents[i].shown = 0;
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
            clipy = 0;
            p7d838 += 2;
            spr_w = *p7d764++;
            spr_h = *p7d764;
            if (!custom) {
                spr_x += 0x13;
                spr_y += 0xE;
            } else {
                spr_x += ((struct attr *)((char *)attrs))[id].w >> 1;
                spr_y += ((struct attr *)((char *)attrs))[id].h >> 1;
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
                spr_w = ((struct attr *)((char *)attrs))[id].w;
                spr_h = ((struct attr *)((char *)attrs))[id].h;
            }
            spr_draw();
        }
        if (shoot_out || two_race) {
            two = 1;
        } else {
            two = 0;
        }
        if (sel == -1 && car_locked[i]) {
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
        if (sel == -1 && two && cur_player == 1 && i == car_taken) {
            sprptr = gn7eae8;
            spr_draw();
        }
    }
}

/* ---- text */

/* 0x146d4: text in large letters, 11 pixels each; scaled: of the size wfont_w, wfont_h */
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
        spr_w = wfont_w;
        spr_h = wfont_h;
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
        sprptr = wfont_pics[c];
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

void spr_draw_opaque(void);
void box_draw(void);

/* 0x14890: text in small letters without a background */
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

/* 0x148f4: text in letters of 8 by 8; mode 1 and 2: in a box */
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
            sprptr = font_pics[c];
            spr_draw();
        }
        spr_x += 8;
    }
}

