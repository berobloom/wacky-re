/* ---- net-synchronized menu (used by every options screen: pumps chat/keys with the peer while open) */

extern short v88bb0, v88b86, v88bb6, v88bb8, v88c80, v88c28, v88cf2;
extern short v88bee, v88bf0, v88bf2, v88c00;
extern char v88ccd, key_down, key_up, v88cd3, v88cd5, v88cd6, v88cdd, key_select;
extern char key_down, key_up, v7b6d9, v7b6db;
extern int v7ecc0, v7ecc4, v7ecac, v7ed0c, v7ea70;
extern int v7d8ac, v7d8a4;
extern char *v7d85c;
extern char *p6a978, *p6a980;
extern char *sp6a528[];
extern char mnames[];                    /* menu item names, 0x3c apart, from 0x7bc3c */

extern short v88c7c, v88c7a, v88c54, v7e794, v88b84;
extern short w7e730[], w7e584[], w7e8c4[];
extern int v7ed08, v7ea5c;
extern short v7ea58s;                     /* v7ea58 seen as short in another game source file */
extern short v7ecb0, v88c04, v88c06, v88b7a, v88b72, v7ec14;
extern int v7eca4;extern char *menu_buf6a518;              /* sp6a518 declared above */
void buttons_poll(void);
void fn_1c068(void);
void fn_1c0ac(void);

/* MATCH. Read off the listing: the counters are ints; sy is computed twice; the item loop runs from 1 over mrows and has a
   row variable of its own (y2); all exits but the two errors break to one end; the third strlen(mnames) is dead (0x158d3);
   after "down" the game goes on to test "up" (0x1637d falls into 0x1638a); ents_show gets mow, not mode (0x15edb, one push
   down). Two variables are shared: j is the chat line's y (0x15ac6 keeps 0xb4 in a register because of it) and the counter of
   state 4; tmp, a short, is strlen's result, the saved page_draw and the chat line's x. `if (n) ;` ends a basic block, and the
   self-copies give the variables the weight that puts them in the game's stack slots: neither emits code, and what the
   original had in their place is not known. */
