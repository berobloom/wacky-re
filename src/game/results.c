/* results.c: after a race */

/* 0x2b270: the points of all drivers; returns where the player stands */
void leaderboard(short *x, short *y, short *who, short *place, short *x2, short *y2, short *who2, short *place2)
{
    char buf[40];
    char name[40];
    int i;
    int row;
    short draw;
    short p;
    int col;

    strcpy(buf, " LEADER BOARD AFTER ");
    strcat(buf, racename);
    strcat(buf, " ");
    { int x_ = (320 - (int)strlen(buf) * 11) / 2; row = 50; wtext((short)x_, 4, buf, 0); }
    strcpy(buf, "POINTS");
    wtext(55, 34, buf, 0);
    wtext(223, 34, buf, 0);
    for (i = 1; (short)i <= nplayers + 1; i++) {
        p = standings[(short)i].player;
        { short v = standings[(short)i].score; itoa(v, buf, 10); }
        if (buf[1] == 0) {
            buf[1] = buf[0];
            buf[2] = 0;
            buf[0] = '0';
        }
        col = (short)i <= 4 ? 2 : 170;
        if ((short)i == 5)
            row = 50;
        { unsigned v_ = col; spr_x = v_; }
        spr_y = row;
        strcpy(name, " ");
        strcat(name, driver_names[p]);
        while (strlen(name) < 8)
            strcat(name, " ");
        print_at(spr_x, spr_y, name, 0);
        spr_x += 8;
        print_at(spr_x, spr_y, buf, 0);
        draw = 1;
        spr_x += 8;
        if (p == myplayer) {
            *x = spr_x;
            MATCH_KEEP(short *, y); *y = spr_y;
            *who = p;
            *place = i;
            draw = 0;
        }
        if (two_race && p == player_two) {
            MATCH_KEEP(short *, x2); *x2 = spr_x;
            *y2 = spr_y;
            MATCH_KEEP(short *, who2); *who2 = p;
            *place2 = (short)i;
            draw = 0;
        }
        if (draw) {
            spr_w = 38;
            sprptr = faces[p].img[0];
            spr_h = 28;
            spr_draw();
        }
        row += 38;
    }
}

/* 0x2b558: a number of two large digits */
void bigdigits(int x, int y, int n)
{
    char buf[12];

    itoa(n, buf, 10);
    if (buf[1] == 0) {
        buf[1] = buf[0];
        buf[2] = 0;
        buf[0] = '0';
    }
    spr_w = 22;
    spr_h = 29;
    spr_x = x;
    spr_y = y;
    sprptr = big_digits[(unsigned char)buf[0]];
    spr_draw();
    sprptr = big_digits[(unsigned char)buf[1]];
    spr_x += 22;
    spr_draw();
    spr_x += 22;
}

