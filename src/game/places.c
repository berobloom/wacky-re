/* ---- timers, error log */

int since2(int t)
{
    return ticks2 - t;
}

int since(int t)
{
    return ticks - t;
}

extern FILE *errlog;

void logerr(char *s)
{
    fprintf(errlog, "%s\n", s);
    fclose(errlog);
    errlog = fopen("ERR.LOG", "at+");
}

/* ---- per-track values */

extern unsigned track;
extern int trk7ebc8, trk7ec44, trk7ebc4, trk7ec40;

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
struct surf {                   /* 0x741f8, 0x12e bytes per surface class surf_class (kart_move) */
    char k1[0x80];              /* per track [track - 1]: 3 = keep the kart's last animation (kart_draw) */
    char k2[0x80];              /* the same for the second animation */
    int f100, f104;             /* animation ids = their offsets in EFFECTS.SP (effects_load) */
    short f108, f10a, f10c, f10e;   /* f108 frame size, */
    short f110, f112, f114, f116, f118, f11a, f11c, f11e;   /* f10a/f10c h/w, f112 frames; f114-f11e the second */
    int f120;                   /* -> kart f36 */
    short f124;                 /* -> kart f3a */
    int f126, f12a;             /* -> kart f60, f64 */
};
struct kart {                   /* karts[] 0x68410, 0x104 bytes: the same records as cars[] (0x68420), seen
                                 * 0x10 earlier (cars[].sndhandle +0xc4 = +0xd4 here); curkart points in */
    short f00, f02, f04;
    short f06;                  /* 0x06: 1 or 2 = short spin, counted by f08 (kart_state) */
    short f08;
    short f0a;
    short f0c, f0e, f10;        /* 0x0C-0x10: set to 8, 0x28, 8 by kart_hit 0x216a0 */
    short f12, f14, f16, f18, f1a, f1c, f1e, f20, f22, f24;
    short f26;                  /* 0x26: speed, decays by f36 (16.16) each call (kart_state) */
    short f28, f2a, f2c;
    int f2e;                    /* 0x2E: race progress, compared with karts[0] (kart_catchup) */
    int f32;                    /* 0x32: ticks2 stamp (shot_hit) */
    int f36;
    short f3a, f3c, f3e, f40;   /* 0x3A-0x40: charge threshold, phase, doubled threshold, countdown */
    short f42, f44;
    short f46, f48;             /* 0x46: spark kind by side (kart_bump) */
    char *f4a;                  /* 0x4A: sparkdata (kart_bump) */
    int *f4e;                   /* 0x4E: &tb7b448[f1a][player] (shot_hit) */
    short f52, f54;             /* 0x52/0x54: drift counters left/right, 0..4 or 0x10 in a spin (kart_move) */
    int f56;                    /* 0x56: surface class surf_class under the kart (kart_move) */
    short f5a, f5c, f5e;
    int f60, f64;               /* 0x60/0x64: from the surface record +0x126/+0x12a (kart_move) */
    short f68;                  /* 0x68: toggles each frame while driving (self_project bob) */
    short f6a;                  /* 0x6A: counts up by 4 per pickup, at most 99 (kart_bump) */
    short f6c;
    int f6e;                    /* 0x6E: id of the surface animation playing (kart_draw) */
    struct surf *f72;           /* 0x72: its surface record */
    struct surf *f76;           /* 0x76: &surfs[f56] (kart_move) */
    short f7a;                  /* 0x7A: its frame (kart_draw) */
    short f7c;                  /* 0x7C: set to 1 on touching an entity or another player (kart_hit) */
    short f7e;                  /* 0x7E: set by a shot hit in a human-player race (shot_hit) */
    short f80;                  /* 0x80: fire held (kart_fire) */
    char f82[0x86 - 0x82];
    int f86;                    /* 0x86: -1 at race start (race_run) */
    int f8a;                    /* 0x8A: ticks2 stamp of f14 */
    int f8e;                    /* 0x8E: ticks2 when fire was pressed (kart_fire) */
    char f92[0xa2 - 0x92];
    short fa2, fa4, fa6, fa8;   /* cleared at race start (race_run) */
    short faa;                  /* 0xAA: 1 when the move hit something or f3c was set (kart_move) */
    short fac;                  /* 0xAC: 1..3 picks the catch-up step (kart_catchup) */
    short fae;                  /* 0xAE: map cell under the kart (race_run) */
    short fb0, fb2;             /* 0xB2: laps done (race_run: nlaps + 1 ends the race) */
    short fb4;
    short fb6;                  /* 0xB6: set to 0x10 with fb4 (kart_boost) */
    int fb8, fbc, fc0, fc4, fc8, fcc, fd0;  /* 0xC0-0xCC = cars[].fb0-fbc (second banner) */
    int fd4;                    /* 0xD4: = cars[].sndhandle */
    int fd8, fdc;               /* = cars[].fc8 / fcc: banner sound handle, playing */
    unsigned char fe0;          /* 0xE0: bits 0x10 / 8 pick weapon 3 / 8 when f16 is 0 (kart_fire) */
    char fe1[0xe4 - 0xe1];
    int fe4, fe8, fec;
    char ff0[0x100 - 0xf0];
    int f100;
};
#pragma pack()
extern struct kart karts[];

