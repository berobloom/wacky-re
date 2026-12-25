/* race_menus.c: the menus for the cup and the shoot-out zone */

/* 0x182d0: n colours of a palette: from another palette, or as they are; the menus let a choice blink with it */
void pal_flash(char *dst, short a2, short a3, short a4, int a5)
{
    long k;
    char *d;
    char *s;
    short i;

    a3 = a3 * 3;
    k = a2 * 3;
    d = dst + k;
    if (a4 != 0) {
        s = (char *)(k + a5);
        for (i = 1; i <= a3; i++)
            *d++ = *s++;
    } else {
        s = dst;
        i = 1;
        while (i <= a3) {
            *d++ = *s++;
            i++;
        }
    }
}

void pal_6bit(unsigned char *p);
void pal_6bit_x(unsigned char *p);
#pragma aux pal_6bit_x "pal_6bit_"
void wait_release(short flag);
void dac_load(void);
void trial_book(int a, int b, int show);

/* 0x1832c: chooses the cup: bronze, silver or gold; player one of a link decides */
void cup_menu(void)
{
    short j;
    char pcx[0x14];             /* "SB1.PCX" dat name */
    short i;
    char card[0x14];            /* "B" or "" */
    char fname[0x14];
    short race_lit;
    short nav;
    char num[0x14];
    short n;
    short down;
    short k;
    char pal[0x300];            /* working palette */
    short race_blink;
    short up;
    short card_n;
    short in_races;
    short cup_lit;
    short cup_blink;

    net_calls = 0;
    byte_timeout = 1088;
    noise_timeout = 680;
retry:
    bonus_race = 0;
    in_races = 0;
    karts[0].wins = 0;
    karts[1].wins = 0;
    for (i = 0; i <= 7; i += 1)
        players[i].points = 0;
    for (i = 0; i <= 1; ++i) {
        karts[i].ammo = 0;                     /* +0x5a first, then the inc, then .face */
        karts[i].weapon = 0;
    }
    if (cursong != song_menu2)
        music_start(song_menu2, 1);
    strcpy(netstats[1], " PLEASE SEE MAIN MENU TO ");
    strcpy(netstats[2], " FIND OUT HOW TO ORDER   ");
    from_cup_menu = 1;
    palptr = screen_pal;
    strcpy(netstats[3], " THESE EXTRA RACES.      ");
    getpalette();
    fade_out(screen_pal);
    cup_race = 1;
    page_draw = PAGE_ONE;
    if (cup_offset != 0)
        strcpy(card, "B");
    else
        strcpy(card, "");
    strcpy(pcx, card);
    strcat(pcx, "SB1.PCX");
    {
        char *p_ = cup_pal;

        datfind(pcx);
        seekdat(telldat() + datsize() - 768);
        readdat(p_, 768);
        pal_6bit_x((unsigned char *)p_);
    }
    for (card_n = 1; card_n <= 3; card_n++) {
        itoa(card_n, num, 10);
        strcpy(fname, card);
        strcat(fname, "SB");
        strcat(fname, num);
        strcat(fname, ".PCX");
        MATCH_KEEP(short, race_lit);
        pcx_load(fname, 2);
        pcx_skip = 0;
        {
            short fs;
            pcx_src = screen2;
            fs = page_draw;
            pcx_blit();
            page_draw = fs;
        }
        MATCH_KEEP(short, in_races); MATCH_KEEP(short, in_races);
        page_draw = page_draw + 16000;
    }
    page_draw = (race_cup - 1) * 16000;
    frame_wait();
    for (k = 0; k <= 767; k++)
        pal[k] = cup_pal[k];
    pal_flash(pal, 233, 1, 0, (int)cup_pal);
    pal_flash(pal, 236, 1, 0, (int)cup_pal);
    pal_flash(pal, 239, 1, 0, (int)cup_pal);
    pal_flash(pal, race_cup + 232 + (race_cup - 1) * 2, 1, 1, (int)cup_pal);
    for (j = 5; j <= 9; j++)
        pal_flash(pal, j, 1, 0, (int)cup_pal);
    fade_in((unsigned char *)pal);
    wait_release(0);
    if (race_class == TIME_TRIAL && cup_race_kept != -1) {
        cup_race = cup_race_kept;
        palptr = pal;
        dac_first = cup_race + 4;
        in_races = 1;
        pal_flash(pal, dac_first, 1, 1, (int)cup_pal);
        dac_count = 1;
        dac_load();
    }
    if (netgame && net_error) {
        for (k = 0; k <= 767; k++)
            next_pal[k] = pal[k];
        escaped = 1;
        return;
    }
    palptr = pal;
    escaped = 0;
    ticks = 0;
    ticks2 = 0;
    cup_blink = 0;
    cup_lit = 0;
mainloop:
    ticks = 0;
    page_draw = (race_cup - 1) * 16000;
    frame_wait();
    ticks2 = 0;
    esc_now = 0;
    while (8 > ticks) {
        if (last_scan == KEY_ESC) {
            esc_now = 1;
            break;
        }
    }
    if (netgame == 0) {
        up = 0;
        down = 0;
        nav = 0;
        player_keys = keys_one;
        ctl_setup(0);
        buttons_poll();
        joy_clear_y();
        if (key_select)
            btn_go = 1;
        if (ctl_down || key_down)
            up = 1;
        if (ctl_up || key_up)
            down = 1;
        if (up || down)
            nav = 1;
        goto merged;
    }
    up = 0;
    down = 0;
    nav = 0;
    player_keys = keys_one;
    ctl_setup(0);
    buttons_poll();
    joy_clear_y();
    if (netgame == HOST) {
        if (key_select)
            btn_go = 1;
        if (ctl_down || key_down)
            up = 1;
        if (ctl_up || key_up)
            down = 1;
        if (up || down)
            nav = 1;
        if (up)
            ctl_down = 1;
        if (down)
            ctl_up = 1;
        if (netgame && btn_go && link_edition == SHAREWARE && race_cup > 1)
            btn_go = 0;
        keys_out = 0;
        chat_out = 0;
        esc_pressed = esc_now;
        if (ctl_up)
            keys_out = 1;
        if (ctl_down)
            keys_out += 2;
        if (btn_go)
            keys_out += 4;
        if (esc_pressed)
            keys_out += 64;
    } else {
        ctl_left = 0;
        ctl_right = 0;
        ctl_up = 0;
        ctl_down = 0;
        btn_go = 0;
        btn_fire = 0;
        btn_brake = 0;
        btn_hop = 0;
        esc_now = 0;
        keys_out = 0;
        chat_out = 0;
        esc_pressed = 0;
        up = 0;
        down = 0;
        nav = 0;
    }
    net_error = net_key(keys_out, chat_out, 0);
    net_calls++;
    if (net_calls > 1) {
        net_calls = 2;
        byte_timeout = 136;
        noise_timeout = 680;
    }
    if (net_error) {
        screen_keep();
        msgbox("EXCESSIVE DATA ERRORS!", 0);
        ticks = 0;
        ticks2 = 0;
        while (ticks <= 300)
            ;
        screen_back();
        for (k = 0; k <= 767; k++)
            next_pal[k] = pal[k];
        escaped = 1;
        return;
    }
    if (netgame == GUEST) {
        ctl_up = keys_in & 1;
        ctl_down = keys_in & 2;
        btn_go = keys_in & 4;
        esc_pressed = keys_in & 0x40;
        if (ctl_down)
            up = 1;
        if (ctl_up)
            down = 1;
        if (up || down)
            nav = 1;
        if (esc_pressed)
            esc_now = 1;
        else
            esc_now = 0;
    }
merged:
    if (btn_go || up || down || esc_now)
        wait_or_key(20);
    cup_blink++;
    if (cup_blink > 12) {
        dac_first = race_cup + 232 + (race_cup - 1) * 2;
        if (cup_lit) {
            pal_flash(pal, dac_first, 1, 1, (int)cup_pal);
            cup_lit = 0;
        } else {
            pal_flash(pal, dac_first, 1, 0, (int)cup_pal);
            cup_lit = 1;
        }
        cup_blink = 0;
        dac_count = 1;
        palptr = pal;
        dac_load();
    }
    if (in_races) {
        btn_go = 1;
        nav = 0;
        up = 0;
        down = 0;
    }
    if (btn_go) {
        if (in_races == 0)
            voice_play(V_PUF);
        else
            in_races = 0;
        k = 0;
        if (upgrade_lock && race_cup > 1) {
            voice_play(V_NO);
            k = 1;
            showlines(3, 1, 0);
        }
        if (k == 0) {
            if (race_class != TIME_TRIAL)
                return;
            palptr = pal;
            { short t = race_cup + 232; t += (race_cup - 1) * 2; dac_first = t; }
            race_lit = k;
            race_blink = k;
            pal_flash(pal, dac_first, 1, 1, (int)cup_pal);
            dac_count = 1;
            dac_load();
            palptr = pal;
            dac_first = cup_race + 4;
            pal_flash(pal, dac_first, 1, 1, (int)cup_pal);
            dac_count = 1;
            dac_load();
            wait_release(0);
            ticks = 0;
joyloop:
            cup_race_kept = cup_race;
            ticks = 0;
            player_keys = keys_one;
            ticks2 = 0;
            ctl_setup(0);
            buttons_poll();
            joy_clear_y();
            if (key_select)
                btn_go = 1;
            while (8 >= ticks) {
                if (last_scan == KEY_ESC) {
                    while (last_scan == KEY_ESC)
                        ;
                    palptr = pal;
                    dac_first = cup_race + 4;
                    pal_flash(pal, dac_first, 1, 0, (int)cup_pal);
                    dac_count = 1;
                    cup_lit = 0;
                    cup_blink = 0;
                    dac_load();
                    goto mainloop;
                }
            }
            race_blink++;
            if (race_blink > 12) {
                dac_first = cup_race + 4;
                if (race_lit) {
                    pal_flash(pal, dac_first, 1, 1, (int)cup_pal);
                    race_lit = 0;
                } else {
                    pal_flash(pal, dac_first, 1, 0, (int)cup_pal);
                    race_lit = 1;
                }
                race_blink = 0;
                dac_count = 1;
                palptr = pal;
                dac_load();
            }
            n = 0;
            down = 0;
            up = 0;
            if (ctl_down || key_down)
                up = 1;
            if (ctl_up || key_up)
                down = 1;
            if (ctl_left || ctl_keys[0][K_LEFT].down)
                down = 1;
            if (ctl_right || ctl_keys[0][K_RIGHT].down)
                up = 1;
            MATCH_KEEP(short, up);
            if (down || up)
                n = 1;
            if (btn_go || n)
                wait_or_key(20);
            if (btn_go) {
                voice_play(V_PUF);
                if (race_class != TIME_TRIAL)
                    return;
                esc_now = 0;
                trial_book(race_cup + cup_offset, cup_race, 0);
                if (esc_now == 0)
                    return;
                palptr = pal;
                dac_first = cup_race + 4;
                pal_flash(pal, dac_first, 1, 0, (int)cup_pal);
                dac_count = 1;
                dac_load();
                goto retry;
            }
            MATCH_KEEP(short, n);
            if (n) {
                palptr = pal;
                dac_first = cup_race + 4;
                pal_flash(pal, dac_first, 1, 0, (int)cup_pal);
                dac_count = 1;
                dac_load();
            }
            if (down) {
                palptr = pal;
                cup_race--;
                if (cup_race < 1)
                    cup_race = 5;
                dac_first = cup_race + 4;
                pal_flash(pal, dac_first, 1, 1, (int)cup_pal);
                dac_count = 1;
                dac_load();
            }
            if (up) {
                palptr = pal;
                cup_race++;
                if (cup_race > 5)
                    cup_race = 1;
                dac_first = cup_race + 4;
                pal_flash(pal, dac_first, 1, 1, (int)cup_pal);
                dac_count = 1;
                dac_load();
            }
            goto joyloop;
        }
    }
    if (nav) {
        cup_lit = 0;
        cup_blink = 0;
        { short t = race_cup + 232; t += (race_cup - 1) * 2; dac_first = t; }
        dac_count = 1;
        pal_flash(pal, dac_first, 1, 0, (int)cup_pal);
        dac_load();
    }
    MATCH_KEEP(short, up);
    if (up) {
        race_cup++;
        if (race_cup > 3)
            race_cup = 1;
    }
    if (down) {
        race_cup--;
        if (race_cup < 1)
            race_cup = 3;
    }
    if (nav) {
        dac_first = race_cup + 232 + (race_cup - 1) * 2;
        pal_flash(pal, dac_first, 1, 1, (int)cup_pal);
        dac_load();
    }
    if (esc_now == 0)
        goto mainloop;
    for (k = 0; k <= 767; k++)
        next_pal[k] = pal[k];
    escaped = 1;
}