/* 0x2b5e8: before (0) and after a duck shoot, with its four best */
void duck_screen(int after)
{
    char buf[80];
    char name[40];
    char num[80];
    int i, j, found, y;
    short x;
    int w;

    pcx_load("ORDER.PCX", 2);
    palptr = screen_pal;
    getpalette();
    fade_out(screen_pal);
    pcx_skip = 0;
    page_draw = PAGE_ONE;
    pcx_src = screen2;
    pcx_blit();
    page_draw = PAGE_ONE;
    if (after) {
        found = 0;
        for (i = 0; i <= 3; i++) {
            if (duck_score >= duckfame[i].score) {
                found = 1;
                break;
            }
        }
        if (found) {
            MUSIC_ONCE(song_win);
            enter_name(name, "DUCK SHOOT HALL OF FAME", 0xf);
            palptr = screen_pal;
            getpalette();
            fade_out(screen_pal);
            pcx_skip = 0;
            page_draw = PAGE_ONE;
            pcx_src = screen2;
            pcx_blit();
            page_draw = PAGE_ONE;
            for (i = 0; i <= 3; i++) {
                if (duck_score >= duckfame[i].score) {
                    if (i != 3) {
                        for (j = 3; j >= i + 1; j--) {
                            duckfame[j].score = duckfame[j - 1].score;
                            strcpy(duckfame[j].name, duckfame[j - 1].name);
                        }
                    }
                    duckfame[i].score = duck_score;
                    strcpy(duckfame[i].name, name);
                    break;
                }
            }
        }
        strcpy(buf, "YOUR DUCK SCORE");
    } else
        strcpy(buf, "THE WACKY DUCK SHOOT");
    wtext((320 - (int)strlen(buf) * 11) / 2, 10, buf, 0);
    if (after)
        bigdigits(138, 60, duck_score);
    else {
        strcpy(buf, "YOU HAVE TWO MINUTES TO");
        w = (320 - (int)strlen(buf) * 8) / 2;
        print_at(w, 30, buf, 0);
        strcpy(buf, "BLAST AS MANY DUCKS AS YOU CAN!");
        w = (320 - (int)strlen(buf) * 8) / 2;
        print_at(w, 40, buf, 0);
    }
    spr_y = 60;
    spr_w = 38;
    spr_h = 28;
    sprptr = faces[digger_face].img[7];
    spr_x = 76;
    spr_draw();
    sprptr = faces[duck_face].img[1];
    spr_x = 205;
    spr_draw();
    strcpy(buf, "THE WACKY DUCK TOP SHOOTERS");
    wtext((320 - (int)strlen(buf) * 11) / 2, 110, buf, 0);
    y = 130;
    for (i = 0; i <= 3; i++) {
        strcpy(buf, duckfame[i].name);
        strcat(buf, " ");
        itoa(duckfame[i].score, num, 10);
        if (num[1] == 0) {
            num[1] = num[0];
            num[2] = 0;
            num[0] = '0';
        }
        strcat(buf, num);
        x = (320 - (int)strlen(buf) * 8) / 2;
        print_at(x, (short)y, buf, 0);
        y += 10;
    }
    if (!after)
        return;                         /* the intro call ends here - no PRESS FIRE, no fade */
    if (cursong != song_menu2)
        music_start(song_menu2, 1);
    strcpy(buf, "PRESS FIRE");
    w = (320 - (int)strlen(buf) * 8) / 2;
    print_at(w, 180, buf, 0);
    page_show();
    if (key_f10) {
        screenshot();
        while (key_f10)
            ;
    }
    fade_in((unsigned char *)fade_pal = main_pal);
    wait_input(0);
    palptr = screen_pal;
    getpalette();
    fade_out(screen_pal);
    escaped = 0;
}

/* 0x2bbd8: who won, after races of two players */
void overall_winner(void)
{
    char buf[80];
    int i, w, t;

    if (cursong != song_menu2)
        music_start(song_menu2, 1);
    net_calls = 0;
    byte_timeout = 1088;
    noise_timeout = 680;
    pcx_load("ORDER.PCX", 0);
    palptr = screen_pal;
    getpalette();
    fade_out(screen_pal);
    pcx_skip = 0;
    page_draw = PAGE_ONE;
    pcx_src = screen0;
    pcx_blit();
    page_draw = PAGE_ONE;
    for (i = 0; i < 2; i++) {
        if (karts[i].wins > hits_target)
            karts[i].wins = hits_target;
    }
    if (karts[0].wins == karts[1].wins)
        w = 255;
    else if (karts[0].wins > karts[1].wins)
        w = myplayer;
    else
        w = player_two;
    if (w == 255)
        strcpy(buf, "YOU HAVE BOTH DRAWN!");
    else {
        strcpy(buf, driver_names[w]);
        strcat(buf, " IS THE OVERALL WINNER!");
    }
    print_at((short)((320 - (int)strlen(buf) * 8) / 2), 54, buf, 0);
    if (w == 255) {
        spr_y = 86;
        spr_w = 38;
        spr_h = 28;
        sprptr = faces[myplayer].img[0];
        spr_x = 120;
        spr_draw();
        sprptr = faces[player_two].img[0];
        spr_x += 40;
        spr_draw();
    } else {
        spr_y = 86;
        spr_w = 38;
        spr_h = 28;
        sprptr = faces[w].img[0];
        spr_x = 141;
        spr_draw();
    }
    strcpy(buf, "PRESS FIRE");
    if (netgame && netgame != HOST)
        strcpy(buf, "WAITING FOR PLAYER ONE TO PRESS FIRE");
    print_at((short)((320 - (int)strlen(buf) * 8) / 2), 180, buf, 0);
    page_show();
    if (key_f10) {
        screenshot();
        while (key_f10)
            ;
    }
    fade_in((unsigned char *)fade_pal = main_pal);
    if (netgame) {
        byte_timeout = 2720;
        noise_timeout = 680;
        ctl_left = 0;
        ctl_right = 0;
        ctl_up = 0;
        ctl_down = 0;
        btn_go = 0;
        btn_fire = 0;
        btn_brake = 0;
        btn_hop = 0;
        if (netgame == HOST)
            wait_input(0);
        chat_out = 0;
        keys_out = 0;
        if (netgame == HOST)
            keys_out = 1;
        net_error = net_key(keys_out, chat_out, 0);
        t = ticks;
        while (ticks - t < 44)
            ;
        if (net_error) {
            screen_keep();
            msgbox("EXCESSIVE ERRORS!", 0);
            ticks = 0;
            ticks2 = 0;
            while (ticks <= 300)
                ;
            screen_back();
        }
    } else
        wait_input(0);
    palptr = screen_pal;
    getpalette();
    fade_out(screen_pal);
}

