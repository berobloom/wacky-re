/* car_select.c: choosing the class, the laps and the animal; the help screen; a name */

/* 0x19eac: chooses the class */
void classes_menu(void)
{
    short nrows;
    int two;

    two = shoot_out;
    kid_mode = 0;
    if (!two)
        two = duck_shoot;
    strcpy(&menu_text[0], " AMATEUR  CLASS ");
    strcpy(&menu_text[0x3c], " PRO      CLASS ");
    strcpy(&menu_text[0x78], " CHAMPION CLASS ");
    menu_kind = 6;
    escaped = 0;
    nrows = 4;
    strcpy(&menu_text[0xb4], " TIME TRIAL     ");
    if (!netgame) {
        strcpy(&menu_text[0xf0], " KID MODE       ");
        nrows = 5;
    }
    v7ecf0 = -1;
    v7ecc8 = 1;
    if (!two) {                          /* two players or net voices: TIME TRIAL, no menu */
        if (!two_race) {
            race_class = 1;
            race_class = menu(nrows, 0, 0, 0);
            if (esc_pressed)
                escaped = 1;
            if (escaped)
                return;
            if (race_class == 5) {           /* KID MODE: what the mode does, then drive as AMATEUR */
                strcpy(&netstats[1][0], " THIS MODE IS FOR YOUNG CHILDREN ");
                strcpy(&netstats[1][0x3c], " WHO MAY EXPERIENCE DIFFICULTY   ");
                strcpy(&netstats[1][0x78], " CONTROLLING THE CARS.           ");
                strcpy(&netstats[1][0xb4], "                                 ");
                strcpy(&netstats[1][0xf0], " THE CHILD ONLY HAS TO STEER THE ");
                strcpy(&netstats[1][0x12c], " VEHICLE IN THIS MODE AND DOES   ");
                strcpy(&netstats[1][0x168], " NOT NEED TO ACCELERATE AS THE   ");
                strcpy(&netstats[1][0x1a4], " COMPUTER FIXES THE SPEED OF THE ");
                race_class = 1;
                kid_mode = 1;
                MATCH_CUT(nrows);
                two = 9;
                MATCH_CUT(nrows);
                strcpy(&netstats[1][0x1e0], " CAR.                            ");
                showlines(two, 1, 0);
                if (escaped)
                    return;
            }
        } else {
            race_class = 1;
            if (two_race == 2 && cur_player == 1) {
                race_class = menu(3, 0, 0, 0);
                if (esc_pressed)
                    escaped = 1;
                if (netgame && net_error)
                    return;
                if (escaped)
                    return;
            }
        }
    } else
        race_class = 4;
    if (shoot_out || two_race || duck_shoot) {
        karts[0].wins = 0;
        karts[1].wins = 0;
    }
}

/* 0x1a148: chooses 6, 8 or 10 laps; kid mode has 3 */
void laps_menu(void)
{
    if (shoot_out || duck_shoot)
        return;
    escaped = 0;
    if (kid_mode) {
        nlaps = 3;
        return;
    }
    strcpy(&menu_text[0], " SIX LAP RACE   ");
    strcpy(&menu_text[0x3c], " EIGHT LAP RACE ");
    menu_kind = 0xd;
    menu_choice = 1;
    strcpy(&menu_text[0x78], " TEN LAP RACE   ");
    if (!two_race) {
        if (race_class != 4) {                  /* TIME TRIAL outside two_race: 6 laps, no menu */
            nlaps = menu(3, 0, 0, 0);
            if (esc_pressed)
                escaped = 1;
            if (escaped == 0) {
                switch (nlaps) {
                case 1: nlaps = 6; break;
                case 2: nlaps = 8; break;
                case 3: nlaps = 10; break;
                }
            }
        } else
            nlaps = 6;
        return;
    }
    if (cur_player != 1)
        return;
    nlaps = menu(3, 0, 0, 0);
    if (esc_pressed)
        escaped = 1;
    if (netgame && net_error)
        return;
    if (escaped)
        return;
    switch (nlaps) {
    case 1: nlaps = 6; break;
    case 2: nlaps = 8; break;
    case 3: nlaps = 10; break;
    }
}

void fill_ints();
#pragma aux fill_ints parm [eax] [edx] [ecx] modify []

/* 0x1a2f8: which animals cannot be chosen */
void cars_lock(void)
{
    int ok;

    fill_ints(car_locked, 0, 8);
    ok = 0;
    if (netgame) {
        if (link_edition == 1)
            ok = 1;
    } else {
        if (upgrade_lock)
            ok = 1;
    }
    if (ok) {
        car_locked[0] = 1;
        car_locked[1] = 1;
        car_locked[5] = 1;
        car_locked[6] = 1;
    }
}

void help_screen(char *buf);

