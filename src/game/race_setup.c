/* race_setup.c: everything that is set and loaded for a race */

/* 0x16ca0: speeds and turns for the engine */
void engine_set(void)
{
    short i;

    switch (detail_lvl) {
    case 1:
        turn_fast = 40;
        break;
    case 2:
        turn_fast = 36;
        break;
    case 3:
        turn_fast = 32;
        break;
    default:
        break;
    }
    if (shoot_out != 0 || duck_shoot != 0)
        turn_fast = 36;
    turn_hop = 120;
    i = race_engine;
    turn_slow = turn_fast >> 1;
    if (i == 2) {
        for (i = 0; i <= 199; i++)
            speeds[i] = speeds_fast[i];
    } else {
        for (i = 0; i <= 199; i++)
            speeds[i] = speeds_slow[i];
    }
    frame_ticks = frame_ticks0;
}

void duck_targets(void);

/* 0x16d68: puts driver a on the driving line b points behind the one before; face: the part of the line for the first */
void grid_place(int a, int b, int face)
{
    int i;

    if (a <= 1) {
        curline = &trklines[(short)face];
        players[1].line_part = face;
        players[1].direction = curline->direction;
        i = (int)curline->pts;
        players[1].line_left = curline->n;
        players[1].line_at = i;
    } else {
        curline = &trklines[players[a - 1].line_part];
        players[a].direction = curline->direction;
        players[a].line_at = players[a - 1].line_at;
        players[a].line_left = players[a - 1].line_left;
        players[a].line_part = players[a - 1].line_part;
        for (i = 1; i <= b; i++) {
            players[a].x = *(short *)players[a].line_at;
            players[a].line_at += 2;
            players[a].y = *(short *)players[a].line_at;
            players[a].line_at += 2;
            if (--players[a].line_left == 0) {
                if (++players[a].line_part > nlines)
                    players[a].line_part = 0;
                curline = &trklines[players[a].line_part];
                players[a].direction = curline->direction;
                players[a].line_at = (int)curline->pts;
                players[a].line_left = curline->n;
            }
        }
    }
}

void drivers_reset(void);

/* 0x16eac: when all targets are shot: the next level */
void duck_check(void)
{
    int cnt, i;

    cnt = 0;
    for (i = 1; i <= nplayers; i++)
        if (players[i].touched == 2 && players[i].fall_frame == 4)   /* +2, not place */
            cnt++;
    if (cnt >= nplayers) {
        nplayers += 2;
        duck_level++;
        if (nplayers > 18)
            nplayers = 18;
        drivers_reset();
    }
}

void srand(unsigned);
int rand(void);

/* 0x16f24: puts the drivers at random places on the line */
void grid_random(void)
{
    int r, m, i, c;

    nplayers = nplayers_all;
    c = 0x104;
    m = racetime;
    MATCH_CUT(m);
    if (m < nlines)
        m = nlines;
    srand(m);
    do {
        r = rand();
    } while (r < 0 || r > nlines);
    for (i = 1; i <= nplayers; i++)
        grid_place(i, c, r);
}

#pragma intrinsic(abs)