void scores_screen(void);

/* 0x2bff0: the leader board, and after the last race the rostrum */
void race_results(void)
{
    struct ptgroup grp[10];
    short dfr;
    short x;
    short dt;
    short dx;
    short dy;
    short who;
    short y2;
    char *pp;
    short ft;
    short songdone;
    short who2;
    short r;
    short i4;
    short place;
    short n;
    short y;
    short frame;
    short dstate;
    short phase;
    short j3;
    short k3;
    short place2;
    short k7;
    short x2;
    short mypod;
    struct podium pods[8];
    short npod;
    short tick;
    short mypod2;
    short j1;
    char buf[40];
    short first;
    short j4;
    short j5;
    short j2;
    short k1;
    short i1;
    short k6;
    short k4;
    short k;
    short k5;
    int w;
    if (cursong != song_menu2)
        music_start(song_menu2, 1);
    j3 = nplayers + 1;
    npod = (j3 != 2) + 2;
    for (k1 = 1; k1 <= 8; k1++)
        grp[k1].n = 0;
    for (i1 = 0; i1 <= nplayers; i1++) {
        standings[i1 + 1].score = players[i1].points;
        standings[i1 + 1].player = players[i1].face;
        if (two_race) {
            if (i1 == 0)
                place = i1;
            if (i1 == 1)
                place2 = i1;
        } else if (i1 == 0)
            place = i1;
    }
    swap_n = 2;
    swap_tmp = (struct crec *)standings;
    for (n = 1; n <= nplayers; n++) {
        for (j1 = n; ++j1 <= nplayers + 1;) {
            if (standings[n].score < standings[j1].score) {
                swap_a = (struct crec *)&standings[n];
                swap_b = (struct crec *)&standings[j1];
                rec_swap();
            }
        }
    }
    pcx_load("ORDER.PCX", 0);
    palptr = screen_pal;
    getpalette();
    fade_out(screen_pal);
    page_draw = PAGE_ONE;
    pcx_skip = 0;
    page_draw = PAGE_ONE;
    pcx_src = screen0;
    pcx_blit();
    page_draw = PAGE_ONE;
    leaderboard(&x, &y, &who, &place, &x2, &y2, &who2, &place2);
    page_from = PAGE_ONE;
    page_to = PAGE_BACK;
    page_copy();
    w = 12;
    frame = 0;
    sprptr = faces[who].img[0];
    spr_w = 38;
    spr_x = x;
    spr_h = 28;
    spr_y = y;
    spr_draw();
    if (two_race) {
        sprptr = faces[who2].img[0];
        spr_w = 38;
        spr_x = x2;
        spr_h = 28;
        spr_y = y2;
        spr_draw();
    }
    page_show();
    if (key_f10_alias) {
        screenshot();
        while (key_f10_alias)
            ;
    }
    page_draw = PAGE_TWO;
    fade_in((unsigned char *)fade_pal = main_pal);
    page_from = PAGE_BACK;
    ticks = 0;
    ticks2 = 0;
    w = 12;
    for (;;) {
        ticks = 0;
        page_to = page_draw;
        page_copy();
        spr_x = x;
        spr_y = y;
        spr_w = 38;
        sprptr = faces[who].img[frame];
        spr_h = 28;
        spr_draw();
        if (two_race) {
            spr_x = x2;
            spr_y = y2;
            spr_w = 38;
            sprptr = faces[who2].img[frame];
            spr_h = 28;
            spr_draw();
        }
        player_keys = keys_one;
        ctl_setup(0);
        buttons_poll();
        if (key_select)
            btn_go = 1;
        if (netgame) {
            byte_timeout = 544;
            noise_timeout = 680;
            if (netgame != HOST) {
                ctl_left_v = 0;
                ctl_right_v = 0;
                ctl_up_v = 0;
                ctl_down_v = 0;
                btn_go = 0;
                btn_fire = 0;
                btn_brake = 0;
                btn_hop = 0;
            }
            keys_out = 0;
            chat_out = 0;
            if (netgame == HOST) {
                if (btn_go)
                    keys_out = 1;
                else
                    keys_out = 0;
            }
            net_error = net_key(keys_out, chat_out, 0);
            if (netgame != HOST && keys_in == 1)
                btn_go = 1;
            if (net_error) {
                screen_keep();
                msgbox("EXCESSIVE ERRORS!", 0);
                ticks = 0;
                ticks2 = 0;
                while (ticks <= 300)
                    ;
                screen_back();
                goto done;
            }
        }
        page_show();
        if (key_f10_alias) {
            screenshot();
            while (key_f10_alias)
                ;
        }
        if (page_draw == PAGE_ONE)
            page_draw = PAGE_TWO;
        else
            page_draw = PAGE_ONE;
        while (w >= ticks)
            ;
        if (btn_go)
            break;
        if (++frame > 7)
            frame = 0;
        ticks = 0;
        ticks2 = 0;
    }
    pcx_skip = 0;
    {
        short save;
        pcx_src = screen0;
        save = page_draw;
        page_draw = PAGE_ONE;
        pcx_blit();
        page_from = PAGE_ONE;
        page_to = PAGE_TWO;
        page_draw = save;
    }
    page_copy();
    page_draw = PAGE_ONE;
    page_show();
    if (key_f10_alias) {
        screenshot();
        while (key_f10_alias)
            ;
    }
    if (cup_race != 5)
        goto done;
    r = 1;
    k = 1;
    do {
        first = r;
        n = 0;
        for (j2 = r; j2 <= j3; j2++) {
            if (standings[first].score != standings[j2].score)
                break;
            grp[k].n++;
            grp[k].pl[grp[k].n] = standings[j2].player;
            n++;
        }
        if (n == 0)
            r++;
        else
            r += n;
        k++;
    } while (k <= npod && r <= j3);
    mypod2 = mypod = 0;
    for (dy = 1; dy <= 5; dy++)
        pods[dy].n = 0;
    for (k3 = 1; k3 <= npod; k3++) {
        pods[k3].n = grp[k3].n;
        for (j3 = 1; j3 <= pods[k3].n; j3++) {
            pods[k3].pl[j3] = grp[k3].pl[j3];
            tick = pods[k3].pl[j3];
            if (pods[k3].pl[j3] == myplayer)
                mypod = k3;
            if (tick == player_two)
                mypod2 = k3;
        }
        pods[k3].done = 0;
    }
    pods[4].n = 0;
    pods[5].n = 0;
    if (mypod == 0) {
        pods[4].n = 1;
        pods[4].x = 10;
        pods[4].y = 158;
        pods[4].pl[1] = myplayer;
    }
    if (two_race && mypod2 == 0) {
        pods[5].n = 1;
        pods[5].x = 272;
        pods[5].y = 158;
        pods[5].pl[1] = player_two;
    }
    if (mypod && bonus_race != 2 && race_class == CHAMP && bonus_won && !two_race) {
        strcpy(netstats[1], " YOU HAVE WON THE RIGHT TO ENTER ");
        strcpy(netstats[2], " THE BONUS TRACK! THIS GIVES YOU ");
        strcpy(netstats[3], " THE CHANCE TO GET MORE POINTS!! ");
        showlines(3, 0, 544);
        bonus_race = 1;
        goto done;
    }
    pods[1].x = 142;
    pods[1].y = 150;
    pods[2].x = 85;
    pods[2].y = 146;
    pods[3].x = 197;
    pods[3].y = 143;
    for (k4 = 1; k4 <= npod; k4++) {
        n = (pods[k4].n - 1) * 28;
        MATCH_KEEP(short, n);
        pods[k4].gx = pods[k4].x + 11;
        pods[k4].gy = 0;
        pods[k4].gyend = pods[k4].y - n;
        pods[k4].gyend -= 11;
    }
strcpy(buf, "THE ROSTRUM");
    pods[1].g = 2;
    pods[2].g = 1;
    pods[3].g = 0;
    win_pic = 0;
    x = (320 - (int)strlen(buf) * 8) / 2;
    dx = 0;
    dy = 170;
    print_at(x, 60, buf, 0);
    ticks = 0;
    ticks2 = 0;
    pcx_load("WIN.PCX", 0);
    pp = work_pal;
    datfind("WIN.PCX");
    seekdat(telldat() + datsize() - 768);
    readdat(pp, 768);
    pal_6bit_x(pp);
    while (ticks < 400)
        ;
    palptr = screen_pal;
    getpalette();
    fade_out(screen_pal);
    pcx_skip = 0;
    {
        short save;
        pcx_src = screen0;
        save = page_draw;
        page_draw = PAGE_ONE;
        pcx_blit();
        page_from = PAGE_ONE;
        page_to = PAGE_BACK;
        page_draw = save;
    }
    page_copy();
    fade_in((unsigned char *)work_pal);
    music88bcc = 0;
    if (npod) ;
    MUSIC_ONCE(song_win);
    page_draw = PAGE_TWO;
    phase = 1;
    page_from = PAGE_BACK;
    ticks = 0;
    ticks2 = 0;
    frame = 0;
    tick = 0;
    dstate = 0;
    cup_first = (race_cup - 1) * 2;
    dt = 0;
    ft = 0;
    songdone = 0;
    if (!musicon)
        songdone = 1;
    voice_play(V_PUF);
    for (;;) {
    frame_began = ticks;
page_to = page_draw;
        page_copy();
        if (musicon && !songdone && !MUSIC_SongPlaying()) {
            songdone = 1;
            music_start(menusong, 1);
        }
        switch (phase) {
        case 1:
            spr_w = 38;
            spr_h = 28;
            sprptr = puff_pics[frame];
            for (j5 = 1; j5 <= 5; j5++) {
                spr_y = pods[j5].y;
                spr_x = pods[j5].x;
                for (j4 = 1; j4 <= pods[j5].n; j4++) {
                    spr_draw();
                    spr_y -= 28;
                }
            }
            if (tick > 2) {
                frame++;
                tick = 0;
            }
            if (frame == 4) {
                ft = 0;
                frame = 5;
                phase = 2;
                tick = 0;
            }
            break;
        case 2:
            if (tick >= 32 && dstate == 0) {
                dstate = 1;
                dfr = 0;
                tick = 0;
                dt = 0;
            }
            spr_w = 38;
            spr_h = 28;
            for (k6 = 1; k6 <= 5; k6++) {
                spr_x = pods[k6].x;
                spr_y = pods[k6].y;
                for (j5 = 1; j5 <= pods[k6].n; j5++) {
                    if (!two_race && pods[k6].pl[j5] == myplayer)
                        sprptr = (char *)*(curkart->pic = &lose_anim[frame]);
                    else if (k6 == 4 || k6 == 5) {
                        if (k6 == 4)
                            curkart->pic = &win_anim[win_pic][0];
                        else
                            curkart->pic = &win_anim[win_pic][1];
                        sprptr = (char *)*curkart->pic;
                    } else
                        sprptr = faces[pods[k6].pl[j5]].img[0];
                    spr_draw();
                    spr_y -= 28;
                }
            }
            if (ft > 2) {
                ft = 0;
                frame++;
            }
            win_pic++;
            if (frame == lose_pics)
                frame = 5;
            if (win_pic == 8)
                win_pic = 0;
            if (dstate) {
                sprptr = cup_pics[dfr + cup_first];
                spr_w = 28;
                spr_x = dx;
                spr_h = 23;
                spr_y = dy;
                spr_draw();
                if (dt > 1) {
                    dt = 0;
                    dfr++;
                }
                if (dfr == 2)
                    dfr = 0;
                if (dstate == 1) {
                    dx += 16;
                    if (dx >= pods[1].x + 6) {
                        dstate = 2;
                        tick = 0;
                        dx = pods[1].x + 6;
                    }
                }
            }
            break;
        }
        if (phase > 1) {
            for (k7 = 1; k7 <= npod; k7++) {
                sprptr = flag_pics[pods[k7].g];
                spr_w = 15;
                spr_x = pods[k7].gx;
                spr_h = 13;
                spr_y = pods[k7].gy;
                spr_draw();
                pods[k7].gy += 14;
                if (pods[k7].gy >= pods[k7].gyend) {
                    pods[k7].gy = pods[k7].gyend;
                    if (!pods[k7].done)
                        voice_play(V_DROP);
                    pods[k7].done = 1;
                }
            }
        }
        player_keys = keys_one;
        ctl_setup(0);
        buttons_poll();
        if (key_select)
            btn_go = 1;
        if (netgame) {
            byte_timeout = 544;
            noise_timeout = 680;
            if (netgame != HOST) {
                ctl_left_v = 0;
                ctl_right_v = 0;
                ctl_up_v = 0;
                ctl_down_v = 0;
                btn_go = 0;
                btn_fire = 0;
                btn_brake = 0;
                btn_hop = 0;
            }
            keys_out = 0;
            chat_out = 0;
            if (netgame == HOST) {
                if (btn_go)
                    keys_out = 1;
                else
                    keys_out = 0;
            }
            net_error = net_key(keys_out, chat_out, 0);
            if (netgame != HOST && keys_in == 1)
                btn_go = 1;
            if (net_error) {
                screen_keep();
                msgbox("EXCESSIVE ERRORS!", 0);
                ticks = 0;
                ticks2 = 0;
                while (ticks <= 300)
                    ;
                screen_back();
                for (frame = 0; frame <= 767; frame++)
                    next_pal[frame] = work_pal[frame];
                goto done;
            }
        }
        page_show();
        if (key_f10_alias) {
            screenshot();
            while (key_f10_alias)
                ;
        }
        while (frame_began + 6 > ticks)
            ;
        dt++;
        ft++;
        tick++;
        if (page_draw == PAGE_ONE)
            page_draw = PAGE_TWO;
        else
            page_draw = PAGE_ONE;
        if (!btn_go)
            continue;
        if (btn_go && mypod != 1)
            break;
        if (btn_go && two_race)
            break;
        if (mypod == 1) {
            scores_screen();
            break;
        }
    }
    for (i4 = 0; i4 <= 767; i4++)
        next_pal[i4] = work_pal[i4];
done:
    page_draw = PAGE_TWO;
}

/* 0x2d264: the text for the place in the race */
void result_msg(void)
{
    msg_shown = 1;
    if (race_class == TIME_TRIAL)
        strcpy(msg_text, "TIMES HAVE BEEN RECORDED");
    else {
        switch (players[cur_player].place) {
        case 1:
            if (race_class == TIME_TRIAL) {
                if (cup_race != 5)
                    strcpy(msg_text, "YOU ARE TOO GOOD! TRY A REAL RACE!");
            } else
                strcpy(msg_text, praise1[cup_race - 1]);
            break;
        case 2:
            if (race_class == TIME_TRIAL) {
                if (cup_race != 5)
                    strcpy(msg_text, "YOU ARE GOOD! TRY A REAL RACE!");
            } else
                strcpy(msg_text, praise2[cup_race - 1]);
            break;
        case 3:
            if (race_class == TIME_TRIAL) {
                if (cup_race != 5)
                    strcpy(msg_text, "YOU ARE GOOD! TRY A REAL RACE!");
            } else
                strcpy(msg_text, praise3[cup_race - 1]);
            break;
        }
    }
    msg_x = (320 - (int)strlen(msg_text) * 8) / 2;
}