/* 0x1a380: chooses the animal; both players of a link see each other's cursor */
void cars_menu(void)
{
    char buf1[0x50];
    short ok;
    short stage;
    int savepal;
    int capx;
    short longwait;
    int blink;
    int done;
    short add158;
    short move;
    short cd15c;
    short col0x;
    short f144;
    short boxx;
    short curgx;
    int idle;
    short iconx[8];
    short curgy;
    short pbase;
    short yrow138;
    short boxy;
    int i;
    short car;
    short yrow134;
    short slide_up;
    int x2e;
    short cd;
    int c110;
    short capy;
    short row0y;
    short slide_dn;
    short yrow13c;
    short f120;
    int sv;
    short carstat[8];
    char buf0[0x50];
    char buf2[0x50];
    short flip;
    int j;
    short n8;

    x2e = 0x2e;
    net_calls = 0;
    byte_timeout = 0x550;
    noise_timeout = 0x2a8;
    strcpy(buf0, "");
    strcpy(buf2, "");
    savepal = page_draw;
    strcpy(buf1, "CHOOSE VEHICLE");
    pbase = 0;
    if (shoot_out != 0 || two_race != 0) {
        if (cur_player == 1) {
            strcpy(buf1, "PLAYER TWO");
            pbase = 2;
        } else
            strcpy(buf1, "PLAYER ONE");
    }
    ctl_label(buf0, buf2);
    capy = center_y(8);                         /* 0x60 goes through EAX, the inlined helper */
    capx = center_x(strlen(buf1) * 8);
    col0x = 0x2e;
    row0y = 0x3a;
    myplayer = -1;
    escaped = 0;
    spr_x = 0x2e;
    spr_y = 0x3a;
    for (i = 0; i <= 3; i++) {                  /* the top row's four icons (0x1a4b1) */
        carstat[i] = 0;
        ents[i].id = i;
        ents[i].frame = 0;
        ents[i].y = 0x3a;
        ents[i].shown = 0;
        iconx[i] = ents[i].x = spr_x;
        spr_x += 0x40;
    }
    spr_x = 0x2e;
    spr_y = 0x72;
    curgy = 0x72;
    if (curgy) ;
    for (i = 4; i <= 7; i++) {                  /* the bottom row's four icons (0x1a52d) */
        carstat[i] = 1;
        ents[i].frame = 0;
        ents[i].x = spr_x;
        ents[i].shown = 0;
        iconx[i] = spr_x;
        ents[i].id = i;
        ents[i].y = 0x72;
        if (i == 7)
            curgx = spr_x;
        spr_x += 0x40;
    }
    ents[8].x = 0xec;
    ents[8].y = 0x8e;
    ents[8].frame = 0;
    ents[8].shown = 0;
    page_draw = 0x7d00;
    print_at(capx, capy, buf1, 0);          /* 0x1a5c6 movsx eax,cx = the centred capx, not x2e (iter 60) */
    boxy = 0x8e;
    boxx = 0xec;
    blink = 0;                                  /* in front of these calls: they use EBX and ECX, so blink gets EDI */
    print_at(x2e, 0xaf, buf0, 0);
    print_at(x2e, 0xbc, buf2, 0);
    page_draw = savepal;
    page_from = 0x7d00;
    voice_play(0x12);

blink:
    frame_start = ticks;
    done = 1;
    page_to = page_draw;
    page_copy();
    if (ents[0].frame >= 2) {                   /* nothing is drawn before frame 2 */
        for (i = 0; i < 8; i++) {
            spr_x = ents[i].x;
            spr_y = ents[i].y;
            spr_w = 0x26;
            spr_h = 0x1c;
            sprptr = faces[ents[i].id].img[0];
            if (carstat[i] != 1)
                sprptr += 0x10a0;               /* the frame-10 variant (0x1a6b8) */
            spr_draw();
        }
        spr_x = ents[8].x;
        spr_y = ents[8].y;
        spr_w = 0x26;
        spr_h = 0x1c;
        sprptr = aj_pics[pbase];
        spr_draw();
    }
    ents_draw(9);
    frame_wait();
    if (page_draw == 0)
        page_draw = 0x3e80;
    else
        page_draw = 0;
    while (since(frame_start) < 8)
        ;
    blink++;
    for (i = 0; i < 9; i++) {                  /* the nine-record walk (0x1a777) */
        if (blink > 1)
            ents[i].frame++;
        if (ents[i].frame <= 3)
            done = 0;
    }
    if (blink > 1)
        blink = 0;
    if (done == 0)
        goto blink;
    ents[0].frame = 4;                          /* the top row slides in, the bottom row waits */
    ents[0].shown = 0;
    ents[1].frame = 4;
    ents[1].shown = 0;
    ents[2].frame = 4;
    ents[2].shown = 0;
    ents[3].frame = 4;
    ents[3].shown = 0;
    ents[4].frame = 0;
    ents[4].shown = 0;
    ents[5].frame = 0;
    ents[5].shown = 0;
    ents[6].frame = 0;
    ents[6].shown = 0;
    ents[7].frame = 0;
    ents[7].shown = 0;
    longwait = 1;
    cd = 9;
    yrow134 = boxy + 4;

nameframe:
    frame_start = ticks;
    car = car_at(curgx, curgy);
    page_to = page_draw;
    page_copy();
    if (longwait == 0) {
        p7d838 = tab6e5b0[cd];
        clipy = 0;
        p7d764 = p7d838;
        wfont_w = *p7d764++;
        wfont_h = *p7d764;
        p7d838 += 2;                        /* 0x1a8f6 add dword [0x7d838],4: once per pass, not per row */
        driver_text(car);                    /* before the row loop, called once per pass */
        {
            short ry = yrow134;

            for (j = 1; j <= 2; j++) {
                wtext(col0x - 1, ry, menu_rows[j], 1);
                ry += 0xc;
            }
        }
        cd--;
        if (cd < 0)
            cd = 0;
    }
    spr_x = ents[8].x;
    spr_w = 0x26;
    spr_h = 0x1c;
    spr_y = ents[8].y;
    sprptr = aj_pics[pbase];
    spr_draw();
    ents_show(-1, 8, 0, 0, 0);
    frame_wait();
    if (page_draw == 0)
        page_draw = 0x3e80;
    else
        page_draw = 0;
    if (longwait != 0) {
        while (since(frame_start) < 0x3c)           /* the first frame waits 60 ticks */
            ;
        longwait = 0;
    } else
        while (since(frame_start) < 0x10)           /* 16 ticks after that */
            ;
    if (ents[4].frame != 6) {
    ents[4].frame++;                            /* the bottom row steps once per frame */
    ents[5].frame++;
    ents[6].frame++;
    ents[7].frame++;
    for (i = 0; i <= 3; i++) {
        ents[i].frame++;
        if (ents[i].frame > 7)
            ents[i].frame = 0;
    }
    goto nameframe;
    }
        kbd_off();
        idle = 0;
        flip = 0;
        slide_up = 0;
        slide_dn = 0;
        move = 0;
        f144 = 1;
        yrow138 = boxy + 4;
        f120 = 0;
        goto input;

input:
    if (netgame != 0) {
        input_clear1();
        player_keys = keys_one;
        i = 0;
        ctl_setup(i);
        buttons_poll();
        btn_hop = (last_scan == 0x3b);          /* F1 on the local keyboard (0x1ab47) */
        if (btn_hop != 0) {
            if (cur_player == 0 && netgame != 1)
                btn_hop = 0;
            if (cur_player == 1 && netgame != 2)
                btn_hop = 0;
        }
        if (btn_fire != 0)
            btn_go = 1;
        if (key_select != 0)
            btn_go = 1;
        if ((&ctl_keys[0][K_LEFT].down)[12 * i] != 0)
            ctl_left = 1;
        if ((&ctl_keys[0][K_RIGHT].down)[12 * i] != 0)
            ctl_right = 1;
        esc_now = (last_scan == 1);
        if (cur_player == 1 && car == car_taken) {     /* not this player's turn to pick */
            btn_go = 0;
            flip = 0;
            idle = 0;
        } else if (car_locked[car] != 0) {          /* the locked cars cannot be confirmed */
            btn_go = 0;
            flip = 0;
            idle = 0;
        }
        netkeys_pack();
        net_error = net_key(keys_out, chat_out, 0);
        net_calls++;
        if (net_calls > 1) {                       /* the second and later passes go fast */
            net_calls = 2;
            byte_timeout = 0x2c;
            noise_timeout = 0x220;
        }

        if (cur_player == 1) {
            if (netgame == 1) {
                ctl_left = keys_in & 1;
                ctl_right = keys_in & 2;
                btn_go = keys_in & 4;
                btn_fire = keys_in & 8;
                btn_brake = keys_in & 0x10;
                btn_hop = keys_in & 0x20;
                esc_now = keys_in & 0x40;
            }
        } else if (netgame == 2) {
            {
                unsigned char bit = keys_in;

                bit &= 1;
                ctl_left = bit;
            }
            {
                unsigned char bit = keys_in;

                bit &= 2;
                ctl_right = bit;
            }
            btn_go = keys_in & 4;
            btn_fire = keys_in & 8;
            btn_brake = keys_in & 0x10;
            btn_hop = keys_in & 0x20;
            esc_now = keys_in & 0x40;
        }
        if (btn_hop == 0)
            btn_hop = keys_in & 0x20;
        if (net_error != 0) {
            screen_keep();
            msgbox("EXCESSIVE ERRORS", 0);
            ticks = 0;
            ticks2 = 0;
            while (ticks <= 0x12c)
                ;
            screen_back();
            return;
        }
    }
    frame_start = ticks;
    if (move == 0 && slide_up == 0 && slide_dn == 0)
        car = car_at(curgx, curgy);
    page_to = page_draw;
    page_copy();
    ents_show(-1, 8, 0, 0, 0);
    spr_x = boxx;
    spr_w = 0x26;
    spr_h = 0x1c;
    spr_y = boxy;
    sprptr = aj_pics[flip + pbase];
    spr_draw();
    driver_text(car);
    {
        short ry = yrow138;

        for (j = 1; j <= 2; j++) {
            wtext(col0x - 1, ry, menu_rows[j], 0);
            ry += 0xc;
        }
    }
    frame_wait();
    if (page_draw == 0)
        page_draw = 0x3e80;
    else
        page_draw = 0;
    if (move == 4) {                            /* a slide back takes 26 ticks */
        while (since(frame_start) < 0x1a)
            ;
        move = 0;
    }
    if (move != 0) {
        while (since(frame_start) < 10)             /* 10 ticks per step of the slide */
            ;
        done = 0;
        for (i = 0; i < 8; i++) {               /* all eight icons (0x1af29, 0x1af8a cmp eax,0x60) */
            if (ents[i].y == row0y) {
                if (move == 1) {
                    ents[i].frame++;
                    if (ents[i].frame == 6)
                        done = 1;
                } else {
                    ents[i].frame--;
                    if (ents[i].frame == 2)
                        done = 1;
                }
            } else {
                if (move == 1) {
                    ents[i].frame--;
                    if (ents[i].frame == 2)
                        done = 1;
                } else {
                    ents[i].frame++;
                    if (ents[i].frame == 6)
                        done = 1;
                }
            }
        }
        if (done != 0)
            move = 4;
        goto input;
    }
    while (since(frame_start) < 4)
        ;
    idle++;
    if (idle > 4) {                             /* the box alternates only while at rest */
        if (slide_up == 0 && slide_dn == 0) {
            flip++;
            if (flip > 1)
                flip = 0;
        }
        idle = 0;
    }
    if (netgame != 0 && btn_hop != 0) {        /* F1 */
        ok = 0;
        if (cur_player == 0 && netgame == 1)
            ok = 1;
        if (cur_player == 1 && netgame == 2)
            ok = 1;
        if (ok == 0) {                          /* the other side reads the help: go quiet */
            page_draw_kept = page_draw;
            page_from_kept = page_from;
            page_to_kept = page_to;
            page_to = 0xbb80;
            page_draw = page_shown;
            page_from = page_shown;
            page_copy();
            msgbox("REMOTE IS VIEWING HELP", 0);
            esc_now = 0;
input_clear2();
input_clear1();
            keys_out = 0;
            chat_out = 0;
            if (blink) ;
            sv = byte_timeout;
            byte_timeout = 0xaa0;
            net_error = net_key(0, 0, 0);
            if (net_error != 0) {
                screen_keep();
                msgbox("EXCESSIVE ERRORS", 0);
                ticks = 0;
                ticks2 = 0;
                while (ticks <= 0x12c)
                    ;
                screen_back();
                return;
            }
            delay(0x46);
            esc_now = 0;
input_clear2();
input_clear1();
            page_from = 0xbb80;
            page_draw = page_shown;
            page_to = page_shown;
            page_copy();
            page_from = page_from_kept;
            page_to = page_to_kept;
            page_draw = page_draw_kept;
            byte_timeout = sv;
        } else {
            help_screen(buf0);                     /* this side reads the help */
            input_clear1();
            esc_now = 0;
            if (net_error != 0) {
                screen_keep();
                msgbox("EXCESSIVE ERRORS", 0);
                ticks = 0;
                ticks2 = 0;
                while (ticks <= 0x12c)
                    ;
                screen_back();
                return;
            }
        }
    }
    if (netgame == 0) {                         /* the local controls */
        player_keys = keys_one;
        i = cur_player;
        ctl_setup(i);
        buttons_poll();
        if ((shoot_out != 0 || two_race != 0) && cur_player == 1) {
            if (cfg7712c == 0)
                btn_go = btn_brake;
            else
                btn_go = ctl_keys[cur_player][K_FIRE].down;
        }
        if (btn_fire != 0)
            btn_go = 1;
        if (key_select != 0)
            btn_go = 1;
        if ((&ctl_keys[0][K_LEFT].down)[12 * i] != 0)
            ctl_left = 1;
        if ((&ctl_keys[0][K_RIGHT].down)[12 * i] != 0)
            ctl_right = 1;
        esc_now = (last_scan == 1);
        btn_hop = (last_scan == 0x3b);
        if (btn_hop != 0) {                    /* F1 shows this player's controls */
            help_screen(buf0);
            input_clear1();
            esc_now = 0;
        }
        if (car_locked[car] != 0) {                 /* the locked-car nag, not in a net game (0x1b27a) */
            flip = 0;
            idle = 0;
            if (btn_go != 0) {
                voice_play(0x1a);
                strcpy(str7c854, " PLEASE READ ORDERING INFO ");
                strcpy(str7c890, " TO FIND OUT HOW TO RACE   ");
                strcpy(str7c8cc, " WITH THIS ANIMAL.         ");
                showlines(3, 1, 0);
            }
        }
        if ((shoot_out != 0 || two_race != 0) && cur_player == 1 && car == car_taken) {
            btn_go = 0;
            flip = 0;
            idle = 0;
        }
    }
    if (esc_now != 0) {
        escaped = 1;                             /* escape leaves the menu chain */
        return;
    }
    if (btn_go != 0 && move == 0 && slide_dn == 0 && slide_up == 0)
        goto confirm;

    if (ctl_left != 0 && slide_up == 0 && slide_dn == 0) {
        if (f144 != 0)
            move = 1;
        f120 = 1;
        f144 = 0;
        flip = 0;
        idle = 0;
        slide_dn = 0;
        slide_up = 8;                           /* the 8-step slide of the top row */
        if (move != 0)
            goto input;
    }
    if (ctl_right != 0 && slide_up == 0 && slide_dn == 0) {
        if (f120 != 0)
            move = 2;
        f144 = 1;
        f120 = 0;
        flip = 0;
        idle = 0;
        slide_up = 0;
        slide_dn = 8;
        if (move != 0)
            goto input;
    }
    if (slide_up == 8 || slide_dn == 8) {       /* tag the icons for the slide */
        for (i = 0; i < 8; i++) {
            if (ents[i].y == row0y) {
                if (slide_dn != 0) {
                    if (ents[i].x == col0x)
                        carstat[i] = 2;
                    else
                        carstat[i] = 0;
                } else {
                    if (ents[i].x == curgx)
                        carstat[i] = 2;
                    else
                        carstat[i] = 1;
                }
            }
            if (ents[i].y == curgy) {
                if (slide_dn != 0) {
                    if (ents[i].x == curgx)
                        carstat[i] = 3;
                    else
                        carstat[i] = 1;
                } else {
                    if (ents[i].x == col0x)
                        carstat[i] = 4 - 1;
                    else
                        carstat[i] = 0;
                }
            }
        }
    }
    if (slide_up != 0 || slide_dn != 0) {       /* the slide itself, one step per frame */
        n8 = 8;
        for (i = 0; i < 8; i++) {
            switch (carstat[i]) {
            case 0:                             /* sliding left out of the cursor column */
                ents[i].frame = 2;
                if (ents[i].x == col0x) {
                    if (ents[i].y == curgy)
                        carstat[i] = 4 - 1;
                    else
                        carstat[i] = 2;
                } else
                    ents[i].x -= n8;
                break;
            case 1:                             /* sliding right out of the cursor column */
                ents[i].frame = 6;
                if (ents[i].x == curgx)
                {
                    if (ents[i].y == curgy)
                        carstat[i] = 3;
                    else
                        carstat[i] = 2;
                } else
                    ents[i].x += n8;
                break;
            case 2:                             /* the row under the cursor moves down */
                if (ents[i].y == curgy) {
                    if (ents[i].x == curgx) {
                        carstat[i] = 0;
                        ents[i].frame = 2;
                    } else {
                        carstat[i] = 1;
                        ents[i].frame = 6;
                    }
                } else
                    ents[i].y += n8;
                break;
            case 3:                             /* the top row moves up */
                if (ents[i].y == row0y) {
                    if (ents[i].x == curgx) {
                        carstat[i] = 0;
                        ents[i].frame = 2;
                    } else {
                        carstat[i] = 1;
                        ents[i].frame = 6;
                    }
                } else
                    ents[i].y -= n8;
                break;
            }
        }
        if (slide_up != 0)
            slide_up--;
        if (slide_dn != 0)
            slide_dn--;
    }
    goto input;

confirm:                                    /* the choice is locked in */
    add158 = 1;
    for (i = 0; i < 8; i++) {               /* the f2 latch of 0x1b946 records the slide direction */
        if (ents[i].frame == 2)
            ents[i].touched = 2;
        if (ents[i].frame == 6)
            ents[i].touched = 6;
    }
    voice_play(car);                        /* the chosen car's voice (0x1b987) */
    stage = 1;
    c110 = 1;
    cd15c = -1;
    yrow13c = boxy + 4;

animframe:
    frame_start = ticks;
    page_to = page_draw;
    page_copy();
    spr_x = boxx;
    spr_w = 0x26;
    spr_h = 0x1c;
    spr_y = boxy;
    sprptr = aj_pics[add158 + pbase];
    spr_draw();
    driver_text(car);
    {
        short ry = yrow13c;

        for (j = 1; j <= 2; j++) {
            wtext(col0x - 1, ry, menu_rows[j], 0);
            ry += 0xc;
        }
    }
    if (stage < 3)
        ents_show(cd15c, 8, 0, 0, 0);       /* the box follows the countdown */
    spr_x = curgx;
    spr_y = curgy;
    spr_w = 0x26;
    spr_h = 0x1c;
    sprptr = faces[ents[car].id].img[ents[car].frame];
    spr_draw();
    frame_wait();
    if (page_draw == 0)
        page_draw = 0x3e80;
    else
        page_draw = 0;
    while (since(frame_start) < 10)
        ;
    for (i = 0; i <= 7; i++) {               /* the chosen icon cycles, the rest keep sliding */
        if (i == car) {
            ents[i].frame++;
            if (ents[i].frame > 7)
                ents[i].frame = 0;
        } else if (stage == 1) {
            if (ents[i].touched == 2)
                ents[i].frame++;
            if (ents[i].touched == 6)
                ents[i].frame--;
        }
    }
    switch (stage) {                    /* 0x1bbbb, the jump table at 0x1a370 */
    case 1:
        c110++;
        if (c110 > 2) {
            cd15c = 0;
            stage = 2;
            c110 = 0;
        }
        break;
    case 2:
        cd15c++;
        if (cd15c > 9) {
            c110 = 0;
            cd15c = -1;
            stage = 3;
        }
        break;
    case 3:
        c110++;
        if (c110 > 5)
            stage = 4;
        break;
    case 4:                                 /* the car is chosen - the menus behind it */
        escaped = 0;
        ents_init();
        if (shoot_out != 0 && cur_player == 1) {
            strcpy(&menu_text[0], " PLAY FOR 5  HITS ");
            strcpy(&menu_text[0x3c], " PLAY FOR 10 HITS ");
            strcpy(&menu_text[0x78], " PLAY FOR 15 HITS ");
            escaped = 0;
            menu_kind = 0xd;
            strcpy(&menu_text[0xb4], " PLAY FOR 20 HITS ");
            menu_choice = 1;
            hits_target = menu(4, 0, 0, 0);
            hits_target = hits_target * 5;  /* lea eax,[eax+eax*4] */
            if (netgame != 0 && net_error != 0)
                return;
            if (esc_pressed != 0)
                escaped = 1;
        }
        if (escaped == 0)
            classes_menu();
        if (escaped == 0) {                      /* the two menus after it are inside this test */
            laps_menu();
            if (escaped == 0)
                engines_menu(FOR_RACE);
            if (escaped == 0) {
                ok = shoot_out;
                if (ok == 0)
                    ok = duck_shoot;
                zones_menu(FOR_RACE, ok);
            }
        }
        if (escaped == 0) {
            ok = 1;
            if (shoot_out != 0 || duck_shoot != 0)
                ok = 0;
            if (two_race != 0 && cur_player != 1)
                ok = 0;
            if (ok != 0) {
                v7d854 = main_pal;
                cup_menu();
            } else if (shoot_out != 0 || duck_shoot != 0) {
                race_cup = 3;
                cup_race = zone_choice;
            }
        }
        stage = 5;
        break;
    }
    if (stage != 5)
        goto animframe;
    myplayer = car;
}