/* 0x16f90: all drivers as at the start of a race */
void drivers_reset(void)
{
    short k, d, bx, dy;
    int j;
    short dx;

    if (duck_shoot) {
        {
            short me = myplayer;

            grid[0] = me;
        }
        for (drv = 0; drv <= 23; drv++) {
            players[drv].pace = 2;
            players[drv].smoke = 0;
            players[drv].smoke_step = 0;
            players[drv].fall_frame = 0;
            players[drv].shots_out = 0;
            players[drv].in_water = 0;
            players[drv].hit = 0;
            players[drv].to_line = 0;
            if (drv <= 7) {
                players[drv].line_part = 0;
                players[drv].x = order_a[drv];
                players[drv].y = order_b[drv];
                players[drv].direction = trklines[0].direction;
            }
            for (j = 0; j <= 1; j++) {
                players[drv].glance[j] = 0;
                players[drv].may_glance[j] = 0;
            }
            players[drv].touched = 0;
            players[drv].cell = 0;
            players[drv].place = 0;
            players[drv].lap = 0;
            players[drv].speed = cpu_speed;
        }
        grid_random();
        duck_targets();
    } else {
        if (!shoot_out) {
            k = 4;
            bx = order_a[0] + 80;
            for (d = 1; d <= 8; d++) {
                order_a[k] = bx;
                order_b[k] = order_b[0];
                bx -= 20;
                k--;
                if (k < 0)
                    k = 7;
            }
        }
        for (drv = 0; drv <= 7; drv++) {
            players[drv].pace = 0;
            players[drv].smoke = 0;
            players[drv].smoke_step = 0;
            players[drv].fall_frame = 0;
            players[drv].shots_out = 0;
            players[drv].in_water = 0;
            players[drv].hit = 0;
            players[drv].to_line = 0;
            for (j = 0; j <= 1; j++) {
                players[drv].glance[j] = 0;
                players[drv].may_glance[j] = 0;
            }
            players[drv].x = order_a[drv];
            players[drv].y = order_b[drv];
            players[drv].direction = trklines[0].direction;
            players[drv].line_part = 0;
            dy = abs(finish_y - players[drv].y);
            dx = abs(finish_x - players[drv].x);
            players[drv].line_left = trklines[0].n - dy;
            players[drv].line_at = (int)(trklines[0].pts + dy * 2);
            if (players[drv].x < finish_x)
                players[drv].to_line = 3;
            if (players[drv].x > finish_x)
                players[drv].to_line = 4;
            players[drv].touched = 0;
            players[drv].cell = 0;
            players[drv].place = 0;
            players[drv].lap = 0;
            MATCH_KEEP(short, dx);
            MATCH_KEEP(short, dx);
            players[drv].line_off = dx;
            players[drv].face = grid[drv];
        }
        j = 0;
        bx = cpu_top;
        d = bx + 60;
        d += j;
        players[7].fast_frames = 60 + j;
        players[6].fast_frames = 58 + j;
        players[5].fast_frames = 50 + j;
        players[4].fast_frames = 40 + j;
        players[3].fast_frames = 34 + j;
        players[2].fast_frames = 30 + j;
        players[1].fast_frames = 28 + j;
        players[0].fast_frames = 22 + j;
        for (drv = 7; drv >= 0; drv--) {
            players[drv].speed = bx;
            players[drv].fast_speed = d;
            d -= 10;
        }
        players[7].start_frames = 24;
        players[6].start_frames = 24;
        players[5].start_frames = 24;
        players[4].start_frames = 24;
        players[3].start_frames = 24;
        players[2].start_frames = 24;
        players[1].start_frames = 24;
        players[0].start_frames = 24;
        dx = cpu_top - 4;
        for (drv = 7; drv >= 0; drv--) {
            players[drv].start_speed = dx;
            dx -= 10;
        }
    }
}

/* ---- my DAT player record load (0x173C4) */

#define SET ((struct animset *)setp)
#define PTRS(t) ((char **)(t))
#define BY_VIEW(t) ((char *(*)[2])(t))          /* image tables with a column per view (cur_player) */

void faces_load(void);

