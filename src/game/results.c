/* ---- 0x2b270, 744 bytes: the leader board between races (caller 0x2c1fb in 0x2bff0):
 * " LEADER BOARD AFTER " + the race name (0x6aa68) centred at y 4 (11 px per character), two
 * POINTS headers, then places 1..nplayers + 1 from the sorted table 0x799d8 (score, player) in
 * two columns of four, 0x26 apart: the name padded to 8, the two-digit score and the face. The
 * own player's (myplayer) and, in split screen, the second player's (v88c6a) place is returned
 * through the pointers (x, y, player, place) instead of drawing the face, for the caller.
 * i is an int read as short (`cmp word ptr`), so its slot 0x5c lies under row's 0x60: slots go to the smaller types
 * first, from the top down, and a short i would get the higher one. `row = 0x32` stands in the title's block, before
 * that call (the scheduler's tie). Three pointer self-copies are weight stand-ins. */
struct standing { short score, player; int f04; };
extern struct standing standings[];
#pragma aux standings "_arr799d8"
extern char racename[];
#pragma aux racename "_arr6aa68"

void leaderboard(short *x, short *y, short *who, short *place, short *x2, short *y2, short *who2, short *place2)
{
    char buf[0x28];
    char name[0x28];
    int i;
    int row;
    short draw;
    short p;
    int col;

    strcpy(buf, " LEADER BOARD AFTER ");
    strcat(buf, racename);
    strcat(buf, " ");
    { int x_ = (0x140 - (int)strlen(buf) * 0xb) / 2; row = 0x32; wtext((short)x_, 4, buf, 0); }
    strcpy(buf, "POINTS");
    wtext(0x37, 0x22, buf, 0);
    wtext(0xdf, 0x22, buf, 0);
    for (i = 1; (short)i <= nplayers + 1; i++) {
        p = standings[(short)i].player;
        { short v = standings[(short)i].score; itoa(v, buf, 10); }
        if (buf[1] == 0) {
            buf[1] = buf[0];
            buf[2] = 0;
            buf[0] = '0';
        }
        col = (short)i <= 4 ? 2 : 0xaa;
        if ((short)i == 5)
            row = 0x32;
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
            { short *c_ = y; y = c_; } *y = spr_y;
            *who = p;
            *place = i;
            draw = 0;
        }
        if (splitscreen && p == v88c6a) {
            { short *c_ = x2; x2 = c_; } *x2 = spr_x;
            *y2 = spr_y;
            { short *c_ = who2; who2 = c_; } *who2 = p;
            *place2 = (short)i;
            draw = 0;
        }
        if (draw) {
            spr_w = 0x26;
            sprptr = faces[p].img[0];
            spr_h = 0x1c;
            spr_draw();
        }
        row += 0x26;
    }
}

/* ---- 0x2b558, 143 bytes: n as two digits (leading 0) in the 0x16 x 0x1d font 0x6e350 at
 * (x, y), 0x16 apart; spr_x ends after the second digit (caller 0x2b86c in 0x2b5e8). */
extern char *font6e350[];
#pragma aux font6e350 "_arr6e350"

void bigdigits(int x, int y, int n)
{
    char buf[0xc];

    itoa(n, buf, 10);
    if (buf[1] == 0) {
        buf[1] = buf[0];
        buf[2] = 0;
        buf[0] = '0';
    }
    spr_w = 0x16;
    spr_h = 0x1d;
    spr_x = x;
    spr_y = y;
    sprptr = font6e350[(unsigned char)buf[0]];
    spr_draw();
    sprptr = font6e350[(unsigned char)buf[1]];
    spr_x += 0x16;
    spr_draw();
    spr_x += 0x16;
}