void netkeys_pack(void);
void buttons_poll(void);
void dac_load(void);

/* 0x193a8: chooses the zone of a shoot-out */
void zone_menu(void)
{
    char pal[0x300];            /* working palette */
    char name[40];
    short flash;                  /* pal_flash a4 toggle */
    short i, idx;

    net_calls = 0;
    byte_timeout = 1360;
    noise_timeout = 680;
    if (cursong != song_menu2)
        music_start(song_menu2, 1);
    strcpy(netstats[1], " PLEASE SEE MAIN MENU TO ");
    strcpy(netstats[2], " FIND OUT HOW TO ORDER   ");
    from_cup_menu = 1;
    palptr = screen_pal;
    strcpy(netstats[3], " THESE EXTRA ZONES.      ");
    getpalette();
    fade_out(screen_pal);
    page_draw = PAGE_ONE;
    if (cup_offset != 0)
        strcpy(name, "BSBCS.PCX");
    else
        strcpy(name, "SBCS.PCX");
    { char *p_ = zone_pal; datfind(name);
    seekdat(telldat() + datsize() - 768);
    readdat(p_, 768);
    pal_6bit_x((void *)p_); }

    pcx_load(name, 2);
    pcx_skip = 0;
    {
        short fs;
        pcx_src = screen2;
        fs = page_draw;
        pcx_blit();
        page_draw = fs;
    }
    page_show();
    if (key_f10) {
        screenshot();
        if (key_f10)
            while (key_f10)
                ;
    }
    for (i = 0; i <= 767; i++)
        pal[i] = zone_pal[i];
    for (i = 5; i <= 10; i++)
        pal_flash(pal, i, 1, 0, (int)zone_pal);
    pal_flash(pal, zone_choice - 1, 1, 1, (int)zone_pal);
    fade_in((unsigned char *)pal);
    flash = 0;
    wait_release(0);
    escaped = 0;
    ticks = 0;
    ticks2 = 0;
    i = 0;
    dac_count = 1;
    palptr = pal;
    if (netgame && net_error) {
        for (; i <= 767; i++)
            next_pal[i] = pal[i];
        escaped = 1;
        return;
    }
mainloop:
    ticks = 0;
    ticks2 = 0;
    esc_now = 0;
    while (8 > ticks) {
        if (last_scan == KEY_ESC) {
            esc_now = 1;
            break;
        }
    }
    if (netgame == 0) {
    player_keys = keys_one;
    ctl_setup(0);
    buttons_poll();
    if (ctl_keys[0][K_GO].down && (ctl_keys[0][K_GO].key == 0x48 || ctl_keys[0][K_GO].key == 0x50))
        btn_go = 0;
        if (key_select)
            btn_go = 1;
        if (ctl_keys[0][K_LEFT].down)
            ctl_left = 1;
        if (ctl_keys[0][K_RIGHT].down)
            ctl_right = 1;
        if (ctl_down || key_down)
            ctl_right = 1;
        if (ctl_up || key_up)
            ctl_left = 1;
        goto joined;
    }
    player_keys = keys_one;
    ctl_setup(0);
    buttons_poll();
    if (ctl_keys[0][K_GO].down && (ctl_keys[0][K_GO].key == 0x48 || ctl_keys[0][K_GO].key == 0x50))
        btn_go = 0;
    if (netgame == HOST) {
        if (key_select)
            btn_go = 1;
        if (ctl_keys[0][K_LEFT].down)
            ctl_left = 1;
        if (ctl_keys[0][K_RIGHT].down)
            ctl_right = 1;
        if (ctl_down || key_down)
            ctl_right = 1;
        if (ctl_up || key_up)
            ctl_left = 1;
        if (netgame && link_edition == SHAREWARE && zone_choice > 7)
            btn_go = 0;
        netkeys_pack();
    } else {
        ctl_left = 0;
        ctl_right = 0;
        ctl_up = 0;
        ctl_down = 0;
        btn_go = 0;
        btn_fire = 0;
        btn_brake = 0;
        btn_hop = 0;
        esc_now = 0;
        keys_out = 0;
        chat_out = 0;
    }
    net_error = net_key(keys_out, chat_out, 0);
    net_calls++;
    if (net_calls > 1) {
        net_calls = 2;
        byte_timeout = 136;
        noise_timeout = 544;
    }
    if (net_error) {
        screen_keep();
        msgbox("EXCESSIVE DATA ERRORS!", 0);
        ticks = 0;
        ticks2 = 0;
        while (ticks <= 300)
            ;
        screen_back();
        for (i = 0; i <= 767; i++)
            next_pal[i] = pal[i];
        escaped = 1;
        return;
    }
    if (netgame == GUEST) {
        ctl_left = keys_in & 1;
        ctl_right = keys_in & 2;
        btn_go = keys_in & 4;
        btn_fire = keys_in & 8;
        btn_brake = keys_in & 0x10;
        btn_hop = keys_in & 0x20;
        esc_now = keys_in & 0x40;
    }
joined:
    if (ctl_left || ctl_right || esc_now || btn_go) {
        ticks = 0;
        ticks2 = 0;
        do {
            if (last_scan == KEY_ESC && connected) {
                sendfail = 1;
                break;
            }
        } while (ticks < 20);
    }
    idx = zone_choice - 1;
    i++;
    dac_first = idx;
    if (i > 12) {
        if (flash) {
            pal_flash(pal, idx, 1, 1, (int)zone_pal);
            flash = 0;
        } else {
            pal_flash(pal, idx, 1, 0, (int)zone_pal);
            flash = 1;
        }
        dac_load();
        i = 0;
    }
    if (ctl_left) {
        pal_flash(pal, idx, 1, 0, (int)zone_pal);
        flash = 0;
        dac_load();
        zone_choice--;
        i = 0;
        if (zone_choice < 6)
            zone_choice = 11;
        pal_flash(pal, zone_choice - 1, 1, 1, (int)zone_pal);
        dac_first = zone_choice - 1;
        dac_load();
    }
    if (ctl_right) {
        pal_flash(pal, idx, 1, 0, (int)zone_pal);
        flash = 0;
        dac_load();
        zone_choice++;
        i = 0;
        if (zone_choice > 11)
            zone_choice = 6;
        pal_flash(pal, zone_choice - 1, 1, 1, (int)zone_pal);
        dac_first = zone_choice - 1;
        dac_load();
    }
    if (btn_go) {
        voice_play(V_PUF);
        idx = 0;
        if (netgame == 0 && upgrade_lock && zone_choice > 7) {
            voice_play(V_NO);
            idx = 1;
            showlines(3, 1, 0);
        }
        if (idx == 0)
            return;
    }
    if (esc_now == 0)
        goto mainloop;
    if (netgame) {
        screen_keep();
        msgbox("ESCAPE PRESSED", 0);
        ticks = 0;
        ticks2 = 0;
        while (ticks <= 300)
            ;
        screen_back();
    }
    for (i = 0; i <= 767; i++)
        next_pal[i] = pal[i];
    escaped = 1;
}