extern char mrows[][0x3c];
short menu(short n, short d, short mode, short c)
{
    int rows;
    int tk;
    int r;
    short d4;
    int show13;
    int bx1;
    int isnet;
    int i;
    int j;                                /* the chat line's y and the counter of state 4 */
    int x0;
    int sy;
    int q;
    int y2;
    short mow;
    int w11;
    int sel;
    int quit;
    int four;
    short tmp;                            /* strlen of the first name, the saved page_draw, the chat line's x */
    int save1;
    int half;
    int cnt;
    int yb;
    char pbuf[0x3c];
    short bounce;
    char cbuf[0x48];
    int ybase;
    int anim;
    short cursor;
    short state;

    if (mode == 2)
        net7ed78 = 0;
    v7ecc4 = 0;
    v7ed20 = 0x440;
    v7ed1c = 0x2a8;
    v7ecc0 = 0;
    mow = 0;
    isnet = net7ed78 != 0;
    quit = 0;
    four = 4;
    if (v88bb0 == 1) {
        show13 = 1;                       /* slot 0xb4: ents_show skip flag */
        four = 2;
    } else
        show13 = 0;
    if (mode == 2) {
        mode = 0;
        quit = 1;
    }
    if (mode == 0) {
        if (v88bb0 == 5) {
            mow = 1;
            cursor = v88b86;
        }
        if (v88bb0 == 0xe)
            cursor = 1;
        if (v88bb0 == 0xd || v88bb0 == 0xe || v88bb0 == 0x10)
            cursor = v88c80;
        if (v88bb0 == 1)
            cursor = v88bb8;
        if (v88bb0 == 6)
            cursor = v88bb2;
        if (v88bb0 == 2) {
            mow = 1;
            cursor = v88bb6;
        }
    } else
        cursor = 1;
    if (mode != 0)
        voices_reset();
    w11 = strlen(&mnames[0]) * 11;
    {                                     /* center_x(w11), written out: the 320 is loaded before a block boundary (0x15784) */
        half = 0x140;

        if (n) ;
        half -= w11;
        half /= 2;
        x0 = half;
    }
    rows = n * 12;
    yb = center_y(rows);
    if (v88bb0 == 1)
        yb += 0x1e;
    else
        yb += 0xc;
    if (mode != 0)
        yb = 0x54;
    bx1 = x0 - 0x12;
    sy = yb - 7 + (cursor - 1) * 12;
    spr_h = w11;
    spr_x = x0;
    spr_y = yb;
    w11 += 0x15;
    if (n) ;
    v88bf0 = bx1 + (w11 + 0x14);
    v88c00 = bx1 + (w11 + 0x14) - bx1;
    v88bf2 = yb - 7 + (n - 1) * 12;
    v88bee = yb - 7 + (n - 1) * 12 + 0x17 - sy;
    v88bf0 = bx1;
    spr_w = rows;
    v88bf2 = sy;
    tmp = strlen(&mnames[0]);
    ticks = 0;
    ticks2 = 0;
    v7ea70 = ticks;
    if (mode != 0) {
        sprptr = p6a980;
        spr_x = v88bf0;
        spr_y = v88bf2;
        save1 = page_draw;
        spr_h = v88c00;
        page_draw = 0;
        sprptr += 0x6400;
        spr_w = v88bee;
        spr_grab();
        page_draw = save1;
    }
    if (mode == 0) {
        v88b4a = 0;
        p7d714 = p6a978;
        tmp = page_draw;
        pcx_blit();
        page_draw = tmp;
    }
    spr_x = 0;
    state = mode == 0;
    bounce = 9;
    tk = 0;
    if (mow == 0)
        d4 = 3;
    else
        d4 = 8;
    { int k_ = quit; quit = k_; }    /* emits nothing, see above */
    anim = 0;
    sel = 0;
    cnt = 0;
    {
        r = (cursor - 1) * 12;
        q = yb - 7;

        q += r;
        sy = q;
    }
    for (y2 = yb, i = 1; i <= n; i++) {
        wtext(x0, y2, mrows[i], 0);
        y2 += 12;
    }
    if (isnet) {
        strcpy(cbuf, " PRESS 'C' TO CHAT ");
        cbuf[7] = '"';
        cbuf[9] = '"';
        tmp = center_x(strlen(cbuf) * 8);
        j = 0xb4;
        stext((short)tmp, (short)j, cbuf);
    }
    page_to = 0x7d00;
    page_from = page_draw;
    page_copy();
    spr_x = bx1;
    spr_h = 0x14;
    spr_y = sy;
    sprptr = sp6a518[sel];
    spr_w = 0x17;
    spr_draw();
    spr_x += w11;
    sprptr = sp6a528[sel];
    spr_draw();
    frame_wait();
    if (d)
        fade_in((unsigned char *)v7d85c);
    if (page_draw == 0)
        page_draw = 16000;
    else
        page_draw = 0;
    if (quit)
        net_end(0);
    ybase = yb - 7;
    page_from = 0x7d00;
    for (;;) {
        /* these six emit nothing; they stand in for uses that set the order of the stack slots */
        { short k_ = c; c = k_; }
        { short k_ = state; state = k_; }
        { int k_ = anim; anim = k_; }
        { int k_ = anim; anim = k_; }
        { int k_ = show13; show13 = k_; }
        { int k_ = tk; tk = k_; }
        v7ea70 = ticks;
        if (net7ed78) {
            if (netgame == 1) {
                v7d8a4 = v7d8ac;
                ctl_setup(0);
                buttons_poll();
                joy_clear_y();
                if (key_select)
                    joy88b40 = 1;
                if (key_down)
                    key88cd3 = 1;
                if (key_up)
                    key88cd6 = 1;
                if (key88cd0 == 1) {
                    v7ecc0 = 1;
                    while (key88cd0 == 1)
                        ;
                } else
                    v7ecc0 = 0;
                v88cf0 = 0;
                if (key88cd6)
                    v88cf0 = 1;
                if (key88cd3)
                    v88cf0 += 2;
                if (joy88b40)
                    v88cf0 += 4;
                if (v7ecc0)
                    v88cf0 += 0x40;
            } else {
                key88cd5 = 0;
                key88cdd = 0;
                key88cd6 = 0;
                key88cd3 = 0;
                joy88b40 = 0;
                joy88b42 = 0;
                joy88b44 = 0;
                joy88b46 = 0;
                v88cf0 = 0;
                v7ecc0 = 0;
            }
            v88cf3 = key88cd0 == 0x2e;
            net88c14 = net_key(v88cf0, v88cf3, 0);
            v7ecc4++;
            if (v7ecc4 > 1) {
                v7ecc4 = 2;
                v7ed20 = 0x88;
                v7ed1c = 0x2a8;
            }
            if (net88c14) {
                fn_1c068();
                msgbox("EXCESSIVE DATA ERRORS!", 0);
                ticks = 0;
                ticks2 = 0;
                while (ticks <= 300)
                    ;
                fn_1c0ac();
                return 1;
            }
            if (*(char *)&v88cf2 == 1 || v88cf3 == 1) {
                chat();
                if (net88c14 == 0)
                    continue;
                fn_1c068();
                msgbox("EXCESSIVE DATA ERRORS!", 0);
                ticks = 0;
                ticks2 = 0;
                while (ticks <= 300)
                    ;
                fn_1c0ac();
                return 1;
            }
            if (netgame != 1) {
                key88cd6 = 1 & v88cef;
                key88cd3 = 2 & v88cef;
                joy88b40 = v88cef & 4;
                v7ecc0 = v88cef & 0x40;
            }
        }
        if (anim == 0)
            sy = ybase + (cursor - 1) * 12;
        page_to = page_draw;
        page_copy();
        if (mode == 0)
            ents_show(bounce, 4, 1, mow, show13);      /* 0x15edb: mow, the menus with the mowers */
        spr_x = bx1;
        spr_h = 0x14;
        spr_y = sy;
        sprptr = sp6a518[sel];
        spr_w = 0x17;
        spr_draw();
        spr_x += w11;
        sprptr = sp6a528[sel];
        spr_draw();
        if (v88bb0 == 0xe) {
            if (cursor == 1)
                strcpy(pbuf, " PLAYER ONE ");
            else
                strcpy(pbuf, " PLAYER TWO ");
            msgbox(pbuf, 0x3c);
        }
        if (c && netgame == 0)
            /* 0x15fad `movsx edx, word [esp+0xc8]`: the sponsor banner goes at the y the caller
               handed menu (engines_menu passes 0x4e, 0x168cd), not at a constant row */
            msgbox("LEE & JACKSON LAWNMOWERS", c);
        if (net7ed78 && netgame == 2 && mode == 0)
            msgbox("REMOTE IS CONTROLLING MENU", 0x3a);
        if (v7ecac)
            msgbox("BOTH SIDES MUST USE SAME RATE", 0x3a);
        frame_wait();
        if (page_draw == 0)
            page_draw = 16000;
        else
            page_draw = 0;
        while (since(v7ea70) < 8)
            ;
        tk += 1;
        cnt++;
        switch (state) {
        case 1:
            if (--bounce == 0) {
                tk = 0;
                state = 2;
            }
            break;
        case 2:
            if (tk > 30) {
                state = 3;
                tk = 0;
            }
            break;
        case 3:
            if (++bounce > 9) {
                bounce = 9;
                state = 4;
                tk = 0;
            }
            break;
        case 4:
            for (j = 0; j < 4; j++) {
                if (four != 4 && (j == 1 || j == 3))
                    continue;
                ents[j].id = d4;
                if (mow == 0 && j >= 2)
                    ents[j].frame = 7;
                else
                    ents[j].frame = 0;
                d4++;
                ents[j].f8 = 0;
                if (mow == 0) {
                    if (d4 > 7)
                        d4 = 0;
                } else if (d4 > 0xc)
                    d4 = 5;
            }
            state = 1;
            break;
        }
        if (anim) {
            v7ed0c = 0;
            if (cnt <= 0)
                continue;
            sel++;
            if (sel > 3) {
                sel = 0;
                anim = 0;
            }
            cnt = 0;
            continue;
        }
        if (net7ed78 == 0) {
            v7d8a4 = v7d8ac;
            ctl_setup(0);
            buttons_poll();
            joy_clear_y();
            if (key_select)
                joy88b40 = 1;
            if (key88cd0 == 1) {
                v7ecc0 = 1;
                while (key88cd0 == 1)
                    ;
            } else
                v7ecc0 = 0;
        }
        if (v88bb0 == 1 || v88bb0 == 0x10) {
            if (v7ecc0)
                cursor = n;
        } else if (v7ecc0 && mode == 0) {
            break;
        }
        if (v88bb0 == 1) {
            if (joy88b40 || key88cd3 || key_down || key_up)
                v7ed0c = 0;
            else {
                v7ed0c++;
                if (v7ed0c >= 500) {
                    break;
                }
            }
        }
        if (joy88b40) {
            break;
        }
        if (key88cd3 || key_down) {
            cursor++;
            anim = 1;
            cnt = 0;
            if (cursor > n)
                cursor = 1;
        }
        if (key88cd6 || key_up) {
            anim = 2;
            cursor--;
            cnt = 0;
            if (cursor < 1)
                cursor = n;
        }
    }
    v88c28 = 0;
    return cursor;
}

