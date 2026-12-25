/* ---- net-synchronized menu (used by every options screen: pumps chat/keys with the peer while open) */

extern short menu_kind, mower_choice, race_cup, main_choice, menu_choice, v88c28, chat_in;
extern short box_h, box_x, box_y, box_w;
extern char v88ccd, key_down, key_up, v88cd3, v88cd5, v88cd6, v88cdd, key_select;
extern char key_down, key_up, v7b6d9, v7b6db;
extern int esc_pressed, net_calls, baud_shown, idle_frames, frame_start;
extern int keys_one, player_keys;
extern char *main_pal;
extern char *screen0, *screen2;
extern char *pointer_right[];
extern char menu_text[];                    /* menu item names, 0x3c apart, from 0x7bc3c */

extern short v88c7c, v88c7a, v88c54, v7e794, v88b84;
extern short w7e730[], w7e584[], w7e8c4[];
extern int v7ed08, v7ea5c;
extern short race_engine_s;                     /* race_engine seen as short in another game source file */
extern short v7ecb0, v88c04, v88c06, v88b7a, v88b72, v7ec14;
extern int v7eca4;extern char *pointer_left_p;              /* pointer_left declared above */
void buttons_poll(void);
void screen_keep(void);
void screen_back(void);

/* MATCH. Read off the listing: the counters are ints; sy is computed twice; the item loop runs from 1 over menu_rows and has a
   row variable of its own (y2); all exits but the two errors break to one end; the third strlen(menu_text) is dead (0x158d3);
   after "down" the game goes on to test "up" (0x1637d falls into 0x1638a); ents_show gets mow, not mode (0x15edb, one push
   down). Two variables are shared: j is the chat line's y (0x15ac6 keeps 0xb4 in a register because of it) and the counter of
   state 4; tmp, a short, is strlen's result, the saved page_draw and the chat line's x. `if (n) ;` ends a basic block, and the
   self-copies give the variables the weight that puts them in the game's stack slots: neither emits code, and what the
   original had in their place is not known. */
