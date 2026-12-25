/* startup.c: starting and ending the game */

/* 0x336c8: asks for all the memory. 0: not enough, mem_need says for what */
int mem_alloc(void)
{
    short i;
    int n;

    mem_total = 0;
    if (fxcard != -1 && fxcard != 7 && fxcard != 2) {
        mem_total += 0x29810;
        voicedata = malloc(0x29810);
        if (voicedata == NULL) {
            if (edited)
                logerr("VOC buffer failed");
            mem_need = 0x29810;
            return 0;
        }
        mem_total += 0x942;
        enginedata = malloc(0x942);
        if (enginedata == NULL) {
            if (edited)
                logerr("Engine VOC failed");
            mem_need = 0x942;
            return 0;
        }
        mem_total += 0xe3a;
        sfx2data = malloc(0xe3a);
        if (sfx2data == NULL) {
            if (edited)
                logerr("My VOC failed");
            mem_need = 0xe3a;
            return 0;
        }
        mem_total += 0xa410;
        gigdata = malloc(0xa410);
        if (gigdata == NULL) {
            if (edited)
                logerr("Devil Voices Failed");
            mem_need = 0xa410;
            return 0;
        }
        sfxdata = malloc(0xfe5);
        if (sfxdata == NULL) {
            if (edited)
                logerr("Horn voice failed");
            mem_need = 0xfe5;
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
    kartsets_size = 0;
    kartsets[5].f00 = 0x1324;
    strcpy(kartsets[5].name, "18X13.INF");
    for (i = 0; i < 6; i++)
        kartsets_size += kartsets[i].f00;
    vectors_size = 0x3c00;
    v7d658 = 0x15e00;
    tiles_size = 0x36000;
    map_size = 0x2000;
    tilemap_size = scale_w * scale_h * 4;
    n = 0x4fa00 + tilemap_size + kartsets_size;
    mem_total += n;
    A_v7d750 = malloc(n);
    if (A_v7d750 == NULL) {
        if (edited)
            logerr("Buffer failed");
        mem_need = n;
        return 0;
    }
    mem_total += 0x1f2c0;
    faces_mem = malloc(0x1f2c0);
    if (faces_mem == NULL) {
        if (edited)
            logerr("Car_pool failed");
        mem_need = 0x1f2c0;
        return 0;
    }
    mem_total += map_size;
    map = malloc(map_size);
    if (map == NULL) {
        if (edited)
            logerr("posmap failed");
        mem_need = map_size;
        return 0;
    }
    mem_total += 0x300;
    pal7d848 = malloc(0x300);
    if (pal7d848 == NULL) {
        if (edited)
            logerr("sel_combat_pal failed");
        mem_need = 0x300;
        return 0;
    }
    mem_total += 0x300;
    pal7d84c = malloc(0x300);
    if (pal7d84c == NULL) {
        if (edited)
            logerr("sel_pal failed");
        mem_need = 0x300;
        return 0;
    }
    mem_total += 0x300;
    pal7d850 = malloc(0x300);
    if (pal7d850 == NULL) {
        if (edited)
            logerr("spare_pal failed");
        mem_need = 0x300;
        return 0;
    }
    mem_total += 0x300;
    v7d858 = malloc(0x300);
    if (v7d858 == NULL) {
        if (edited)
            logerr("dum_pal failed");
        mem_need = 0x300;
        return 0;
    }
    mem_total += 0xfa00;
    screen0 = malloc(0xfa00);
    if (screen0 == NULL) {
        if (edited)
            logerr("Picbufs[0] Failed");
        mem_need = 0xfa00;
        return 0;
    }
    A_v7ed14 = screen0;
    v7ec98 = screen0;
    mem_total += 0xabe0;
    p6a97c = malloc(0xabe0);
    if (p6a97c == NULL) {
        if (edited)
            logerr("picbufs[1] failed");
        mem_need = 0xabe0;
        return 0;
    }
    mem_total += 0x13880;
    screen2 = malloc(0x13880);
    if (screen2 == NULL) {
        if (edited)
            logerr("Picbufs[2] Failed");
        mem_need = 0x13880;
        return 0;
    }
    mem_total += 0x15c6;
    icons = malloc(0x15c6);
    if (icons == NULL) {
        if (edited)
            logerr("Icons sp Failed");
        mem_need = 0x15c6;
        return 0;
    }
    mem_total += 0x1900;
    hogdata = malloc(0x1900);
    if (hogdata == NULL) {
        if (edited)
            logerr("Weapons sp Failed");
        mem_need = 0x1900;
        return 0;
    }
    mem_total += 0x1458;
    crackdata = malloc(0x1458);
    if (crackdata == NULL) {
        if (edited)
            logerr("crack sp Failed");
        mem_need = 0x1458;
        return 0;
    }
    mem_total += ent_size;
    ent_mem = malloc(ent_size);
    if (ent_mem == NULL) {
        if (edited)
            logerr("ingame sprites failed");
        mem_need = ent_size;
        return 0;
    }
    mem_total += effect_size;
    effect_mem = malloc(effect_size);
    if (effect_mem == NULL) {
        if (edited)
            logerr("effects Failed");
        mem_need = effect_size;
        return 0;
    }
    mem_total += 0x300;
    v7d710 = malloc(0x300);
    if (v7d710 == NULL) {
        if (edited)
            logerr("tmp_pal Failed");
        mem_need = 0x300;
        return 0;
    }
    mem_total += 0x300;
    p7d718 = malloc(0x300);
    if (p7d718 == NULL) {
        if (edited)
            logerr("pp Failed");
        mem_need = 0x300;
        return 0;
    }
    mem_total += 0x300;
    cycle_pal = malloc(0x300);
    if (cycle_pal == NULL) {
        if (edited)
            logerr("cpl Failed");
        mem_need = 0x300;
        return 0;
    }
    mem_total += 0x300;
    main_pal = malloc(0x300);
    if (main_pal == NULL) {
        if (edited)
            logerr("menu_pal Failed");
        mem_need = 0x300;
        return 0;
    }
    mem_total += 0x1ffe;
    wfont = malloc(0x1ffe);
    if (wfont == NULL) {
        if (edited)
            logerr("font1_ptr Failed");
        mem_need = 0x1ffe;
        return 0;
    }
    mem_total += 0xf40;
    ofont = malloc(0xf40);
    if (ofont == NULL) {
        if (edited)
            logerr("font2_ptr Failed");
        mem_need = 0xf40;
        return 0;
    }
    mem_total += 0x2240;
    ofont3 = malloc(0x2240);
    if (ofont3 == NULL) {
        if (edited)
            logerr("s_font Failed");
        mem_need = 0x2240;
        return 0;
    }
    mem_total += 0xb6e0;
    anidata = malloc(0xb6e0);
    if (anidata == NULL) {
        if (edited)
            logerr("gigdat failed");
        mem_need = 0xb6e0;
        return 0;
    }
    mem_total += 0xebc;
    ofont2 = malloc(0xebc);
    if (ofont2 == NULL) {
        if (edited)
            logerr("Logo failed");
        mem_need = 0xebc;
        return 0;
    }
    mem_total += 0x10a0;
    ajdata = malloc(0x10a0);
    if (ajdata == NULL) {
        if (edited)
            logerr("aj Failed");
        mem_need = 0x10a0;
        return 0;
    }
    mem_total += 0x10a0;
    pufdata = malloc(0x10a0);
    if (pufdata == NULL) {
        if (edited)
            logerr("puf Failed");
        mem_need = 0x10a0;
        return 0;
    }
    mem_total += 0xe60;
    handledata = malloc(0xe60);
    if (handledata == NULL) {
        if (edited)
            logerr("handle Failed");
        mem_need = 0xe60;
        return 0;
    }
    mem_total += 0x4c56;
    lapdata = malloc(0x4c56);
    if (lapdata == NULL) {
        if (edited)
            logerr("lap_sp Failed");
        mem_need = 0x4c56;
        return 0;
    }
    mem_total += 0x168;
    sparkdata = malloc(0x168);
    if (sparkdata == NULL) {
        if (edited)
            logerr("orig_spark Failed");
        mem_need = 0x168;
        return 0;
    }
    mem_total += 0x3964;
    genef = malloc(0x3964);
    if (genef == NULL) {
        if (edited)
            logerr("genef Failed");
        mem_need = 0x3964;
        return 0;
    }
    medal_pic = malloc(0xf3c);
    mem_total += 0xf3c;
    if (medal_pic == NULL) {
        if (edited)
            logerr("Little maps failed");
        mem_need = 0xf3c;
        return 0;
    }
    map_pic = malloc(0xf3c);
    mem_total += 0xf3c;
    if (map_pic == NULL) {
        if (edited)
            logerr("Little maps save SP failed");
        mem_need = 0xf3c;
        return 0;
    }
    if (edited)
        fprintf(errlog, "tot malloc=%d\n", mem_total);
    return 1;
}

/* 0x341d8: waits for a key, in text mode */
void waitkey(void)
{
    while (kbhit())
        getch();
    printf("    \n");
    printf("Press any key when ready..\n");
    getch();
}

/* 0x34208: the karts of the intro, that drive away */
void players_ahead(void)
{
    short c, k, n;
    int d;

    for (curdriver = players, drv = 0; drv <= 7; drv++) {
        if (curdriver->to_line != 1) {
            curdriver++;
            continue;
        }
        d = abs(view_y - curdriver->y);
        c = 0xa0;
        if (d > 1000) {
            curdriver->to_line = 2;
            curdriver++;
            continue;
        }
        k = (d - 0x7c) / 0x46;
        if (k < 0)
            k = 0;
        if (k > 9)
            k = 9;
        spr_y = tb6bd00[d];
        p7d838 = tab6e470[k];
        sprptr = faces[drv].img[4];
        p7d764 = p7d838;
        p7d838 += 2;
        spr_w = *p7d764++;
        spr_h = *p7d764;
        spr_y -= spr_h;
        if (spr_y > 0xc7) {
            curdriver++;
            continue;
        }
        c -= spr_w >> 1;
        clipy = 0;
        if (spr_h - 1 + spr_y > 0xc7) {
            n = spr_h - 1 + spr_y - 0xc7;
            spr_h -= n;
            if (spr_h <= 0) {
                curdriver++;
                continue;
            }
            clipy = 4 * n;
        }
        spr_x = c;
        spr_draw_scaled();
        curdriver++;
    }
}

/* 0x343a0: a picture at a distance d, for the intro */
void pic_at(int d, int lift, short x)
{
    short k, y; int n, c;
    c = d;
    if (c) ;

    k = (d - 0x7c) / 0x46;
    if (k < 0)
        k = 0;
    MATCH_KEEP(short, k);
    if (k > 9)
        k = 9;
    { short v_ = tb6bd00[c];
    MATCH_KEEP(short, spr_y);
    spr_y = v_; }
    if (k) ;
    p7d838 = tab6e470[k];
    sprptr = screen2;
    clipy = 0;
    p7d764 = p7d838;
    p7d838 += 2;
    spr_w = *p7d764++;
    spr_h = *p7d764;
    spr_y -= spr_h;
    spr_y -= lift;
    spr_x = x - (spr_w >> 1);
    spr_draw_scaled();
}

/* 0x34458: which version this is, and the first screen */
void release_check(void)
{
    char lines[10][40];
    short n, y;
    short i;
    char *pal;

    strcpy(lines[1], "WACKY WHEELS VERSION 1.1");
    file_found = datfind("42.GAM");
    if (!file_found) {
        file_found = datfind("20.GAM");
        if (!file_found) {
            upgrade_lock = 1;
            edition = 1;
        } else {
            upgrade_lock = 0;
            edition = 2;
        }
    } else {
        upgrade_lock = 0;
        edition = 3;
    }
    if (upgrade_lock) {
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
    for (i = 1; i <= n; i = 1 + i) {
        print_at(center_x(strlen(lines[i]) * 8), y, lines[i], 0);
        y += 10;
    }
    strcpy(lines[1], "COPYRIGHT BEAVIS-SOFT 1994");
    print_at(center_x(strlen(lines[1]) * 8), 0xa0, lines[1], 0);
    print_at(center_x(strlen("PRESS FIRE") * 8), 0xb8, "PRESS FIRE", 0);
    page_show();
    if (key_f10) {
        screenshot();
        if (key_f10)
            while (key_f10)
                ;
    }
    if (!skip_intro) {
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

void grab32(void);

/* 0x347b4: the ground of the intro */
void tiles_setup(void)
{
    int i, j, k, row;
    char *p, *base;

    spr_w = 0x20;
    spr_h = 0x20;
    spr_y = 0;
    p = tiles_mem;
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
    tilep = (int *)tilemap;
    for (j = 0; j <= 0x7f; j++) {
        p = tiles_mem + row * 0x2800;
        base = p;
        k = 0;
        for (i = 0; i <= 0x7f; i++) {
            *tilep++ = (int)p;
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

void vram_clear(void);
void rows_restore(void);

/* 0x348f4: the intro */
void intro(void)
{
    char buf[20];
    int oldmode, first, n, fly;
    short done;
    int y, w, lift, dist, snd, t;
    short i, k, j;
    char *pal;

    after_intro = 1;
    oldmode = demo_state;
    MATCH_KEEP(int, oldmode); /* self-copies: they order the frame slots, see the note */
    MATCH_KEEP(int, oldmode);
    if (skip_intro) {
        kartsets_load(0);
        goto out;
    }
    if (musicon) {
        makepath(buf, "APOGEE");
        datfind(buf);
        {
            void *music = (void *)race_song; /* loaded before datfile */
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
        if (key_f10) {
            screenshot();
            if (key_f10)
                while (key_f10)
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
    demo_state = 1;
    pcx_skip = 0;
    i = page_draw;
    pcx_src = screen0;
    pcx_blit();
    page_draw = i;
    page_show();
    if (key_f10) {
        screenshot();
        if (key_f10)
            while (key_f10)
                ;
    }
    tiles_setup();
    detail_lvl = 1;
    facing = 0x5a0;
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
        if (key_f10) {
            screenshot();
            if (key_f10)
                while (key_f10)
                    ;
        }
        if (!page_draw)
            page_draw = 0x3e80;
        else
            page_draw = 0;
        if (first) {
            MUSIC_ONCE(race_song);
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
            from_x = probe_x;
            from_y = probe_y;
            facing += 0x1e;
            if (facing >= 0x780)
                facing -= 0x780;
            path_pt_scale();
            step_x = from_x - probe_x;
            step_y = from_y - probe_y;
            view_x += step_x;
            ticks2++;
            view_y += step_y;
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
    demo_state = oldmode;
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
    if (key_f10) {
        screenshot();
        if (key_f10)
            while (key_f10)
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
    if (key_f10) {
        screenshot();
        if (key_f10)
            while (key_f10)
                ;
    }
    fade_in((unsigned char *)main_pal);
    ticks = 0;
    while (ticks < 0x3c)
        ;
    page_from = 0x7d00;
    view_y = 0;
    for (curdriver = players, i = 0; i <= 7; i++) {
        curdriver->to_line = 0;
        curdriver->x = view_x;
        curdriver++;
        curdriver[-1].y = view_y + 0x3c;
    }
    players[0].to_line = 1;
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
        if (key_f10) {
            screenshot();
            if (key_f10)
                while (key_f10)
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
        for (curdriver = players, j = 0; j <= 7; j++, curdriver++) {
            done = curdriver->to_line == 2;
            if (curdriver->to_line)
                curdriver->y += 0x1c;
            if (!curdriver->to_line && j == k + 1 && abs(curdriver->y - players[k].y) >= 400) {
                if (sfxon) {
                    if (FX_SoundActive(intro_sound))
                        FX_StopSound(intro_sound);
                    voice_play(snd);
                }
                k++;
                curdriver->to_line = 1;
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

/* 0x352dc: is there a VGA card */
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

/* 0x35324: writes the records of the time trials */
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
    fwrite(trials, 0xe10, 1, f);
    fclose(f);
}

/* 0x3542c: writes the records */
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

/* 0x35534: loads the best of the duck shoot, or makes them */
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

/* 0x35718: writes them */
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

/* 0x357ac: loads all records, or takes the ones that came with the game */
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
        fread(trials, 0xe10, 1, datfile);
        f = fopen(name, "wb");
        fwrite(trials, 0xe10, 1, f);
        fclose(f);
        f = fopen(name, "rb");
    }
    fread(trials, 0xe10, 1, f);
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

/* 0x35b78: puts the cursor of text mode at (x, y), or hides it */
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

void textscreen_show(void);
void cursor_at_x(int x, int y, int show);
#pragma aux cursor_at_x "cursor_at_"

/* 0x35bb0: the last screen, in text mode */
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

struct task *TS_ScheduleTask(void (*f)(struct task *), int rate, int prio, void *data);
void TS_Dispatch(void);
void TS_Terminate(struct task *t);
void MUSIC_Shutdown(void);
void FX_Shutdown(void);
void rowtab_init(void);
void modex_init(void);

void setvmode_x(char mode);
#pragma aux setvmode_x "setvmode_"
short datopen_s(char *name);
#pragma aux datopen_s "datopen_"
short save_config_s(short keep);
#pragma aux save_config_s "save_config_"
short mem_alloc_s(void);
#pragma aux mem_alloc_s "mem_alloc_"

/* 0x35ca4: starts the game: the command line, the settings, the memory, the menu */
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
    net_bad_max = 0x50;
    frame_ticks0 = 0xc;
    countplays = 0;
    skip_intro = 0;
    v7ecdc = 0;
    map_mode = 0;
    musicpaused = 0;
    v7ec78 = 0;
    keys_one = (int)ctl_keys;
    keys_two = (int)ctl_keys + 0xc;
    keytab = (int)ctl_keys;
    player_keys = (int)ctl_keys;
    duck_shoot = 0;
    demo_state = 0;
    v7ea68 = 0;
    netgame = 0;
    linked = 0;
    net_error = 0;
    v7ec54 = 0;
    fade_song = 0;
    music88bcc = 0;
    w88bce = 0;
    MATCH_CUT(v);
    if (datopen_s("WACKY.DAT") == -1) {
        setvmode(3);
        printf("\n");
        printf("Could not find WACKY.DAT \n");
        waitkey_x();
        exit(1);
    }
    datfind("WACKY.ING");
    fread(cfg_game, 0x492, 1, datfile);
    ent_size = *(int *)(cfg_game + 0x18);
    effect_size = *(int *)(cfg_game + 0x14);
    strcpy(savedir, "");
    strcpy(cfgname, "");
    flag = 0;
    MATCH_KEEP(int, flag);
    env = getenv("APOGEECD");
    if (env) {
        MATCH_KEEP(char *, env);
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
        fread(cfg_game, 0x492, 1, f);
        fread(ctl_keys, 0x18, 1, f);
        fread(cfg_setup, 0x630, 1, f);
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
    MATCH_KEEP(int, flag);
    MATCH_KEEP(int, flag);
    if (flag)
        waitkey_x();
    v88c78 = 0;
    kfe0_684f0 = 0;
    kfe0_685f4 = 0;
    edited = 0;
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
            skip_intro = 1;
        if (!strcmp(argv[v], "/1"))
            frame_ticks0 = 0xc;
        if (!strcmp(argv[v], "/2"))
            frame_ticks0 = 6;
        if (!strcmp(argv[v], "/3"))
            frame_ticks0 = 0;
        if (!strcmp(argv[v], "/DEBUG")) {
            printf("Debug ON\n");
            edited = 1;
        }
    }
    kfe0_685f4 = kfe0_684f0;
    powers_kept0 = kfe0_684f0;
    powers_kept1 = kfe0_684f0;
    setvmode_x(3);
    r.w.ax = 0x1a00;
    int386(0x10, &r, &r);
    flag = r.h.al == 0x1a;
    MATCH_KEEP(int, flag);
    if (!flag) {
        printf("WACKY WHEELS requires a VGA card you do not seem to have one\n");
        exit(1);
    }
    fade_step_alias = 4;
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
    if (edited || v7ec78)
        errlog = fopen("ERR.LOG", "wt");
    if (v7ec78)
        printf("Trace on\n");
    if (!mem_alloc_s()) {
nomem:
        setvmode(3);
        printf("Insufficient memory/Allocation failure. ");
        printf("Allocated %d bytes\n", mem_total - mem_need);
        printf("Needed a further %d bytes \n", mem_need);
        printf("Please execute HELP_ME.EXE for possible solutions.\n");
        waitkey_x();
        exit(1);
    }
    if (!sound_init())
        exit(1);
    com_delay0 = w775e6;
    if (com_delay0 < 0 || com_delay0 > 0x63)
        com_delay0 = 0;
    ticks = 0;
    ticks2 = 0;
    racetime = 0;
    ticks3 = 0;
    task_ticks = TS_ScheduleTask(tick_task, 0x88, 1, (void *)&ticks);
    task_race = TS_ScheduleTask(tick_task, 10, 1, (void *)&racetime);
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
    file_found = datfind("VEL.TAB");
    if (!file_found && edited)
        logerr("vel.tab");
    fread(speeds_slow, 0x190, 1, datfile);
    datfind("VEL2.TAB");
    fread(speeds_fast, 0x190, 1, datfile);
    for (bad = 0; bad <= 199; bad++)
        speeds[bad] = speeds_slow[bad];
    file_found = datfind("VIEW");
    if (!file_found && edited)
        logerr("view");
    fread(tb6b7f8, 0x500, 1, datfile);
    file_found = datfind("SLP");
    if (!file_found && edited)
        logerr("slp");
    fread(slp6e858, 0x1e00, 1, datfile);
    cycle4_pal = cycle_pal + 0x87;
    dac_count = 0x100;
    palptr = v7d858;
    dac_first = 0;
    setvmode_keep(0x13);
    dac_load();
    modex_init();
    pal = cycle_pal;
    MATCH_KEEP(char *, pal);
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
    sky_first = 0xa7d00;
    sky_from_last = 0xa7d50;
    sky_from_first = 0xa7da0;
    sky_last = 0xa7df0;
    sky_at = 0xa7d50;
    sky2_at = 0xa7d50;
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
    if (upgrade_lock) {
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
        if (key_f10_alias) {
            screenshot();
            while (key_f10_alias != 0)
                ;
        }
        fade_in((unsigned char *)pal7d850);
        wait_release(0);
        wait_input(1);
    }
    fade_song = 1;
    palptr = pal7d850;
    getpalette();
    fade_out(pal7d850);
    TS_Terminate(task_ticks);
    TS_Terminate(task_race);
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
    if (edited)
        fclose(errlog);
    if (upgrade_lock)
        end_screen("WWSW.BIN");
    else
        end_screen("WWREG.BIN");
    if (datfile)
        fclose(datfile);
    exit(0);
}

