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
    strcpy(&menu_text[60], " PRO      CLASS ");
    strcpy(&menu_text[120], " CHAMPION CLASS ");
    menu_kind = MENU_CLASS;
    escaped = 0;
    nrows = 4;
    strcpy(&menu_text[180], " TIME TRIAL     ");
    if (!netgame) {
        strcpy(&menu_text[240], " KID MODE       ");
        nrows = 5;
    }
    cup_race_kept = -1;
    v7ecc8 = 1;
    if (!two) {                          /* two players or net voices: TIME TRIAL, no menu */
        if (!two_race) {
            race_class = AMATEUR;
            race_class = menu(nrows, 0, 0, 0);
            if (esc_pressed)
                escaped = 1;
            if (escaped)
                return;
            if (race_class == 5) {           /* KID MODE: what the mode does, then drive as AMATEUR */
                strcpy(&netstats[1][0], " THIS MODE IS FOR YOUNG CHILDREN ");
                strcpy(&netstats[1][60], " WHO MAY EXPERIENCE DIFFICULTY   ");
                strcpy(&netstats[1][120], " CONTROLLING THE CARS.           ");
                strcpy(&netstats[1][180], "                                 ");
                strcpy(&netstats[1][240], " THE CHILD ONLY HAS TO STEER THE ");
                strcpy(&netstats[1][300], " VEHICLE IN THIS MODE AND DOES   ");
                strcpy(&netstats[1][360], " NOT NEED TO ACCELERATE AS THE   ");
                strcpy(&netstats[1][420], " COMPUTER FIXES THE SPEED OF THE ");
                race_class = AMATEUR;
                kid_mode = 1;
                MATCH_CUT(nrows);
                two = 9;
                MATCH_CUT(nrows);
                strcpy(&netstats[1][480], " CAR.                            ");
                showlines(two, 1, 0);
                if (escaped)
                    return;
            }
        } else {
            race_class = AMATEUR;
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
        race_class = TIME_TRIAL;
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
    strcpy(&menu_text[60], " EIGHT LAP RACE ");
    menu_kind = MENU_PLAIN;
    menu_choice = 1;
    strcpy(&menu_text[120], " TEN LAP RACE   ");
    if (!two_race) {
        if (race_class != TIME_TRIAL) {                  /* TIME TRIAL outside two_race: 6 laps, no menu */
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
        if (link_edition == SHAREWARE)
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
    char title[80];
    short ok;
    short stage;
    int savepal;
    int capx;
    short longwait;
    int blink;
    int done;
    short wink;
    short move;
    short box_size;
    short left_x;
    short was_right;
    short boxx;
    short curgx;
    int idle;
    short iconx[8];
    short curgy;
    short pbase;
    short text_y2;
    short boxy;
    int i;
    short car;
    short text_y;
    short slide_up;
    int label_x;
    short cd;
    int wait_n;
    short capy;
    short top_y;
    short slide_dn;
    short text_y3;
    short was_left;
    int sv;
    short carstat[8];
    char control[80];
    char control2[80];
    short flip;
    int j;
    short n8;

    label_x = 46;
    net_calls = 0;
    byte_timeout = 1360;
    noise_timeout = 680;
    strcpy(control, "");
    strcpy(control2, "");
    savepal = page_draw;
    strcpy(title, "CHOOSE VEHICLE");
    pbase = 0;
    if (shoot_out != 0 || two_race != 0) {
        if (cur_player == 1) {
            strcpy(title, "PLAYER TWO");
            pbase = 2;
        } else
            strcpy(title, "PLAYER ONE");
    }
    ctl_label(control, control2);
    capy = center_y(8);
    capx = center_x(strlen(title) * 8);
    left_x = 46;
    top_y = 58;
    myplayer = -1;
    escaped = 0;
    spr_x = 46;
    spr_y = 58;
    for (i = 0; i <= 3; i++) {                  /* the top row's four icons */
        carstat[i] = 0;
        ents[i].id = i;
        ents[i].frame = 0;
        ents[i].y = 58;
        ents[i].shown = 0;
        iconx[i] = ents[i].x = spr_x;
        spr_x += 64;
    }
    spr_x = 46;
    spr_y = 114;
    curgy = 114;
    if (curgy) ;
    for (i = 4; i <= 7; i++) {                  /* the bottom row's four icons */
        carstat[i] = 1;
        ents[i].frame = 0;
        ents[i].x = spr_x;
        ents[i].shown = 0;
        iconx[i] = spr_x;
        ents[i].id = i;
        ents[i].y = 114;
        if (i == 7)
            curgx = spr_x;
        spr_x += 64;
    }
    ents[8].x = 236;
    ents[8].y = 142;
    ents[8].frame = 0;
    ents[8].shown = 0;
    page_draw = PAGE_BACK;
    print_at(capx, capy, title, 0);
    boxy = 142;
    boxx = 236;
    blink = 0;
    print_at(label_x, 175, control, 0);
    print_at(label_x, 188, control2, 0);
    page_draw = savepal;
    page_from = PAGE_BACK;
    voice_play(V_PUF);

blink:
    frame_start = ticks;
    done = 1;
    page_to = page_draw;
    page_copy();
    if (ents[0].frame >= 2) {                   /* nothing is drawn before frame 2 */
        for (i = 0; i < 8; i++) {
            spr_x = ents[i].x;
            spr_y = ents[i].y;
            spr_w = 38;
            spr_h = 28;
            sprptr = faces[ents[i].id].img[0];
            if (carstat[i] != 1)
                sprptr += 0x10a0;               /* the frame-10 variant */
            spr_draw();
        }
        spr_x = ents[8].x;
        spr_y = ents[8].y;
        spr_w = 38;
        spr_h = 28;
        sprptr = aj_pics[pbase];
        spr_draw();
    }
    ents_draw(9);
    frame_wait();
    if (page_draw == PAGE_ONE)
        page_draw = PAGE_TWO;
    else
        page_draw = PAGE_ONE;
    while (since(frame_start) < 8)
        ;
    blink++;
    for (i = 0; i < 9; i++) {                  /* the nine-record walk */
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
    text_y = boxy + 4;

nameframe:
    frame_start = ticks;
    car = car_at(curgx, curgy);
    page_to = page_draw;
    page_copy();
    if (longwait == 0) {
        scalep = scales_text[cd];
        clipy = 0;
        scale_size = scalep;
        wfont_w = *scale_size++;
        wfont_h = *scale_size;
        scalep += 2;
        driver_text(car);                    /* before the row loop, called once per pass */
        {
            short ry = text_y;

            for (j = 1; j <= 2; j++) {
                wtext(left_x - 1, ry, menu_rows[j], 1);
                ry += 12;
            }
        }
        cd--;
        if (cd < 0)
            cd = 0;
    }
    spr_x = ents[8].x;
    spr_w = 38;
    spr_h = 28;
    spr_y = ents[8].y;
    sprptr = aj_pics[pbase];
    spr_draw();
    ents_show(-1, 8, 0, 0, 0);
    frame_wait();
    if (page_draw == PAGE_ONE)
        page_draw = PAGE_TWO;
    else
        page_draw = PAGE_ONE;
    if (longwait != 0) {
        while (since(frame_start) < 60)           /* the first frame waits 60 ticks */
            ;
        longwait = 0;
    } else
        while (since(frame_start) < 16)           /* 16 ticks after that */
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
        was_right = 1;
        text_y2 = boxy + 4;
        was_left = 0;
        goto input;

input:
    if (netgame != 0) {
        input_clear1();
        player_keys = keys_one;
        i = 0;
        ctl_setup(i);
        buttons_poll();
        btn_hop = (last_scan == KEY_F1);          /* F1 on the local keyboard */
        if (btn_hop != 0) {
            if (cur_player == 0 && netgame != HOST)
                btn_hop = 0;
            if (cur_player == 1 && netgame != GUEST)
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
        esc_now = (last_scan == KEY_ESC);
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
            byte_timeout = 44;
            noise_timeout = 544;
        }

        if (cur_player == 1) {
            if (netgame == HOST) {
                ctl_left = keys_in & 1;
                ctl_right = keys_in & 2;
                btn_go = keys_in & 4;
                btn_fire = keys_in & 8;
                btn_brake = keys_in & 0x10;
                btn_hop = keys_in & 0x20;
                esc_now = keys_in & 0x40;
            }
        } else if (netgame == GUEST) {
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
            while (ticks <= 300)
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
    spr_w = 38;
    spr_h = 28;
    spr_y = boxy;
    sprptr = aj_pics[flip + pbase];
    spr_draw();
    driver_text(car);
    {
        short ry = text_y2;

        for (j = 1; j <= 2; j++) {
            wtext(left_x - 1, ry, menu_rows[j], 0);
            ry += 12;
        }
    }
    frame_wait();
    if (page_draw == PAGE_ONE)
        page_draw = PAGE_TWO;
    else
        page_draw = PAGE_ONE;
    if (move == 4) {                            /* a slide back takes 26 ticks */
        while (since(frame_start) < 26)
            ;
        move = 0;
    }
    if (move != 0) {
        while (since(frame_start) < 10)             /* 10 ticks per step of the slide */
            ;
        done = 0;
        for (i = 0; i < 8; i++) {               /* all eight icons */
            if (ents[i].y == top_y) {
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
        if (cur_player == 0 && netgame == HOST)
            ok = 1;
        if (cur_player == 1 && netgame == GUEST)
            ok = 1;
        if (ok == 0) {                          /* the other side reads the help: go quiet */
            page_draw_kept = page_draw;
            page_from_kept = page_from;
            page_to_kept = page_to;
            page_to = PAGE_KEEP;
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
            byte_timeout = 2720;
            net_error = net_key(0, 0, 0);
            if (net_error != 0) {
                screen_keep();
                msgbox("EXCESSIVE ERRORS", 0);
                ticks = 0;
                ticks2 = 0;
                while (ticks <= 300)
                    ;
                screen_back();
                return;
            }
            delay(70);
            esc_now = 0;
input_clear2();
input_clear1();
            page_from = PAGE_KEEP;
            page_draw = page_shown;
            page_to = page_shown;
            page_copy();
            page_from = page_from_kept;
            page_to = page_to_kept;
            page_draw = page_draw_kept;
            byte_timeout = sv;
        } else {
            help_screen(control);                     /* this side reads the help */
            input_clear1();
            esc_now = 0;
            if (net_error != 0) {
                screen_keep();
                msgbox("EXCESSIVE ERRORS", 0);
                ticks = 0;
                ticks2 = 0;
                while (ticks <= 300)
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
            if (no_joy2 == 0)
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
        esc_now = (last_scan == KEY_ESC);
        btn_hop = (last_scan == KEY_F1);
        if (btn_hop != 0) {                    /* F1 shows this player's controls */
            help_screen(control);
            input_clear1();
            esc_now = 0;
        }
        if (car_locked[car] != 0) {                 /* the locked-car nag, not in a net game */
            flip = 0;
            idle = 0;
            if (btn_go != 0) {
                voice_play(V_NO);
                strcpy(msg1_alias, " PLEASE READ ORDERING INFO ");
                strcpy(msg2_alias, " TO FIND OUT HOW TO RACE   ");
                strcpy(msg3_alias, " WITH THIS ANIMAL.         ");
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
        if (was_right != 0)
            move = 1;
        was_left = 1;
        was_right = 0;
        flip = 0;
        idle = 0;
        slide_dn = 0;
        slide_up = 8;                           /* the 8-step slide of the top row */
        if (move != 0)
            goto input;
    }
    if (ctl_right != 0 && slide_up == 0 && slide_dn == 0) {
        if (was_left != 0)
            move = 2;
        was_right = 1;
        was_left = 0;
        flip = 0;
        idle = 0;
        slide_up = 0;
        slide_dn = 8;
        if (move != 0)
            goto input;
    }
    if (slide_up == 8 || slide_dn == 8) {       /* tag the icons for the slide */
        for (i = 0; i < 8; i++) {
            if (ents[i].y == top_y) {
                if (slide_dn != 0) {
                    if (ents[i].x == left_x)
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
                    if (ents[i].x == left_x)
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
                if (ents[i].x == left_x) {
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
                if (ents[i].y == top_y) {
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
    wink = 1;
    for (i = 0; i < 8; i++) {
        if (ents[i].frame == 2)
            ents[i].touched = 2;
        if (ents[i].frame == 6)
            ents[i].touched = 6;
    }
    voice_play(car);                        /* the chosen car's voice */
    stage = 1;
    wait_n = 1;
    box_size = -1;
    text_y3 = boxy + 4;

animframe:
    frame_start = ticks;
    page_to = page_draw;
    page_copy();
    spr_x = boxx;
    spr_w = 38;
    spr_h = 28;
    spr_y = boxy;
    sprptr = aj_pics[wink + pbase];
    spr_draw();
    driver_text(car);
    {
        short ry = text_y3;

        for (j = 1; j <= 2; j++) {
            wtext(left_x - 1, ry, menu_rows[j], 0);
            ry += 12;
        }
    }
    if (stage < 3)
        ents_show(box_size, 8, 0, 0, 0);       /* the box follows the countdown */
    spr_x = curgx;
    spr_y = curgy;
    spr_w = 38;
    spr_h = 28;
    sprptr = faces[ents[car].id].img[ents[car].frame];
    spr_draw();
    frame_wait();
    if (page_draw == PAGE_ONE)
        page_draw = PAGE_TWO;
    else
        page_draw = PAGE_ONE;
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
    switch (stage) {
    case 1:
        wait_n++;
        if (wait_n > 2) {
            box_size = 0;
            stage = 2;
            wait_n = 0;
        }
        break;
    case 2:
        box_size++;
        if (box_size > 9) {
            wait_n = 0;
            box_size = -1;
            stage = 3;
        }
        break;
    case 3:
        wait_n++;
        if (wait_n > 5)
            stage = 4;
        break;
    case 4:                                 /* the car is chosen - the menus behind it */
        escaped = 0;
        ents_init();
        if (shoot_out != 0 && cur_player == 1) {
            strcpy(&menu_text[0], " PLAY FOR 5  HITS ");
            strcpy(&menu_text[60], " PLAY FOR 10 HITS ");
            strcpy(&menu_text[120], " PLAY FOR 15 HITS ");
            escaped = 0;
            menu_kind = MENU_PLAIN;
            strcpy(&menu_text[180], " PLAY FOR 20 HITS ");
            menu_choice = 1;
            hits_target = menu(4, 0, 0, 0);
            hits_target = hits_target * 5;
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
                fade_pal = main_pal;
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
    srand(m);
    for (i = 0; i <= 7; i++)
        grid[i] = -1;
    seat = 1;
    grid[0] = myplayer;
    if (shoot_out != 0 || two_race != 0) {
        grid[1] = player_two;
        seat = 2;
    }
    cd = seat;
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

    n = nplayers;
    MATCH_CUT(n);
    cnt = duck_level + 1;
    if (cnt > 21)
        cnt = 21;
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
    palptr = screen_pal;
    getpalette();
    fade_out(screen_pal);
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

    dos_getdate(&t);
    itoa(t.day, s, 10);
    if (s[1] == 0) {                    /* a one-digit value gets a leading '0' */
        s[2] = 0;
        c = s[0];
        s[0] = '0';
        s[1] = c;
    }
    strcat(s, " ");
    strcat(s, mth[t.month - 1]);
    strcat(s, " ");
    itoa(t.year, num, 10);
    src = num;
    p = s;
    while (1) {
        strcat(p, src);
        if (strlen(s) >= 10)
            return;
        src = " ";
        p = s;
    }
}

/* 0x1cad0: cur_score: record rec of class which, for this cup */
void score_row(int which, int rec)
{
    char *p;

    rec *= 46;
    switch (which) {                    /* the compare chain 2 / <2 / 3 */
    case 1:
        p = scores + (race_cup + cup_offset) * 1104;
        break;
    case 2:
        p = scores + (race_cup + cup_offset) * 1104 + 368;
        break;
    case 3:
        p = scores + (race_cup + cup_offset) * 1104 + 736;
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
    spr_w = 320;
    spr_h = 200;
    ink = 44;
    vals[4] = page_draw;
    border = 38;
    vals[2] = page_shown;
    page_draw = PAGE_KEEP;
    box_draw();
    if (ctl_device != 0) {
        if (pad_one != 0)
            vals[0] = 2;
        else
            vals[0] = 1;
    } else
        vals[0] = 0;
    if (no_joy2 != 0)
        vals[1] = 0;
    else if (pad_two != 0)
        vals[1] = 2;
    else
        vals[1] = 1;
    strcpy(rows[10], "PLAYER ");
    itoa(cur_player + 1, rows[11], 10);
    strcat(rows[10], rows[11]);
    strcat(rows[10], " CONTROLS");
    x = (320 - (int)strlen(rows[10]) * 8) / 2;
    spr_y = 8;
    spr_x = x;
    print_at(x, 8, rows[10], 0);
    strcpy(rows[10], "USE LEFT AND RIGHT CONTROLS TO CHOOSE");
    x = (320 - (int)strlen(rows[10]) * 8) / 2;
    spr_y = 20;
    spr_x = x;
    print_at(x, 20, rows[10], 0);
    strcpy(rows[10], "THEN PRESS FIRE TO SELECT THE CAR");
    spr_y = 30;
    t = (int)strlen(rows[10]) * 8;
    x = (320 - t) / 2;
    spr_x = x;
    print_at(x, spr_y, rows[10], 0);
    spr_x = 16;
    spr_y = 60;
    print_at(16, 60, buf, 0);
    p = ctl_names + vals[3] * 0x54;
    strcpy(rows[1], "STEER LEFT      - ");
    strcpy(rows[2], "STEER RIGHT     - ");
    strcpy(rows[3], "ACCELERATE      - ");
    strcpy(rows[4], "FIRE WEAPONS    - ");
    strcpy(rows[5], "BRAKES          - ");
    strcpy(rows[6], "HAND BRAKE TURN - ");
    spr_y += 16;
    strcat(rows[1], p);
    strcat(rows[2], p + 14);
    strcat(rows[3], p + 28);
    strcat(rows[4], p + 42);
    n = 6;
    if (shoot_out || two_race) {
        p = ctl_names + vals[3] * 84 + 70;
        q = ctl_names + vals[3] * 84 + 56;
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
            strcat(rows[5], p + 56);
            strcat(rows[6], p + 70);
            break;
        case 2:
            strcat(rows[5], "BUTTON3");
            strcat(rows[6], "BUTTON4");
            break;
        }
    }
    for (i = 1; i <= n; i++) {
        q = rows[0];
        spr_x = 16;
        print_at(16, spr_y, q + 80 + (i - 1) * 80, 0);
        spr_y += 10;
    }
    strcpy(rows[10], "PRESS FIRE TO LEAVE HELP");
    spr_y = 186;
    x = (320 - (int)strlen(rows[10]) * 8) / 2;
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
    while (last_scan == KEY_F1)                            /* wait for F1 to come up */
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
            int c = t;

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
        page_to = PAGE_KEEP;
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
        page_from = PAGE_KEEP;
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
    page_draw = PAGE_ONE;
    palptr = (unsigned char *)screen_pal;
    getpalette();
    fade_out(screen_pal);
    menu_fade = 1;
}

/* 0x1cb44: the player types a name of up to n + 1 letters */
void enter_name(char *name, char *heading, int n)
{
    char prompt[40];
    union REGS r;
    struct SREGS s;
    short nx, y, cx, lim, xc, cy, x, i;
    char ch;

    page_to = PAGE_BACK;
    page_from = page_draw;
    page_copy();
    xc = center_x(strlen(heading) * 11);
    wtext(xc, 10, heading, 0);
    x = 10;
    strcpy(prompt, "PLEASE ENTER NAME..");
    {
        int v = 96;
        y = v;
    }
    {
        int py = y;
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
    if (page_draw == PAGE_ONE)
        page_draw = PAGE_TWO;
    else
        page_draw = PAGE_ONE;
    fade_in((unsigned char *)main_pal);
    wait_release(0);
    r.x.edx = oldkbd_off;
    r.x.eax = 0x2509;
    s.ds = oldkbd_seg;
    s.es = 0;
    int386x(0x21, &r, &r, &s);
    kbd_off();
    page_from = PAGE_BACK;
    if (n > 11)
        strcpy(name, "                ");
    else
        strcpy(name, "            ");
    cx = x + 160;
    lim = cx + (n + 1) * 8;
    cy = y - 5;
    nx = cx;
    i = 0;
    for (;;) {
        page_to = page_draw;
        page_copy();
        sprptr = caret_pic;
        spr_w = 15;
        spr_x = cx;
        spr_h = 13;
        spr_y = cy;
        spr_draw();
        wtext(xc, 10, heading, 0);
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
        if (page_draw == PAGE_ONE)
            page_draw = PAGE_TWO;
        else
            page_draw = PAGE_ONE;
        ch = getch();
        if (ch == 0xd || ch == 0x1b)
            break;
        if (ch >= 'a')
            ch -= 32;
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