/* ---- the option screens that drive menu() */

extern short v7ee58, v774de, v88b9e, v88c80, detail_lvl;
extern int v7ebd4, v7ec9c, v7eca0, v7edb0, v7ecb8;
void records_load(int n);

void detail_menu(void)
{
    int r;

    strcpy(&mnames[0], " HIGH   DETAIL ");
    strcpy(&mnames[0x3c], " MEDIUM DETAIL ");
    strcpy(&mnames[0x78], " LOW    DETAIL ");
    v88c80 = v7ee58;
    v88b9e = 0;
    r = menu(3, 0, 0, 0);
    if (v7ecc0)
        v88b9e = 1;
    else
        v7ee58 = r;
}

void detail2_menu(void)
{
    int r;

    strcpy(&mnames[0], " HIGH   DETAIL ");
    strcpy(&mnames[0x3c], " MEDIUM DETAIL ");
    strcpy(&mnames[0x78], " LOW    DETAIL ");
    v88c80 = v774de;
    v88b9e = 0;
    r = menu(3, 0, 0, 0);
    if (v7ecc0)
        v88b9e = 1;
    else
        v774de = r;
}

int baud_menu(void)
{
    int r;

    v88bb0 = 0xd;
    v7ecac = 1;
    v88b9e = 0;
    switch (v7ebd4) {
    case 0x2580:
        v88c80 = 1;
        break;
    case 0x4b00:
        v88c80 = 2;
        break;
    case 0x9600:
        v88c80 = 3;
        break;
    case 0xe100:
        v88c80 = 4;
        break;
    }
    strcpy(&mnames[0], " 9600  BAUD      ");
    strcpy(&mnames[0x3c], " 19200 BAUD      ");
    strcpy(&mnames[0x78], " 38400 BAUD      ");
    strcpy(&mnames[0xb4], " 57600 BAUD      ");
    strcpy(&mnames[0xf0], " LEAVE THIS MENU ");
    r = menu(5, 0, 0, 0);
    v7ecac = 0;
    if (v7ecc0)
        v88b9e = 1;
    if (v88b9e != 0 || r == 5)
        return 0;
    switch (r) {
    case 1:
        v7ebd4 = 0x2580;
        break;
    case 2:
        v7ebd4 = 0x4b00;
        break;
    case 3:
        v7ebd4 = 0x9600;
        break;
    case 4:
        v7ebd4 = 0xe100;
        break;
    }
    return 1;
}

