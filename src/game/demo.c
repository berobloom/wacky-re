/* demo.c: demos, and the records of the time trials */

#pragma pack(1)
#pragma pack()

/* 0x2e238: starts to record or play a demo */
void demo_start(void)
{
    if (demo_state == DEMO_RECORD) {
        strcpy((char *)file_name, (char *)track_name);
        strcat((char *)file_name, ".MAC");
        demo_out = fopen((char *)file_name, "wb");
        return;
    }
    demo_at = 0;
    demo_left = demo_runs[0].n;
}

/* 0x2e2cc: loads a demo */
void demo_load(char *name)
{
    short n;
    int m;

    datfind(name);
    fread(&n, 2, 1, datfile);
    m = n * 3;
    fread(demo_runs, m, 1, datfile);
}

/* 0x2e318: records a frame. Nobody calls it */
void demo_rec(void)
{
    netkeys_pack();
    demo_keys = keys_out;
    fwrite(&demo_keys, 1, 1, demo_out);
}

/* 0x2e348: plays a frame. Nobody calls it */
void demo_play(void)
{
    unsigned char k, j;

    k = demo_runs[demo_at].k;
    j = k;
    demo_keys = k;
    MATCH_CUT(k);
    ctl_left = j & 1;
    ctl_right = k & 2;
    btn_go = k & 4;
    btn_fire = k & 8;
    btn_brake = k & 0x10;
    btn_hop = k & 0x20;
    esc_now = k & 0x40;
    if (--demo_left <= 0) {
        demo_at++;
        demo_left = demo_runs[demo_at].n;
    }
    keys_in = k;
}

/* 0x2e3f4: makes n rows of a menu as long as row a */
void rows_pad(int a, int n)
{
    int len, i;

    len = strlen(menu_rows[a]);
    for (i = 1; i <= n; i++)
        while (strlen(menu_rows[i]) < len)
            strcat(menu_rows[i], " ");
}

void trial_write(int n);
void print_at_s(short x, short y, char *s, short mode);
#pragma aux print_at_s "print_at_"

