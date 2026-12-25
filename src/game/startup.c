/* ---- 0x336c8, 2832 bytes (caller 0x35ca4 at 0x363f3, start-up): allocates every fixed buffer:
 * the voice / engine / horn sample buffers (only for fx cards other than -1, 2 and 7), the six kart
 * sprite set names and sizes (kartsets[], 38X28 .. 18X13.INF), the level block v7d750 (0x4fa00 +
 * v7d648 * v7d644 * 4 + the set sizes), the car pool, palettes, picture buffers, sprite sets and
 * fonts. v7ebb8 sums the sizes; on a failure the request size goes to v7eb88, the message (the
 * game's own names: "Car_pool", "posmap", "sel_pal", ...) to the log when v88bea, and it returns 0.
 * Returns 1 after logging "tot malloc". */
extern char *A_voicedata;
#pragma aux A_voicedata "_voicedata"
extern char *A_enginedata;
#pragma aux A_enginedata "_enginedata"
extern char *A_sfx2data;
#pragma aux A_sfx2data "_sfx2data"
extern char *A_gigdata;
#pragma aux A_gigdata "_gigdata"
extern char *A_sfxdata;
#pragma aux A_sfxdata "_sfxdata"
extern char *A_v7d750;
#pragma aux A_v7d750 "_v7d750"
extern char *A_v7d708;
#pragma aux A_v7d708 "_v7d708"
extern char *A_map;
#pragma aux A_map "_map"
extern char *A_pal7d848;
#pragma aux A_pal7d848 "_pal7d848"
extern char *A_pal7d84c;
#pragma aux A_pal7d84c "_pal7d84c"
extern char *A_pal7d850;
#pragma aux A_pal7d850 "_pal7d850"
extern char *A_v7d858;
#pragma aux A_v7d858 "_v7d858"
extern char *A_screen0;
#pragma aux A_screen0 "_screen0"
extern char *A_p6a97c;
#pragma aux A_p6a97c "_p6a97c"
extern char *A_p6a980;
#pragma aux A_p6a980 "_screen2"
extern char *A_icons;
#pragma aux A_icons "_icons"
extern char *A_hogdata;
#pragma aux A_hogdata "_hogdata"
extern char *A_crackdata;
#pragma aux A_crackdata "_crackdata"
extern char *A_v7eb20;
#pragma aux A_v7eb20 "_v7eb20"
extern char *A_v7d820;
#pragma aux A_v7d820 "_v7d820"
extern char *A_v7d710;
#pragma aux A_v7d710 "_v7d710"
extern char *A_p7d718;
#pragma aux A_p7d718 "_p7d718"
extern char *A_v7d758;
#pragma aux A_v7d758 "_v7d758"
extern char *A_v7d85c;
#pragma aux A_v7d85c "_main_pal"
extern char *A_wfont;
#pragma aux A_wfont "_wfont"
extern char *A_ofont;
#pragma aux A_ofont "_ofont"
extern char *A_ofont3;
#pragma aux A_ofont3 "_ofont3"
extern char *A_anidata;
#pragma aux A_anidata "_anidata"
extern char *A_ofont2;
#pragma aux A_ofont2 "_ofont2"
extern char *A_ajdata;
#pragma aux A_ajdata "_ajdata"
extern char *A_pufdata;
#pragma aux A_pufdata "_pufdata"
extern char *A_handledata;
#pragma aux A_handledata "_handledata"
extern char *A_lapdata;
#pragma aux A_lapdata "_lapdata"
extern char *A_sparkdata;
#pragma aux A_sparkdata "_sparkdata"
extern char *A_genef;
#pragma aux A_genef "_genef"
extern char *A_img7eb5c;
#pragma aux A_img7eb5c "_img7eb5c"
extern char *A_img7eb3c;
#pragma aux A_img7eb3c "_img7eb3c"
extern char *A_v7ed14;
#pragma aux A_v7ed14 "_v7ed14"
extern char *A_v7ec98;
#pragma aux A_v7ec98 "_v7ec98"
extern int v7eb88, v7d62c, v7eba4, v7eba0;