/* 0x19c68: the name of the controls of the player who chooses */
void ctl_label(char *label, char *line)
{
    int num = cur_player;
    int dev;

    if (netgame) {
        num = 0;
        if (netgame == HOST) {
            if (cur_player == 1) {
                strcpy(label, "");
                strcpy(line, "REMOTE IS CHOOSING A CAR");
                return;
            }
        } else if (cur_player == 0) {
            strcpy(label, "");
            strcpy(line, "REMOTE IS CHOOSING A CAR");
            return;
        }
    }
    if (cur_player == 0 || netgame != 0) {
        dev = ctl_device;
        if (dev && ((short *) cfg_setup)[0])
            dev = 2;
    } else {
        if (((short *) cfg_setup)[2] == 0) {
            dev = 1;
        } else {
            dev = 0;
        }
        if (dev && ((short *) cfg_setup)[1])
            dev = 2;
    }
    if (dev != 0) {
        if (dev == 1)
            strcpy(label, "JOYSTICK #");
        else
            strcpy(label, "GAME PAD #");
    } else
        strcpy(label, "KEYBOARD");
    if (dev != 0) {
        itoa(num + 1, line, 10);
        strcat(label, line);
    }
    strcpy(line, "PRESS F1 TO VIEW YOUR CONTROLS");
}

/* 0x19db8: the text of the class, and how good the computer's drivers are */
void class_set(void)
{
    short keep = cpu_top;
    short sel = race_class;

    MATCH_KEEP(short, sel);
    MATCH_KEEP(short, sel);
    MATCH_KEEP(short, sel);
    MATCH_CUT(sel);
    switch (sel) {
    case 4:                      /* TIME TRIAL: no class line */
        catch_up = 20;
        keep = 84;
        strcpy(cls_name, "");
        break;
    case 1:                      /* AMATEUR CLASS */
        catch_up = 8;
        {
            short line = 89 + (engine != ENGINE_FAST);

            keep = line;
        }
        strcpy(cls_name, "AMATEUR. ");
        break;
    case 2:                      /* PRO CLASS */
        catch_up = 4;
        if (engine == ENGINE_FAST)
            keep = 94;
        else
            keep = 92;
        strcpy(cls_name, "PRO. ");
        break;
    case 3:                      /* CHAMPION CLASS */
        catch_up = 1;
        if (engine == ENGINE_FAST)
            keep = 99;
        else
            keep = 94;
        strcpy(cls_name, "CHAMPION. ");
        break;
    }
    cpu_top = keep;
}

