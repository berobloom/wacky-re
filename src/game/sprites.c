/* sprites.c: the pictures, the data file WACKY.DAT, and text */

/* ---- sprites */

/* 0x13a74: loads the pictures that are always in memory, and sets where each one starts */
void sprites_load(void)
{
    char *p;
    int i;

    ani_giggles();
    datfind("WFONT1.SP");
    readdat(wfont, 8190);
    datfind("AJ.SP");
    readdat(ajdata, 4256);
    datfind("PUF.SP");
    readdat(pufdata, 4256);
    datfind("HANDLE.SP");
    readdat(handledata, 3680);
    datfind("LAP.SP");
    readdat(lapdata, 19542);
    datfind("HOGMIS.SP");
    readdat(hogdata, 6084);
    datfind("SPARK.SP");
    readdat(sparkdata, 360);
    datfind("OFONT.SP");
    readdat(ofont, 3904);
    readdat(ofont2, 3772);
    readdat(ofont3, 8768);
    datfind("GENEF.SP");
    readdat(genef, 14692);
    datfind("CRACK.SP");
    readdat(crackdata, 5208);
    datfind("ICONS.SP");
    readdat(icons, 5574);
    p = ofont3;
    for (i = 0; i < 137; i++) {
        font3_pics[i] = p;
        p += 64;
    }
    p = anidata;
    for (i = 0; i < 7; i++) {
        giggle_pics[i] = p;
        p += 6688;
    }
    p = icons;
    for (i = 0; i < 6; i++) {
        icon_pics[i] = p;
        p += 546;
    }
    speed_panel = p;
    p += 798;
    for (i = 0; i < 10; i++) {
        icon2_pics[i] = p;
        p += 150;
    }
    p = hogdata;
    p += 702;
    hog_pics = p;
    p += 702;
    fire_pic = p;
    p += 234;
    side_pic = p;
    p += 234;
    drop1_pic = p;
    p += 234;
    drop2_pic = p;
    p += 234;
    drop3_pic = p;
    p += 234;
    marker1_pics = p;
    p += 936;
    marker2_pics = p;
    p += 936;
    marker3_pics = p;
    p += 936;
    ice_pics = p;
    p = lapdata;
    p += 5104;
    for (i = 0; i < 10; i++) {
        lap_pics[i] = p;
        p += 638;
    }
    wrong_way1 = p;
    p += 1360;
    wrong_way2 = p;
    p += 1360;
    weapon_panel = p;
    p += 1558;
    lives_panel = p;
    p += 1235;
    ammo_panel = p;
    p += 1159;
    for (i = 0; i < 10; i++) {
        lives_pics[i] = p;
        p += 90;
    }
    locked_pic = p;
    datfind("SPRITE.ATR");
    readdat(&nsprattr, 2);
    readdat((char *)attrs, nsprattr * 40);
    p = wfont;
    for (i = 0; i < 42; i++) {
        wfont_pics[i] = p;
        p += 195;
    }
    p = ajdata;
    for (i = 0; i < 4; i++) {
        aj_pics[i] = p;
        p += 1064;
    }
    p = pufdata;
    for (i = 0; i < 4; i++) {
        puff_pics[i] = p;
        p += 1064;
    }
    p = handledata;
    for (i = 0; i < 8; i++) {
        pointer_left[i] = p;
        p += 460;
    }
    p = ofont;
    for (i = 0; i < 61; i++) {
        font_pics[i] = p;
        p += 64;
    }
    p = genef;
    for (i = 0; i < 6; i++) {
        cup_pics[i] = p;
        p += 644;
    }
    flag_pics[0] = p;
    p += 195;
    flag2_pic = p;
    p += 195;
    caret_pic = p;
    p += 195;
    lights[0] = p;
    p += 1064;
    light2_pic = p;
    p += 1064;
    light3_pic = p;
    p += 1064;
    boom_pics[0] = p;
    p += 1064;
    boom2_pic = p;
    p += 1064;
    boom3_pic = p;
    p += 1064;
    boom4_pic = p;
    p += 1064;
    taken_pic = p;
    p += 1064;
    mark_pic = p;
    p += 308;
    swipe_pic = p;
    p += 308;
    arrow_pic = p;
    p += 156;
    for (i = 0; i < 11; i++) {
        genef_pics[i] = p;
        p += 63;
    }
    duck_panel = p;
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
    ents[0].x = 27;
    ents[0].y = 16;
    ents[1].frame = 0;
    ents[1].x = 27;
    ents[1].y = 184;
    ents[2].frame = 7;
    ents[2].x = 294;
    ents[2].y = 16;
    ents[3].frame = 7;
    ents[3].x = 294;
    ents[3].y = 184;
    for (i = 0; i <= 3; i++) {
        ents[i].x -= 19;
        ents[i].y -= 14;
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
        spr_w = 38;
        spr_h = 28;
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
            sprptr = attrs[id].data
                + attrs[id].w * attrs[id].h * ents[i].frame;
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
                    if (++ents[i].frame == attrs[id].nframes)
                        ents[i].frame = 0;
                }
                ents[i].shown = 0;
            }
        }
        spr_x = ents[i].x;
        spr_y = ents[i].y;
        if (sel != -1) {
            if (!custom)
                scalep = scales[sel];
            else
                scalep = scales_ent[sel];
            scale_size = scalep;
            clipy = 0;
            scalep += 2;
            spr_w = *scale_size++;
            spr_h = *scale_size;
            if (!custom) {
                spr_x += 19;
                spr_y += 14;
            } else {
                spr_x += attrs[id].w >> 1;
                spr_y += attrs[id].h >> 1;
            }
            spr_y -= spr_h >> 1;
            spr_x -= spr_w >> 1;
            spr_draw_scaled();
            continue;
        } else {
            if (!custom) {
                spr_w = 38;
                spr_h = 28;
            } else {
                spr_w = attrs[id].w;
                spr_h = attrs[id].h;
            }
            spr_draw();
        }
        if (shoot_out || two_race) {
            two = 1;
        } else {
            two = 0;
        }
        if (sel == -1 && car_locked[i]) {
            spr_w = 54;
            spr_h = 9;
            sprptr = locked_pic;
            spr_x -= 11;
            spr_y += 18;
            spr_draw();
            spr_w = 38;
            spr_h = 28;
            spr_x += 11;
            spr_y -= 18;
        }
        if (sel == -1 && two && cur_player == 1 && i == car_taken) {
            sprptr = taken_pic;
            spr_draw();
        }
    }
}