int mem_alloc(void)
{
    short i;
    int n;

    v7ebb8 = 0;
    if (fxcard != -1 && fxcard != 7 && fxcard != 2) {
        v7ebb8 += 0x29810;
        A_voicedata = malloc(0x29810);
        if (A_voicedata == NULL) {
            if (v88bea)
                logerr("VOC buffer failed");
            v7eb88 = 0x29810;
            return 0;
        }
        v7ebb8 += 0x942;
        A_enginedata = malloc(0x942);
        if (A_enginedata == NULL) {
            if (v88bea)
                logerr("Engine VOC failed");
            v7eb88 = 0x942;
            return 0;
        }
        v7ebb8 += 0xe3a;
        A_sfx2data = malloc(0xe3a);
        if (A_sfx2data == NULL) {
            if (v88bea)
                logerr("My VOC failed");
            v7eb88 = 0xe3a;
            return 0;
        }
        v7ebb8 += 0xa410;
        A_gigdata = malloc(0xa410);
        if (A_gigdata == NULL) {
            if (v88bea)
                logerr("Devil Voices Failed");
            v7eb88 = 0xa410;
            return 0;
        }
        A_sfxdata = malloc(0xfe5);
        if (A_sfxdata == NULL) {
            if (v88bea)
                logerr("Horn voice failed");
            v7eb88 = 0xfe5;
            return 0;
        }
    }
    kartsets[0].f00 = 0x519c;
    strcpy(kartsets[0].name, "38X28.INF");
    kartsets[1].f00 = 0x3c28;
    strcpy(kartsets[1].name, "28X28.INF");
    kartsets[2].f00 = 0x1e38;
    strcpy(kartsets[2].name, "14X28.INF");
    kartsets[3].f00 = 0x3a70;
    strcpy(kartsets[3].name, "32X24.INF");
    kartsets[4].f00 = 0xffc;
    strcpy(kartsets[4].name, "15X13.INF");
    v7d628 = 0;
    kartsets[5].f00 = 0x1324;
    strcpy(kartsets[5].name, "18X13.INF");
    for (i = 0; i < 6; i++)
        v7d628 += kartsets[i].f00;
    v7d640 = 0x3c00;
    v7d658 = 0x15e00;
    v7d604 = 0x36000;
    v7d62c = 0x2000;
    v7d600 = v7d648 * v7d644 * 4;
    n = 0x4fa00 + v7d600 + v7d628;
    v7ebb8 += n;
    A_v7d750 = malloc(n);
    if (A_v7d750 == NULL) {
        if (v88bea)
            logerr("Buffer failed");
        v7eb88 = n;
        return 0;
    }
    v7ebb8 += 0x1f2c0;
    A_v7d708 = malloc(0x1f2c0);
    if (A_v7d708 == NULL) {
        if (v88bea)
            logerr("Car_pool failed");
        v7eb88 = 0x1f2c0;
        return 0;
    }
    v7ebb8 += v7d62c;
    A_map = malloc(v7d62c);
    if (A_map == NULL) {
        if (v88bea)
            logerr("posmap failed");
        v7eb88 = v7d62c;
        return 0;
    }
    v7ebb8 += 0x300;
    A_pal7d848 = malloc(0x300);
    if (A_pal7d848 == NULL) {
        if (v88bea)
            logerr("sel_combat_pal failed");
        v7eb88 = 0x300;
        return 0;
    }
    v7ebb8 += 0x300;
    A_pal7d84c = malloc(0x300);
    if (A_pal7d84c == NULL) {
        if (v88bea)
            logerr("sel_pal failed");
        v7eb88 = 0x300;
        return 0;
    }
    v7ebb8 += 0x300;
    A_pal7d850 = malloc(0x300);
    if (A_pal7d850 == NULL) {
        if (v88bea)
            logerr("spare_pal failed");
        v7eb88 = 0x300;
        return 0;
    }
    v7ebb8 += 0x300;
    A_v7d858 = malloc(0x300);
    if (A_v7d858 == NULL) {
        if (v88bea)
            logerr("dum_pal failed");
        v7eb88 = 0x300;
        return 0;
    }
    v7ebb8 += 0xfa00;
    A_screen0 = malloc(0xfa00);
    if (A_screen0 == NULL) {
        if (v88bea)
            logerr("Picbufs[0] Failed");
        v7eb88 = 0xfa00;
        return 0;
    }
    A_v7ed14 = A_screen0;
    A_v7ec98 = A_screen0;
    v7ebb8 += 0xabe0;
    A_p6a97c = malloc(0xabe0);
    if (A_p6a97c == NULL) {
        if (v88bea)
            logerr("picbufs[1] failed");
        v7eb88 = 0xabe0;
        return 0;
    }
    v7ebb8 += 0x13880;
    A_p6a980 = malloc(0x13880);
    if (A_p6a980 == NULL) {
        if (v88bea)
            logerr("Picbufs[2] Failed");
        v7eb88 = 0x13880;
        return 0;
    }
    v7ebb8 += 0x15c6;
    A_icons = malloc(0x15c6);
    if (A_icons == NULL) {
        if (v88bea)
            logerr("Icons sp Failed");
        v7eb88 = 0x15c6;
        return 0;
    }
    v7ebb8 += 0x1900;
    A_hogdata = malloc(0x1900);
    if (A_hogdata == NULL) {
        if (v88bea)
            logerr("Weapons sp Failed");
        v7eb88 = 0x1900;
        return 0;
    }
    v7ebb8 += 0x1458;
    A_crackdata = malloc(0x1458);
    if (A_crackdata == NULL) {
        if (v88bea)
            logerr("crack sp Failed");
        v7eb88 = 0x1458;
        return 0;
    }
    v7ebb8 += v7eba4;
    A_v7eb20 = malloc(v7eba4);
    if (A_v7eb20 == NULL) {
        if (v88bea)
            logerr("ingame sprites failed");
        v7eb88 = v7eba4;
        return 0;
    }
    v7ebb8 += v7eba0;
    A_v7d820 = malloc(v7eba0);
    if (A_v7d820 == NULL) {
        if (v88bea)
            logerr("effects Failed");
        v7eb88 = v7eba0;
        return 0;
    }
    v7ebb8 += 0x300;
    A_v7d710 = malloc(0x300);
    if (A_v7d710 == NULL) {
        if (v88bea)
            logerr("tmp_pal Failed");
        v7eb88 = 0x300;
        return 0;
    }
    v7ebb8 += 0x300;
    A_p7d718 = malloc(0x300);
    if (A_p7d718 == NULL) {
        if (v88bea)
            logerr("pp Failed");
        v7eb88 = 0x300;
        return 0;
    }
    v7ebb8 += 0x300;
    A_v7d758 = malloc(0x300);
    if (A_v7d758 == NULL) {
        if (v88bea)
            logerr("cpl Failed");
        v7eb88 = 0x300;
        return 0;
    }
    v7ebb8 += 0x300;
    A_v7d85c = malloc(0x300);
    if (A_v7d85c == NULL) {
        if (v88bea)
            logerr("menu_pal Failed");
        v7eb88 = 0x300;
        return 0;
    }
    v7ebb8 += 0x1ffe;
    A_wfont = malloc(0x1ffe);
    if (A_wfont == NULL) {
        if (v88bea)
            logerr("font1_ptr Failed");
        v7eb88 = 0x1ffe;
        return 0;
    }
    v7ebb8 += 0xf40;
    A_ofont = malloc(0xf40);
    if (A_ofont == NULL) {
        if (v88bea)
            logerr("font2_ptr Failed");
        v7eb88 = 0xf40;
        return 0;
    }
    v7ebb8 += 0x2240;
    A_ofont3 = malloc(0x2240);
    if (A_ofont3 == NULL) {
        if (v88bea)
            logerr("s_font Failed");
        v7eb88 = 0x2240;
        return 0;
    }
    v7ebb8 += 0xb6e0;
    A_anidata = malloc(0xb6e0);
    if (A_anidata == NULL) {
        if (v88bea)
            logerr("gigdat failed");
        v7eb88 = 0xb6e0;
        return 0;
    }
    v7ebb8 += 0xebc;
    A_ofont2 = malloc(0xebc);
    if (A_ofont2 == NULL) {
        if (v88bea)
            logerr("Logo failed");
        v7eb88 = 0xebc;
        return 0;
    }
    v7ebb8 += 0x10a0;
    A_ajdata = malloc(0x10a0);
    if (A_ajdata == NULL) {
        if (v88bea)
            logerr("aj Failed");
        v7eb88 = 0x10a0;
        return 0;
    }
    v7ebb8 += 0x10a0;
    A_pufdata = malloc(0x10a0);
    if (A_pufdata == NULL) {
        if (v88bea)
            logerr("puf Failed");
        v7eb88 = 0x10a0;
        return 0;
    }
    v7ebb8 += 0xe60;
    A_handledata = malloc(0xe60);
    if (A_handledata == NULL) {
        if (v88bea)
            logerr("handle Failed");
        v7eb88 = 0xe60;
        return 0;
    }
    v7ebb8 += 0x4c56;
    A_lapdata = malloc(0x4c56);
    if (A_lapdata == NULL) {
        if (v88bea)
            logerr("lap_sp Failed");
        v7eb88 = 0x4c56;
        return 0;
    }
    v7ebb8 += 0x168;
    A_sparkdata = malloc(0x168);
    if (A_sparkdata == NULL) {
        if (v88bea)
            logerr("orig_spark Failed");
        v7eb88 = 0x168;
        return 0;
    }
    v7ebb8 += 0x3964;
    A_genef = malloc(0x3964);
    if (A_genef == NULL) {
        if (v88bea)
            logerr("genef Failed");
        v7eb88 = 0x3964;
        return 0;
    }
    A_img7eb5c = malloc(0xf3c);
    v7ebb8 += 0xf3c;
    if (A_img7eb5c == NULL) {
        if (v88bea)
            logerr("Little maps failed");
        v7eb88 = 0xf3c;
        return 0;
    }
    A_img7eb3c = malloc(0xf3c);
    v7ebb8 += 0xf3c;
    if (A_img7eb3c == NULL) {
        if (v88bea)
            logerr("Little maps save SP failed");
        v7eb88 = 0xf3c;
        return 0;
    }
    if (v88bea)
        fprintf(errlog, "tot malloc=%d\n", v7ebb8);
    return 1;
}