/* ---- 0x2b5e8, 1518 bytes: the Duck Shoot screen on ORDER.PCX (callers 0x17e41, 0x31142).
 * With after set (the shoot is over) the score v7edb4 enters the four-place hall of fame
 * 0x6e768 if it reaches a place (jingle v7c64c, enter_name, the lower places move down) and
 * is shown big; before it the two-line instructions. Then the two drivers' faces (v7ec70
 * facing right, v7ec6c left), THE WACKY DUCK TOP SHOOTERS with the table, after the shoot
 * the race song v7c658 again, PRESS FIRE, fade_in and wait_input. Without after the function
 * returns right after the table (0x2bad6 `je` to the epilogue 0x2bbc9): no PRESS FIRE, no fade,
 * no wait - CONFIRMED by the bytes (the caller does the rest).
 * MATCH (2026-12-23): MUSIC_ONCE, music_start(x, 0) with a block's end after its arguments (0x2b692-0x2b699). */
struct hiscore { char name[0x14]; int score; };
extern struct hiscore duckfame[4];
#pragma aux duckfame "_arr6e768"
extern int v7c64c;
extern int i7ec70;
#pragma aux i7ec70 "_v7ec70"

void duck_screen(int after)
{
    char buf[0x50];
    char name[0x28];
    char num[0x50];
    int i, j, found, y;
    short x;
    int w;

    pcx_load("ORDER.PCX", 2);
    palptr = pal7d850;
    getpalette();
    fade_out(pal7d850);
    pcx_skip = 0;
    page_draw = 0;
    pcx_src = screen2;
    pcx_blit();
    page_draw = 0;
    if (after) {
        found = 0;
        for (i = 0; i <= 3; i++) {
            if (v7edb4 >= duckfame[i].score) {
                found = 1;
                break;
            }
        }
        if (found) {
            MUSIC_ONCE(v7c64c);
            enter_name(name, "DUCK SHOOT HALL OF FAME", 0xf);
            palptr = pal7d850;
            getpalette();
            fade_out(pal7d850);
            pcx_skip = 0;
            page_draw = 0;
            pcx_src = screen2;
            pcx_blit();
            page_draw = 0;
            for (i = 0; i <= 3; i++) {
                if (v7edb4 >= duckfame[i].score) {
                    if (i != 3) {
                        for (j = 3; j >= i + 1; j--) {
                            duckfame[j].score = duckfame[j - 1].score;
                            strcpy(duckfame[j].name, duckfame[j - 1].name);
                        }
                    }
                    duckfame[i].score = v7edb4;
                    strcpy(duckfame[i].name, name);
                    break;
                }
            }
        }
        strcpy(buf, "YOUR DUCK SCORE");
    } else
        strcpy(buf, "THE WACKY DUCK SHOOT");
    wtext((0x140 - (int)strlen(buf) * 0xb) / 2, 0xa, buf, 0);
    if (after)
        bigdigits(0x8a, 0x3c, v7edb4);
    else {
        strcpy(buf, "YOU HAVE TWO MINUTES TO");
        w = (0x140 - (int)strlen(buf) * 8) / 2;
        print_at(w, 0x1e, buf, 0);
        strcpy(buf, "BLAST AS MANY DUCKS AS YOU CAN!");
        w = (0x140 - (int)strlen(buf) * 8) / 2;
        print_at(w, 0x28, buf, 0);
    }
    spr_y = 0x3c;
    spr_w = 0x26;
    spr_h = 0x1c;
    sprptr = faces[i7ec70].img[7];
    spr_x = 0x4c;
    spr_draw();
    sprptr = faces[i7ec6c].img[1];
    spr_x = 0xcd;
    spr_draw();
    strcpy(buf, "THE WACKY DUCK TOP SHOOTERS");
    wtext((0x140 - (int)strlen(buf) * 0xb) / 2, 0x6e, buf, 0);
    y = 0x82;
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
        x = (0x140 - (int)strlen(buf) * 8) / 2;
        print_at(x, (short)y, buf, 0);
        y += 0xa;
    }
    if (!after)
        return;                         /* 0x2bad6: the intro call ends here - no PRESS FIRE, no fade */
    if (cursong != v7c658)
        music_start(v7c658, 1);
    strcpy(buf, "PRESS FIRE");
    w = (0x140 - (int)strlen(buf) * 8) / 2;
    print_at(w, 0xb4, buf, 0);
    page_show();
    if (key88ccd) {
        screenshot();
        while (key88ccd)
            ;
    }
    fade_in((unsigned char *)v7d854 = main_pal);
    wait_input(0);
    palptr = pal7d850;
    getpalette();
    fade_out(pal7d850);
    escaped = 0;
}

