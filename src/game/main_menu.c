/* main_menu.c: the main menu, the volumes and the credits */

/* 0x1e6dc: plays a sound again and again in the volume menu */
void sound_test(void)
{
    int play = 0;

    if (test_first != 0) {
        if (ticks2 >= 19)
            test_first = play;
        return;
    }
    if (test_sound != -1) {
        if (!FX_SoundActive(test_sound)) {
            test_first = 1;
            test_sound = -1;
            ticks2 = play;
        }
    } else
        play = 1;
    if (play)
        test_sound = FX_PlayVOC(test_data, 0, fxvol, fxvol, fxvol, 1, 0);
}

/* 0x1e760: the volumes of the music, the sounds and the engines */
void volume_menu(void)
{
    int n;
    int textx;                        /* x after the label text */
    char rows[4][0x28];               /* rows[1..3] */
    int i;
    int barx;
    int ys[4];                        /* each row's y */
    int sel;
    int kind[4];                      /* 1 music, 2 sound fx, 3 engine */
    int k;
    int vol;
    int blink;
    int changed;
    char buf[0x50];                   /* the centred help lines */

    if (!musicready && !sfxsoft) {
        screen_keep();
        msgbox("BOTH SOUND DEVICES SET TO NONE!", 0);
        ticks = 0;
        ticks2 = 0;
        while (ticks <= 300)
            ;
        screen_back();
        return;
    }
    duck_shoot = 0;
    v7ec90 = 0;
    shoot_out = 0;
    two_race = 0;
    blink = 0;
    menu_fade = 0;
    escaped = 0;
    pcx_skip = 0;
    {
        short fs;
        pcx_src = screen0;
        fs = page_draw;
        pcx_blit();
        page_draw = fs;
    }
    n = 0;
    if (musicready) {
        n = 1;
        strcpy(rows[n], "MUSIC     -");
        kind[n] = 1;
    }
    if (sfxsoft) {
        n++;
        strcpy(rows[n], "SOUND FX  -");
        kind[n] = 2;
        n++;
        strcpy(rows[n], "ENGINE FX -");
        kind[n] = 3;
    }
    strcpy(buf, "UP AND DOWN TO SELECT");
    spr_y = 176;
    {
        int x = (320 - (int)strlen(buf) * 8) / 2;
        spr_x = x;
    }
    print_at(spr_x, spr_y, buf, 0);
    strcpy(buf, "LEFT AND RIGHT TO ADJUST. ESC TO QUIT");
    spr_y += 10;
    spr_x = (320 - (int)strlen(buf) * 8) / 2;
    print_at(spr_x, spr_y, buf, 0);
    strcpy(buf, "SOUND VOLUMES");
    spr_y = 70;
    spr_x = (320 - (int)strlen(buf) * 8) / 2;
    print_at(spr_x, spr_y, buf, 0);
    spr_y += 20;
    for (i = 1; i <= n; i++) {
        ys[i] = spr_y;
        spr_x = 10;
        textx = spr_x + strlen(rows[i]) * 8;
        print_at(spr_x, spr_y, rows[i], 0);
        spr_y += 20;
    }
    page_to = PAGE_KEEP;
    page_from = page_draw;
    page_copy();
    sel = 1;
    ticks2 = 0;
    test_sound = -1;
    test_first = 0;
    page_from = page_to;
    if (sfxsoft) {
        sound_test();
        karts[0].engine_sound = -1;
        karts[1].engine_sound = -1;
        engine_start();
    }
    for (;;) {
        frame_began = ticks;
        page_to = page_draw;
        page_copy();
        for (i = 1; i <= n; i++) {
            k = kind[i];
            spr_x = textx;
            spr_y = ys[i] + 2;
            if (k == 1)
                vol = musicvol;
            else if (k == 2)
                vol = fxvol;
            else
                vol = enginevol;
            { int v5 = vol / 5; vol = v5; }
            if (vol < 0)
                vol = 1;
            if (vol > 51)
                vol = 51;
            spr_w = vol * 4;
            spr_h = 5;
            ink = 44;
            border = 38;
            box_draw();                 /* the bar */
            if (i == sel)
                { int q = spr_x; barx = q + (spr_w - 2); }
        }
        spr_x = barx;

        spr_y = ys[sel] - 8;
        if (blink) {
            blink = 0;
            spr_x = barx - 2;
            spr_y += 2;
        } else
            blink = 1;
        spr_w = 12;
        spr_h = 13;
        sprptr = arrow_pic;
        spr_draw();
        page_show();
        if (key_f10) {
            screenshot();
            while (key_f10)
                ;
        }
        if (page_draw == PAGE_ONE)
            page_draw = PAGE_TWO;
        else
            page_draw = PAGE_ONE;
        for (;;) {
            int t0;
            if (sfxsoft)
                sound_test();
            t0 = frame_began; if (ticks - t0 >= 14) break;
        }

        ticks2++;
        if (last_scan == KEY_ESC)
            break;
        { unsigned v_ = keys_one; player_keys = v_; }
        ctl_setup(0);
        buttons_poll();
        changed = 0;
        {
            int kd = kind[sel];
            MATCH_KEEP(int, kd);
            MATCH_KEEP(int, kd);
            switch (kd) {
            case 1: vol = musicvol; break;
            case 2: vol = fxvol; break;
            case 3: vol = enginevol; break;
            }
        }
        if (ctl_left || left_key_down) {     /* left */
            vol -= 5;
            blink = 0;
            if (vol < 5)
                vol = 5;
            changed = 1;
        }
        if (ctl_right || right_key_down) {     /* right */
            blink = 0;
            vol += 5;
            changed = 1;
            if (vol > 255)
                vol = 255;
        }
        MATCH_KEEP(int, changed);
        if (changed) {
            switch (kind[sel]) {
            case 1:
                musicvol = vol;
                MUSIC_SetVolume(vol);
                break;
            case 2:
                fxvol = vol;
                FX_SetVolume(vol);
                sfxvol = fxvol;
                if (soundon) {
                    FX_StopSound(karts[0].engine_sound);
                    karts[0].engine_sound = -1;
                }
                engine_start();
                break;
            case 3:
                enginevol = vol;
                if (soundon) {
                    FX_StopSound(karts[0].engine_sound);
                    karts[0].engine_sound = -1;
                }
                engine_start();
                break;
            }
        }
        if (ctl_up || key_up) {   /* up */
            blink = 0;
            if (sel > 1)
                sel--;
        }
        if (ctl_down || key_down) {   /* down */
            blink = 0;
            if (sel < n)
                sel++;
        }
    }
    while (last_scan == KEY_ESC)
        ;
    if (sfxsoft)
        FX_StopAllSounds();
    save_config(1);
    menu_fade = 0;
    escaped = 0;
}