void zones_menu(int which, int bonus)
{
    int netok, t, r;

    v7ecb4 = 0;
    v88b9e = 0;
    netok = 0;
    if (netgame != 0) {
        if (v7ec9c == 3)
            netok = 1;
    } else {
        if (v7eca0 == 3)
            netok = 1;
    }
    if (netok == 0)
        return;
    v88bb0 = 0xd;
    t = 0;
    if (which == 2)
        t = 1;
    if (t != 0) {
        if (twoplayer != 0 || splitscreen != 0)
            if (v88b7e != 1)
                return;
    }
    v88c80 = 1;
    if (bonus != 0) {
        strcpy(&mnames[0], " REGULAR ZONES    ");
        strcpy(&mnames[0x3c], " BONUS PACK ZONES ");
    } else {
        strcpy(&mnames[0], " REGULAR RACES    ");
        strcpy(&mnames[0x3c], " BONUS PACK RACES ");
    }
    r = menu(2, 0, 0, 0);
    if (netgame && t && net88c14 != 0)
        return;
    if (v7ecc0 != 0)
        v88b9e = 1;
    if (v88b9e == 0) {
        key88cd5 = 0;
        key88cdd = 0;
        key88cd6 = 0;
        key88cd3 = 0;
        joy88b40 = 0;
        joy88b42 = 0;
        joy88b44 = 0;
        joy88b46 = 0;
        if (r == 2)
            v7ecb4 = 3;
    }
}