/* ---- 0x2bbd8, 1045 bytes: the two-player overall winner on ORDER.PCX (caller 0x31468 in
 * 0x30aae): the scores cars[0/1].fc0 capped at hits_target; the higher one (myplayer for car 0,
 * v88c6a for car 1) IS THE OVERALL WINNER! with the face, or YOU HAVE BOTH DRAWN! with both.
 * PRESS FIRE (the net second player waits for player one); in a net game the fire is
 * exchanged with net_key (player one sends 1), EXCESSIVE ERRORS! on failure. */
void overall_winner(void)
{
    char buf[0x50];
    int i, w, t;

    if (cursong != v7c658)
        music_start(v7c658, 1);
    net_calls = 0;
    byte_timeout = 0x440;
    noise_timeout = 0x2a8;
    pcx_load("ORDER.PCX", 0);
    palptr = pal7d850;
    getpalette();
    fade_out(pal7d850);
    pcx_skip = 0;
    page_draw = 0;
    pcx_src = screen0;
    pcx_blit();
    page_draw = 0;
    for (i = 0; i < 2; i++) {
        if (cars[i].fc0 > hits_target)
            cars[i].fc0 = hits_target;
    }
    if (cars[0].fc0 == cars[1].fc0)
        w = 0xff;
    else if (cars[0].fc0 > cars[1].fc0)
        w = myplayer;
    else
        w = v88c6a;
    if (w == 0xff)
        strcpy(buf, "YOU HAVE BOTH DRAWN!");
    else {
        strcpy(buf, driver_names[w]);
        strcat(buf, " IS THE OVERALL WINNER!");
    }
    print_at((short)((0x140 - (int)strlen(buf) * 8) / 2), 0x36, buf, 0);
    if (w == 0xff) {
        spr_y = 0x56;
        spr_w = 0x26;
        spr_h = 0x1c;
        sprptr = faces[myplayer].img[0];
        spr_x = 0x78;
        spr_draw();
        sprptr = faces[v88c6a].img[0];
        spr_x += 0x28;
        spr_draw();
    } else {
        spr_y = 0x56;
        spr_w = 0x26;
        spr_h = 0x1c;
        sprptr = faces[w].img[0];
        spr_x = 0x8d;
        spr_draw();
    }
    strcpy(buf, "PRESS FIRE");
    if (netgame && netgame != 1)
        strcpy(buf, "WAITING FOR PLAYER ONE TO PRESS FIRE");
    print_at((short)((0x140 - (int)strlen(buf) * 8) / 2), 0xb4, buf, 0);
    page_show();
    if (key88ccd) {
        screenshot();
        while (key88ccd)
            ;
    }
    fade_in((unsigned char *)v7d854 = main_pal);
    if (netgame) {
        byte_timeout = 0xaa0;
        noise_timeout = 0x2a8;
        ctl_left = 0;
        ctl_right = 0;
        ctl_up = 0;
        ctl_down = 0;
        btn_go = 0;
        btn_fire = 0;
        btn_brake = 0;
        btn_hop = 0;
        if (netgame == 1)
            wait_input(0);
        chat_out = 0;
        keys_out = 0;
        if (netgame == 1)
            keys_out = 1;
        net_error = net_key(keys_out, chat_out, 0);
        t = ticks;
        while (ticks - t < 0x2c)
            ;
        if (net_error) {
            screen_keep();
            msgbox("EXCESSIVE ERRORS!", 0);
            ticks = 0;
            ticks2 = 0;
            while (ticks <= 0x12c)
                ;
            screen_back();
        }
    } else
        wait_input(0);
    palptr = pal7d850;
    getpalette();
    fade_out(pal7d850);
}