/* 0x1eee4: draws n lines of the credits, from line first */
void credits_page(int n, int first)
{
    int k, w;
    int x;                            /* kept for print_at's cwde */

    spr_y = 76;
    for (k = 1; k <= n; k++) {
        w = strlen(credits[first - 1]) * 8;
        x = (320 - w) / 2;
        spr_x = x;
        cboxes[k].x = x;
        cboxes[k].x2 = w - 1 + x;
        cboxes[k].y = spr_y;
        print_at(spr_x, spr_y, credits[first - 1], 0);
        if (strlen(credits[first - 1]) == 0)
            cboxes[k].x2 = 0;
        first++;
        spr_y += 10;
    }
}

/* 0x1efb0: the credits, with an animal that walks over the lines */
void credits_screen(void)
{
    int save;
    int first, page, dir, y;
    int k, x, face, frame;

    first = 1;
    save = page_draw;
    pcx_load("CHECK.PCX", 2);
    pcx_skip = 0;
    page_draw = PAGE_BACK;
    pcx_src = screen2;
    pcx_blit();
    page_draw = PAGE_KEEP;
    page_from = PAGE_BACK;
    page_to = PAGE_KEEP;
    page_copy();
    face = 0;
    {
        int k_first = first;

        first = k_first;
    }
    credits_page(12, first);
    page = 1;
    page_draw = save;
    for (;;) {
        k = 1;
        x = cboxes[1].x;              /* .x, not .x2 */
        frame = 0;
        dir = 1;
        for (;;) {
            y = cboxes[k].y - 10;
            ticks = 0;
            save = page_draw;
            page_draw = PAGE_KEEP;
            if (dir != 0)
                spr_x = x;
            else
                spr_x = x + 38;
            spr_w = 8;
            spr_y = cboxes[k].y;
            spr_h = 8;
            sprptr = back_pic;
            spr_grab();
            page_draw = PAGE_BACK;
            spr_draw_opaque();
            page_draw = save;
            page_to = save;
            page_from = PAGE_BACK;
            page_copy();
            {
                int top = y;

                spr_y = top;
            }
            spr_w = 38;
            spr_h = 28;
            sprptr = faces[face].img[frame];
            spr_x = x;
            spr_draw();
            page_show();
            if (key_f10) {
                screenshot();
                while (key_f10)
                    ;
            }
            if (page_draw == PAGE_ONE)
                page_draw = PAGE_TWO;
            else
                page_draw = PAGE_ONE;
            while (ticks <= 4)
                ;
            if (last_scan == KEY_ESC)
                return;
            if (++frame > 7)
                frame = 0;
            if (dir != 0) {
                x += 8;
                if (x <= cboxes[k].x2)
                    continue;
                k += 1;
                if (k > 12)
                    break;
                if (cboxes[k].x2 == 0)
                    k++;
                if (k >= 12 && cboxes[k].x2 == 0)
                    break;
                dir = 0;
                x = cboxes[k].x2 - 38;
                if (++face > 7)
                    face = 0;
            } else {
                x -= 8;
                if (x > cboxes[k].x - 46)
                    continue;
                k++;
                if (k > 12)
                    break;
                if (cboxes[k].x2 == 0)
                    k++;
                if (k >= 12 && cboxes[k].x2 == 0)
                    break;
                dir = 1;
                x = cboxes[k].x;
                if (++face > 7)
                    face = 0;
            }
        }
        ticks2 = 0;
        if (dir != 0)
            x += 16;
        else
            x -= 16;
        for (;;) {
            ticks = 0;
            page_from = PAGE_KEEP;
            page_to = page_draw;
            page_copy();
            spr_y = y;
            {
                int k_y = y;

                y = k_y;
            }
            sprptr = faces[face].img[frame];
            spr_w = 38;
            spr_x = x;
            spr_h = 28;
            spr_draw();
            page_show();
            if (key_f10) {
                screenshot();
                while (key_f10)
                    ;
            }
            while (ticks <= 12)
                ;
            ticks2++;
            if (page_draw == PAGE_ONE)
                page_draw = PAGE_TWO;
            else
                page_draw = PAGE_ONE;
            if (ticks2 > 136)
                break;
            btn_go = 0;
            btn_fire = 0;
            btn_brake = 0;
            player_keys = keys_one;
            btn_hop = 0;
            buttons_poll();
            if (key_select || btn_go || btn_fire || btn_brake || btn_hop)
                break;
            if (last_scan == KEY_ESC)
                return;
            if (++frame > 7)
                frame = 0;
        }
        pcx_skip = 0;
        first += 12;
        save = page_draw;
        page_draw = PAGE_BACK;
        pcx_src = screen2;
        pcx_blit();
        page_draw = PAGE_KEEP;
        page_from = PAGE_BACK;
        page_to = PAGE_KEEP;
        page_copy();
        page++;
        credits_page(12, first);
        page_draw = save;
        if (page > 5)
            return;
    }
}