/* 0x173c4: the pictures of the animals of this computer's players */
void faces_load(void)
{
    int i, n, m;
    char *p;

    set_onep = (int)(size_t)set_one;
    set_twop = (int)(size_t)set_two;
    if (cur_player == 0) {
        datfind(face_files + myplayer * 12);
        {
            void *buf = (void *)(size_t)face_mem;

            fread(buf, faces[myplayer].size, 1, datfile);
        }
        set_now = set_onep;
    } else {
        set_now = (int)(size_t)set_two;
        p = (char *)(size_t)face_mem + 4256;
        datfind(face_files + myplayer * 12);
        fread(p, 4256, 1, datfile);
        for (i = 0; i <= 1; i++) {
            faces[9].img[12 + i] = faces[myplayer].img[12 + i];
            faces[9].img[14 + i] = faces[myplayer].img[14 + i];
        }
        for (i = 0; i <= 1; i++) {
            faces[myplayer].img[12 + i] = p;
            p += 1064;
        }
        for (i = 0; i <= 1; i++) {
            faces[myplayer].img[14 + i] = p;
            p += 1064;
        }
    }
    setp = set_now;
    SET->img = (int)faces[myplayer].img[1];
    setp += 8;
    SET->img = (int)faces[myplayer].img[2];
    setp += 8;
    SET->img = (int)faces[myplayer].img[3];
    setp += 8;
    SET->img = (int)faces[myplayer].img[5];
    setp += 8;
    SET->img = (int)faces[myplayer].img[6];
    setp += 8;
    SET->img = (int)faces[myplayer].img[7];
    setp = set_now;
    SET->n = 17;
    setp += 8;
    SET->n = 10;
    setp += 8;
    SET->n = 0;
    setp += 8;
    SET->n = 18;
    setp += 8;
    SET->n = 8;
    setp += 8;
    SET->n = 1;
    for (i = 0; i <= 7; i++)
        PTRS(up_anim_mem + 4)[i] = faces[myplayer].img[16 + i];
    fall_pics = faces[myplayer].fall_n;
    for (i = 1; i <= fall_pics; i++)
        PTRS(fall_anim_mem + 4)[i] = faces[myplayer].img[23 + i];
    lose_pics = faces[myplayer].lose_n;
    n = 0;
    for (i = 4; i >= 0; i--)
        PTRS(lose_anim_less + 4)[n++] = faces[myplayer].img[i];
    for (i = 1; i <= lose_pics; i++)
        PTRS(lose_anim_less + 4)[n++] = faces[myplayer].img[27 + i];
    BY_VIEW(turn_anim)[0][cur_player] = faces[myplayer].img[12];
    BY_VIEW(turn_anim)[1][cur_player] = faces[myplayer].img[13];
    BY_VIEW(turn_anim)[2][cur_player] = faces[myplayer].img[4];
    BY_VIEW(turn_anim)[3][cur_player] = faces[myplayer].img[14];
    BY_VIEW(turn_anim)[4][cur_player] = faces[myplayer].img[15];
    BY_VIEW(skid_anim)[0][cur_player] = faces[myplayer].img[3];
    BY_VIEW(skid_anim)[1][cur_player] = faces[myplayer].img[12];
    BY_VIEW(skid_anim)[2][cur_player] = faces[myplayer].img[13];
    BY_VIEW(skid_anim)[3][cur_player] = faces[myplayer].img[4];
    BY_VIEW(skid_anim)[4][cur_player] = faces[myplayer].img[14];
    BY_VIEW(skid_anim)[5][cur_player] = faces[myplayer].img[15];
    BY_VIEW(skid_anim)[6][cur_player] = faces[myplayer].img[5];
    lose_pics += 5;
    m = 4;
    for (i = 0; i <= 16; i++) {
        BY_VIEW(spin_anim)[i][cur_player] = faces[myplayer].img[m];
        if (++m > 7)
            m = 0;
    }
    BY_VIEW(look_anim)[0][cur_player] = faces[myplayer].img[9];
    BY_VIEW(look_anim)[1][cur_player] = faces[myplayer].img[8];
    BY_VIEW(look_anim)[2][cur_player] = faces[myplayer].img[4];
    BY_VIEW(look_anim)[3][cur_player] = faces[myplayer].img[10];
    BY_VIEW(look_anim)[4][cur_player] = faces[myplayer].img[11];
    BY_VIEW(win_anim)[0][cur_player] = faces[myplayer].img[8];
    BY_VIEW(win_anim)[1][cur_player] = faces[myplayer].img[9];
    BY_VIEW(win_anim)[2][cur_player] = faces[myplayer].img[8];
    BY_VIEW(win_anim)[3][cur_player] = faces[myplayer].img[4];
    BY_VIEW(win_anim)[4][cur_player] = faces[myplayer].img[10];
    BY_VIEW(win_anim)[5][cur_player] = faces[myplayer].img[11];
    BY_VIEW(win_anim)[6][cur_player] = faces[myplayer].img[10];
    BY_VIEW(win_anim)[7][cur_player] = faces[myplayer].img[4];
    win_pics = 8;
    if (cur_player != 0)
        for (i = 0; i <= 1; i++) {
            faces[myplayer].img[12 + i] = faces[9].img[12 + i];
            faces[myplayer].img[14 + i] = faces[9].img[14 + i];
        }
}