/* 0x1be3c: the order of the start: the players first, then the others, at random with one player */
void grid_shuffle(void)
{
    short i, seat, cd, cand;
    int m;

    m = racetime;
    if (m < 8)
        m = 8;
    srand(m);                           /* 0x1be4e (clib srand at 0x430ac) */
    for (i = 0; i <= 7; i++)
        grid[i] = -1;
    seat = 1;
    grid[0] = myplayer;
    if (shoot_out != 0 || two_race != 0) {
        grid[1] = player_two;
        seat = 2;
    }
    cd = seat;                          /* 0x1bea6 (the pre-test 0x1bea8 is on seat, eax) */
    cand = -1;
    while (cd <= 7) {
    retry:
        if (two_race == 0) {
            cand = rand();
            if (cand < 0 || cand > 7)
                goto retry;
        }
        cand++;
        if (cand > 7)
            cand = 0;
        for (i = 0; i <= 7; i++)
            if (cand == grid[i])
                goto retry;
        grid[cd++] = cand;
    }
}

/* 0x1bf00: the faces of the targets in a duck shoot */
void duck_targets(void)
{
    short n, cnt, i, val;

    n = nplayers;                       /* 0x1bf04 (the game's first load) */
    MATCH_CUT(n);
    cnt = duck_level + 1;
    if (cnt > 0x15)
        cnt = 0x15;
    i = 1;
    for (;;) {
        if (cnt > 0) {
            {
                short q = cnt;

                cnt = q;
            }
            cnt--;
            val = duck_face_alias;
            {                           /* and of val */
                short q = val;

                val = q;
            }
            players[i].duck_lives = 1;
            players[i].face = val;
            i++;
            if (i > n)
                break;
            continue;
        }
        val = digger_face_alias;
        players[i].duck_lives = 1;
        players[i].face = val;
        i++;
        if (i <= n)
            continue;
        break;
    }
    nplayers = n;
}