/* 0x1f43c: what to play over a link, and with how much detail */
void link_menu(void)
{
    short sel;

    do {
        strcpy(&menu_text[0], " RACE HEAD TO HEAD  ");
        escaped = 0;
        strcpy(&menu_text[60], " RACE WITH ALL CARS ");
        menu_kind = MENU_LINK;
        byte_timeout = 408;
        noise_timeout = 408;
        strcpy(&menu_text[120], " SHOOT OUT GAME     ");
        strcpy(&menu_text[180], " TERMINATE LINK     ");
        menu_choice = 1;
        menu_choice = menu(4, menu_fade, 0, 0);
        if (menu_fade)
            menu_fade = 0;
        if (net_error)
            return;
        if (menu_choice == 4) {
            link_game = 4;
            return;
        }
        if (menu_choice == 1) {
            link_race = 1;
            link_game = 2;
        }
        if (menu_choice == 2) {
            link_race = 2;
            link_game = 2;
        }
        if (menu_choice == 3)
            link_game = 3;
        link_split = 1;
        strcpy(&menu_text[0], " SPLIT SCREEN MODE ");
        menu_kind = MENU_PLAIN;
        strcpy(&menu_text[60], " FULL SCREEN MODE  ");
        menu_choice = 1;
        sel = menu(2, 0, 0, 0);
        link_split = sel;
        if (net_error)
            return;
    } while (esc_pressed != 0);
    if (sel == 2)
        link_split = 0;
    if (link_split != 0)
        link_detail = detail_split;
    else
        link_detail = detail_full;
    net_error = net_key((unsigned char)link_detail, 0, 0);
    {
        int start = ticks;
        while (ticks - start < 70)
            ;
    }
    if (net_error)
        return;
    if (keys_in > link_detail)                          /* the other side's level */
        link_detail = keys_in;
    switch (link_detail) {
    case 1:
        screen_keep();
        msgbox("HIGH DETAIL SELECTED", 0);
        ticks = 0;
        ticks2 = 0;
        while (ticks <= 300)
            ;
        screen_back();
        break;
    case 2:
        screen_keep();
        msgbox("MEDIUM DETAIL SELECTED", 0);
        ticks = 0;
        ticks2 = 0;
        while (ticks <= 300)
            ;
        screen_back();
        break;
    case 3:
        screen_keep();
        msgbox("LOW DETAIL SELECTED", 0);
        ticks = 0;
        ticks2 = 0;
        while (ticks <= 300)
            ;
        screen_back();
        break;
    }
    karts[0].powers = 0;
    karts[1].powers = 0;
    byte_timeout = 1088;
    noise_timeout = 680;
}