/* ---- 0x2bff0, 4722 bytes: after a race (callers 0x315fa, 0x31e01 in 0x30aae). The points
 * players[].f1e / face go to standings[1..] (0x799d8), sorted by score with rec_swap, and
 * leaderboard draws them on ORDER.PCX; the own (and split-screen second) face then talks
 * (faces[].img[0..7]) until fire (net: exchanged with net_key). After the last race (v88b88 5):
 * the places with equal scores are grouped onto the three rostrum steps (two in a two-player
 * game; a player not on it stands left / right), or with a bonus track won (race_class 3, v7ed98)
 * three showlines lines and v7ec80 = 1. Else THE ROSTRUM on WIN.PCX: the karts drop in
 * (sp6a538 frames, phase 1), then stand as faces, the own kart animated (kd7b378) and the side
 * ones (kd7b238), a duck (sp7c800) walks to the winner, and the flags (gn7eb24[g]) rise on
 * each step with voice 0x17; fire ends it (the own winner first goes to scores_screen).
 * MATCH (2026-12-24). The fire test leaves early (`if (!btn_go) continue;` 0x2d1f1), so scores_screen needs no second
 * look at btn_go. `w = 0xc` stands twice (0x2c311): assigned once it is folded into the compare. Which counter shares
 * which variable is one of several solutions, not evidence of the original's; the self-copy of n and the empty test
 * before MUSIC_ONCE are stand-ins. */