/* ---- 0x341d8, 48 bytes (callers sound setup 0x1127, 0x1146, ...; T2.C): drains the key buffer,
 * prints "Press any key when ready.." and waits for a key. */
void waitkey(void)
{
    while (kbhit())
        getch();
    printf("    \n");
    printf("Press any key when ready..\n");
    getch();
}

/* ---- 0x34208, 408 bytes (no direct caller found): draws every player with f00 == 1 straight ahead
 * of the camera (no turn, no side offset: spr_x centred on 0xa0) with the 4th face frame
 * (img[4]) at the scale of its distance |view_y - y|; a player more than 1000 away gets f00 = 2.
 * A cut-down players_project; LIKELY the start-line view of the karts in front.
 * v7d878 = the rows cut off the bottom * 4, from the n computed before spr_h is shortened (0x34332-0x3435f).
 * MATCH (2026-12-23), no stand-ins: every skip steps the global itself (`v7d800++; continue;`) and so does the end of the
 * body; 9.5b merges the tails (0x3437c), only the far skip keeps its own (0x3425b). With one shared step the pointer has
 * too few uses for a register and stays in memory: that was the "promotion" this function was thought to miss. */
void players_ahead(void)
{
    short c, k, n;
    int d;

    for (v7d800 = players, v88b72 = 0; v88b72 <= 7; v88b72++) {
        if (v7d800->f00 != 1) {
            v7d800++;
            continue;
        }
        d = abs(view_y - v7d800->y);
        c = 0xa0;
        if (d > 1000) {
            v7d800->f00 = 2;
            v7d800++;
            continue;
        }
        k = (d - 0x7c) / 0x46;
        if (k < 0)
            k = 0;
        if (k > 9)
            k = 9;
        spr_y = tb6bd00[d];
        p7d838 = tab6e470[k];
        sprptr = faces[v88b72].img[4];
        p7d764 = p7d838;
        p7d838 += 2;
        spr_w = *p7d764++;
        spr_h = *p7d764;
        spr_y -= spr_h;
        if (spr_y > 0xc7) {
            v7d800++;
            continue;
        }
        c -= spr_w >> 1;
        v7d878 = 0;
        if (spr_h - 1 + spr_y > 0xc7) {
            n = spr_h - 1 + spr_y - 0xc7;
            spr_h -= n;
            if (spr_h <= 0) {
                v7d800++;
                continue;
            }
            v7d878 = 4 * n;
        }
        spr_x = c;
        spr_draw_scaled();
        v7d800++;
    }
}

/* ---- 0x343a0, 184 bytes (caller 0x348f4 at 0x34c08): draws the screen2 picture at the scale of
 * distance d (row tb6bd00[d], frame size tab6e470[(d - 0x7c) / 0x46, 0..9]), lifted by `lift` and
 * centred on x.
 * spr_y itself is the register value (BX): stored before the call, loaded again after it, 0x3444b. c is a copy of d used
 * once, so it lives in a stack slot (0x343a9). Stand-ins without code: the empty ifs and the self-copies. */
void pic_at(int d, int lift, short x)
{
    short k, y; int n, c;
    c = d;
    if (c) ;

    k = (d - 0x7c) / 0x46;
    if (k < 0)
        k = 0;
    { short c_ = k; k = c_; }
    if (k > 9)
        k = 9;
    { short v_ = tb6bd00[c];
    { short c_ = spr_y; spr_y = c_; }
    spr_y = v_; }
    if (k) ;
    p7d838 = tab6e470[k];
    sprptr = screen2;
    v7d878 = 0;
    p7d764 = p7d838;
    p7d838 += 2;
    spr_w = *p7d764++;
    spr_h = *p7d764;
    spr_y -= spr_h;
    spr_y -= lift;
    spr_x = x - (spr_w >> 1);
    spr_draw_scaled();
}

/* ---- 0x34458, 860 bytes (caller 0x35ca4 at 0x3677f, start-up): the release check. 42.GAM in the
 * DAT means registered and upgraded (edition 3), 20.GAM registered (2), neither shareware (1, and
 * v7e574 1). Shows CHECK.PCX (palette from its last 0x300 bytes into v7d858) with the release
 * lines, the copyright and PRESS FIRE; unless v7ecbc, fades in and waits up to 2000 ticks for fire
 * (or the key_select key) or Esc.
 * differs: only the stack slots of n and y swap (game n esp+0x190 and y esp+0x194 - fndiff's game
 * column at 0x344f5 is `mov dword [esp+0x190],2` and at 0x345f0 `mov dword [esp+0x194],0x54`; ours
 * the reverse); declaration order, placement and int/short mixes do not move them. Documented dead end: Watcom's
 * scalar slot permutation (GOTCHAS "Watcom does not allocate scalar stack slots in declaration
 * order", 43 declaration orders probed for enter_name). Iter 30: y first assigned at the top or
 * before the v7e574 test (8 rows), int n, y (34 rows). Iter 54: `volatile short n, y` - 18 rows, the
 * two slots unchanged (0x190/0x194): volatile forces memory but not the slot order. */
extern int v7ecbc;