/* MATCH (2026-12-23), from 21 rows: the final choice between edxv and the saved t is made in a local of its own, so edxv
 * stays in EDX and needs no stack slot; the block cut after it is a stand-in. */
void engines_menu(int a)
{
    int edxv, t, u;

    v88bb0 = 0xd;
    v88b9e = 0;
    if (twoplayer != 0)
        return;
    if (netvoices != 0)
        return;
    edxv = 0;
    u = 0;
    if (a == 3) {
        edxv = 1;
        a = 0;
    }
    if (a == 2) {
        u = 1;
        a = 0;
    }
    if (a)
        t = v7ee5a;
    if (v7edb0 != 0) {
        v7ee5a = 2;
        edxv = 2;
        goto setr;
    }
    if (edxv != 0) {
        edxv = v7ee5a;
        goto setr;
    }
    if (u == 0)
        goto domenu;
    if (twoplayer == 0 && splitscreen == 0)
        goto domenu;
    if (v88b7e != 1)
        return;
domenu:
    strcpy(&mnames[0], " FAST 12 HP ENGINES ");
    strcpy(&mnames[0x3c], " SLOW 6 HP ENGINES  ");
    v88c80 = v7ee5a;
    edxv = menu(2, 0, 0, 0x4e);
    if (netgame && u != 0 && net88c14 != 0)
        return;
    if (v7ecc0 != 0)
        v88b9e = 1;
    if (v88b9e != 0)
        return;
setr:
    v7ecb8 = edxv;
    records_load(edxv);
    {
        int w = edxv;                 /* the result: EDX (0x16915) */

        if (a)
            w = t;
        v7ee5a = w;
        v7ea58 = (short)w;
    }
    if (a)
        ;                             /* no code; ends the block, the key stores stay below (0x16933) */
    key88cd5 = 0;
    key88cdd = 0;
    key88cd6 = 0;
    key88cd3 = 0;
    joy88b40 = 0;
    joy88b42 = 0;
    joy88b44 = 0;
    joy88b46 = 0;
}

void screen_menu(void)
{
    int sel, m;

    sel = 1;
    for (;;) {
        strcpy(&mnames[0], " SINGLE SCREEN DETAIL ");
        strcpy(&mnames[0x3c], " SPLIT SCREEN DETAIL  ");
        v88c80 = sel;
        v88b9e = 0;
        strcpy(&mnames[0x78], " LEAVE THIS MENU      ");
        v88bb0 = 0xd;
        m = menu(3, 0, 0, 0);
        sel = m;
        if (v7ecc0 != 0)
            v88b9e = 1;
        if (v88b9e != 0)
            break;
        if (m == 3)
            break;
        switch (m) {
        case 1:
            detail_menu();
            break;
        case 2:
            detail2_menu();
            break;
        default:
            break;
        }
    }
done:
    save_config(1);
    detail_lvl = v7ee58;
    v88b9e = 0;
    v7ea58 = v7ee5a;
}

short find12(short x, short y)
{
    int i;

    for (i = 0; i <= 84; i += 12) {
        if (x == *(short *)((char *)ents + i + 4) &&
            y == *(short *)((char *)ents + i + 6))
            return *(short *)((char *)ents + i);
    }
    return -1;
}

void pnames_init(void)
{
    strcpy(pnames[0], "UNO");
    strcpy(pnames[1], "SULTAN");
    strcpy(pnames[2], "MORRIS");
    strcpy(pnames[3], "PEGGLES");
    strcpy(pnames[4], "RAZER");
    strcpy(pnames[5], "RINGO");
    strcpy(pnames[6], "BLOMBO");
    strcpy(pnames[7], "TIGI");
}

void pname_desc(short idx)
{
    switch (idx) {
    case 0:
        strcpy(&mnames[0], "       UNO       ");
        strcpy(&mnames[0x3c], "  CUTE AND FAST  ");
        break;
    case 1:
        strcpy(&mnames[0], "      SULTAN     ");
        strcpy(&mnames[0x3c], " ONE HUMP OR TWO ");
        break;
    case 2:
        strcpy(&mnames[0], "      MORRIS     ");
        strcpy(&mnames[0x3c], "   OLD RELIABLE  ");
        break;
    case 3:
        strcpy(&mnames[0], "     PEGGLES     ");
        strcpy(&mnames[0x3c], "  TURBO SQUAWK!  ");
        break;
    case 4:
        strcpy(&mnames[0], "      RAZER      ");
        strcpy(&mnames[0x3c], "  KILLER WHEELS  ");
        break;
    case 5:
        strcpy(&mnames[0], "      RINGO      ");
        strcpy(&mnames[0x3c], "   RAPID RASCAL  ");
        break;
    case 6:
        strcpy(&mnames[0], "     BLOMBO      ");
        strcpy(&mnames[0x3c], "  NEVER FORGETS  ");
        break;
    case 7:
        strcpy(&mnames[0], "      TIGI       ");
        strcpy(&mnames[0x3c], "  VROOM! GROWL!  ");
        break;
    default:
        break;
    }
}

