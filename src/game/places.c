/* places.c: time, the map of the track, the view of player two, places and laps */

/* ---- timers, error log */

/* 0x12490: ticks2 since t */
int since2(int t)
{
    return ticks2 - t;
}

/* 0x124a0: ticks since t */
int since(int t)
{
    return ticks - t;
}

/* 0x124b0: writes a line to ERR.LOG, at once */
void logerr(char *s)
{
    fprintf(errlog, "%s\n", s);
    fclose(errlog);
    errlog = fopen("ERR.LOG", "at+");
}

/* ---- per-track values */

/* 0x124e8: between which headings the boosts and ramps of this track work */
void track_setup(void)
{
    int x, y;

    y = boost_to;
    x = boost_from;
    MATCH_CUT(track);
    switch (track) {
    case 3:
    case 4:
    case 9:
        ramp_from = 0x528;
        ramp_to = 0x618;
        x = 0x528;
        y = 0x618;
        break;
    case 6:
    case 10:
    case 13:
    case 15:
    case 25:
        x = 0x348;
        y = 0x438;
        break;
    case 24:
    case 29:
    case 35:
        x = 0x528;
        y = 0x618;
        break;
    }
    boost_from = x;
    boost_to = y;
}

/* ---- zone test, map cells */

#pragma pack(1)
#pragma pack()

/* 0x125bc: does the kart go the right way for the boost or ramp that it is on */
int in_zone(void)
{
    int r = 0;

    if (curkart->boost) {
        if (facing >= boost_from && facing <= boost_to)
            r = 1;
    } else if (curkart->jump) {
        if (facing >= ramp_from && facing <= ramp_to)
            r = 1;
    }
    return r;
}

/* 0x1260c: the map at (x, y): 0 off the road, else the number of the part, which counts up along the track */
short map_at(short x, short y)
{
    x -= 0x400;
    y -= 0x400;
    if (x < 0 || x > 0x7FF || y < 0 || y > 0x7FF)
        return 0;
    mapp = map + (y >> 5) * 64 + (x >> 5);
    return *mapp;
}

/* 0x12660: the index in the map */
int map_cell(short x, short y)
{
    return (y >> 5) * 64 + (x >> 5);
}

/* ---- swapping the second player's view in and out */

#pragma pack(1)                 /* the game has int f5e at +0x5E: pack(1) confirmed */
#pragma pack()

/* raw short/int at an absolute address (Watcom folds [reg+disp] like the game) */
#define WS(a) (*(short *)((size_t)(size_t)(a)))
#define WU(a) (*(unsigned short *)((size_t)(size_t)(a)))
#define WI(a) (*(int *)((size_t)(size_t)(a)))

/* 0x12678: player two's view and kart become the current ones */
void view2_in(void)
{
    view_x_kept = view_x;
    view_y_kept = view_y;
    myplayer_kept = myplayer;
    sky_kept = sky_at;
    curkart = kart_two;
    view_x = view2_x;
    view_y = view2_y;
    facing = players[1].pos;
    myplayer = player_two;
    sky_at = sky2_at;
    cur_player = 1;
}

/* 0x126f4: keeps the view of player two */
void view2_save(void)
{
    view2_x = view_x;
    view2_y = view_y;
    players[1].pos = facing;
    sky2_at = sky_at;
}

/* 0x12724: player one's view and kart are the current ones again */
void view2_out(void)
{
    view_x = view_x_kept;
    view_y = view_y_kept;
    facing = players[0].pos;
    myplayer = myplayer_kept;
    sky_at = sky_kept;
    curkart = kart_one;
    cur_player = 0;
}

/* ---- place display */

void print_at(short x, int y, char *s, short mode);

/* 0x12770: 1ST, 2ND or 3RD with the face of who just finished */
void show_place(short n)
{
    char buf[4];
    unsigned short save;

    if (two_race || demo_state || race_class == 4)
        return;
    switch (players[n].place) {
    case 1:
        strcpy(buf, "1ST");
        break;
    case 2:
        strcpy(buf, "2ND");
        break;
    case 3:
        strcpy(buf, "3RD");
        break;
    }
    save = page_draw;
    spr_y = 4 + (players[n].place - 1) * 0x1C;
    page_draw = 0;
    print_at(0xF0, spr_y, buf, 0);
    sprptr = faces[players[n].face].img[0];
    spr_x = 0x10E;
    spr_y = 4 + (players[n].place - 1) * 0x1C;
    spr_w = 0x26;
    spr_h = 0x1C;
    spr_draw();
    page_draw = 16000;
    spr_draw();
    print_at(0xF0, spr_y, buf, 0);
    page_draw = save;
}

/* ---- race places */