void release_check(void)
{
    char lines[10][40];
    short n, y;
    short i;
    char *pal;

    strcpy(lines[1], "WACKY WHEELS VERSION 1.1");
    v88bd6 = datfind("42.GAM");
    if (!v88bd6) {
        v88bd6 = datfind("20.GAM");
        if (!v88bd6) {
            v7e574 = 1;
            edition = 1;
        } else {
            v7e574 = 0;
            edition = 2;
        }
    } else {
        v7e574 = 0;
        edition = 3;
    }
    if (v7e574) {
        n = 2;
        strcpy(lines[2], "SHAREWARE RELEASE.");
    } else {
        n = 4;
        strcpy(lines[2], "THIS IS REGISTERED");
        if (edition == 3)
            strcat(lines[2], " AND UPGRADED");
        strcat(lines[2], ".");
        strcpy(lines[3], "IF YOU DID NOT PURCHASE THIS COPY");
        strcpy(lines[4], "THEN PLEASE SELECT ORDERING.");
    }
    pcx_load("CHECK.PCX", 0);
    pal = v7d858;
    datfind("CHECK.PCX");
    seekdat(telldat() + datsize() - 0x300);
    y = 0x54;
    readdat(pal, 0x300);
    pal_6bit_x((unsigned char *)pal);
    pcx_skip = 0;
    page_draw = 0x3e80;
    pcx_src = screen0;
    pcx_blit();
    page_draw = 0x3e80;
    for (i = 1; i <= n; i = 1 + i) {    /* this spelling gives the game's slot order (permute.py, iter 56) */
        print_at(center_x(strlen(lines[i]) * 8), y, lines[i], 0);
        y += 10;
    }
    strcpy(lines[1], "COPYRIGHT BEAVIS-SOFT 1994");
    print_at(center_x(strlen(lines[1]) * 8), 0xa0, lines[1], 0);
    print_at(center_x(strlen("PRESS FIRE") * 8), 0xb8, "PRESS FIRE", 0);
    page_show();
    if (key88ccd) {
        screenshot();
        if (key88ccd)
            while (key88ccd)
                ;
    }
    if (!v7ecbc) {
        fade_in((unsigned char *)v7d858);
        wait_release(0);
        ticks = 0;
        do {
            player_keys = keys_one;
            ctl_setup(0);
            buttons_poll();
            if (key_select)
                btn_go = 1;
        } while (!btn_go && last_scan != 1 && ticks < 2000);
        wait_release(0);
    }
}

/* ---- 0x347b4, 320 bytes (caller 0x348f4 at 0x34b63): draws the 60 32x32 tiles of v7d75c
 * (0x400 bytes each) as a 10 x 6 grid with grab32, then fills the 128 x 128 tile-pointer map at
 * tilemap (through v7d688) with them repeated: row r of the map uses tile row r % 6, column c tile
 * c % 10. LIKELY the background of a menu screen. */
void grab32(void);

void tiles_setup(void)
{
    int i, j, k, row;
    char *p, *base;

    spr_w = 0x20;
    spr_h = 0x20;
    spr_y = 0;
    p = v7d75c;
    for (j = 0; j <= 5; j++) {
        spr_x = 0;
        for (i = 0; i <= 9; i++) {
            sprptr = p;
            grab32();
            p += 0x400;
            spr_x += 0x20;
        }
        spr_y += 0x20;
    }
    row = 0;
    v7d688 = (int *)tilemap;
    for (j = 0; j <= 0x7f; j++) {
        p = v7d75c + row * 0x2800;
        base = p;
        k = 0;
        for (i = 0; i <= 0x7f; i++) {
            *v7d688++ = (int)p;
            p += 0x400;
            if (++k > 9) {
                p = base;
                k = 0;
            }
        }
        if (++row > 5)
            row = 0;
    }
}

/* ---- 0x348f4, 2534 bytes (caller 0x35ca4 at 0x36784, start-up): the intro. Unless v7ecbc (skip):
 * the APOGEE song (+ pathext) into v7eb00; TABLES.DAT as a picture (up to 3000 ticks, fire / Esc
 * after 100); then APOG1.PCX as the camera flies along the demo track (curpos from 0x5a0, the view
 * growing from a 1-line strip, spr_y 0x81 / spr_h 1, by 6 a frame) while the screen0 logo drops in
 * with pic_at once the view is full (voice 0xc); the APOGEE song plays once (to its end with music,
 * else 0x16 logo steps). Then the menu song, BEAVIS.PCX (0x110 ticks), and WINTRO.PCX with the
 * eight karts driving past one by one (players_ahead, voice 8 as each starts) until the last is
 * gone, 0x3c ticks and a key. Ends with the WINTRO palette copied to v7d858 and CHECK.PCX loaded
 * (palette into main_pal). v7d998 is 1 during the fly-over and restored after.
 * MATCH (2026-12-23), from 12 rows: the fread buffer in a local (0x3499a); MUSIC_ONCE for music_start(v7eb00, 0)
 * (0x34c5c); frame_start in a local with one self-copy in the wait loop (EAX, the difference EDX, 0x3515d); `j == k + 1`
 * once that was right; y and w declared before lift and dist; two self-copies of oldmode for the frame order. The
 * self-copies are stand-ins for weight the source had by other means. */
void vram_clear(void);
void rows_restore(void);
extern int v7aa98;