void fade_out(char *p);

/* 0x1bf80: fades out what is on the screen */
void fade_out_screen(void)
{
    palptr = pal7d850;
    getpalette();
    fade_out(pal7d850);
}

extern void dos_getdate(struct dosdate *t);

/* 0x1c994: today as "DD MON YYYY" */
void date_text(char *s)
{
    char mth[12][4] = { "JAN", "FEB", "MAR", "APR", "MAY", "JUN",
                        "JUL", "AUG", "SEP", "OCT", "NOV", "DEC" };
    char num[16];
    struct dosdate t;
    char *src;
    char c;
    char *p;

    dos_getdate(&t);                    /* 0x1c9b8 (arg eax = esp+0x40) */
    itoa(t.day, s, 10);                 /* 0x1c9bd movzx eax,BYTE [esp+0x40]; call 0x425f9 */
    if (s[1] == 0) {                    /* a one-digit value gets a leading '0' */
        s[2] = 0;
        c = s[0];
        s[0] = '0';
        s[1] = c;
    }
    strcat(s, " ");                     /* 0x1c9db (inlined strcat, repnz scas + copy) */
    strcat(s, mth[t.month - 1]);        /* eax = month*4 - 4, esi = esp + eax */
    strcat(s, " ");
    itoa(t.year, num, 10);              /* 0x1ca75 movzx eax,WORD [esp+0x42]; edx = esp+0x30 */
    src = num;
    p = s;
    while (1) {
        strcat(p, src);                 /* 0x1ca83 (edi re-armed from ebp = s at 0x1caa9, 0x1cabf) */
        if (strlen(s) >= 10)            /* cmp ecx,0xa; jae exit */
            return;
        src = " ";
        p = s;
    }
}