/* 0x128a4: the places in the race, by lap and part of the map */
void calc_places(void)
{
    int idx[10];
    int score[10];
    int n;
    int i, j, t, found, s, pl;

    for (i = 1; i <= 8; i++) {
        score[i] = karts[i - 1].rank_score;
        idx[i] = i - 1;
    }
    for (i = 1; i <= 7; i++) {
        for (j = i + 1; j <= 8; j++) {
            if (score[i] < score[j]) {
                t = score[i];
                score[i] = score[j];
                score[j] = t;
                t = idx[i];
                idx[i] = idx[j];
                idx[j] = t;
            }
        }
    }
    if (two_race && nplayers > 1) {
        for (i = 0; i <= nplayers; i++) {
            if (idx[i + 1] != 0 && idx[i + 1] != 1)
                karts[idx[i + 1]].place = i + 1;
        }
    }
    for (i = 0; i <= nplayers; i++) {
        if (idx[i + 1] == 0) {
            j = i;
            n = i + 1;
            break;
        }
    }
    s = karts[0].rank_score;
    found = 0;
    for (i = 0; i <= nplayers; i++) {
        if (i != j && karts[idx[i + 1]].rank_score == s) {
            found = 1;
            break;
        }
    }
    if (!found) {
        if (race_class == 4)
            n = 1;
        if (n < 1)
            n = 1;
        if (n > 8)
            n = 8;
        karts[0].place = n;
    }
    if (two_race) {
        for (i = 0; i <= nplayers; i++) {
            if (idx[i + 1] == 1) {
                j = i;
                n = i + 1;
                break;
            }
        }
        if (n < 1)
            n = 1;
        if (n > 8)
            n = 8;
        s = karts[1].rank_score;
        found = 0;
        for (i = 0; i <= nplayers; i++) {
            if (i != j && karts[idx[i + 1]].rank_score == s) {
                found = 1;
                break;
            }
        }
        if (!found) {
            if (race_class == 4)
                n = 1;
            if (n < 1)
                n = 1;
            if (n > 8)
                n = 8;
            karts[1].place = n;
        }
    } else {
        j = 0;
    }
    for (i = 0; i <= j; i++) {
        pl = (short)players[i].place;
        if (pl) {
            if (pl < 1)
                pl = 1;
            if (pl > 8)
                pl = 8;
            if (race_class == 4)
                pl = 1;
            karts[i].place = pl;
        }
    }
}

/* ---- laps */

void FX_StopSound(int handle);
void car_finished(int i);

/* 0x12b44: counts the laps, sees who goes the wrong way, and who finishes */
void car_laps(void)
{
    int n;
    int i;
    int c;
    int t;

    n = two_race != 0;
    for (i = 0; i <= n; i++) {
        curcell = map_at(players[i].x, players[i].y);
        if (curcell == 0)
            continue;
        if (curcell == 1 && karts[i].cell == ncells) {
            karts[i].wrong_way = 0;
            if (karts[i].backward) {
                karts[i].backward = 0;
            } else {
                karts[i].lap++;
                if (!shoot_out && !two_race && !demo_state && race_class == 4 && karts[i].lap > 1 && karts[i].lap <= 7) {
                    {
                        int k = karts[i].lap - 2;

                        laptimes[k] = k == 0 ? racetime : racetime - lastlap;
                    }
                    lastlap = racetime;
                }
                if (karts[i].lap <= nlaps) {
                    karts[i].lap_note = 1;
                    if (karts[i].lap == nlaps) {
                        voice_check(9);
                        if (!voicebusy)
                            voice_play(9);
                        karts[i].banner = 7;
                        karts[i].banner_there = 0;
                        karts[i].banner_gig = 6;
                        karts[i].banner_frame = 0;
                        karts[i].banner_step = 0;
                        if (soundon) {
                            if (karts[i].banner_playing) {
                                FX_StopSound(karts[i].banner_sound);
                                karts[i].banner_playing = 0;
                            }
                            car_finished(i);
                        }
                    }
                }
            }
        } else if (curcell == ncells && karts[i].cell == 1) {
            if (karts[i].bumped) {
                if (!karts[i].wrong_way) {
                    karts[i].wrong_blink = 0;
                    karts[i].wrong_time = ticks2;
                }
                karts[i].wrong_way = 1;
            }
            karts[i].backward = 1;
        } else if (curcell < karts[i].cell) {
            if (!karts[i].bumped) {
                if (!karts[i].wrong_way) {
                    karts[i].wrong_blink = 0;
                    karts[i].wrong_time = ticks2;
                }
                karts[i].wrong_way = 1;
            }
        } else if (karts[i].wrong_way) {
            if (curcell > karts[i].cell || (t = karts[i].wrong_time, ticks2 - t) >= 10)
                karts[i].wrong_way = 0;
        }
        karts[i].cell = curcell;
        if (!karts[i].backward) {
            karts[i].rank_score = (karts[i].lap << 10) + curcell;
            karts[i].progress = curcell + karts[i].lap * ncells;
        } else {
            karts[i].rank_score = ((karts[i].lap - 1) << 10) + curcell;
            karts[i].progress = curcell + (karts[i].lap - 1) * ncells;
        }
        if (karts[i].lap == nlaps + 1 && players[i].place == 0) {
            players[i].place = ++finished;
            if (finished <= 3)
                show_place(i);
        }
    }
    for (i = 0; i <= nplayers; i++) {
        if (i == 0)
            continue;
        if (two_race && i == 1)
            continue;
        c = map_at(players[i].x, players[i].y);
        if (c == 1 && players[i].cell == ncells) {
            {
                int last = nlaps + 1;

                MATCH_KEEP(int, last);
                if (players[i].lap < last)
                    players[i].lap++;
            }
            if (players[i].lap == nlaps + 1 && players[i].place == 0) {
                players[i].place = ++finished;
                if (finished <= 3)
                    show_place(i);
            }
        }
        karts[i].rank_score = (players[i].lap << 10) + c;
        karts[i].progress = players[i].lap * ncells + c;
        players[i].cell = c;
    }
    calc_places();
}