void intro(void)
{
    char buf[20];
    int oldmode, first, n, fly;
    short done;
    int y, w, lift, dist, snd, t;
    short i, k, j;
    char *pal;

    v88bd4 = 1;
    oldmode = v7d998;
    { int c = oldmode; oldmode = c; } /* self-copies: they order the frame slots, see the note */
    { int c = oldmode; oldmode = c; }
    if (v7ecbc) {
        kartsets_load(0);
        goto out;
    }
    if (musicon) {
        makepath(buf, "APOGEE");
        datfind(buf);
        {
            void *music = (void *)v7eb00; /* 0x3499a: loaded before datfile */
            FILE *f = datfile;

            fread(music, datdir[datidx].size, 1, f);
        }
    }
    if (pcxfile_load("TABLES.DAT", 0)) {
        file_pal("TABLES.DAT", (unsigned char *)v7d858);
        palptr = pal7d850;
        getpalette();
        fade_out(pal7d850);
        pcx_skip = 0;
        page_draw = 0x3e80;
        pcx_src = screen0;
        pcx_blit();
        page_draw = 0x3e80;
        page_show();
        if (key88ccd) {
            screenshot();
            if (key88ccd)
                while (key88ccd)
                    ;
        }
        fade_in((unsigned char *)v7d858);
        ticks = 0;
        do {
            if (ticks >= 100) {
                player_keys = keys_one;
                ctl_setup(0);
                buttons_poll();
                if (key_select)
                    btn_go = 1;
                if (btn_go || last_scan == 1)
                    break;
            }
        } while (ticks < 3000);
    }
    palptr = pal7d850;
    getpalette();
    fade_out(pal7d850);
    vram_clear();
    page_draw = 0xbb80;
    pcx_load("APOG1.PCX", 0);
    pal = v7d858;
    datfind("APOG1.PCX");
    seekdat(telldat() + datsize() - 0x300);
    readdat(pal, 0x300);
    pal_6bit_x((unsigned char *)pal);
    v7d998 = 1;
    pcx_skip = 0;
    i = page_draw;
    pcx_src = screen0;
    pcx_blit();
    page_draw = i;
    page_show();
    if (key88ccd) {
        screenshot();
        if (key88ccd)
            while (key88ccd)
                ;
    }
    tiles_setup();
    detail_lvl = 1;
    curpos = 0x5a0;
    view_x = 0xbcc;
    view_y = 0x834;
    page_draw = 0x3e80;
    ticks = 0;
    ticks2 = 0;
    first = 1;
    y = 0x81;
    w = 1;
    lift = 0x3c;
    dist = 0x462;
    fly = 0;
    n = 0;
    for (;;) {
        ticks = 0;
        spr_y = y;
        spr_h = w;
        floor_draw();
        rows_restore();
        if (fly)
            pic_at(dist, lift, 0x82);
        page_show();
        if (key88ccd) {
            screenshot();
            if (key88ccd)
                while (key88ccd)
                    ;
        }
        if (!page_draw)
            page_draw = 0x3e80;
        else
            page_draw = 0;
        if (first) {
            MUSIC_ONCE(v7eb00);
            dac_count = 0x100;
            dac_first = 0;
            first = 0;
            palptr = v7d858;
            dac_load();
        }
        while (ticks <= 6)
            ;
        if (musicon) {
            if (!MUSIC_SongPlaying() && n >= 8)
                break;
        } else if (n >= 0x16)
            break;
        player_keys = keys_one;
        ctl_setup(0);
        buttons_poll();
        if (key_select)
            btn_go = 1;
        if (btn_go || last_scan == 1)
            break;
        if (fly) {
            lift -= 4;
            if (lift < 0)
                lift = 0;
            dist -= 100;
            if (dist < 0x8c) {
                dist = 0x8c;
                n++;
            }
        }
        y -= 6;
        w += 6;
        if (y < 0) {
            w = 0x82;
            y = 0;
        }
        if (w > 0x82) {
            w = 0x82;
            y = 0;
        }
        if (y == 0 && w == 0x82) {
            path_pt_scale();
            v7d798 = probe_x;
            v7d79c = probe_y;
            curpos += 0x1e;
            if (curpos >= 0x780)
                curpos -= 0x780;
            path_pt_scale();
            v7d768 = v7d798 - probe_x;
            v7d76c = v7d79c - probe_y;
            view_x += v7d768;
            ticks2++;
            view_y += v7d76c;
            if (ticks2 > 3) {
                if (!fly) {
                    fly = 1;
                    voice_play(0xc);
                }
                ticks2 = 0;
            }
        } else
            view_y += 6;
    }
    palptr = pal7d850;
    getpalette();
    fade_out(pal7d850);
    v7d998 = oldmode;
    music_start(menusong, 1);
    kartsets_load(0);
    pcx_load("BEAVIS.PCX", 0);
    pal = v7d858;
    datfind("BEAVIS.PCX");
    seekdat(telldat() + datsize() - 0x300);
    readdat(pal, 0x300);
    pal_6bit_x((unsigned char *)pal);
    pcx_skip = 0;
    page_draw = 0x3e80;
    pcx_src = screen0;
    pcx_blit();
    page_draw = 0x3e80;
    page_show();
    if (key88ccd) {
        screenshot();
        if (key88ccd)
            while (key88ccd)
                ;
    }
    fade_in((unsigned char *)v7d858);
    ticks = 0;
    do {
        player_keys = keys_one;
        ctl_setup(0);
        buttons_poll();
        if (key_select)
            btn_go = 1;
    } while (!btn_go && last_scan != 1 && ticks < 0x110);
    palptr = pal7d850;
    getpalette();
    fade_out(pal7d850);
    pcx_load("WINTRO.PCX", 0);
    pal = main_pal;
    datfind("WINTRO.PCX");
    seekdat(telldat() + datsize() - 0x300);
    readdat(pal, 0x300);
    pal_6bit_x((unsigned char *)pal);
    pcx_skip = 0;
    page_draw = 0x3e80;
    pcx_src = screen0;
    pcx_blit();
    page_draw = 0x3e80;
    page_from = 0x3e80;
    page_to = 0x7d00;
    page_copy();
    page_show();
    if (key88ccd) {
        screenshot();
        if (key88ccd)
            while (key88ccd)
                ;
    }
    fade_in((unsigned char *)main_pal);
    ticks = 0;
    while (ticks < 0x3c)
        ;
    page_from = 0x7d00;
    view_y = 0;
    for (v7d800 = players, i = 0; i <= 7; i++) {
        v7d800->f00 = 0;
        v7d800->x = view_x;
        v7d800++;
        v7d800[-1].y = view_y + 0x3c;
    }
    players[0].f00 = 1;
    k = 0;
    ticks = 0;
    ticks2 = 0;
    voices_reset();
    voice_play(8);
    snd = 8;
    for (;;) {
        frame_start = ticks;
        page_to = page_draw;
        page_copy();
        players_ahead();
        page_show();
        if (key88ccd) {
            screenshot();
            if (key88ccd)
                while (key88ccd)
                    ;
        }
        if (!page_draw)
            page_draw = 0x3e80;
        else
            page_draw = 0;
        {
            int t0 = frame_start;

            while (ticks - t0 <= 8) {
                int c = t0;           /* a self-copy: t0 gets EAX, the difference EDX (0x35162) */

                t0 = c;
            }
        }
        for (v7d800 = players, j = 0; j <= 7; j++, v7d800++) {
            done = v7d800->f00 == 2;
            if (v7d800->f00)
                v7d800->y += 0x1c;
            if (!v7d800->f00 && j == k + 1 && abs(v7d800->y - players[k].y) >= 400) {
                if (sfxon) {
                    if (FX_SoundActive(v7aa98))
                        FX_StopSound(v7aa98);
                    voice_play(snd);
                }
                k++;
                v7d800->f00 = 1;
            }
        }
        if (done)
            break;
        if (ticks < 0x3c)
            continue;
        player_keys = keys_one;
        ctl_setup(0);
        buttons_poll();
        if (key_select)
            btn_go = 1;
        if (btn_go || last_scan == 1)
            break;
    }
out:
    for (i = 0; i <= 0x2ff; i++)
        v7d858[i] = main_pal[i];
    pcx_load("CHECK.PCX", 0);
    pal = main_pal;
    datfind("CHECK.PCX");
    seekdat(telldat() + datsize() - 0x300);
    readdat(pal, 0x300);
    pal_6bit_x((unsigned char *)pal);
}

/* ---- 0x352dc, 69 bytes (missing from the start list; caller see names file): sets text mode 3
 * (int 10h AX 3), then asks for the display combination code (AX 0x1a00); returns 1 when the BIOS
 * answers AL 0x1a, i.e. a VGA BIOS is present. */
int vga_check(void)
{
    union REGS m, r;

    m.h.ah = 0;
    m.h.al = 3;
    int386(0x10, &m, &m);
    r.w.ax = 0x1a00;
    int386(0x10, &r, &r);
    return r.h.al == 0x1a;
}

/* ---- 0x35324, 261 bytes (caller trial_book 0x2f01b): writes the time-trial book trial70730
 * (0xe10 bytes) to <savedir>WACKY<n>.TIM. */
extern char savedir[];                  /* 0x7c158: directory prefix of the save files */
#pragma aux savedir "_arr7c158"

