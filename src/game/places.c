/* ---- timers, error log */

int since2(int t)
{
    return ticks2 - t;
}

int since(int t)
{
    return ticks - t;
}

void logerr(char *s)
{
    fprintf(errlog, "%s\n", s);
    fclose(errlog);
    errlog = fopen("ERR.LOG", "at+");
}

/* ---- per-track values */

/* MATCH (2026-12-23): `if (v) ;` leaves no code but ends the basic block, and 9.5b's scheduler works block
 * by block (findings/compiler.md "The scheduler's rule"). That the original had such a test is SPECULATIVE. 
 * Here the loads of y, x and track then keep the source's order (0x124ea-0x124f6). */
void track_setup(void)
{
    int x, y;

    y = trk7ec44;
    x = trk7ebc8;
    if (track)
        ;                           /* no code; cuts the block, see the note */
    switch (track) {
    case 3:
    case 4:
    case 9:
        trk7ebc4 = 0x528;
        trk7ec40 = 0x618;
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
    trk7ebc8 = x;
    trk7ec44 = y;
}

/* ---- zone test, map cells */

#pragma pack(1)
#pragma pack()

int in_zone(void)
{
    int r = 0;

    if (curkart->fb4) {
        if (curpos >= trk7ebc8 && curpos <= trk7ec44)
            r = 1;
    } else if (curkart->f0a) {
        if (curpos >= trk7ebc4 && curpos <= trk7ec40)
            r = 1;
    }
    return r;
}

short map_at(short x, short y)
{
    x -= 0x400;
    y -= 0x400;
    if (x < 0 || x > 0x7FF || y < 0 || y > 0x7FF)
        return 0;
    mapp = map + (y >> 5) * 64 + (x >> 5);
    return *mapp;
}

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

void view2_in(void)
{
    v88c6e = view_x;
    v88c72 = view_y;
    v88c76 = myplayer;
    v7d898 = v7d860;
    curkart = kart7d5bc;
    view_x = v88ca2;
    view_y = v88ca6;
    curpos = players[1].pos;
    myplayer = v88c6a;
    v7d860 = v7d840;
    v88b7e = 1;
}

void view2_save(void)
{
    v88ca2 = view_x;
    v88ca6 = view_y;
    players[1].pos = curpos;
    v7d840 = v7d860;
}

void view2_out(void)
{
    view_x = v88c6e;
    view_y = v88c72;
    curpos = players[0].pos;
    myplayer = v88c76;
    v7d860 = v7d898;
    curkart = kart7d5c0;
    v88b7e = 0;
}

/* ---- place display */

void print_at(short x, int y, char *s, short mode);

void show_place(short n)
{
    char buf[4];
    unsigned short save;

    if (splitscreen || v7d998 || race_class == 4)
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

void calc_places(void)
{
    int idx[10];
    int score[10];
    int n;
    int i, j, t, found, s, pl;

    for (i = 1; i <= 8; i++) {
        score[i] = cars[i - 1].score;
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
    if (splitscreen && nplayers > 1) {
        for (i = 0; i <= nplayers; i++) {
            if (idx[i + 1] != 0 && idx[i + 1] != 1)
                cars[idx[i + 1]].place = i + 1;
        }
    }
    for (i = 0; i <= nplayers; i++) {
        if (idx[i + 1] == 0) {
            j = i;
            n = i + 1;
            break;
        }
    }
    s = cars[0].score;
    found = 0;
    for (i = 0; i <= nplayers; i++) {
        if (i != j && cars[idx[i + 1]].score == s) {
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
        cars[0].place = n;
    }
    if (splitscreen) {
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
        s = cars[1].score;
        found = 0;
        for (i = 0; i <= nplayers; i++) {
            if (i != j && cars[idx[i + 1]].score == s) {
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
            cars[1].place = n;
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
            cars[i].place = pl;
        }
    }
}

/* ---- laps */

void FX_StopSound(int handle);
void car_finished(int i);

/* MATCH (2026-12-23): the lap cap goes through a local, `last = nlaps + 1`, copied once more
   (`k = last; last = k;`: no code, one more use), so the allocator serves it before the lap: the game's
   `cmp edi,eax; jge` 0x12ee0 with both loads in place. The 21 one-line spellings tried before could
   not reach it. The laptimes index is a block-local `int k` (0x12c0f), the backward score2 is
   `(lap - 1) * ncells` (the shared imul tail 0x12e1e takes lap-1 in EDI). */
void car_laps(void)
{
    int n;
    int i;
    int c;
    int t;

    n = splitscreen != 0;
    for (i = 0; i <= n; i++) {
        curcell = map_at(players[i].x, players[i].y);
        if (curcell == 0)
            continue;
        if (curcell == 1 && cars[i].lastcell == ncells) {
            cars[i].f96 = 0;
            if (cars[i].backward) {
                cars[i].backward = 0;
            } else {
                cars[i].lap++;
                if (!twoplayer && !splitscreen && !v7d998 && race_class == 4 && cars[i].lap > 1 && cars[i].lap <= 7) {
                    {
                        int k = cars[i].lap - 2;

                        laptimes[k] = k == 0 ? racetime : racetime - lastlap;
                    }
                    lastlap = racetime;
                }
                if (cars[i].lap <= nlaps) {
                    cars[i].f94 = 1;
                    if (cars[i].lap == nlaps) {
                        voice_check(9);
                        if (!voicebusy)
                            voice_play(9);
                        cars[i].fd4 = 7;
                        cars[i].fe0 = 0;
                        cars[i].fdc = 6;
                        cars[i].fe4 = 0;
                        cars[i].fe8 = 0;
                        if (soundon) {
                            if (cars[i].ff0) {
                                FX_StopSound(cars[i].fec);
                                cars[i].ff0 = 0;
                            }
                            car_finished(i);
                        }
                    }
                }
            }
        } else if (curcell == ncells && cars[i].lastcell == 1) {
            if (cars[i].f9a) {
                if (!cars[i].f96) {
                    cars[i].f98 = 0;
                    cars[i].f82 = ticks2;
                }
                cars[i].f96 = 1;
            }
            cars[i].backward = 1;
        } else if (curcell < cars[i].lastcell) {
            if (!cars[i].f9a) {
                if (!cars[i].f96) {
                    cars[i].f98 = 0;
                    cars[i].f82 = ticks2;
                }
                cars[i].f96 = 1;
            }
        } else if (cars[i].f96) {
            if (curcell > cars[i].lastcell || (t = cars[i].f82, ticks2 - t) >= 10)
                cars[i].f96 = 0;
        }
        cars[i].lastcell = curcell;
        if (!cars[i].backward) {
            cars[i].score = (cars[i].lap << 10) + curcell;
            cars[i].score2 = curcell + cars[i].lap * ncells;
        } else {
            cars[i].score = ((cars[i].lap - 1) << 10) + curcell;
            cars[i].score2 = curcell + (cars[i].lap - 1) * ncells;
        }
        if (cars[i].lap == nlaps + 1 && players[i].place == 0) {
            players[i].place = ++finished;
            if (finished <= 3)
                show_place(i);
        }
    }
    for (i = 0; i <= nplayers; i++) {
        if (i == 0)
            continue;
        if (splitscreen && i == 1)
            continue;
        c = map_at(players[i].x, players[i].y);
        if (c == 1 && players[i].cell == ncells) {
            {
                int last = nlaps + 1;

                { int k = last; last = k; }   /* no code: one more use of the sum, which puts it in the
                                               * register the game's cmp has first (redcat's lever) */
                if (players[i].lap < last)
                    players[i].lap++;
            }
            if (players[i].lap == nlaps + 1 && players[i].place == 0) {
                players[i].place = ++finished;
                if (finished <= 3)
                    show_place(i);
            }
        }
        cars[i].score = (players[i].lap << 10) + c;
        cars[i].score2 = players[i].lap * ncells + c;
        players[i].cell = c;
    }
    calc_places();
}