struct ptgroup { int n; int pl[10]; };
extern char *flags7eb24[];
extern volatile char ctl_left_v, ctl_right_v, ctl_up_v, ctl_down_v;    /* written by the keyboard handler; */
#pragma aux ctl_left_v "_ctl_left"                              /* volatile here keeps the game's */
#pragma aux ctl_right_v "_ctl_right"                              /* re-test of netgame after the */
#pragma aux ctl_up_v "_ctl_up"                              /* stores (global volatile loses */
#pragma aux ctl_down_v "_ctl_down"                              /* a match elsewhere) */
#pragma aux flags7eb24 "_gn7eb24"
struct podium { short x, y, n; short pl[10]; short g, gx, gy, gyend, done; };
extern char *v7d858;
extern short v88bec;
void scores_screen(void);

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
    short pod2;
    short j1;
    char buf[0x28];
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
    if (cursong != v7c658)
        music_start(v7c658, 1);
    j3 = nplayers + 1;
    npod = (j3 != 2) + 2;
    for (k1 = 1; k1 <= 8; k1++)
        grp[k1].n = 0;
    for (i1 = 0; i1 <= nplayers; i1++) {
        standings[i1 + 1].score = players[i1].f1e;
        standings[i1 + 1].player = players[i1].face;
        if (splitscreen) {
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
    palptr = pal7d850;
    getpalette();
    fade_out(pal7d850);
    page_draw = 0;
    pcx_skip = 0;
    page_draw = 0;
    pcx_src = screen0;
    pcx_blit();
    page_draw = 0;
    leaderboard(&x, &y, &who, &place, &x2, &y2, &who2, &place2);
    page_from = 0;
    page_to = 0x7d00;
    page_copy();
    w = 0xc;
    frame = 0;
    sprptr = faces[who].img[0];
    spr_w = 0x26;
    spr_x = x;
    spr_h = 0x1c;
    spr_y = y;
    spr_draw();
    if (splitscreen) {
        sprptr = faces[who2].img[0];
        spr_w = 0x26;
        spr_x = x2;
        spr_h = 0x1c;
        spr_y = y2;
        spr_draw();
    }
    page_show();
    if (key88ccd) {
        screenshot();
        while (key88ccd)
            ;
    }
    page_draw = 0x3e80;
    fade_in((unsigned char *)v7d854 = main_pal);
    page_from = 0x7d00;
    ticks = 0;
    ticks2 = 0;
    w = 0xc;
    for (;;) {
        ticks = 0;
        page_to = page_draw;
        page_copy();
        spr_x = x;
        spr_y = y;
        spr_w = 0x26;
        sprptr = faces[who].img[frame];
        spr_h = 0x1c;
        spr_draw();
        if (splitscreen) {
            spr_x = x2;
            spr_y = y2;
            spr_w = 0x26;
            sprptr = faces[who2].img[frame];
            spr_h = 0x1c;
            spr_draw();
        }
        player_keys = keys_one;
        ctl_setup(0);
        buttons_poll();
        if (key_select)
            btn_go = 1;
        if (netgame) {
            byte_timeout = 0x220;
            noise_timeout = 0x2a8;
            if (netgame != 1) {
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
            if (netgame == 1) {
                if (btn_go)
                    keys_out = 1;
                else
                    keys_out = 0;
            }
            net_error = net_key(keys_out, chat_out, 0);
            if (netgame != 1 && keys_in == 1)
                btn_go = 1;
            if (net_error) {
                screen_keep();
                msgbox("EXCESSIVE ERRORS!", 0);
                ticks = 0;
                ticks2 = 0;
                while (ticks <= 0x12c)
                    ;
                screen_back();
                goto done;
            }
        }
        page_show();
        if (key88ccd) {
            screenshot();
            while (key88ccd)
                ;
        }
        if (page_draw == 0)
            page_draw = 0x3e80;
        else
            page_draw = 0;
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
        page_draw = 0;
        pcx_blit();
        page_from = 0;
        page_to = 0x3e80;
        page_draw = save;
    }
    page_copy();
    page_draw = 0;
    page_show();
    if (key88ccd) {
        screenshot();
        while (key88ccd)
            ;
    }
    if (v88b88 != 5)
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
    pod2 = mypod = 0;
    for (dy = 1; dy <= 5; dy++)
        pods[dy].n = 0;
    for (k3 = 1; k3 <= npod; k3++) {
        pods[k3].n = grp[k3].n;
        for (j3 = 1; j3 <= pods[k3].n; j3++) {
            pods[k3].pl[j3] = grp[k3].pl[j3];
            tick = pods[k3].pl[j3];
            if (pods[k3].pl[j3] == myplayer)
                mypod = k3;
            if (tick == v88c6a)
                pod2 = k3;
        }
        pods[k3].done = 0;
    }
    pods[4].n = 0;
    pods[5].n = 0;
    if (mypod == 0) {
        pods[4].n = 1;
        pods[4].x = 0xa;
        pods[4].y = 0x9e;
        pods[4].pl[1] = myplayer;
    }
    if (splitscreen && pod2 == 0) {
        pods[5].n = 1;
        pods[5].x = 0x110;
        pods[5].y = 0x9e;
        pods[5].pl[1] = v88c6a;
    }
    if (mypod && v7ec80 != 2 && race_class == 3 && v7ed98 && !splitscreen) {
        strcpy(str7c854, " YOU HAVE WON THE RIGHT TO ENTER ");
        strcpy(str7c890, " THE BONUS TRACK! THIS GIVES YOU ");
        strcpy(str7c8cc, " THE CHANCE TO GET MORE POINTS!! ");
        showlines(3, 0, 0x220);
        v7ec80 = 1;
        goto done;
    }
    pods[1].x = 0x8e;
    pods[1].y = 0x96;
    pods[2].x = 0x55;
    pods[2].y = 0x92;
    pods[3].x = 0xc5;
    pods[3].y = 0x8f;
    for (k4 = 1; k4 <= npod; k4++) {
        n = (pods[k4].n - 1) * 0x1c;
        { short c = n; n = c; }
        pods[k4].gx = pods[k4].x + 0xb;
        pods[k4].gy = 0;
        pods[k4].gyend = pods[k4].y - n;
        pods[k4].gyend -= 0xb;
    }
strcpy(buf, "THE ROSTRUM");
    pods[1].g = 2;
    pods[2].g = 1;
    pods[3].g = 0;
    v88c5a = 0;
    x = (0x140 - (int)strlen(buf) * 8) / 2;
    dx = 0;
    dy = 0xaa;
    print_at(x, 0x3c, buf, 0);
    ticks = 0;
    ticks2 = 0;
    pcx_load("WIN.PCX", 0);
    pp = v7d858;
    datfind("WIN.PCX");
    seekdat(telldat() + datsize() - 0x300);
    readdat(pp, 0x300);
    pal_6bit_x(pp);
    while (ticks < 0x190)
        ;
    palptr = pal7d850;
    getpalette();
    fade_out(pal7d850);
    pcx_skip = 0;
    {
        short save;
        pcx_src = screen0;
        save = page_draw;
        page_draw = 0;
        pcx_blit();
        page_from = 0;
        page_to = 0x7d00;
        page_draw = save;
    }
    page_copy();
    fade_in((unsigned char *)v7d858);
    music88bcc = 0;
    if (npod) ;
    MUSIC_ONCE(v7c64c);
    page_draw = 0x3e80;
    phase = 1;
    page_from = 0x7d00;
    ticks = 0;
    ticks2 = 0;
    frame = 0;
    tick = 0;
    dstate = 0;
    v88bec = (race_cup - 1) * 2;
    dt = 0;
    ft = 0;
    songdone = 0;
    if (!musicon)
        songdone = 1;
    voice_play(0x12);
    for (;;) {
    v7e724 = ticks;
page_to = page_draw;
        page_copy();
        if (musicon && !songdone && !MUSIC_SongPlaying()) {
            songdone = 1;
            music_start(menusong, 1);
        }
        switch (phase) {
        case 1:
            spr_w = 0x26;
            spr_h = 0x1c;
            sprptr = sp6a538[frame];
            for (j5 = 1; j5 <= 5; j5++) {
                spr_y = pods[j5].y;
                spr_x = pods[j5].x;
                for (j4 = 1; j4 <= pods[j5].n; j4++) {
                    spr_draw();
                    spr_y -= 0x1c;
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
            if (tick >= 0x20 && dstate == 0) {
                dstate = 1;
                dfr = 0;
                tick = 0;
                dt = 0;
            }
            spr_w = 0x26;
            spr_h = 0x1c;
            for (k6 = 1; k6 <= 5; k6++) {
                spr_x = pods[k6].x;
                spr_y = pods[k6].y;
                for (j5 = 1; j5 <= pods[k6].n; j5++) {
                    if (!splitscreen && pods[k6].pl[j5] == myplayer)
                        sprptr = (char *)*(curkart->f4e = &kd7b378[frame]);
                    else if (k6 == 4 || k6 == 5) {
                        if (k6 == 4)
                            curkart->f4e = &kd7b238[v88c5a][0];
                        else
                            curkart->f4e = &kd7b238[v88c5a][1];
                        sprptr = (char *)*curkart->f4e;
                    } else
                        sprptr = faces[pods[k6].pl[j5]].img[0];
                    spr_draw();
                    spr_y -= 0x1c;
                }
            }
            if (ft > 2) {
                ft = 0;
                frame++;
            }
            v88c5a++;
            if (frame == v88c52)
                frame = 5;
            if (v88c5a == 8)
                v88c5a = 0;
            if (dstate) {
                sprptr = sp7c800[dfr + v88bec];
                spr_w = 0x1c;
                spr_x = dx;
                spr_h = 0x17;
                spr_y = dy;
                spr_draw();
                if (dt > 1) {
                    dt = 0;
                    dfr++;
                }
                if (dfr == 2)
                    dfr = 0;
                if (dstate == 1) {
                    dx += 0x10;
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
                sprptr = flags7eb24[pods[k7].g];
                spr_w = 0xf;
                spr_x = pods[k7].gx;
                spr_h = 0xd;
                spr_y = pods[k7].gy;
                spr_draw();
                pods[k7].gy += 0xe;
                if (pods[k7].gy >= pods[k7].gyend) {
                    pods[k7].gy = pods[k7].gyend;
                    if (!pods[k7].done)
                        voice_play(0x17);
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
            byte_timeout = 0x220;
            noise_timeout = 0x2a8;
            if (netgame != 1) {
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
            if (netgame == 1) {
                if (btn_go)
                    keys_out = 1;
                else
                    keys_out = 0;
            }
            net_error = net_key(keys_out, chat_out, 0);
            if (netgame != 1 && keys_in == 1)
                btn_go = 1;
            if (net_error) {
                screen_keep();
                msgbox("EXCESSIVE ERRORS!", 0);
                ticks = 0;
                ticks2 = 0;
                while (ticks <= 0x12c)
                    ;
                screen_back();
                for (frame = 0; frame <= 0x2ff; frame++)
                    p7d718[frame] = v7d858[frame];
                goto done;
            }
        }
        page_show();
        if (key88ccd) {
            screenshot();
            while (key88ccd)
                ;
        }
        while (v7e724 + 6 > ticks)
            ;
        dt++;
        ft++;
        tick++;
        if (page_draw == 0)
            page_draw = 0x3e80;
        else
            page_draw = 0;
        if (!btn_go)
            continue;
        if (btn_go && mypod != 1)
            break;
        if (btn_go && splitscreen)
            break;
        if (mypod == 1) {
            scores_screen();
            break;
        }
    }
    for (i4 = 0; i4 <= 0x2ff; i4++)
        p7d718[i4] = v7d858[i4];
done:
    page_draw = 0x3e80;
}

/* ---- 0x2d264, 406 bytes: the result message (caller 0x31896 in 0x30aae) into str6aa18 with
 * v88c48 set and centred at v88b66 (8 px per character): in time trial (race_class 4) TIMES HAVE
 * BEEN RECORDED, else by the place of player v88b7e the line of race v88b88 from the 0x28-byte
 * tables 0x63d44 (1st), 0x63e0c (2nd), 0x63ed4 (3rd). The case bodies keep a dead race_class == 4
 * branch (YOU ARE (TOO) GOOD! TRY A REAL RACE!, except in race 5) that the game also has. */
extern char praise1[][0x28], praise2[][0x28], praise3[][0x28];
#pragma aux praise1 "_arr63d44"
#pragma aux praise2 "_arr63e0c"
#pragma aux praise3 "_arr63ed4"

void result_msg(void)
{
    v88c48 = 1;
    if (race_class == 4)
        strcpy(str6aa18, "TIMES HAVE BEEN RECORDED");
    else {
        switch (players[v88b7e].place) {
        case 1:
            if (race_class == 4) {
                if (v88b88 != 5)
                    strcpy(str6aa18, "YOU ARE TOO GOOD! TRY A REAL RACE!");
            } else
                strcpy(str6aa18, praise1[v88b88 - 1]);
            break;
        case 2:
            if (race_class == 4) {
                if (v88b88 != 5)
                    strcpy(str6aa18, "YOU ARE GOOD! TRY A REAL RACE!");
            } else
                strcpy(str6aa18, praise2[v88b88 - 1]);
            break;
        case 3:
            if (race_class == 4) {
                if (v88b88 != 5)
                    strcpy(str6aa18, "YOU ARE GOOD! TRY A REAL RACE!");
            } else
                strcpy(str6aa18, praise3[v88b88 - 1]);
            break;
        }
    }
    v88b66 = (0x140 - (int)strlen(str6aa18) * 8) / 2;
}