void fn_16ca0(void)
{
    short i;

    switch (detail_lvl) {
    case 1:
        v88c7c = 0x28;
        break;
    case 2:
        v88c7c = 0x24;
        break;
    case 3:
        v88c7c = 0x20;
        break;
    default:
        break;
    }
    if (twoplayer != 0 || netvoices != 0)
        v88c7c = 0x24;
    v88c54 = 0x78;
    i = v7ea58s;
    v88c7a = v88c7c >> 1;
    if (i == 2) {
        for (i = 0; i <= 199; i++)
            w7e730[i] = w7e584[i];
    } else {
        for (i = 0; i <= 199; i++)
            w7e730[i] = w7e8c4[i];
    }
    v7ea5c = v7ed08;
}

extern short arr16[];               /* 0x6AA90: per-vehicle state shorts (0x68 stride) */
extern short order_a[], order_b[];  /* 0x7D7CC / 0x7D7E0: start order tables */
extern short v70720[];              /* 0x70720 (indexed table) */

void fn_1bf00(void);

struct trkline { short *pts; short n, f06; };
extern struct trkline trklines[];
#pragma aux trklines "_arr72350"
extern struct trkline *v7d7f8;

/* differs (4 rows, 324 bytes = the game's length; 22 rows are the masked-fixup artefact
 * [reg - @]/[reg + @]): the a <= 1 arm loads pts first, the game f06 and n first and pts last
 * (0x16d8b-0x16d9a). Iter 102 vbatch 8 variants (.work/vbatch/fn_16d68.py): the other five orders of
 * the three stores cost 5, 5, 7, 12 and 12 rows, so the written f1a / f10 / f5e is the closest of
 * all six, and dropping the `(int)` cast, moving the f1c store last or an explicit `short nn` for
 * v7d7f8->n emit the same bytes as this - the pair swap is 9.5b's schedule, not the source's.
 * All 6 orders of the three stores, f1c stored first, f1c re-read as the index,
 * *(int *)v7d7f8 and permute.py (20 rounds) leave it. Iter 37 rewrite (58 -> 26): named fields
 * instead of WS/WI absolute addresses (the game addresses players[] through fixups), v7d7f8 itself
 * as the trkline pointer (the game caches it in ESI and stores it once at the exit), and the inner
 * refresh works on players[a] (0x16e0b `mov edx,eax`) - the old C used players[a - 1] there. */
void fn_16d68(int a, int b, int face)   /* arg regs: EAX, EDX, EBX */
{
    int i;

    if (a <= 1) {
        v7d7f8 = &trklines[(short)face];
        players[1].f1c = face;
        players[1].f1a = v7d7f8->f06;
        i = (int)v7d7f8->pts;   /* through i, loaded before the count (iter 107 astperm: 4 -> 0) */
        players[1].f10 = v7d7f8->n;
        players[1].f5e = i;
    } else {
        v7d7f8 = &trklines[players[a - 1].f1c];
        players[a].f1a = v7d7f8->f06;
        players[a].f5e = players[a - 1].f5e;
        players[a].f10 = players[a - 1].f10;
        players[a].f1c = players[a - 1].f1c;
        for (i = 1; i <= b; i++) {
            players[a].x = *(short *)players[a].f5e;
            players[a].f5e += 2;
            players[a].y = *(short *)players[a].f5e;
            players[a].f5e += 2;
            if (--players[a].f10 == 0) {
                if (++players[a].f1c > v88b7a)
                    players[a].f1c = 0;
                v7d7f8 = &trklines[players[a].f1c];
                players[a].f1a = v7d7f8->f06;
                players[a].f5e = (int)v7d7f8->pts;
                players[a].f10 = v7d7f8->n;
            }
        }
    }
}