void trial_write(int n)
{
    char name[0x80];
    char num[0x28];
    FILE *f;

    strcpy(name, savedir);
    itoa(n, num, 10);
    strcat(name, "WACKY");
    strcat(name, num);
    strcat(name, ".TIM");
    f = fopen(name, "wb");
    fwrite(trial70730, 0xe10, 1, f);
    fclose(f);
}

/* ---- 0x3542c, 261 bytes (caller 0x1d0d0, the high-score entry): writes the score rows from
 * tbl77758 + 0x450 (0x19e0 bytes, six rows of 0x450) to <savedir>WACKY<n>.HI. */
void scores_write(int n)
{
    char name[0x80];
    char num[0x28];
    FILE *f;

    strcpy(name, savedir);
    itoa(n, num, 10);
    strcat(name, "WACKY");
    strcat(name, num);
    strcat(name, ".HI");
    f = fopen(name, "wb");
    fwrite(tbl77758 + 0x450, 0x19e0, 1, f);
    fclose(f);
}

/* ---- 0x35534, 483 bytes (caller 0x35ca4 at 0x36845, start-up): reads WACKY.DTT (0x60 bytes: four
 * records {name padded with blanks to 16, value}) into dtt6e768. When the file is missing it first
 * writes the defaults SHAUN 16, ANDY 12, NUGGET 8, RUEBEN 6. This is the Duck Shoot hall of fame
 * (duckfame, shown and updated by duck_screen). */

void duckfame_load(void)
{
    char name[0x80];
    char names[4][10] = { "SHAUN", "ANDY", "NUGGET", "RUEBEN" };
    int vals[4];
    FILE *f;
    int i;

    vals[0] = 0x10;
    vals[1] = 0xc;
    vals[2] = 8;
    vals[3] = 6;
    strcpy(name, savedir);
    strcat(name, "WACKY.DTT");
    f = fopen(name, "rb");
    if (!f) {
        for (i = 0; i < 4; i++) {
            strcpy(duckfame[i].name, names[i]);
            while (strlen(duckfame[i].name) < 0x10)
                strcat(duckfame[i].name, " ");
            duckfame[i].score = vals[i];
        }
        f = fopen(name, "wb");
        fwrite(duckfame, 0x60, 1, f);
        fclose(f);
        f = fopen(name, "rb");
    }
    fread(duckfame, 0x60, 1, f);
    fclose(f);
}

/* ---- 0x35718, 148 bytes (caller main_menu 0x20585): writes the Duck Shoot hall of fame to
 * <savedir>WACKY.DTT. */
void duckfame_write(void)
{
    char name[0x80];
    FILE *f;

    strcpy(name, savedir);
    strcat(name, "WACKY.DTT");
    f = fopen(name, "wb");
    fwrite(duckfame, 0x60, 1, f);
    fclose(f);
}

/* ---- 0x357ac, 970 bytes (callers detail_menu 0x... and start-up, n = the save slot engine):
 * reads <savedir>WACKY<n>.TIM into trial70730 (0xe10) and WACKY<n>.HI into tbl77758 + 0x450
 * (0x19e0); a missing file is first created from the DAT's defaults WAC<n>.OTT / WAC<n>.HTT. */
void records_load(int n)
{
    char name[0x80];
    char dname[0x50];
    char num[0x28];
    FILE *f;

    strcpy(name, savedir);
    itoa(n, num, 10);
    strcat(name, "WACKY");
    strcat(name, num);
    strcat(name, ".TIM");
    f = fopen(name, "rb");
    if (!f) {
        itoa(n, num, 10);
        strcpy(dname, "WAC");
        strcat(dname, num);
        strcat(dname, ".OTT");
        datfind(dname);
        fread(trial70730, 0xe10, 1, datfile);
        f = fopen(name, "wb");
        fwrite(trial70730, 0xe10, 1, f);
        fclose(f);
        f = fopen(name, "rb");
    }
    fread(trial70730, 0xe10, 1, f);
    fclose(f);
    strcpy(name, savedir);
    itoa(n, num, 10);
    strcat(name, "WACKY");
    strcat(name, num);
    strcat(name, ".HI");
    f = fopen(name, "rb");
    if (!f) {
        itoa(n, num, 10);
        strcpy(dname, "WAC");
        strcat(dname, num);
        strcat(dname, ".HTT");
        datfind(dname);
        fread(tbl77758 + 0x450, 0x19e0, 1, datfile);
        f = fopen(name, "wb");
        fwrite(tbl77758 + 0x450, 0x19e0, 1, f);
        fclose(f);
        f = fopen(name, "rb");
    }
    fread(tbl77758 + 0x450, 0x19e0, 1, f);
    fclose(f);
}

/* ---- 0x35b78, 54 bytes (caller end_screen): puts the text cursor at column x, row y (1-based;
 * int 10h AH 2, page 0); without `show` parks it below the screen (row 0x19, column 0). */
void cursor_at(int x, int y, int show)
{
    union REGS in, out;

    y--;
    x--;
    if (!show) {
        y = 0x19;
        x = 0;
    }
    in.h.ah = 2;
    in.h.dl = x;
    in.h.dh = y;
    in.h.bh = 0;
    int386(0x10, &in, &out);
}

/* ---- 0x35bb0, 241 bytes (caller 0x35ca4 at 0x36a2f, on exit): shows the DOS end screen `name`
 * from the DAT (0xfa0 bytes = 80 x 25 text cells, read into screen0 and put on screen by textscreen_show),
 * cursor to the last row, waits for a key. When the entry is missing: beep, "Cannot find DOS end
 * screen %s", key. */
void textscreen_show(void);
void cursor_at_x(int x, int y, int show);
#pragma aux cursor_at_x "cursor_at_"

void end_screen(char *name)
{
    int found;

    found = datfind(name);
    if (!found) {
        while (kbhit())
            getch();
        putchar(7);
        printf("Cannot find DOS end screen %s\n", name);
        fflush(stdout);
        getch();
        return;
    }
    pcx_src = screen0;
    fread(screen0, 0xfa0, 1, datfile);
    while (kbhit())
        getch();
    textscreen_show();
    cursor_at_x(0x4f, 0x18, 1);
    getch();
}