/* 0x1cad0: cur_score: record rec of class which, for this cup */
void score_row(int which, int rec)
{
    char *p;

    rec *= 0x2e;
    switch (which) {                    /* the compare chain 2 / <2 / 3 */
    case 1:
        p = tbl77758 + (race_cup + cup_offset) * 0x450;
        break;
    case 2:
        p = tbl77758 + (race_cup + cup_offset) * 0x450 + 0x170;
        break;
    case 3:
        p = tbl77758 + (race_cup + cup_offset) * 0x450 + 0x2e0;
        break;
    default:
        return;
    }
    cur_score = p + rec;
}

int wait_input(short mode);

/* 0x1c0f4: F1: the controls */
void help_screen(char *buf)
{
    int vals[5];
    char rows[12][80];
    char *p, *q;
    short x;
    int i, n, t;

    if (netgame != 0)
        vals[3] = 0;
    else
        vals[3] = cur_player;
    spr_x = 0;
    spr_y = 0;
    spr_w = 0x140;
    spr_h = 0xc8;
    ink = 0x2c;
    vals[4] = page_draw;
    border = 0x26;
    vals[2] = page_shown;
    page_draw = 0xbb80;
    box_draw();
    if (ctl_device != 0) {
        if (cfg77128w != 0)
            vals[0] = 2;
        else
            vals[0] = 1;
    } else
        vals[0] = 0;
    if (cfg7712c != 0)
        vals[1] = 0;
    else if (cfg7712a != 0)
        vals[1] = 2;
    else
        vals[1] = 1;
    strcpy(rows[10], "PLAYER ");
    itoa(cur_player + 1, rows[11], 10);
    strcat(rows[10], rows[11]);
    strcat(rows[10], " CONTROLS");
    x = (0x140 - (int)strlen(rows[10]) * 8) / 2;
    spr_y = 8;
    spr_x = x;
    print_at(x, 8, rows[10], 0);
    strcpy(rows[10], "USE LEFT AND RIGHT CONTROLS TO CHOOSE");
    x = (0x140 - (int)strlen(rows[10]) * 8) / 2;
    spr_y = 0x14;
    spr_x = x;
    print_at(x, 0x14, rows[10], 0);
    strcpy(rows[10], "THEN PRESS FIRE TO SELECT THE CAR");
    spr_y = 0x1e;
    t = (int)strlen(rows[10]) * 8;                      /* the game computes len*8 first */
    x = (0x140 - t) / 2;
    spr_x = x;
    print_at(x, spr_y, rows[10], 0);
    spr_x = 0x10;
    spr_y = 0x3c;
    print_at(0x10, 0x3c, buf, 0);
    p = ctl_names77432 + vals[3] * 0x54;                /* 0x1c3b4, base added at 0x1c43d */
    strcpy(rows[1], "STEER LEFT      - ");
    strcpy(rows[2], "STEER RIGHT     - ");
    strcpy(rows[3], "ACCELERATE      - ");
    strcpy(rows[4], "FIRE WEAPONS    - ");
    strcpy(rows[5], "BRAKES          - ");
    strcpy(rows[6], "HAND BRAKE TURN - ");
    spr_y += 0x10;
    strcat(rows[1], p);
    strcat(rows[2], p + 0x0e);
    strcat(rows[3], p + 0x1c);
    strcat(rows[4], p + 0x2a);
    n = 6;
    if (shoot_out || two_race) {
        p = ctl_names77432 + vals[3] * 0x54 + 0x46;
        q = ctl_names77432 + vals[3] * 0x54 + 0x38;
        if (netgame == 0) {
            strcat(rows[5], q);
            strcat(rows[6], p);
        } else switch (vals[vals[3]]) {
        case 0:
        case 1:
            strcat(rows[5], q);
            strcat(rows[6], p);
            break;
        case 2:
            strcat(rows[5], "BUTTON3");
            strcat(rows[6], "BUTTON4");
            break;
        }
        strcpy(rows[7], "");
        n = 8;
        if (vals[3] == 0 || netgame != 0)
            strcpy(rows[8], "F1 - F6 ARE YOUR GIGGLE KEYS!");
        else                                            /* player 2 of a local game */
            strcpy(rows[8], "1  - 6  ARE YOUR GIGGLE KEYS!");
    } else {
        switch (vals[vals[3]]) {
        case 0:
        case 1:
            strcat(rows[5], p + 0x38);
            strcat(rows[6], p + 0x46);
            break;
        case 2:
            strcat(rows[5], "BUTTON3");
            strcat(rows[6], "BUTTON4");
            break;
        }
    }
    for (i = 1; i <= n; i++) {
        q = rows[0];
        spr_x = 0x10;
        print_at(0x10, spr_y, q + 80 + (i - 1) * 80, 0);
        spr_y += 0xa;
    }
    strcpy(rows[10], "PRESS FIRE TO LEAVE HELP");
    spr_y = 0xba;
    x = (0x140 - (int)strlen(rows[10]) * 8) / 2;
    spr_x = x;
    print_at(x, spr_y, rows[10], 0);
    page_show();
    if (key_f10_alias) {
        screenshot();
        if (key_f10_alias)
            do
                ;
            while (key_f10_alias);
    }
    while (last_scan == 0x3b)                            /* wait for F1 to come up */
        ;
    wait_release(0);
    if (netgame == 0) {
        wait_input(0);
    } else {
        keys_out = 0;
        chat_out = 0;
        wait_input(0);
        net_error = net_key(keys_out, chat_out, 0);
        t = ticks;
        while (ticks - t < 60) {
            int c = t;                                  /* a self-copy: t gets EAX, the difference EDX (0x1c826) */

            t = c;
        }
    }
    page_draw = vals[2];
    page_show();
    if (key_f10_alias) {
        screenshot();
        if (key_f10_alias)
            do
                ;
            while (key_f10_alias);
    }
    page_shown = vals[2];
    page_draw = vals[4];
}