/* 0x1f760: the rows of the main menu */
void main_menu_names(void)
{
    strcpy(&menu_text[0], " SINGLE PLAYER RACING ");
    strcpy(&menu_text[60], " TWO PLAYER RACE      ");
    strcpy(&menu_text[120], " TWO PLAYER SHOOT OUT ");
    strcpy(&menu_text[180], " WACKY DUCK SHOOT     ");
    strcpy(&menu_text[240], " COMM#BAT~ PLAY       ");
    strcpy(&menu_text[300], " GAME OPTIONS         ");
    strcpy(&menu_text[360], " WACKY WHEELS INFO    ");
    strcpy(&menu_text[420], " ORDERING INFO        ");
    menu_kind = MENU_MAIN;                       /* inside the last copy's unit */
    strcpy(&menu_text[480], " LEAVE GAME           ");
}

void fade_out_screen_call(void);
#pragma aux fade_out_screen_call "fade_out_screen_"
void digger_load(void);
void faces_reset(void);
void duckfame_write(void);
short net_sync(void);

#define FADE(v) { pcx_src = screen0; v = page_draw; page_draw = PAGE_BACK; pcx_blit(); page_draw = v; }
#define WAIT300() { ticks = 0; ticks2 = 0; while (ticks <= 300) ; }
#define PALSAVE() { page_draw_kept = page_draw; page_from_kept = page_from; page_to_kept = page_to; page_to = PAGE_KEEP; page_draw = page_shown; page_from = page_shown; page_copy(); }
#define PALREST() { page_from = PAGE_KEEP; page_draw = page_shown; page_to = page_shown; page_copy(); page_from = page_from_kept; page_to = page_to_kept; page_draw = page_draw_kept; }