extern struct kart *curkart;
extern int curpos;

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

extern short *map;
extern short *mapp;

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

extern short view_x, view_y, v88c6e, v88c72, v88c76, v88ca2, v88ca6, v88c6a, v88b7e;
extern int v7d898, v7d860, v7d840;

#pragma pack(1)                 /* the game has int f5e at +0x5E: pack(1) confirmed */
struct player {                 /* 0x68 bytes; base 0x6AA90 (CONFIRMED by menu sprptr code) */
    short f00, f02, f04, f06, f08, f0a, f0c, f0e;
    short f10, f12, f14;
    short x, y;                 /* 0x16, 0x18 */
    short f1a;                  /* 0x1A: set from [0x72356], then fn_16d68 table writes */
    short f1c, f1e;
    unsigned short place;       /* 0x20 */
    short lap, cell, face;      /* 0x22, 0x24, 0x26 */
    short f28[2], f2c[2], f30[2], f34[2];   /* 0x28-0x37: per viewing player [v88b7e] (kart_bump) */
    short f38[2];               /* 0x38: per-player values, [v88b7e] (shot_hit) */
    int f3c[2];                 /* 0x3C: ticks2 stamps (kart_bump) */
    char f44[0x4c - 0x44];
    int f4c;                    /* 0x4C: ticks2 stamp of f58 (shot_hit) */
    int pos;                    /* 0x50 */
    short f54, f56, f58, f5a, f5c;
    int f5e;                    /* 0x5E: animation cursor (fn_16d68) */
    short f62, f64, f66;
};
#pragma pack()

/* raw short/int at an absolute address (Watcom folds [reg+disp] like the game) */
#define WS(a) (*(short *)((size_t)(size_t)(a)))
#define WU(a) (*(unsigned short *)((size_t)(size_t)(a)))
#define WI(a) (*(int *)((size_t)(size_t)(a)))

extern struct player players[];
extern struct kart *kart7d5bc, *kart7d5c0;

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

extern int v7d998;
extern short race_class;   /* signed: the game's loads are movsx (0x1ce7d, 0x1d120) */
struct face {                 /* 0x98-byte DAT record (0x73C08) */
    char *img[35];
    short f8c, f8e;           /* img tail words if unused */
    short f90, f92;           /* frame counts (0x73C98 / 0x73C9A) */
    int f94;                  /* record byte size (0x73C9C) */
};
extern struct face faces[];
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

extern short nplayers;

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

extern short curcell, ncells, nlaps, finished;
extern int racetime, lastlap;
extern int laptimes[];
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