/* ---- 0x35ca4, 3498 bytes: main (called from the C start-up 0x4374a). Initialises the globals,
 * opens WACKY.DAT and reads WACKY.ING into cfg7ee1c, finds WACKY.CFG (in %APOGEECD% when set),
 * checks its size (0xada) and its 0xfa marker, parses the command line (cheats TURBO 1, JUMP 2,
 * HOG 4, ICE 8, FIRE 0x10 into the karts' fe0 flags; NOW skips the intro; /1 /2 /3 the frame
 * rate v7ed08 12 / 6 / 0; /DEBUG the error log), checks for VGA, allocates (mem_alloc), starts
 * sound and the three timer tasks, loads songs, sprites and tables (VEL.TAB, VEL2.TAB, VIEW,
 * SLP), sets mode 0x13 with the BEACH.PCX palette, installs the keyboard handler, runs the
 * release check, the intro and the main menu; on the way out END1.PCX for the shareware
 * release, shuts everything down and shows the DOS end screen (WWSW.BIN / WWREG.BIN).
 * MATCH (2026-12-23). `k = 6` stands before the sprites_load call (0x3656f). Which uses share a variable decided the rest:
 * the exact text has one flag for the CD path and the VGA test, one palette pointer, `v` for the options too and `bad` as
 * the VEL2 counter. The sharing is what the search found, not proof of the author's names. setvmode sets ah before al
 * (0x35dd0), the size test is an inlined flength (0x36002). Self-copies and the int copies are stand-ins, no code. */
struct task *TS_ScheduleTask(void (*f)(struct task *), int rate, int prio, void *data);
void TS_Dispatch(void);
void TS_Terminate(struct task *t);
void MUSIC_Shutdown(void);
void FX_Shutdown(void);
void rowtab_init(void);
void modex_init(void);
extern struct task *t7ee00, *t7ee04;
#pragma aux t7ee00 "_v7ee00"
#pragma aux t7ee04 "_v7ee04"
extern struct task *comtask_t;
#pragma aux comtask_t "_comtask"
extern int v7ecdc, v7ec78, keytab, v7ec54, rowtab, v7d81c, v7d818, w775e6;
#pragma aux w775e6 "_v775e6"
extern short v88caa, v88c78, v88c1c, kbd_busy;
extern short w7d328[8];
#pragma aux w7d328 "_arr7d328"
extern int kfe0_684f0, kfe0_685f4;
#pragma aux kfe0_684f0 "_v684f0"
#pragma aux kfe0_685f4 "_v685f4"
extern short tab706a0[8][8];
#pragma aux tab706a0 "_arr706a0"
extern short vel7e8c4[200];
#pragma aux vel7e8c4 "_arr7e8c4"
extern short vel2_7e584[200];
#pragma aux vel2_7e584 "_arr7e584"
extern char slp6e858[];
#pragma aux slp6e858 "_arr6e858"
extern short w77430;
#pragma aux w77430 "_v77430"
extern char cfg77128[];
#pragma aux cfg77128 "_cfg77128w"

void setvmode_x(char mode);
#pragma aux setvmode_x "setvmode_"
short datopen_s(char *name);
#pragma aux datopen_s "datopen_"
short save_config_s(short keep);
#pragma aux save_config_s "save_config_"
short mem_alloc_s(void);
#pragma aux mem_alloc_s "mem_alloc_"
extern short w88c46;
#pragma aux w88c46 "_v88c46"