/* ---- text */

/* 0x146d4: text in large letters, 11 pixels each; scaled: of the size wfont_w, wfont_h */
void wtext(int x, int y, char *s, int scaled)
{
    int i, ok, c, xv;
    volatile int sl[4];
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
        spr_w = 15;
        spr_h = 13;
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
                c = 40;
                break;
            case '?':
            case '~':
                c = 41;
                break;
            case ' ':
                c = 36;
                break;
            case '.':
                c = 37;
                break;
            case '<':
                c = 38;
                break;
            case '>':
            case '#':
                c = 39;
                break;
            default:
                ok = 0;
            }
        }
        if (!ok)
            c = 36;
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
        spr_x += 11;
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
            spr_h = 16;
            ink = 44;
            border = 38;
        } else {
            spr_x = x;
            border = 44;
            ink = 44;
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
                c = 36;
                ok = 1;
                break;
            case '.':
            case ':':
                c = 53;
                ok = 1;
                break;
            case '#':
                c = 38;
                ok = 1;
                break;
            case ',':
                c = 54;
                ok = 1;
                break;
            case '-':
                c = 55;
                ok = 1;
                break;
            case '\'':
                c = 57;
                ok = 1;
                break;
            case '@':
                c = 56;
                ok = 1;
                break;
            case '(':
                c = 44;
                ok = 1;
                break;
            case ')':
                c = 45;
                ok = 1;
                break;
            case '?':
                c = 52;
                ok = 1;
                break;
            case '&':
                c = 42;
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