extern char menu_rows[][0x3c];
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
        linked = 0;
    net_calls = 0;
    byte_timeout = 0x440;
    noise_timeout = 0x2a8;
    esc_pressed = 0;
    mow = 0;
    isnet = linked != 0;
    quit = 0;
    four = 4;
    if (menu_kind == 1) {
        show13 = 1;                       /* slot 0xb4: ents_show skip flag */
        four = 2;
    } else
        show13 = 0;
    if (mode == 2) {
        mode = 0;
        quit = 1;
    }
    if (mode == 0) {
        if (menu_kind == 5) {
            mow = 1;
            cursor = mower_choice;
        }
        if (menu_kind == 0xe)
            cursor = 1;
        if (menu_kind == 0xd || menu_kind == 0xe || menu_kind == 0x10)
            cursor = menu_choice;
        if (menu_kind == 1)
            cursor = main_choice;
        if (menu_kind == 6)
            cursor = race_class;
        if (menu_kind == 2) {
            mow = 1;
            cursor = race_cup;
        }
    } else
        cursor = 1;
    if (mode != 0)
        voices_reset();
    w11 = strlen(&menu_text[0]) * 11;
    {                                     /* center_x(w11), written out: the 320 is loaded before a block boundary (0x15784) */
        half = 0x140;

        if (n) ;
        half -= w11;
        half /= 2;
        x0 = half;
    }
    rows = n * 12;
    yb = center_y(rows);
    if (menu_kind == 1)
        yb += 0x1e;
    else
        yb += 0xc;
    if (mode != 0)
        yb = 0x54;
    bx1 = x0 - 0x12;
    sy = yb - 7 + (cursor - 1) * 12;
    spr_w = w11;
    spr_x = x0;
    spr_y = yb;
    w11 += 0x15;
    if (n) ;
    box_x = bx1 + (w11 + 0x14);
    box_w = bx1 + (w11 + 0x14) - bx1;
    box_y = yb - 7 + (n - 1) * 12;
    box_h = yb - 7 + (n - 1) * 12 + 0x17 - sy;
    box_x = bx1;
    spr_h = rows;
    box_y = sy;
    tmp = strlen(&menu_text[0]);
    ticks = 0;
    ticks2 = 0;
    frame_start = ticks;
    if (mode != 0) {
        sprptr = screen2;
        spr_x = box_x;
        spr_y = box_y;
        save1 = page_draw;
        spr_w = box_w;
        page_draw = 0;
        sprptr += 0x6400;
        spr_h = box_h;
        spr_grab();
        page_draw = save1;
    }
    if (mode == 0) {
        pcx_skip = 0;
        pcx_src = screen0;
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
        wtext(x0, y2, menu_rows[i], 0);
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
    spr_w = 0x14;
    spr_y = sy;
    sprptr = pointer_left[sel];
    spr_h = 0x17;
    spr_draw();
    spr_x += w11;
    sprptr = pointer_right[sel];
    spr_draw();
    frame_wait();
    if (d)
        fade_in((unsigned char *)main_pal);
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
        frame_start = ticks;
        if (linked) {
            if (netgame == 1) {
                player_keys = keys_one;
                ctl_setup(0);
                buttons_poll();
                joy_clear_y();
                if (key_select)
                    btn_go = 1;
                if (key_down)
                    ctl_down = 1;
                if (key_up)
                    ctl_up = 1;
                if (last_scan == 1) {
                    esc_pressed = 1;
                    while (last_scan == 1)
                        ;
                } else
                    esc_pressed = 0;
                keys_out = 0;
                if (ctl_up)
                    keys_out = 1;
                if (ctl_down)
                    keys_out += 2;
                if (btn_go)
                    keys_out += 4;
                if (esc_pressed)
                    keys_out += 0x40;
            } else {
                ctl_left = 0;
                ctl_right = 0;
                ctl_up = 0;
                ctl_down = 0;
                btn_go = 0;
                btn_fire = 0;
                btn_brake = 0;
                btn_hop = 0;
                keys_out = 0;
                esc_pressed = 0;
            }
            chat_out = last_scan == 0x2e;
            net_error = net_key(keys_out, chat_out, 0);
            net_calls++;
            if (net_calls > 1) {
                net_calls = 2;
                byte_timeout = 0x88;
                noise_timeout = 0x2a8;
            }
            if (net_error) {
                screen_keep();
                msgbox("EXCESSIVE DATA ERRORS!", 0);
                ticks = 0;
                ticks2 = 0;
                while (ticks <= 300)
                    ;
                screen_back();
                return 1;
            }
            if (*(char *)&chat_in == 1 || chat_out == 1) {
                chat();
                if (net_error == 0)
                    continue;
                screen_keep();
                msgbox("EXCESSIVE DATA ERRORS!", 0);
                ticks = 0;
                ticks2 = 0;
                while (ticks <= 300)
                    ;
                screen_back();
                return 1;
            }
            if (netgame != 1) {
                ctl_up = 1 & keys_in;
                ctl_down = 2 & keys_in;
                btn_go = keys_in & 4;
                esc_pressed = keys_in & 0x40;
            }
        }
        if (anim == 0)
            sy = ybase + (cursor - 1) * 12;
        page_to = page_draw;
        page_copy();
        if (mode == 0)
            ents_show(bounce, 4, 1, mow, show13);      /* 0x15edb: mow, the menus with the mowers */
        spr_x = bx1;
        spr_w = 0x14;
        spr_y = sy;
        sprptr = pointer_left[sel];
        spr_h = 0x17;
        spr_draw();
        spr_x += w11;
        sprptr = pointer_right[sel];
        spr_draw();
        if (menu_kind == 0xe) {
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
        if (linked && netgame == 2 && mode == 0)
            msgbox("REMOTE IS CONTROLLING MENU", 0x3a);
        if (baud_shown)
            msgbox("BOTH SIDES MUST USE SAME RATE", 0x3a);
        frame_wait();
        if (page_draw == 0)
            page_draw = 16000;
        else
            page_draw = 0;
        while (since(frame_start) < 8)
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
            idle_frames = 0;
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
        if (linked == 0) {
            player_keys = keys_one;
            ctl_setup(0);
            buttons_poll();
            joy_clear_y();
            if (key_select)
                btn_go = 1;
            if (last_scan == 1) {
                esc_pressed = 1;
                while (last_scan == 1)
                    ;
            } else
                esc_pressed = 0;
        }
        if (menu_kind == 1 || menu_kind == 0x10) {
            if (esc_pressed)
                cursor = n;
        } else if (esc_pressed && mode == 0) {
            break;
        }
        if (menu_kind == 1) {
            if (btn_go || ctl_down || key_down || key_up)
                idle_frames = 0;
            else {
                idle_frames++;
                if (idle_frames >= 500) {
                    break;
                }
            }
        }
        if (btn_go) {
            break;
        }
        if (ctl_down || key_down) {
            cursor++;
            anim = 1;
            cnt = 0;
            if (cursor > n)
                cursor = 1;
        }
        if (ctl_up || key_up) {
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

extern short detail_full, detail_split, escaped, menu_choice, detail_lvl;
extern int link_baud, link_edition, edition, kid_mode, records_engine;
void records_load(int n);

void detail_menu(void)
{
    int r;

    strcpy(&menu_text[0], " HIGH   DETAIL ");
    strcpy(&menu_text[0x3c], " MEDIUM DETAIL ");
    strcpy(&menu_text[0x78], " LOW    DETAIL ");
    menu_choice = detail_full;
    escaped = 0;
    r = menu(3, 0, 0, 0);
    if (esc_pressed)
        escaped = 1;
    else
        detail_full = r;
}

void detail2_menu(void)
{
    int r;

    strcpy(&menu_text[0], " HIGH   DETAIL ");
    strcpy(&menu_text[0x3c], " MEDIUM DETAIL ");
    strcpy(&menu_text[0x78], " LOW    DETAIL ");
    menu_choice = detail_split;
    escaped = 0;
    r = menu(3, 0, 0, 0);
    if (esc_pressed)
        escaped = 1;
    else
        detail_split = r;
}

int baud_menu(void)
{
    int r;

    menu_kind = 0xd;
    baud_shown = 1;
    escaped = 0;
    switch (link_baud) {
    case 0x2580:
        menu_choice = 1;
        break;
    case 0x4b00:
        menu_choice = 2;
        break;
    case 0x9600:
        menu_choice = 3;
        break;
    case 0xe100:
        menu_choice = 4;
        break;
    }
    strcpy(&menu_text[0], " 9600  BAUD      ");
    strcpy(&menu_text[0x3c], " 19200 BAUD      ");
    strcpy(&menu_text[0x78], " 38400 BAUD      ");
    strcpy(&menu_text[0xb4], " 57600 BAUD      ");
    strcpy(&menu_text[0xf0], " LEAVE THIS MENU ");
    r = menu(5, 0, 0, 0);
    baud_shown = 0;
    if (esc_pressed)
        escaped = 1;
    if (escaped != 0 || r == 5)
        return 0;
    switch (r) {
    case 1:
        link_baud = 0x2580;
        break;
    case 2:
        link_baud = 0x4b00;
        break;
    case 3:
        link_baud = 0x9600;
        break;
    case 4:
        link_baud = 0xe100;
        break;
    }
    return 1;
}

void zones_menu(int which, int bonus)
{
    int netok, t, r;

    cup_offset = 0;
    escaped = 0;
    netok = 0;
    if (netgame != 0) {
        if (link_edition == 3)
            netok = 1;
    } else {
        if (edition == 3)
            netok = 1;
    }
    if (netok == 0)
        return;
    menu_kind = 0xd;
    t = 0;
    if (which == 2)
        t = 1;
    if (t != 0) {
        if (twoplayer != 0 || splitscreen != 0)
            if (v88b7e != 1)
                return;
    }
    menu_choice = 1;
    if (bonus != 0) {
        strcpy(&menu_text[0], " REGULAR ZONES    ");
        strcpy(&menu_text[0x3c], " BONUS PACK ZONES ");
    } else {
        strcpy(&menu_text[0], " REGULAR RACES    ");
        strcpy(&menu_text[0x3c], " BONUS PACK RACES ");
    }
    r = menu(2, 0, 0, 0);
    if (netgame && t && net_error != 0)
        return;
    if (esc_pressed != 0)
        escaped = 1;
    if (escaped == 0) {
        ctl_left = 0;
        ctl_right = 0;
        ctl_up = 0;
        ctl_down = 0;
        btn_go = 0;
        btn_fire = 0;
        btn_brake = 0;
        btn_hop = 0;
        if (r == 2)
            cup_offset = 3;
    }
}

/* MATCH (2026-12-23), from 21 rows: the final choice between edxv and the saved t is made in a local of its own, so edxv
 * stays in EDX and needs no stack slot; the block cut after it is a stand-in. */
void engines_menu(int a)
{
    int edxv, t, u;

    menu_kind = 0xd;
    escaped = 0;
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
        t = engine;
    if (kid_mode != 0) {
        engine = 2;
        edxv = 2;
        goto setr;
    }
    if (edxv != 0) {
        edxv = engine;
        goto setr;
    }
    if (u == 0)
        goto domenu;
    if (twoplayer == 0 && splitscreen == 0)
        goto domenu;
    if (v88b7e != 1)
        return;
domenu:
    strcpy(&menu_text[0], " FAST 12 HP ENGINES ");
    strcpy(&menu_text[0x3c], " SLOW 6 HP ENGINES  ");
    menu_choice = engine;
    edxv = menu(2, 0, 0, 0x4e);
    if (netgame && u != 0 && net_error != 0)
        return;
    if (esc_pressed != 0)
        escaped = 1;
    if (escaped != 0)
        return;
setr:
    records_engine = edxv;
    records_load(edxv);
    {
        int w = edxv;                 /* the result: EDX (0x16915) */

        if (a)
            w = t;
        engine = w;
        race_engine = (short)w;
    }
    if (a)
        ;                             /* no code; ends the block, the key stores stay below (0x16933) */
    ctl_left = 0;
    ctl_right = 0;
    ctl_up = 0;
    ctl_down = 0;
    btn_go = 0;
    btn_fire = 0;
    btn_brake = 0;
    btn_hop = 0;
}

void screen_menu(void)
{
    int sel, m;

    sel = 1;
    for (;;) {
        strcpy(&menu_text[0], " SINGLE SCREEN DETAIL ");
        strcpy(&menu_text[0x3c], " SPLIT SCREEN DETAIL  ");
        menu_choice = sel;
        escaped = 0;
        strcpy(&menu_text[0x78], " LEAVE THIS MENU      ");
        menu_kind = 0xd;
        m = menu(3, 0, 0, 0);
        sel = m;
        if (esc_pressed != 0)
            escaped = 1;
        if (escaped != 0)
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
    detail_lvl = detail_full;
    escaped = 0;
    race_engine = engine;
}

short car_at(short x, short y)
{
    int i;

    for (i = 0; i <= 84; i += 12) {
        if (x == *(short *)((char *)ents + i + 4) &&
            y == *(short *)((char *)ents + i + 6))
            return *(short *)((char *)ents + i);
    }
    return -1;
}

void driver_names_init(void)
{
    strcpy(driver_names[0], "UNO");
    strcpy(driver_names[1], "SULTAN");
    strcpy(driver_names[2], "MORRIS");
    strcpy(driver_names[3], "PEGGLES");
    strcpy(driver_names[4], "RAZER");
    strcpy(driver_names[5], "RINGO");
    strcpy(driver_names[6], "BLOMBO");
    strcpy(driver_names[7], "TIGI");
}

void driver_text(short idx)
{
    switch (idx) {
    case 0:
        strcpy(&menu_text[0], "       UNO       ");
        strcpy(&menu_text[0x3c], "  CUTE AND FAST  ");
        break;
    case 1:
        strcpy(&menu_text[0], "      SULTAN     ");
        strcpy(&menu_text[0x3c], " ONE HUMP OR TWO ");
        break;
    case 2:
        strcpy(&menu_text[0], "      MORRIS     ");
        strcpy(&menu_text[0x3c], "   OLD RELIABLE  ");
        break;
    case 3:
        strcpy(&menu_text[0], "     PEGGLES     ");
        strcpy(&menu_text[0x3c], "  TURBO SQUAWK!  ");
        break;
    case 4:
        strcpy(&menu_text[0], "      RAZER      ");
        strcpy(&menu_text[0x3c], "  KILLER WHEELS  ");
        break;
    case 5:
        strcpy(&menu_text[0], "      RINGO      ");
        strcpy(&menu_text[0x3c], "   RAPID RASCAL  ");
        break;
    case 6:
        strcpy(&menu_text[0], "     BLOMBO      ");
        strcpy(&menu_text[0x3c], "  NEVER FORGETS  ");
        break;
    case 7:
        strcpy(&menu_text[0], "      TIGI       ");
        strcpy(&menu_text[0x3c], "  VROOM! GROWL!  ");
        break;
    default:
        break;
    }
}