int main(int argc, char **argv)
{
    int size;
    union REGS r;
    short v;
    short j;
    FILE *f;
    int bad;
    int flag;                        /* a CD path is set; later: the card is a VGA */
    short k;
    short i;
    char *env;
    short q;
    char *pal;

    link_baud = 0x2580;
    baud_shown = 0;
    signal(7, (void (*)(int))1);
    signal(4, (void (*)(int))1);
    v7ed34 = 0x50;
    v7ed08 = 0xc;
    countplays = 0;
    v7ecbc = 0;
    v7ecdc = 0;
    v88ca0 = 0;
    musicpaused = 0;
    v7ec78 = 0;
    keys_one = (int)cfg7b6d8;
    keys_two = (int)cfg7b6d8 + 0xc;
    keytab = (int)cfg7b6d8;
    player_keys = (int)cfg7b6d8;
    netvoices = 0;
    v7d998 = 0;
    v7ea68 = 0;
    netgame = 0;
    linked = 0;
    net_error = 0;
    v7ec54 = 0;
    v88caa = 0;
    music88bcc = 0;
    w88bce = 0;
    if (v)
        ;
    if (datopen_s("WACKY.DAT") == -1) {
        setvmode(3);
        printf("\n");
        printf("Could not find WACKY.DAT \n");
        waitkey_x();
        exit(1);
    }
    datfind("WACKY.ING");
    fread(cfg7ee1c, 0x492, 1, datfile);
    v7eba4 = *(int *)(cfg7ee1c + 0x18);
    v7eba0 = *(int *)(cfg7ee1c + 0x14);
    strcpy(savedir, "");
    strcpy(cfgname, "");
    flag = 0;
    { int c = flag; flag = c; }
    env = getenv("APOGEECD");
    if (env) {
        { char *c = env; env = c; }
        strcpy(cfgname, env);
        size = strlen(cfgname);
        if (size == 0)
            strcpy(cfgname, "\\");
        else if (cfgname[size - 1] != '\\')
            strcat(cfgname, "\\");
        strcpy(savedir, cfgname);
        printf("APOGEECD enviroment label found\n");
        printf("Path=%s\n", cfgname);
        printf("WACKY.CFG will be written here.\n");
        flag = 1;
    }
    strcat(cfgname, "WACKY.CFG");
    f = fopen(cfgname, "rb");
    if (!f) {
        setvmode(3);
        printf("Wacky Wheels Config File not found. Please run SETUP.EXE\n");
        printf("Press a key..\n");
        while (kbhit())
            getch();
        getch();
        exit(1);
    }
    { char c = flength(f) != 0xada; bad = c; }
    if (!bad) {
        fread(cfg7ee1c, 0x492, 1, f);
        fread(cfg7b6d8, 0x18, 1, f);
        fread(cfg77128, 0x630, 1, f);
        if (w77430 != 0xfa)
            bad = 1;
    }
    fclose(f);
    if (bad) {
        setvmode(3);
        printf("Incorrect Wacky Wheels Config File!\n");
        printf("Please run SETUP.EXE to correct this\n");
        printf("If this error persists your SETUP.EXE\n");
        printf("May not be the correct version.\n");
        printf("Your WACKY.CFG file may also be corrupted\n");
        printf("Delete this file and run SETUP.EXE\n");
        printf("Press a key..\n");
        while (kbhit())
            getch();
        getch();
        exit(1);
    }
    if (!save_config_s(0))
        exit(1);
    { int c = flag; flag = c; }
    { int c = flag; flag = c; }
    if (flag)
        waitkey_x();
    v88c78 = 0;
    kfe0_684f0 = 0;
    kfe0_685f4 = 0;
    v88bea = 0;
    if (argc - 1 > 0)
    for (v = 1; v < argc; v++) {
        strupr(argv[v]);
        if (!strcmp(argv[v], "TURBO"))
            kfe0_684f0++;
        if (!strcmp(argv[v], "JUMP"))
            kfe0_684f0 += 2;
        if (!strcmp(argv[v], "HOG"))
            kfe0_684f0 = kfe0_684f0 + 4;
        if (!strcmp(argv[v], "ICE"))
            kfe0_684f0 += 8;
        if (!strcmp(argv[v], "FIRE"))
            kfe0_684f0 += 0x10;
        if (!strcmp(argv[v], "NOW"))
            v7ecbc = 1;
        if (!strcmp(argv[v], "/1"))
            v7ed08 = 0xc;
        if (!strcmp(argv[v], "/2"))
            v7ed08 = 6;
        if (!strcmp(argv[v], "/3"))
            v7ed08 = 0;
        if (!strcmp(argv[v], "/DEBUG")) {
            printf("Debug ON\n");
            v88bea = 1;
        }
    }
    kfe0_685f4 = kfe0_684f0;
    net7ed64 = kfe0_684f0;
    net7ed68 = kfe0_684f0;
    setvmode_x(3);
    r.w.ax = 0x1a00;
    int386(0x10, &r, &r);
    flag = r.h.al == 0x1a;
    { int c = flag; flag = c; }
    if (!flag) {
        printf("WACKY WHEELS requires a VGA card you do not seem to have one\n");
        exit(1);
    }
    w88c46 = 4;
    w7d328[6] = 4;
    w7d328[7] = 5;
    w7d328[0] = 6;
    w7d328[1] = 7;
    w7d328[2] = 0;
    w7d328[3] = 1;
    w7d328[4] = 2;
    w7d328[5] = 3;
    v88c1c = 1;
    render_scales();
    if (v88bea || v7ec78)
        errlog = fopen("ERR.LOG", "wt");
    if (v7ec78)
        printf("Trace on\n");
    if (!mem_alloc_s()) {
nomem:
        setvmode(3);
        printf("Insufficient memory/Allocation failure. ");
        printf("Allocated %d bytes\n", v7ebb8 - v7eb88);
        printf("Needed a further %d bytes \n", v7eb88);
        printf("Please execute HELP_ME.EXE for possible solutions.\n");
        waitkey_x();
        exit(1);
    }
    if (!sound_init())
        exit(1);
    v7edbc = w775e6;
    if (v7edbc < 0 || v7edbc > 0x63)
        v7edbc = 0;
    ticks = 0;
    ticks2 = 0;
    racetime = 0;
    ticks3 = 0;
    t7ee00 = TS_ScheduleTask(tick_task, 0x88, 1, (void *)&ticks);
    t7ee04 = TS_ScheduleTask(tick_task, 10, 1, (void *)&racetime);
    comtask_t = TS_ScheduleTask(tick_task, 1, 1, (void *)&ticks3);
    TS_Dispatch();
    printf("Loading...\n");
    sounds_load();
    if (!songs_load())
        goto nomem;
    {
        for (q = 0; q <= 0x2ff; q++)
            v7d858[q] = 0;
    }
    kbd_off();
    ticks = 0;
    ticks2 = 0;
    k = 6;                           /* 0x3656f, before the call */
    sprites_load();
    for (i = 0; i <= 7; i++) {
        v = k;
        for (j = 0; j <= 7; j++) {
            *(short *)((char *)tab706a0 + j * 2 + i * 16) = v;    /* tab706a0[i][j], j first: 0x36583 */
            if (++v > 7)
                v = 0;
        }
        if (--k < 0)
            k = 7;
    }
    rowtab = (int)(size_t)lit7cbe8;
    rowtab_init();
    v7d81c = 0x462;
    v7d818 = 0x460;
    v88bd6 = datfind("VEL.TAB");
    if (!v88bd6 && v88bea)
        logerr("vel.tab");
    fread(vel7e8c4, 0x190, 1, datfile);
    datfind("VEL2.TAB");
    fread(vel2_7e584, 0x190, 1, datfile);
    for (bad = 0; bad <= 199; bad++)
        tbl7e730[bad] = vel7e8c4[bad];
    v88bd6 = datfind("VIEW");
    if (!v88bd6 && v88bea)
        logerr("view");
    fread(tb6b7f8, 0x500, 1, datfile);
    v88bd6 = datfind("SLP");
    if (!v88bd6 && v88bea)
        logerr("slp");
    fread(slp6e858, 0x1e00, 1, datfile);
    v7d6d0 = v7d758 + 0x87;
    dac_count = 0x100;
    palptr = v7d858;
    dac_first = 0;
    setvmode_keep(0x13);
    dac_load();
    modex_init();
    pal = v7d758;
    { char *c = pal; pal = c; }
    datfind("BEACH.PCX");
    seekdat(telldat() + datsize() - 0x300);
    readdat(pal, 0x300);
    pal_6bit_x((unsigned char *)pal);
    while (kbhit())
        getch();
    kbd_on();
    data_load();
    faces_reset();
    ytab_init();
    release_check();
    intro();
    v7d824 = 0xa7d00;
    v7d828 = 0xa7d50;
    v7d82c = 0xa7da0;
    v7d830 = 0xa7df0;
    v7d860 = 0xa7d50;
    v7d840 = 0xa7d50;
    page_draw = 0x3e80;
    kbd_busy = 0;
    ctl_left = 0;
    ctl_up = 0;
    ctl_down = 0;
    ctl_right = 0;
    last_scan = 0;
    race_class = 4;
    mower_choice = 1;
    main_choice = 1;
    detail_lvl = detail_full;
    race_cup = 1;
    race_engine = engine;
    driver_names_init();
    comopen = 0;
    duckfame_load();
    main_menu();
    if (v7e574) {
        palptr = pal7d850;
        getpalette();
        fade_out(pal7d850);
        pcx_load("END1.PCX", 2);
        { int c = pal7d850; pal = c; }
        datfind("END1.PCX");
        seekdat(telldat() + datsize() - 0x300);
        readdat(pal, 0x300);
        pal_6bit_x((unsigned char *)pal);
        pcx_skip = 0;
        j = page_draw;
        pcx_src = screen2;
        pcx_blit();
        page_draw = j;
        page_show();
        if (key88ccd) {
            screenshot();
            while (key88ccd != 0)
                ;
        }
        fade_in((unsigned char *)pal7d850);
        wait_release(0);
        wait_input(1);
    }
    v88caa = 1;
    palptr = pal7d850;
    getpalette();
    fade_out(pal7d850);
    TS_Terminate(t7ee00);
    TS_Terminate(t7ee04);
    TS_Terminate(comtask_t);
    if (musicon) {
        MUSIC_StopSong();
        MUSIC_Shutdown();
    }
    if (sfxon)
        FX_Shutdown();
    save_config(1);
    kbd_restore();
    setvmode_keep(3);
    setvmode(3);
    while (kbhit())
        getch();
    if (v88bea)
        fclose(errlog);
    if (v7e574)
        end_screen("WWSW.BIN");
    else
        end_screen("WWREG.BIN");
    if (datfile)
        fclose(datfile);
    exit(0);
}