/* 0x1f858: the main menu: chooses a game and plays it, until LEAVE GAME */
void main_menu(void)
{
    short i;
    short s6;
    short d1;
    short k;
    short m;
    short d2;
    short s7;
    short d3;
    short d4;
    short d5;
    int sel;
    short d6;
    int t;
    int a;
    short j;

    menu_fade = 0;
    link_game = 0;
    for (;;) {
        kid_mode = 0;
        demo_player = 0;
        idle_frames = 0;
        demo_state = 0;
        cup_offset = 0;
        anidope = 0;
        map_mode = optmap;
        resume_game = 0;
        if (cursong != menusong)
            music_start(menusong, 1);
        ticks = 0;
        ticks2 = 0;
        escaped = 0;
        duck_shoot = 0;
        v7ec90 = 0;
        shoot_out = 0;
        two_race = 0;
        m = 9;
        ents_init();
        cup_race = 1;
        main_menu_names();
        menu_kind = MENU_MAIN;
        if (after_intro == 0) {
            if (netgame) {
                for (;;) {
                    if (net_error != 0 || link_game == 4) {
                        main_menu_names();
                        sel = menu(m, menu_fade, 2, 0);
                        idle_frames = 0;
                        net_error = 0;
                        break;
                    }
                    link_menu();
                    idle_frames = 0;
                    if (menu_fade)
                        menu_fade = 0;
                    if (net_error == 0 && link_game != 4) {
                        sel = link_game;
                        break;
                    }
                }
            } else {
                main_menu_names();
                if (k) ;
                sel = menu(m, menu_fade, 0, 0);
                if (idle_frames >= 500) {
                    demo_mode(3);
                    continue;
                }
            }
            if (menu_fade)
                menu_fade = 0;
        } else {
            after_intro = 0;
            if (k) ;
            palptr = screen_pal;
            getpalette();
            fade_out(screen_pal);
            MATCH_KEEP(short, m); MATCH_KEEP(short, m);
            sel = menu(m, 1, 0, 0);
            if (idle_frames >= 500) {
                demo_mode(3);
                continue;
            }
        }
        two_race = 0;
        main_choice = sel;
        if (netgame == 0)
            link_race = 1;
        if (sel == 2) {
            sel = 1;
            two_race = link_race;
        }
        switch (sel) {
        case 1:
            link_game = 0;
            song_turn = 0;
            shoot_out = 0;
            duck_shoot = 0;
            v7ec90 = 0;
            from_cup_menu = 0;
            race_cup = 1;
            cup_race = 1;
            escaped = 0;
            pcx_skip = 0;
            FADE(d1);
            resume_game = 0;
            if (netgame == 0) {
                if (two_race) {
                    if (saved_games[1].on)
                        resume_game = 2;
                } else if (saved_games[0].on)
                    resume_game = 1;
            }
            if (resume_game) {
                cup_offset = 0;
                menu_choice = 1;
                strcpy(&menu_text[0], " RESTORE SAVED GAME ");
                escaped = 0;
                strcpy(&menu_text[60], " START NEW GAME     ");
                menu_kind = MENU_PLAIN;
                menu_choice = menu(2, 0, 0, 0);
                pcx_skip = 0;
                FADE(d2);
                if (menu_choice == 2) {
                    saved_games[resume_game - 1].on = 0;
                    resume_game = 0;
                }
            }
            cur_player = 0;
            if (resume_game == 0) {
                if (two_race == 1 && netgame == 0) {
                    menu_choice = 1;
                    strcpy(&menu_text[0], " RACE HEAD TO HEAD  ");
                    escaped = 0;
                    strcpy(&menu_text[60], " RACE WITH ALL CARS ");
                    menu_kind = MENU_PLAIN;
                    menu_choice = menu(2, 0, 0, 0);
                    pcx_skip = 0;
                    FADE(d3);
                    if (esc_pressed)
                        escaped = 1;
                    if (escaped)
                        continue;
                    two_race = menu_choice;
                }
                cars_lock();
                cars_menu();
            } else {
                from_cup_menu = 0;
                escaped = 0;
                if (two_race) {
                    escaped = 1;
                    two_race = saved_two;
                }
                if (escaped == 0) {
                    engine = saved1_engine;
                    cup_offset = saved1_cups;
                } else {
                    engine = saved2_engine;
                    cup_offset = saved2_cups;
                }
                myplayer = saved_games[escaped].myplayer;
                player_two = saved_games[escaped].other;
                nlaps = saved_games[escaped].laps;
                race_class = saved_games[escaped].cls;
                race_cup = saved_games[escaped].cup;
                cup_race = saved_games[escaped].track;
                for (i = 0; i <= 7; i++) {
                    players[i].points = saved_games[escaped].points[i];
                    grid[i] = saved_games[escaped].seats[i];
                }
                karts[0].ammo = saved_games[escaped].ammo0;
                karts[0].weapon = saved_games[escaped].weapon0;
                karts[0].wins = saved_games[escaped].wins0;
                karts[1].ammo = saved_games[escaped].ammo1;
                karts[1].weapon = saved_games[escaped].weapon1;
                karts[1].wins = saved_games[escaped].wins1;
                escaped = 0;
                engines_menu(FOR_SAVED);
            }
            if (two_race) {
                detail_kept = detail_lvl;
                if (escaped == 0 && resume_game == 0) {
                    pcx_skip = 0;
                    car_taken = myplayer;
                    FADE(d4);
                    cur_player = 1;
                    cars_menu();
                    player_two = myplayer;
                    myplayer = car_taken;
                }
            }
            if (escaped) {
                pcx_load("CHECK.PCX", 0);
                if (from_cup_menu) {
                    palptr = next_pal;
                    page_draw = PAGE_ONE;
                    fade_out_screen_call();
                    menu_fade = 1;
                }
            } else {
                if (two_race) {
                    if (netgame)
                        detail_lvl = link_detail;
                    else
                        detail_lvl = detail_split;
                }
                if (resume_game == 0)
                    grid_shuffle();
                for (;;) {
                    fade_pal = main_pal;
                again:
                    race_next = 0;
                    race_load();
                    if (escaped == 0) {
                        resume_game = 0;
                        countplays = 1;
                        race_run();
                        countplays = 0;
                        voices_reset();
                    }
                    if (race_next != 3 || race_class == TIME_TRIAL) {
                        escaped = 0;
                        if (resume_game == 0)
                            cup_menu();
                        else {
                            escaped = 1;
                            resume_game = 0;
                        }
                        if (escaped == 0)
                            continue;
                        pcx_load("CHECK.PCX", 0);
                        palptr = next_pal;
                        page_draw = PAGE_ONE;
                        fade_out_screen_call();
                        menu_fade = 1;
            if (k) ;
                        break;
                    }
                    cup_race++;
                    goto again;
                }
            }
            if (two_race)
                detail_lvl = detail_kept;
            if (anidope)
                ani_giggles();
            break;
        case 3:
            race_engine = ENGINE_SLOW;
            link_game = 0;
            engine_kept = engine;
            engine = ENGINE_SLOW;
            if (k) ;
            song_turn = 1;
            zone_choice = 6;
            from_cup_menu = 0;
            escaped = 0;
            pcx_skip = 0;
            FADE(d5);
            karts[0].wins = 0;
            karts[1].wins = 0;
            shoot_out = 1;
            detail_kept = detail_lvl;
            if (netgame)
                detail_lvl = link_detail;
            else
                detail_lvl = detail_split;
            if (escaped == 0) {
                pcx_skip = 0;
                FADE(d2);
                cur_player = 0;
                cars_lock();
                cars_menu();
                if (escaped == 0) {
                    pcx_skip = 0;
                    car_taken = myplayer;
                    FADE(d6);
                    cur_player = 1;
                    cars_menu();
                    player_two = myplayer;
                    myplayer = car_taken;
                }
            }
            if (escaped == 0) {
                for (;;) {
                    escaped = 0;
                    zone_menu();
                    if (escaped)
                        break;
                    zone = zone_choice - 6;
                    cup_race = zone_choice;
                    fade_pal = main_pal;
                    race_load();
                    if (escaped == 0) {
                        grid_shuffle();
                        song_turn = 1;
                        music88bcc = 0;
                        countplays = 1;
                        race_run();
                        countplays = 0;
                        voices_reset();
                    }
                }
                pcx_load("CHECK.PCX", 0);
                palptr = screen_pal;
                getpalette();
                fade_out(screen_pal);
                page_draw = PAGE_ONE;
                menu_fade = 1;
            }
            race_cup = 1;
            detail_lvl = detail_kept;
            cup_race = 1;
            engine = engine_kept;
            shoot_out = 0;
            race_engine = engine_kept;
            break;
        case 4:
            shoot_out = 0;
            two_race = 0;
            race_engine = ENGINE_SLOW;
            link_game = 0;
            detail_lvl = detail_full;
            engine_kept = engine;
            engine = ENGINE_SLOW;
            if (k) ;
            song_turn = 1;
            zone_choice = 6;
            from_cup_menu = 0;
            escaped = 0;
            pcx_skip = 0;
            FADE(d6);
            karts[0].wins = 0;
            karts[1].wins = 0;
            duck_shoot = 1;
            v7ec90 = 1;
            if (escaped == 0) {
                pcx_skip = 0;
                FADE(d4);
                cur_player = 0;
                cars_lock();
                cars_menu();
            }
            if (escaped == 0) {
                digger_load();
                for (;;) {
                    escaped = 0;
                    zone_menu();
                    if (escaped)
                        break;
                    zone = zone_choice - 6;
                    cup_race = zone_choice;
                    fade_pal = main_pal;
                    race_load();
                    if (escaped == 0) {
                        song_turn = 1;
                        music88bcc = 0;
                        countplays = 1;
                        race_run();
                        countplays = 0;
                        voices_reset();
                    }
                }
                pcx_load("CHECK.PCX", 0);
                palptr = screen_pal;
                getpalette();
                fade_out(screen_pal);
                datfind("CARS.SP");
                { char *p = faces_mem; fread(p, 0x18f00, 1, datfile); }
                faces_reset();
                page_draw = PAGE_ONE;
                menu_fade = 1;
            }
            race_cup = 1;
            cup_race = 1;
            duckfame_write();
            duck_shoot = 0;
            engine = engine_kept;
            v7ec90 = 0;
            race_engine = engine_kept;
            break;
        case 5:
            musicpaused = 0;
            link_game = 0;
            v7ebd0 = 0;
            strcpy(&menu_text[0], " MODEM           ");
            v7ebd8 = 0;
            strcpy(&menu_text[60], " SERIAL CABLE    ");
            menu_kind = MENU_PLAIN;
            menu_choice = 1;
            menu_fade = 0;
            strcpy(&menu_text[120], " LEAVE THIS MENU ");
            escaped = 0;
            menu_choice = menu(3, 0, 0, 0);
            if (esc_pressed)
                escaped = 1;
            if (escaped == 0 && menu_choice != 3) {
                escaped = 0;
                linktype = menu_choice;
                menu_choice = 1;
                if (linktype == LINK_MODEM) {
                    strcpy(&menu_text[0], " MAKE CALL     ");
                    strcpy(&menu_text[60], " WAIT FOR CALL ");
                } else {
                    strcpy(&menu_text[0], " MAKE CONNECTION      ");
                    strcpy(&menu_text[60], " WAIT FOR CONNECTION  ");
                }
                menu_kind = MENU_PLAYER;
                menu_choice = menu(2, menu_fade, 0, 0);
                if (esc_pressed)
                    escaped = 1;
                menu_kind = MENU_PLAIN;
                if (escaped)
                    goto out;
                netgame = menu_choice;
                k = 0;
                net_error = 0;
                if (linktype == LINK_MODEM) {
                    com_port = modem_port;
                    if (netgame == HOST) {
                        for (;;) {
                            for (j = 1; j <= 6; j++) {
                                strcpy(menu_rows[j], " ");
                                { int p = j; p *= 48; p += (int)pbook; strcat(menu_rows[j], (char *)p + 4); }
                                while (strlen(menu_rows[j]) < 20)
                                    strcat(menu_rows[j], " ");
                            }
                            strcpy(menu_rows[7], " LEAVE THIS MENU");
                            while (strlen(menu_rows[7]) < 20)
                                strcat(menu_rows[7], " ");
                            escaped = 0;
                            menu_choice = 1;
                            k = menu(7, menu_fade, 0, 0);
                            if (esc_pressed)
                                escaped = 1;
                            if (escaped || k == 7)
                                goto out;
                            { int p = k * 48; p += (int)pbook; p += 26; strcpy(phone, (char *)p); }
                            if (phone[0])
                                break;
                            screen_keep();
                            msgbox("THIS ENTRY IS BLANK!", 0);
                            WAIT300();
                            screen_back();
                        }
                    }
                } else
                    com_port = cable_port;
                if ((sendfail = baud_menu()) == 0)
                    goto out;
                sendfail = 0;
                link_open();
                if (net_error)
                    goto out;
                sendfail = 0;
                connected = 1;
                v7ebb4 = pbook[k].f00;
                if (linktype == LINK_MODEM) {
                    if (modem(0) == 0) {
                        if (comopen) {
                            com_close();
                            comopen = 0;
                        }
                        goto out;
                    }
                    screen_keep();
                    msgbox("MODEM INITIALIZED", 0);
                    WAIT300();
                    screen_back();
                    if (netgame == HOST) {
                        if (dial() == 0) {
                            modem(0);
                            if (comopen) {
                                com_close();
                                comopen = 0;
                            }
                            goto out;
                        }
                    } else if (answer_call() == 0) {
                        modem(1);
                        if (comopen) {
                            com_close();
                            comopen = 0;
                        }
                        goto out;
                    }
                }
                PALSAVE();
                msgbox("SYNC IN PROGRESS", 0);
                net_error = net_sync();
                if (net_error) {
                    PALREST();
                    screen_keep();
                    msgbox("COULD NOT SYNC!!!", 0);
                    WAIT300();
                    screen_back();
                    if (linktype == LINK_MODEM)
                        modem(1);
                    if (comopen) {
                        com_close();
                        comopen = 0;
                    }
                out:
                    if (musicpaused) {
                        music_resume();
                        musicpaused = 0;
                    }
                    link_game = 0;
                    netgame = 0;
                    linked = 0;
                    break;
                }
                PALREST();
                connected = 0;
                if (musicpaused) {
                    music_resume();
                    musicpaused = 0;
                }
                PALSAVE();
                msgbox("CHECKING VERSION INFO", 0);
                net_error = net_key(edition, 0, 0);
                t = ticks;
                do
                    ;
                while (ticks - t < 70);
                PALREST();
                if (net_error) {
                    if (linktype == LINK_MODEM)
                        modem(1);
                    if (comopen) {
                        com_close();
                        comopen = 0;
                    }
                    link_game = 0;
                    netgame = 0;
                    linked = 0;
                    break;
                }
                a = 0;
                link_edition = edition;
                if (keys_in != link_edition)
                    a = 1;
                if (keys_in < edition)
                    link_edition = keys_in;
                if (a) {
                    strcpy(netstats[1], " TWO DIFFERENT VERSIONS ARE    ");
                    strcpy(netstats[2], " PLAYING. THE GAME WILL SWITCH ");
                    strcpy(netstats[3], " TO THE LOWER VERSION WHICH IS ");
                    strcpy(netstats[4], "                               ");
                    if (link_edition == SHAREWARE)
                        strcpy(msg5, " A SHAREWARE VERSION           ");
                    if (link_edition == REGISTERED)
                        strcpy(msg5, " A REGISTERED VERSION          ");
                    if (link_edition == UPGRADED)
                        strcpy(msg5, " A REGISTERED AND UPGRADED     ");
                    showlines(5, 0, 408);
                }
                link_game = 0;
                net_error = 0;
                break;
            }
            goto out;
        case 7:
            menu_fade = 0;
            s7 = 1;
            for (;;) {
                menu_choice = s7;
                ents_init();
                if (cursong != menusong)
                    music_start(menusong, 1);
                strcpy(&menu_text[0], " ORDERING        ");
                strcpy(&menu_text[60], " INSTRUCTIONS    ");
                strcpy(&menu_text[120], " FAMOUS DRIVERS  ");
                strcpy(&menu_text[180], " CREDITS         ");
                menu_kind = MENU_PLAIN;
                strcpy(&menu_text[240], " LEAVE THIS MENU ");
                escaped = 0;
                menu_choice = menu(5, menu_fade, 0, 0);
                if (esc_pressed)
                    escaped = 1;
                if (menu_fade)
                    menu_fade = 0;
                if (escaped || menu_choice == 5)
                    break;
                s7 = menu_choice;
                switch (menu_choice) {
                case 1:
                    demo_mode(1);
                    menu_fade = 1;
                    break;
                case 2:
                    demo_mode(2);
                    menu_fade = 1;
                    break;
                case 3:
                    menu_choice = 1;
                    engines_menu(FOR_RECORDS);
                    if (escaped) {
                        escaped = 0;
                        break;
                    }
                    zones_menu(0, 0);
                    if (escaped) {
                        escaped = 0;
                        break;
                    }
                    for (;;) {
                        strcpy(&menu_text[0], " AMATEUR CLASS DRIVERS ");
                        strcpy(&menu_text[60], " PRO CLASS DRIVERS     ");
                        strcpy(&menu_text[120], " CHAMP CLASS DRIVERS   ");
                        strcpy(&menu_text[180], " TIME TRIAL DRIVERS    ");
                        menu_kind = MENU_PLAIN;
                        strcpy(&menu_text[240], " LEAVE THIS MENU       ");
                        escaped = 0;
                        menu_choice = menu(5, menu_fade, 0, 0);
                        if (esc_pressed)
                            escaped = 1;
                        if (menu_choice == 5)
                            escaped = 1;
                        if (escaped) {
                            escaped = 0;
                            break;
                        }
                        if (menu_choice == 4)
                            trial_records_menu();
                        else
                            race_records_menu(menu_choice);
                    }
                    break;
                case 4:
                    credits_screen();
                    break;
                }
            }
            menu_fade = 0;
            escaped = 0;
            break;
        case 6:
            menu_fade = 0;
            s6 = 1;
            for (;;) {
                strcpy(&menu_text[0], " GRAPHIC DETAIL LEVELS ");
                strcpy(&menu_text[60], " VOLUME LEVELS         ");
                strcpy(&menu_text[120], " RACE SCREEN OPTIONS   ");
                menu_choice = s6;
                menu_kind = MENU_PLAIN;
                strcpy(&menu_text[180], " LEAVE THIS MENU       ");
                escaped = 0;
                s6 = menu(4, 0, 0, 0);
                if (esc_pressed)
                    escaped = 1;
                if (escaped || s6 == 4)
                    break;
                switch (s6) {
                case 1:
                    details_menu();
                    break;
                case 2:
                    volume_menu();
                    break;
                case 3:
                    k = 1;
                    for (;;) {
                        escaped = 0;
                        menu_choice = k;
                        if (optmap)
                            strcpy(&menu_text[0], " OVERHEAD MAP  ON  ");
                        else
                            strcpy(&menu_text[0], " OVERHEAD MAP  OFF ");
                        if (optclock)
                            strcpy(&menu_text[60], " CLOCK DISPLAY ON  ");
                        else
                            strcpy(&menu_text[60], " CLOCK DISPLAY OFF ");
                        if (optspeed)
                            strcpy(&menu_text[120], " SPEEDOMETER   ON  ");
                        else
                            strcpy(&menu_text[120], " SPEEDOMETER   OFF ");
                        strcpy(&menu_text[180], " LEAVE THIS MENU   ");
                        k = menu(4, 0, 0, 0);
                        if (esc_pressed)
                            escaped = 1;
                        if (escaped || k == 4)
                            break;
                        if (k == 1) {
                            if (optmap)
                                optmap = 0;
                            else
                                optmap = 1;
                        }
                        if (k == 2) {
                            if (optclock)
                                optclock = 0;
                            else
                                optclock = 1;
                        }
                        if (k == 3) {
                            if (optspeed)
                                optspeed = 0;
                            else
                                optspeed = 1;
                        }
                    }
                    break;
                }
            }
            break;
        case 8:
            demo_mode(1);
            break;
        case 9:
            return;
        }
    }
}