/* 0x2e4b8: the records of a track; show: after a race, with the player's times */
void trial_book(int a, int b, int show)
{
    int at;
    int j;
    char title[80];
    int idx;
    int newlap;
    int bestlap;
    int oy;
    int pos;
    int ry;
    int ox;
    char buf[80];
    char num[80];
    int my;
    int mx;
    int i;
    int best;
    int ny;
    int entered;
    char name[20];
    int y;
    int nx;
    int done;
    int newrace;
    int first;
    int rx;

    pcx_load("ORDER.PCX", 0);
    palptr = screen_pal;
    getpalette();
    entered = 0;
    fade_out(screen_pal);
    pcx_skip = 0;
    page_draw = PAGE_ONE;
    pcx_src = screen0;
    pcx_blit();
    page_draw = PAGE_ONE;
    switch (a) {
    case 1:
        MATCH_KEEP(int, i);
        strcpy(title, "BRONZE WHEELS. TRACK ");
        idx = b;
        break;
    case 2:
        strcpy(title, "SILVER WHEELS. TRACK ");
        idx = b + 5;
        break;
    case 3:
        strcpy(title, "GOLD WHEELS. TRACK ");
        idx = b + 10;
        break;
    case 4:
        strcpy(title, "BONUS BRONZE . TRACK ");
        idx = b + 15;
        break;
    case 5:
        strcpy(title, "BONUS SILVER. TRACK ");
        idx = b + 20;
        break;
    case 6:
        strcpy(title, "BONUS GOLD. TRACK ");
        idx = b + 25;
        break;
    }
    idx--;
    itoa(b, num, 10);
    strcat(title, num);
    if (records_engine == ENGINE_FAST)
        strcat(title, ". 12HP");
    else
        strcat(title, ". 6HP");
    pos = -1;
    newrace = -1;
    newlap = -1;
    bestlap = -1;
    if (show) {
        best = laptimes[0];
        for (i = 0; i <= 5; i++) {
            MATCH_KEEP(int, pos);
            if (best > laptimes[i]) {
                bestlap = i;
                best = laptimes[i];
            }
        }
        for (i = 0; i <= 3; i++) {
            if (best <= trials[idx].lap[i]) {
                pos = i;
                break;
            }
        }
        if (pos == -1) {
            bestlap = pos;
            if (total_time <= trials[idx].race)
                pos = 6;
        }
        if (pos != -1) {
            MUSIC_ONCE(song_win);
            enter_name(name, "TIME TRIAL - HALL OF FAME!", 15);
            palptr = screen_pal;
            getpalette();
            fade_out(screen_pal);
            pcx_skip = 0;
            page_draw = PAGE_ONE;
            pcx_src = screen0;
            pcx_blit();
            page_draw = PAGE_ONE;
            entered = 1;
            if (total_time <= trials[idx].race) {
                trials[idx].race = total_time;
                strcpy(trials[idx].racename, name);
                newrace = 1;
            }
            if (pos != 6) {
                for (at = 0; at <= 3; at++) {
                    if (best <= trials[idx].lap[at]) {
                        if (at != 3)
                        for (j = 3; j >= at + 1; j--) {
                            trials[idx].lap[j] = trials[idx].lap[j - 1];
                            strcpy(trials[idx].lapname[j], trials[idx].lapname[j - 1]);
                        }
                        newlap = at;
                        trials[idx].lap[at] = best;
                        strcpy(trials[idx].lapname[at], name);
                        break;
                    }
                }
            }
        }
    }
    page_draw = PAGE_ONE;
    y = 8;
    spr_x = center_x(strlen(title) * 11);
    wtext(spr_x, y, title, 0);
    y += 20;
    if (show) {
        for (j = 0; j <= 5; j++) {
            strcpy(buf, "LAP ");
            itoa(j + 1, num, 10);
            strcat(buf, num);
            strcat(buf, " - ");
            time_str(laptimes[j], num);
            strcat(buf, num);
            print_at_s(center_x(strlen(buf) * 8), y, buf, 0);
            if (bestlap == j) {
                mx = spr_x + 2;
                my = y - 10;
            }
            y += 10;
        }
        strcpy(buf, "RACE - ");
        time_str(total_time, num);
        strcat(buf, num);
        y += 6;
        print_at_s(center_x(strlen(buf) * 8), y, buf, 0);
        y += 16;
    }
    strcpy(buf, "TIME TRIAL HALL OF FAME");
    spr_x = center_x(strlen(buf) * 11);
    wtext(spr_x, y, buf, 0);
    y += 20;
    if (!show) {
        strcpy(buf, "TOP FOUR LAP TIMES");
        spr_x = center_x(strlen(buf) * 11);
        wtext(spr_x, y, buf, 0);
        y += 20;
    }
    for (j = 0; j <= 3; j++) {
        strcpy(buf, trials[idx].lapname[j]);
        strcat(buf, " ");
        time_str(trials[idx].lap[j], num);
        strcat(buf, num);
        spr_x = center_x(strlen(buf) * 8);
        print_at_s(spr_x, y, buf, 0);
        if (j == newlap) {
            nx = spr_x + 2;
            ny = y - 10;
        }
        y += 10;
    }
    y += 10;
    if (!show) {
        strcpy(buf, "BEST TIME FOR ENTIRE RACE");
        spr_x = center_x(strlen(buf) * 11);
        wtext(spr_x, y, buf, 0);
        y += 20;
        strcpy(buf, "");
    } else {
        strcpy(buf, "RACE - ");
    }
    strcat(buf, trials[idx].racename);
    strcat(buf, " ");
    time_str(trials[idx].race, num);
    strcat(buf, num);
    spr_x = center_x(strlen(buf) * 8);
    print_at_s(spr_x, y, buf, 0);
    rx = spr_x + 2;
    ry = y - 10;
    if (!show) {
        strcpy(buf, "SEE IF YOU CAN BEAT THESE!");
        y = 158;
        spr_x = center_x(strlen(buf) * 8);
        print_at_s(spr_x, y, buf, 0);
        strcpy(buf, "PRESS FIRE");
        y = 180;
        spr_x = center_x(strlen(buf) * 8);
        print_at_s(spr_x, y, buf, 0);
    }
    MATCH_KEEP(int, nx);
    MATCH_KEEP(int, nx);
    MATCH_KEEP(int, nx);
    MATCH_KEEP(int, nx);
    page_draw = PAGE_ONE;
    if (entered)
        trial_write(engine);
    if (cursong != song_menu2)
        music_start(song_menu2, 1);
    page_from = PAGE_ONE;
    page_to = PAGE_BACK;
    first = 1;
    page_copy();
    i = 0;
    page_from = PAGE_BACK;
    wait_release(0);
    do {
        ticks = 0;
        page_to = page_draw;
        page_copy();
        if (i) {
            oy = ox = 2;
            i = 0;
        } else {
            i = 1;
            oy = ox = 0;
        }
        spr_w = 12;
        spr_h = 13;
        sprptr = arrow_pic;
        if (newlap != -1) {
            spr_x = nx - ox;
            spr_y = oy + ny;
            spr_draw();
        }
        if (bestlap != -1) {
            spr_x = mx - ox;
            spr_y = my + oy;
            spr_draw();
        }
        if (newrace != -1) {
            spr_x = rx - ox;
            spr_y = ry + oy;
            spr_draw();
        }
        page_show();
        if (key_f10) {
            screenshot();
            if (key_f10)
                while (key_f10)
                    ;
        }
        if (first) {
            first = 0;
            fade_pal = main_pal;
            fade_in((unsigned char *)main_pal);
            if (!newlap) {
                strcpy(title, "YOU HAVE THE BEST LAP TIME EVER!");
                screen_keep();
                msgbox(title, 0);
                ticks = 0;
                ticks2 = 0;
                while (ticks <= 300)
                    ;
                screen_back();
                if (newrace != -1) {
                    strcpy(title, "AND THE BEST RACE TIME EVER!");
                    screen_keep();
                    msgbox(title, 0);
                    ticks = 0;
                    ticks2 = 0;
                    while (ticks <= 300)
                        ;
                    screen_back();
                }
            } else if (newrace != -1) {
                strcpy(title, "YOU HAVE THE BEST RACE TIME EVER!");
                screen_keep();
                msgbox(title, 0);
                ticks = 0;
                ticks2 = 0;
                while (ticks <= 300)
                    ;
                screen_back();
            }
        }
        if (page_draw == PAGE_ONE)
            page_draw = PAGE_TWO;
        else
            page_draw = PAGE_ONE;
        do {
            esc_now = 0;
            done = 0;
            btn_go = 0;
            btn_fire = 0;
            btn_brake = 0;
            btn_hop = 0;
            player_keys = keys_one;
            buttons_poll();
            if (key_select)
                done = 1;
            if (last_scan == KEY_ESC) {
                done = 1;
                esc_now = 1;
            }
            if (key_f10) {
                screenshot();
                if (key_f10)
                    while (key_f10)
                        ;
            }
            if (btn_go || btn_fire || btn_brake || btn_hop)
                done = 1;
        } while (ticks < 34 && !done);
    } while (!done);
    while (last_scan == KEY_ESC)
        ;
    wait_release(0);
    palptr = screen_pal;
    getpalette();
    fade_out(screen_pal);
    page_draw = PAGE_ONE;
    page_show();
    if (key_f10) {
        screenshot();
        if (key_f10)
            while (key_f10)
                ;
    }
}