/* 0x1c88c: shows a text for 300 ticks. Nobody calls it */
void wait_box(char *s, int flag)
{
    if (flag) {
        page_draw_kept = page_draw;
        page_from_kept = page_from;
        page_to_kept = page_to;
        page_to = 0xbb80;
        page_draw = page_shown;
        page_from = page_shown;
        page_copy();
    }
    msgbox(s, 0);
    if (flag) {
        ticks = 0;
        ticks2 = 0;
        while (ticks <= 300)
            ;
        page_from = 0xbb80;
        page_draw = page_shown;
        page_to = page_shown;
        page_copy();
        page_from = page_from_kept;
        page_to = page_to_kept;
        page_draw = page_draw_kept;
    }
}

/* 0x1c968: fades the screen out. Nobody calls it */
void pal_out(void)
{
    page_draw = 0;
    palptr = (unsigned char *)pal7d850;
    getpalette();
    fade_out(pal7d850);
    menu_fade = 1;
}

/* 0x1cb44: the player types a name of up to n + 1 letters */
void enter_name(char *name, char *heading, int n)
{
    char prompt[0x28];
    union REGS r;
    struct SREGS s;
    short nx, y, cx, lim, xc, cy, x, i;
    char ch;

    page_to = 0x7d00;
    page_from = page_draw;
    page_copy();
    xc = center_x(strlen(heading) * 11);            /* 0x1cb74-0x1cb8c (both inlined) */
    wtext(xc, 0xa, heading, 0);
    x = 0xa;
    strcpy(prompt, "PLEASE ENTER NAME..");          /* 0x1cbbf, the literal 0x60d8c */
    {
        int v = 0x60;
        y = v;
    }
    {
        int py = y;                                 /* print_at takes an int y: the movsx at 0x1cbc1 */
        MATCH_KEEP(int, py);
        print_at(x, py, prompt, 0);
    }
    page_show();
    if (key_f10_alias) {
        screenshot();
        if (key_f10_alias)
            while (key_f10_alias)
                ;
    }
    if (page_draw == 0)
        page_draw = 0x3e80;
    else
        page_draw = 0;
    fade_in((unsigned char *)main_pal);
    wait_release(0);
    r.x.edx = oldkbd_off;
    r.x.eax = 0x2509;
    s.ds = oldkbd_seg;
    s.es = 0;
    int386x(0x21, &r, &r, &s);
    kbd_off();
    page_from = 0x7d00;
    if (n > 0xb)
        strcpy(name, "                ");           /* 0x1cc81, the literal 0x60da0 */
    else
        strcpy(name, "            ");               /* 0x1cc8d, the literal 0x60db4 */
    cx = x + 0xa0;
    lim = cx + (n + 1) * 8;
    cy = y - 5;
    nx = cx;
    i = 0;                                          /* EDI (0x1ccb8) */
    for (;;) {
        page_to = page_draw;
        page_copy();
        sprptr = gn7eb2c;
        spr_w = 0xf;
        spr_x = cx;
        spr_h = 0xd;
        spr_y = cy;
        spr_draw();
        wtext(xc, 0xa, heading, 0);
        MATCH_KEEP(short, x);
        MATCH_KEEP(short, x);
        print_at(x, y, prompt, 0);
        print_at(nx, y, name, 0);
        page_show();
        if (key_f10_alias) {
            screenshot();
            if (key_f10_alias)
                while (key_f10_alias)
                    ;
        }
        if (page_draw == 0)
            page_draw = 0x3e80;
        else
            page_draw = 0;
        ch = getch();
        if (ch == 0xd || ch == 0x1b)
            break;
        if (ch >= 'a')
            ch -= 0x20;
        if (ch == 8 && i > 0) {
            i--;
            cx -= 8;
            name[i] = ' ';
        }
        if ((ch >= 'A' && ch <= 'Z') || ch == ' ' || (ch >= '0' && ch <= '9')) {
            if (i <= n)
                name[i++] = ch;
            if (cx < lim)
                cx += 8;
        }
    }
    kbd_on();
}

