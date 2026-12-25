/* ---- 0x2e238..0x2e3f4: demo recording and playback (v7d998 1 = record, 2/3 = play). The
 * recording is the .MAC file (one control byte per frame, demo_rec); playback reads the .BMC
 * entry, runs of (count, control byte) at 0x7d9a0. */
#pragma pack(1)
struct demorun { short n; unsigned char k; };
#pragma pack()
extern struct demorun demo7d9a0[];
#pragma aux demo7d9a0 "_arr7d9a0"
extern int v7d994, v7e564;
extern FILE *v7eb68;
extern unsigned char v88cca;

/* 0x2e238, 145 bytes (caller 0x30f77): record: opens <level>.MAC for writing; play: first run. */
void demo_start(void)
{
    if (v7d998 == 1) {
        strcpy((char *)lit7d7b8, (char *)lit7d770);
        strcat((char *)lit7d7b8, ".MAC");
        v7eb68 = fopen((char *)lit7d7b8, "wb");
        return;
    }
    v7d994 = 0;
    v7e564 = demo7d9a0[0].n;
}

/* 0x2e2cc, 75 bytes (no caller found): loads the runs of DAT entry name. */
void demo_load(char *name)
{
    short n;
    int m;

    datfind(name);
    fread(&n, 2, 1, datfile);
    m = n * 3;
    fread(demo7d9a0, m, 1, datfile);
}

/* 0x2e318, 47 bytes (no caller found): packs this frame's controls and appends them.
 * differs: only the call displacement to netkeys_pack (the near misses before it are 4 bytes
 * shorter here in total); the code is identical. */
void demo_rec(void)
{
    netkeys_pack();
    v88cca = keys_out;
    fwrite(&v88cca, 1, 1, v7eb68);
}

/* 0x2e348, 169 bytes (no caller found): sets this frame's controls from the current run.
 * MATCH (2026-12-23): `if (v) ;` leaves no code but ends the basic block, and 9.5b's scheduler works block
 * by block (findings/compiler.md "The scheduler's rule"). That the original had such a test is SPECULATIVE. 
 * Here the store to v88cca must stay with the copy before the first mask (0x2e35f-0x2e367). */
void demo_play(void)
{
    unsigned char k, j;

    k = demo7d9a0[v7d994].k;
    j = k;
    v88cca = k;
    if (k)
        ;                           /* no code; cuts the block, see the note */
    ctl_left = j & 1;
    ctl_right = k & 2;
    btn_go = k & 4;
    btn_fire = k & 8;
    btn_brake = k & 0x10;
    btn_hop = k & 0x20;
    v88cec = k & 0x40;
    if (--v7e564 <= 0) {
        v7d994++;
        v7e564 = demo7d9a0[v7d994].n;
    }
    keys_in = k;
}

/* ---- 0x2e3f4, 172 bytes (no caller found): pads menu rows 1..n with spaces to the length of
 * row a. */
void rows_pad(int a, int n)
{
    int len, i;

    len = strlen(menu_rows[a]);
    for (i = 1; i <= n; i++)
        while (strlen(menu_rows[i]) < len)
            strcat(menu_rows[i], " ");
}

/* ---- 0x2e4b8, 4080 bytes: the TIME TRIAL hall of fame for track b of group a (1..3 bronze /
 * silver / gold, 4..6 bonus). With show set (after a time trial, caller 0x31e98) the six lap
 * times of the run (laptimes) and the race time v7eccc are shown first; a best lap that makes
 * the top four, or a race time at least as good as the record, asks for a name (enter_name)
 * and goes into the book, trial70730[(a - 1) * 5 + b - 1]. Records are marked with a blinking
 * pointer (gn7eae4) until fire / Esc / a joystick button. The menu calls (0x1911f, 0x1d6ca)
 * only show the book.
 * MATCH. ny and my are plain `y - 10`: the compiler makes the stepped copies itself (0x2ec8b, 0x2eb0a). The music starts
 * through MUSIC_ONCE (0x2e728). The loop counters are shared: i is the counter of the two searches and the blink flag, j that of
 * the shift loop, the lap list and the hall of fame; only `at` is on its own. That this sharing is the original's is likely, not
 * certain. The self-copies give i, pos and nx the weight that puts the variables in the game's stack slots: they emit no code,
 * and what the original had in their place is not known. */
struct trialrec {
    char lapname[4][20];
    int lap[4];
    char racename[20];
    int race;
};
extern struct trialrec trial70730[];
#pragma aux trial70730 "_arr70730"
void trial_write(int n);
void print_at_s(short x, short y, char *s, short mode);
#pragma aux print_at_s "print_at_"