/* 0x17888: a text in the middle, on both pages; y 0 means 96 */
void shadow_text(char *s, short y)
{
    int save;
    int x;

    save = page_draw;
    page_draw = PAGE_ONE;
    x = (320 - (short)((int)strlen(s) * 8)) / 2;
    if (y == 0)
        y = 96;
    print_at((short)x, y, s, 0);
    page_draw = PAGE_TWO;
    print_at((short)x, y, s, 0);
    page_draw = save;
}

void track_load(void);
void effects_load(void);
int wait_input(short mode);
void duck_screen(int after);
void songs_pick(void);
void horizon_upload(void);

/* 0x17928: loads everything for a race */
void race_load(void)
{
    char numbuf[0x50];
    char msg[0x50];
    short bmcn;
    int t;
    short r;
    int n, edx;
    int eax;
    short mp;

    net_calls = 0;
    byte_timeout = 1088;
    noise_timeout = 680;
    bonus_won = 0;
    if (shoot_out || two_race) {
        split_screen = 1;
        if (netgame)
            split_screen = link_split;
        if (split_screen) {
            p2offset = 100;
            view_on[0] = 1;
            view_on[1] = 1;
            goto setdone;
        }
        p2offset = 0;
        if (netgame != HOST) {
            view_on[0] = 0;
            view_on[1] = 1;
            goto setdone;
        }
    } else {
        p2offset = 0;
        split_screen = 0;
    }
    view_on[0] = 1;
    view_on[1] = 0;
setdone:;
    if (shoot_out == 0 && duck_shoot == 0) {
        eax = split_screen ? (int)(size_t)lapdata + 5742 : (int)(size_t)lapdata;
        edx = 0;
        do {
            edx += 16;
            WI(placeic_c - 12 + edx) = eax;  eax += 638;
            WI(placeic_c - 8 + edx) = eax;  eax += 638;
            WI(placeic_c - 4 + edx) = eax;  eax += 638;
            WI(placeic_c + edx) = eax;  eax += 638;
        } while (edx != 32);
    }
    switch ((short)race_cup + cup_offset - 1) {
    case 0:
        strcpy((char *)medal_file, "BRONZEM.SP");
        bonus_won = 1;
        track = cup_race;
        if (bonus_race) {
            strcpy((char *)medal_file, "SILVERM.SP");
            track = 7;
        }
        break;
    case 1:
        strcpy((char *)medal_file, "SILVERM.SP");
        track = cup_race + 5;
        break;
    case 2:
        strcpy((char *)medal_file, "GOLDM.SP");
        track = cup_race + 10;
        break;
    case 3:
        strcpy((char *)medal_file, "BONUSB.SP");
        track = cup_race + 21;
        break;
    case 4:
        strcpy((char *)medal_file, "BONUSS.SP");
        track = cup_race + 26;
        break;
    case 5:
        strcpy((char *)medal_file, "BONUSG.SP");
        track = cup_race + 31;
        break;
    }
    songs_pick();
    if (shoot_out == 0 && duck_shoot == 0) {
        if (demo_state) {
            if (demo_state == DEMO_IDLE)
                strcpy(msg, " LOADING DEMO ");
            else
                strcpy(msg, " LOADING ");
        } else {
            strcpy(msg, " LOADING");
            if (cup_race == 5) {
                if (bonus_race) {
                    strcat(msg, " BONUS! ");
                    strcpy((char *)racename, "BONUS");
                } else {
                    strcat(msg, " FINAL ");
                    strcpy((char *)racename, "FINAL");
                }
            } else {
                itoa(cup_race, numbuf, 10);
                strcpy((char *)racename, "RACE ");
                strcat((char *)racename, numbuf);
                strcat(msg, " RACE ");
                strcat(msg, numbuf);
                strcat(msg, (char *)lit600a0);
            }
        }
    } else
        strcpy(msg, "LOADING ZONE");
    page_show();
    if (key_f10) {
        screenshot();
        if (key_f10)
            while (key_f10)
                ;
    }
    msgbox(msg, 0);
    track_load();
    effects_load();
    cur_player = 0;
    if (shoot_out == 0 && two_race == 0) {
        faces_load();
    } else {
        faces_load();
        cur_player = 1;
        mp = myplayer;            /* kept in dx across the call */
        myplayer = player_two;
        faces_load();
        MATCH_CUT(mp);
        myplayer = mp;
    }
    if (demo_state == 0 || demo_state == DEMO_IDLE) {
        if (duck_shoot == 0) {
            pcx_load((char *)shrink_file, 2);
            palptr = screen_pal;
            getpalette();
            fade_out(screen_pal);
            pcx_skip = 0;
            pcx_src = screen2;
            page_draw = PAGE_ONE;
            pcx_blit();
            page_draw = PAGE_ONE;
        }
        if (duck_shoot)
            duck_screen(0);
        file_found = datfind((char *)par_file);
        fread(screen2, 25600, 1, datfile);
        if (demo_state == 0 || demo_state == DEMO_IDLE) {
            page_src = screen2;
            horizon_upload();
        }
        page_from = PAGE_ONE;
        page_to = PAGE_TWO;
        page_copy();
        page_draw = PAGE_ONE;
        page_show();
        if (key_f10) {
            screenshot();
            if (key_f10)
                while (key_f10)
                    ;
        }
        if (demo_state != DEMO_IDLE && bonus_race == 0)
            fade_in((unsigned char *)next_pal);
    }
    escaped = 0;
    if (demo_state)
        goto demo;
    if (bonus_race)
        goto music;
    if (netgame == 0) {
        r = wait_input(1);
        escaped = r;
        if (r)
            return;
        goto music;
    }
    page_draw_kept = page_draw;
    page_from_kept = page_from;
    page_to_kept = page_to;
    page_to = PAGE_KEEP;
    page_draw = page_shown;
    page_from = page_shown;
    page_copy();
    if (netgame == HOST) {
        msgbox("PRESS FIRE", 0);
        r = wait_input(1);
        chat_out = 0;
        escaped = r;
        if (r)
            keys_out = 126;
        else
            keys_out = 1;
        net_error = net_key(keys_out, chat_out, 0);
        if (net_error == 0) {
            t = ticks;
            while (ticks - t < 60)
                ;
            if (escaped)
                return;
        }
    } else {
        msgbox("WAITING FOR PLAYER ONE TO PRESS FIRE", 0);
        net_error = net_key(0, 0, 0);
        t = ticks;
        while (ticks - t < 60)
            ;
        if (keys_in == 126 && net_error == 0) {
            page_from = PAGE_KEEP;
            page_draw = page_shown;
            page_to = page_shown;
            page_copy();
            page_from = page_from_kept;
            page_to = page_to_kept;
            page_draw = page_draw_kept;
            screen_keep();
            msgbox("REMOTE PRESSED ESCAPE", 0);
            ticks = 0;
            ticks2 = 0;
            while (ticks <= 300)
                ;
            screen_back();
            escaped = 1;
            return;
        }
    }
    page_from = PAGE_KEEP;
    page_draw = page_shown;
    page_to = page_shown;
    page_copy();
    page_from = page_from_kept;
    page_to = page_to_kept;
    page_draw = page_draw_kept;
    if (net_error == 0)
        goto music;
    screen_keep();
    msgbox("EXCESSIVE ERRORS!!", 0);
    ticks = 0;
    ticks2 = 0;
    while (ticks <= 300)
        ;
    screen_back();
    escaped = 1;
    return;
demo:
    if (demo_state == DEMO_PLAY || demo_state == DEMO_IDLE) {
        strcpy((char *)file_name, (char *)track_name);
        strcat((char *)file_name, ".BMC");
        datfind((char *)file_name);
        readdat(&bmcn, 2);
        readdat((char *)((char *)demo_runs), bmcn * 3);
    }
music:
    if (musicon && demo_state != DEMO_PLAY) {
        if (shoot_out || duck_shoot)
            r = zone;
        else {
            r = cup_race - 1;
        }
        datfind(((char *)song_files) + r * 14);
        edx = WI(((char *)datdir) + 14 + datidx * 22);
        if (cursong == race_song) {
            if (MUSIC_SongPlaying())
                MUSIC_StopSong();
        }
        {
            void *buf = (void *)race_song;

            fread(buf, edx, 1, datfile);
        }
    }
}

