/* main_menu.c: the main menu, the volumes and the credits */

/* 0x1e6dc: plays a sound again and again in the volume menu */
void sound_test(void)
{
    int play = 0;                     /* ECX */

    if (test_first != 0) {
        if (ticks2 >= 0x13)
            test_first = play;
        return;
    }
    if (test_sound != -1) {               /* 0x1e6fd; `play = 1` is the cold arm (0x1e730) */
        if (!FX_SoundActive(test_sound)) {
            test_first = 1;
            test_sound = -1;
            ticks2 = play;
        }
    } else
        play = 1;
    if (play)
        test_sound = FX_PlayVOC(test_data, 0, fxvol, fxvol, fxvol, 1, 0);   /* fxvol 0x77428, not sfxvol */
}

/* 0x1e760: the volumes of the music, the sounds and the engines */
void volume_menu(void)
{
    int n;
    int textx;                        /* esp+0x114: x after the label text */
    char rows[4][0x28];               /* esp+0x00, rows[1..3] */
    int i;
    int barx;                         /* esp+0x118 */
    int ys[4];                        /* esp+0xf0: each row's y */
    int sel;
    int kind[4];                      /* esp+0x100: 1 music, 2 sound fx, 3 engine */
    int k;
    int vol;                          /* esp+0x128 */
    int blink;                        /* esp+0x110 */
    int changed;
    char buf[0x50];                   /* esp+0xa0: the centred help lines */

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
    spr_y = 0xb0;
    {
        int x = (0x140 - (int)strlen(buf) * 8) / 2;
        spr_x = x;
    }
    print_at(spr_x, spr_y, buf, 0);
    strcpy(buf, "LEFT AND RIGHT TO ADJUST. ESC TO QUIT");
    spr_y += 10;
    spr_x = (0x140 - (int)strlen(buf) * 8) / 2;
    print_at(spr_x, spr_y, buf, 0);
    strcpy(buf, "SOUND VOLUMES");
    spr_y = 0x46;
    spr_x = (0x140 - (int)strlen(buf) * 8) / 2;
    print_at(spr_x, spr_y, buf, 0);
    spr_y += 0x14;
    for (i = 1; i <= n; i++) {
        ys[i] = spr_y;
        spr_x = 10;
        textx = spr_x + strlen(rows[i]) * 8;
        print_at(spr_x, spr_y, rows[i], 0);
        spr_y += 0x14;
    }
    page_to = 0xbb80;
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
            if (vol < 0)              /* test eax,eax / jge (0x1eb77): < 0, not < 1 */
                vol = 1;
            if (vol > 0x33)
                vol = 0x33;
            spr_w = vol * 4;
            spr_h = 5;
            ink = 0x2c;
            border = 0x26;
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
        spr_w = 0xc;
        spr_h = 0xd;
        sprptr = gn7eae4;
        spr_draw();
        page_show();
        if (key_f10) {
            screenshot();
            while (key_f10)
                ;
        }
        if (page_draw == 0)
            page_draw = 0x3e80;
        else
            page_draw = 0;
        for (;;) {
            int t0;
            if (sfxsoft)
                sound_test();
            t0 = frame_began; if (ticks - t0 >= 0xe) break;
        }

        ticks2++;
        if (last_scan == 1)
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
            if (vol > 0xff)
                vol = 0xff;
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
        if (ctl_up || key_up) {   /* up, 0x1ee50 */
            blink = 0;
            if (sel > 1)
                sel--;
        }
        if (ctl_down || key_down) {   /* down, 0x1ee73 */
            blink = 0;
            if (sel < n)
                sel++;
        }
    }
    while (last_scan == 1)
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
    int x;                            /* EAX, kept for print_at's cwde (0x1ef60) */

    spr_y = 0x4c;
    for (k = 1; k <= n; k++) {
        w = strlen(credits[first - 1]) * 8;
        x = (0x140 - w) / 2;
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
    int save;                         /* EDI: movzx loads (0x1efd2) */
    int first, page, dir, y;          /* esp+0x08, esp+0x00, esp+0x0c, esp+0x10: this order is the closest */
    int k, x, face, frame;            /* EDX, EBX, ESI, ECX */

    first = 1;
    save = page_draw;
    pcx_load("CHECK.PCX", 2);
    pcx_skip = 0;
    page_draw = 0x7d00;
    pcx_src = screen2;
    pcx_blit();
    page_draw = 0xbb80;
    page_from = 0x7d00;
    page_to = 0xbb80;
    page_copy();
    face = 0;
    {
        int k_first = first;          /* a self-copy: weight for `first` in the allocator */

        first = k_first;
    }
    credits_page(12, first);
    page = 1;                         /* 0x1efcb; the scheduler moves it up, its place breaks a tie */
    page_draw = save;
    for (;;) {
        k = 1;
        x = cboxes[1].x;              /* .x (0x7b19e), not .x2 */
        frame = 0;
        dir = 1;
        for (;;) {
            y = cboxes[k].y - 10;
            ticks = 0;
            save = page_draw;
            page_draw = 0xbb80;
            if (dir != 0)
                spr_x = x;
            else
                spr_x = x + 0x26;
            spr_w = 8;
            spr_y = cboxes[k].y;
            spr_h = 8;
            sprptr = p6a97c;
            spr_grab();
            page_draw = 0x7d00;
            spr_draw_opaque();
            page_draw = save;
            page_to = save;
            page_from = 0x7d00;
            page_copy();
            {
                int top = y;

                spr_y = top;
            }
            spr_w = 0x26;
            spr_h = 0x1c;
            sprptr = faces[face].img[frame];
            spr_x = x;
            spr_draw();
            page_show();
            if (key_f10) {
                screenshot();
                while (key_f10)
                    ;
            }
            if (page_draw == 0)
                page_draw = 0x3e80;
            else
                page_draw = 0;
            while (ticks <= 4)
                ;
            if (last_scan == 1)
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
                x = cboxes[k].x2 - 0x26;
                if (++face > 7)
                    face = 0;
            } else {
                x -= 8;
                if (x > cboxes[k].x - 0x2e)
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
            x += 0x10;
        else
            x -= 0x10;
        for (;;) {
            ticks = 0;
            page_from = 0xbb80;
            page_to = page_draw;
            page_copy();
            spr_y = y;
            {
                int k_y = y;          /* a self-copy, as above */

                y = k_y;
            }
            sprptr = faces[face].img[frame];
            spr_w = 0x26;
            spr_x = x;
            spr_h = 0x1c;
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
            if (page_draw == 0)
                page_draw = 0x3e80;
            else
                page_draw = 0;
            if (ticks2 > 0x88)
                break;
            btn_go = 0;
            btn_fire = 0;
            btn_brake = 0;
            player_keys = keys_one;
            btn_hop = 0;
            buttons_poll();
            if (key_select || btn_go || btn_fire || btn_brake || btn_hop)
                break;
            if (last_scan == 1)
                return;
            if (++frame > 7)
                frame = 0;
        }
        pcx_skip = 0;
        first += 12;
        save = page_draw;
        page_draw = 0x7d00;
        pcx_src = screen2;
        pcx_blit();
        page_draw = 0xbb80;
        page_from = 0x7d00;
        page_to = 0xbb80;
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
    short sel;                        /* EDX after the second menu */

    do {
        strcpy(&menu_text[0], " RACE HEAD TO HEAD  ");
        escaped = 0;
        strcpy(&menu_text[0x3c], " RACE WITH ALL CARS ");
        menu_kind = 0x10;
        byte_timeout = 0x198;
        noise_timeout = 0x198;
        strcpy(&menu_text[0x78], " SHOOT OUT GAME     ");
        strcpy(&menu_text[0xb4], " TERMINATE LINK     ");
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
        menu_kind = 0xd;
        strcpy(&menu_text[0x3c], " FULL SCREEN MODE  ");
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
        while (ticks - start < 0x46)
            ;
    }
    if (net_error)
        return;
    if (keys_in > link_detail)                          /* the other side's level */
        link_detail = keys_in;
    switch (link_detail) {                             /* the tree 2 / <2 / 3 */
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
    byte_timeout = 0x440;
    noise_timeout = 0x2a8;
}

/* 0x1f760: the rows of the main menu */
void main_menu_names(void)
{
    strcpy(&menu_text[0], " SINGLE PLAYER RACING ");
    strcpy(&menu_text[0x3c], " TWO PLAYER RACE      ");
    strcpy(&menu_text[0x78], " TWO PLAYER SHOOT OUT ");
    strcpy(&menu_text[0xb4], " WACKY DUCK SHOOT     ");
    strcpy(&menu_text[0xf0], " COMM#BAT~ PLAY       ");
    strcpy(&menu_text[0x12c], " GAME OPTIONS         ");
    strcpy(&menu_text[0x168], " WACKY WHEELS INFO    ");
    strcpy(&menu_text[0x1a4], " ORDERING INFO        ");
    menu_kind = 1;                       /* 0x1f812, inside the last copy's unit */
    strcpy(&menu_text[0x1e0], " LEAVE GAME           ");
}

void fade_out_screen_call(void);
#pragma aux fade_out_screen_call "fade_out_screen_"
void digger_load(void);
void faces_reset(void);
void duckfame_write(void);
short net_sync(void);

#define FADE(v) { pcx_src = screen0; v = page_draw; page_draw = 0x7d00; pcx_blit(); page_draw = v; }
#define WAIT300() { ticks = 0; ticks2 = 0; while (ticks <= 0x12c) ; }
#define PALSAVE() { page_draw_kept = page_draw; page_from_kept = page_from; page_to_kept = page_to; page_to = 48000; page_draw = page_shown; page_from = page_shown; page_copy(); }
#define PALREST() { page_from = 48000; page_draw = page_shown; page_to = page_shown; page_copy(); page_from = page_from_kept; page_to = page_to_kept; page_draw = page_draw_kept; }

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
        menu_kind = 1;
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
            palptr = pal7d850;
            getpalette();
            fade_out(pal7d850);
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
            w88bce = 0;
            shoot_out = 0;
            duck_shoot = 0;
            v7ec90 = 0;
            v88c58 = 0;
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
                strcpy(&menu_text[0x3c], " START NEW GAME     ");
                menu_kind = 0xd;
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
                    strcpy(&menu_text[0x3c], " RACE WITH ALL CARS ");
                    menu_kind = 0xd;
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
                v88c58 = 0;
                escaped = 0;
                if (two_race) {
                    escaped = 1;
                    two_race = ctl775cc;
                }
                if (escaped == 0) {
                    engine = ctl775d6;
                    cup_offset = ctl775da;
                } else {
                    engine = ctl775d8;
                    cup_offset = ctl775dc;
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
                v88c1e = detail_lvl;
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
                if (v88c58) {
                    palptr = p7d718;
                    page_draw = 0;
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
                    v7d854 = main_pal;
                again:
                    w88c08 = 0;
                    race_load();
                    if (escaped == 0) {
                        resume_game = 0;
                        countplays = 1;
                        race_run();
                        countplays = 0;
                        voices_reset();
                    }
                    if (w88c08 != 3 || race_class == 4) {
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
                        palptr = p7d718;
                        page_draw = 0;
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
                detail_lvl = v88c1e;
            if (anidope)
                ani_giggles();
            break;
        case 3:
            race_engine = 2;
            link_game = 0;
            engine_kept = engine;
            engine = 2;
            if (k) ;
            w88bce = 1;
            zone_choice = 6;
            v88c58 = 0;
            escaped = 0;
            pcx_skip = 0;
            FADE(d5);
            karts[0].wins = 0;
            karts[1].wins = 0;
            shoot_out = 1;
            v88c1e = detail_lvl;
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
                    v7d854 = main_pal;
                    race_load();
                    if (escaped == 0) {
                        grid_shuffle();
                        w88bce = 1;
                        music88bcc = 0;
                        countplays = 1;
                        race_run();
                        countplays = 0;
                        voices_reset();
                    }
                }
                pcx_load("CHECK.PCX", 0);
                palptr = pal7d850;
                getpalette();
                fade_out(pal7d850);
                page_draw = 0;
                menu_fade = 1;
            }
            race_cup = 1;
            detail_lvl = v88c1e;
            cup_race = 1;
            engine = engine_kept;
            shoot_out = 0;
            race_engine = engine_kept;
            break;
        case 4:
            shoot_out = 0;
            two_race = 0;
            race_engine = 2;
            link_game = 0;
            detail_lvl = detail_full;
            engine_kept = engine;
            engine = 2;
            if (k) ;
            w88bce = 1;
            zone_choice = 6;
            v88c58 = 0;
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
                    v7d854 = main_pal;
                    race_load();
                    if (escaped == 0) {
                        w88bce = 1;
                        music88bcc = 0;
                        countplays = 1;
                        race_run();
                        countplays = 0;
                        voices_reset();
                    }
                }
                pcx_load("CHECK.PCX", 0);
                palptr = pal7d850;
                getpalette();
                fade_out(pal7d850);
                datfind("CARS.SP");
                { char *p = faces_mem; fread(p, 0x18f00, 1, datfile); }
                faces_reset();
                page_draw = 0;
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
            strcpy(&menu_text[0x3c], " SERIAL CABLE    ");
            menu_kind = 0xd;
            menu_choice = 1;
            menu_fade = 0;
            strcpy(&menu_text[0x78], " LEAVE THIS MENU ");
            escaped = 0;
            menu_choice = menu(3, 0, 0, 0);
            if (esc_pressed)
                escaped = 1;
            if (escaped == 0 && menu_choice != 3) {
                escaped = 0;
                linktype = menu_choice;
                menu_choice = 1;
                if (linktype == 1) {
                    strcpy(&menu_text[0], " MAKE CALL     ");
                    strcpy(&menu_text[0x3c], " WAIT FOR CALL ");
                } else {
                    strcpy(&menu_text[0], " MAKE CONNECTION      ");
                    strcpy(&menu_text[0x3c], " WAIT FOR CONNECTION  ");
                }
                menu_kind = 0xe;
                menu_choice = menu(2, menu_fade, 0, 0);
                if (esc_pressed)
                    escaped = 1;
                menu_kind = 0xd;
                if (escaped)
                    goto out;
                netgame = menu_choice;
                k = 0;
                net_error = 0;
                if (linktype == 1) {
                    com_port = cfg77178;
                    if (netgame == 1) {
                        for (;;) {
                            for (j = 1; j <= 6; j++) {
                                strcpy(menu_rows[j], " ");
                                { int p = j; p *= 0x30; p += (int)pbook; strcat(menu_rows[j], (char *)p + 4); }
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
                            { int p = k * 0x30; p += (int)pbook; p += 0x1a; strcpy(phone, (char *)p); }
                            if (phone[0])
                                break;
                            screen_keep();
                            msgbox("THIS ENTRY IS BLANK!", 0);
                            WAIT300();
                            screen_back();
                        }
                    }
                } else
                    com_port = cfg77174;
                if ((sendfail = baud_menu()) == 0)
                    goto out;
                sendfail = 0;
                link_open();
                if (net_error)
                    goto out;
                sendfail = 0;
                connected = 1;
                v7ebb4 = pbook[k].f00;
                if (linktype == 1) {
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
                    if (netgame == 1) {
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
                    if (linktype == 1)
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
                while (ticks - t < 0x46);
                PALREST();
                if (net_error) {
                    if (linktype == 1)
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
                    if (link_edition == 1)
                        strcpy(str7c944, " A SHAREWARE VERSION           ");
                    if (link_edition == 2)
                        strcpy(str7c944, " A REGISTERED VERSION          ");
                    if (link_edition == 3)
                        strcpy(str7c944, " A REGISTERED AND UPGRADED     ");
                    showlines(5, 0, 0x198);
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
                strcpy(&menu_text[0x3c], " INSTRUCTIONS    ");
                strcpy(&menu_text[0x78], " FAMOUS DRIVERS  ");
                strcpy(&menu_text[0xb4], " CREDITS         ");
                menu_kind = 0xd;
                strcpy(&menu_text[0xf0], " LEAVE THIS MENU ");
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
                        strcpy(&menu_text[0x3c], " PRO CLASS DRIVERS     ");
                        strcpy(&menu_text[0x78], " CHAMP CLASS DRIVERS   ");
                        strcpy(&menu_text[0xb4], " TIME TRIAL DRIVERS    ");
                        menu_kind = 0xd;
                        strcpy(&menu_text[0xf0], " LEAVE THIS MENU       ");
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
                strcpy(&menu_text[0x3c], " VOLUME LEVELS         ");
                strcpy(&menu_text[0x78], " RACE SCREEN OPTIONS   ");
                menu_choice = s6;
                menu_kind = 0xd;
                strcpy(&menu_text[0xb4], " LEAVE THIS MENU       ");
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
                            strcpy(&menu_text[0x3c], " CLOCK DISPLAY ON  ");
                        else
                            strcpy(&menu_text[0x3c], " CLOCK DISPLAY OFF ");
                        if (optspeed)
                            strcpy(&menu_text[0x78], " SPEEDOMETER   ON  ");
                        else
                            strcpy(&menu_text[0x78], " SPEEDOMETER   OFF ");
                        strcpy(&menu_text[0xb4], " LEAVE THIS MENU   ");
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