void trial_book(int a, int b, int show)
{
    int at;
    int j;
    char title[0x50];
    int idx;
    int newlap;
    int bestlap;
    int oy;
    int pos;
    int ry;
    int ox;
    char buf[0x50];
    char num[0x50];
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
    palptr = pal7d850;
    getpalette();
    entered = 0;
    fade_out(pal7d850);
    pcx_skip = 0;
    page_draw = 0;
    pcx_src = screen0;
    pcx_blit();
    page_draw = 0;
    switch (a) {
    case 1:
        { int k_ = i; i = k_; }       /* emits nothing, see above; so do the next five */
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
    if (records_engine == 1)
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
            { int k_ = pos; pos = k_; }
            if (best > laptimes[i]) {
                bestlap = i;
                best = laptimes[i];
            }
        }
        for (i = 0; i <= 3; i++) {
            if (best <= trial70730[idx].lap[i]) {
                pos = i;
                break;
            }
        }
        if (pos == -1) {
            bestlap = pos;
            if (v7eccc <= trial70730[idx].race)
                pos = 6;
        }
        if (pos != -1) {
            MUSIC_ONCE(v7c64c);
            enter_name(name, "TIME TRIAL - HALL OF FAME!", 15);
            palptr = pal7d850;
            getpalette();
            fade_out(pal7d850);
            pcx_skip = 0;
            page_draw = 0;
            pcx_src = screen0;
            pcx_blit();
            page_draw = 0;
            entered = 1;
            if (v7eccc <= trial70730[idx].race) {
                trial70730[idx].race = v7eccc;
                strcpy(trial70730[idx].racename, name);
                newrace = 1;
            }
            if (pos != 6) {
                for (at = 0; at <= 3; at++) {
                    if (best <= trial70730[idx].lap[at]) {
                        if (at != 3)
                        for (j = 3; j >= at + 1; j--) {
                            trial70730[idx].lap[j] = trial70730[idx].lap[j - 1];
                            strcpy(trial70730[idx].lapname[j], trial70730[idx].lapname[j - 1]);
                        }
                        newlap = at;
                        trial70730[idx].lap[at] = best;
                        strcpy(trial70730[idx].lapname[at], name);
                        break;
                    }
                }
            }
        }
    }
    page_draw = 0;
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
        time_str(v7eccc, num);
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
        strcpy(buf, trial70730[idx].lapname[j]);
        strcat(buf, " ");
        time_str(trial70730[idx].lap[j], num);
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
    strcat(buf, trial70730[idx].racename);
    strcat(buf, " ");
    time_str(trial70730[idx].race, num);
    strcat(buf, num);
    spr_x = center_x(strlen(buf) * 8);
    print_at_s(spr_x, y, buf, 0);
    rx = spr_x + 2;
    ry = y - 10;
    if (!show) {
        strcpy(buf, "SEE IF YOU CAN BEAT THESE!");
        y = 0x9e;
        spr_x = center_x(strlen(buf) * 8);
        print_at_s(spr_x, y, buf, 0);
        strcpy(buf, "PRESS FIRE");
        y = 0xb4;
        spr_x = center_x(strlen(buf) * 8);
        print_at_s(spr_x, y, buf, 0);
    }
    { int k_ = nx; nx = k_; }
    { int k_ = nx; nx = k_; }
    { int k_ = nx; nx = k_; }
    { int k_ = nx; nx = k_; }
    page_draw = 0;
    if (entered)
        trial_write(engine);
    if (cursong != v7c658)
        music_start(v7c658, 1);
    page_from = 0;
    page_to = 0x7d00;
    first = 1;
    page_copy();
    i = 0;
    page_from = 0x7d00;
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
        sprptr = gn7eae4;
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
        if (key88ccd) {
            screenshot();
            if (key88ccd)
                while (key88ccd)
                    ;
        }
        if (first) {
            first = 0;
            v7d854 = main_pal;
            fade_in((unsigned char *)main_pal);
            if (!newlap) {
                strcpy(title, "YOU HAVE THE BEST LAP TIME EVER!");
                screen_keep();
                msgbox(title, 0);
                ticks = 0;
                ticks2 = 0;
                while (ticks <= 0x12c)
                    ;
                screen_back();
                if (newrace != -1) {
                    strcpy(title, "AND THE BEST RACE TIME EVER!");
                    screen_keep();
                    msgbox(title, 0);
                    ticks = 0;
                    ticks2 = 0;
                    while (ticks <= 0x12c)
                        ;
                    screen_back();
                }
            } else if (newrace != -1) {
                strcpy(title, "YOU HAVE THE BEST RACE TIME EVER!");
                screen_keep();
                msgbox(title, 0);
                ticks = 0;
                ticks2 = 0;
                while (ticks <= 0x12c)
                    ;
                screen_back();
            }
        }
        if (page_draw == 0)
            page_draw = 0x3e80;
        else
            page_draw = 0;
        do {
            v88cec = 0;
            done = 0;
            btn_go = 0;
            btn_fire = 0;
            btn_brake = 0;
            btn_hop = 0;
            player_keys = keys_one;
            buttons_poll();
            if (key_select)
                done = 1;
            if (last_scan == 1) {
                done = 1;
                v88cec = 1;
            }
            if (key88ccd) {
                screenshot();
                if (key88ccd)
                    while (key88ccd)
                        ;
            }
            if (btn_go || btn_fire || btn_brake || btn_hop)
                done = 1;
        } while (ticks < 0x22 && !done);
    } while (!done);
    while (last_scan == 1)
        ;
    wait_release(0);
    palptr = pal7d850;
    getpalette();
    fade_out(pal7d850);
    page_draw = 0;
    page_show();
    if (key88ccd) {
        screenshot();
        if (key88ccd)
            while (key88ccd)
                ;
    }
}

