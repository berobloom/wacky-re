/* ---- 0x29e0c, 1114 bytes: the race HUD (callers 0x13684, 0x314f2, 0x3195d), not in split
 * screen without v88bde, a v7d998 mode other than 0/3, or a net game. One player: the lives
 * digit karts[v7eb80 ? 0 : 1].f6c at (0x76, 0xb); two players: both scores (v684e0/v685e4, the own
 * one first by netgame) as two zero-padded digits from the font at 0x6e380 by character. With
 * v88bde: the two 'SCORE' panels (box_draw) and in the full screen both scores at (0x107, 0x64)
 * and (0x107, 0). Then, in a one-player race with no lives left (curkart->f6c), GAME OVER and
 * the v7c650 tune to its end (or 500 ticks without music), then the menu song. */
extern char *font6e380[];
#pragma aux font6e380 "_arr6e380"
extern int v7c650;
void spr_draw_key(void);
void music_start_c(int song, int loop);         /* music_start, called (not inlined) */
#pragma aux music_start_c "music_start_"

#define PAD2(b) { if ((b)[1] == 0) { c = (b)[0]; (b)[2] = 0; (b)[0] = '0'; (b)[1] = c; } }

void hud_draw(void)
{
    char buf[4];
    char c;

    spr_w = 0xa;
    spr_h = 9;
    if (splitscreen && v88bde == 0)
        return;
    if (v7d998 != 0 && v7d998 != 3)
        return;
    if (netvoices)
        return;
    if (v88bde == 0) {
        if (twoplayer == 0) {
            spr_x = 0x76;
            spr_y = 0xb;
            sprptr = sp6e440[v7eb80 ? (int)karts[0].f6c : (int)karts[1].f6c];
            spr_draw_opaque();
        } else {
            ink = '.';
            if (netgame == 1)
                itoa(v684e0, buf, 10);
            else
                itoa(v685e4, buf, 10);
            spr_x = 0x76;
            spr_y = 0xb;
            PAD2(buf)
            spr_w = 0xa;
            sprptr = font6e380[(unsigned char)buf[0]];
            spr_h = 9;
            spr_draw_key();
            spr_x += 0xa;
            sprptr = font6e380[(unsigned char)buf[1]];
            spr_draw_key();
            if (netgame == 1)
                itoa(v685e4, buf, 10);
            else
                itoa(v684e0, buf, 10);
            spr_x = 0x76;
            spr_y = v7ec7c;
            PAD2(buf)
            sprptr = font6e380[(unsigned char)buf[0]];
            spr_draw_key();
            spr_x += 0xa;
            sprptr = font6e380[(unsigned char)buf[1]];
            spr_draw_key();
        }
    } else if (splitscreen) {
        border = '.';
        ink = '.';
        spr_y = 0x65;
        spr_x = 0xdd;
        spr_w = 0x26;
        spr_h = 8;
        box_draw();
        spr_x = 0xdd;
        spr_y = 1;
        box_draw();
    } else {
        border = '.';
        ink = '.';
        spr_y = 0x65;
        spr_x = 0xdd;
        spr_w = 0x26;
        spr_h = 8;
        box_draw();
        print_at(spr_x, spr_y, "SCORE", 0);
        spr_w = 0x26;
        spr_h = 8;
        spr_x = 0xdd;
        spr_y = 1;
        box_draw();
        print_at(spr_x, spr_y, "SCORE", 0);
        itoa(v684e0, buf, 10);
        PAD2(buf)
        spr_w = 0xa;
        spr_h = 9;
        spr_y = 0x64;
        spr_x = 0x107;
        sprptr = font6e380[(unsigned char)buf[0]];
        spr_draw_opaque();
        spr_x += 0xa;
        sprptr = font6e380[(unsigned char)buf[1]];
        spr_draw_opaque();
        spr_x -= 0xa;
        spr_y -= 0x64;
        itoa(v685e4, buf, 10);
        PAD2(buf)
        sprptr = font6e380[(unsigned char)buf[0]];
        spr_draw_opaque();
        spr_x += 0xa;
        sprptr = font6e380[(unsigned char)buf[1]];
        spr_draw_opaque();
        spr_x -= 0xa;
        spr_y -= 0x64;
    }
    if (!twoplayer && !splitscreen && curkart->f6c == 0) {
        fn_17888("GAME OVER", 0);
        if (musicon) {
            music_start_c(v7c650, 0);
            while (MUSIC_SongPlaying())
                ;
            music_start_c(menusong, 1);
        } else {
            ticks = 0;
            ticks2 = 0;
            while (ticks < 0x1f4)
                ;
        }
    }
}

/* ---- 0x2a268, 425 bytes: shows netstats[1..n] in a centred box (the width from netstats[1]) on
 * the dimmed palette (page_to 0xbb80, page_draw = page_from = page_shown; restored after), then with `wait`
 * waits for a key (escaped = wait_input(1)) or else until ticks passes t (callers 0x113f3,
 * 0x18de3 and more). Defined under its own name: the callers' prototype carries a pragma for
 * the ECX pass-through.
 * Iter 73: 18 -> 13 rows and the game's 428 bytes with `for (i = 1; i <= n; i++, y += 9)
 * print_at(x, y, netstats[i], 0)` - an index loop, not the line pointer: 9.5b folds a pointer's
 * `&netstats[1]` into one immediate, an index's strength-reduced pointer starts as `mov esi,0x3c` +
 * `add esi,netstats` like the game (probe: the shape needs an int index, GOTCHAS dead-end entry
 * rewritten). Left: the x/y vs n/wait slot order and the two `mov ax` loads (`int x, y` fixes the
 * loads but gives y a register: 24 rows).
 * MATCH (2026-12-23): x and y are ints cast to short at print_at, i starts before the loop, page_draw is stored before
 * page_from (0x2a2b1) and page_to (0x2a3dc), and x is mentioned first so it gets the slot at esp+0 (the self-copy is a
 * stand-in for whatever did that). */
void showlines_def(int n, int wait, int t);
#pragma aux showlines_def "showlines_"

void showlines_def(int n, int wait, int t)
{
    int i;
    int y;
    int x;
    short h;

#ifdef __WATCOMC__                    /* emits nothing; the first mention of x gives it the slot at esp+0. x is not set
                                       * yet, so other compilers must not see this */
    {
        int k_x = x;

        x = k_x;
    }
#endif

    save_a = page_draw;
    save_b = page_from;
    save_c = page_to;
    page_to = 0xbb80;
    page_from = page_draw = page_shown;
    page_copy();
    h = strlen(netstats[1]) * 8 + 8;
    spr_h = n * 9 + 8;
    spr_x = (0x140 - h) / 2;
    spr_y = (0xc8 - spr_h) / 2;
    ink = 0x2c;
    border = 0x26;
    spr_w = h;
    box_draw();
    y = spr_y + 4;
    x = spr_x + 4;
    i = 1;
    for (; i <= n; i++, y += 9)   /* index, not a pointer: the game's `mov esi,0x3c; add esi,netstats` */
        print_at((short)x, (short)y, netstats[i], 0);
    if (wait) {
        wait_release(0);
        escaped = wait_input(1);
        wait_release(0);
    } else {
        ticks = 0;
        while (ticks <= t)
            ;
    }
    page_from = 0xbb80;
    page_to = page_draw = page_shown;
    page_copy();
    page_from = save_b;
    page_to = save_c;
    page_draw = save_a;
}

/* ---- 0x2a414, 152 bytes: one line in a centred box, 0x10 high, at row y (0x5c when 0). */
void msgbox(char *s, int y)
{
    short h;
    int row;

    h = strlen(s) * 8 + 8;
    spr_x = (0x140 - h) / 2;
    spr_h = 0x10;
    spr_w = h;
    if ((short)y == 0) {
        row = 0x5c;
        spr_y = row;
    } else
        spr_y = y;
    ink = 0x2c;
    border = 0x26;
    box_draw();
    print_at((short)(spr_x + 4), (short)(spr_y + 4), s, 0);
}

/* ---- 0x2a4ac, 364 bytes: the minimap (caller 0x2a935 in 0x2a92c), while v88ca0: the map image
 * img7eb3c at (0, 0x3c), 0x32 x 0x4e, then a dot per player (pixel_plot) at the track position mapped
 * through the 0x800-entry tables MAP.XY (arr802cc for x, arr7faca for y, +0x3c), x/y - 0x400
 * clamped to 0..0x7ff. Colour 0xff for the own player (1 for netgame 2), 0x54 for the other one
 * in a net game with more than two players, else 0x5a.
 * MATCH (iter 36): spr_x and spr_y are the clamp variables themselves; the game caches spr_y in
 * ESI across the loop because it is the working variable (no local copies). */
void pixel_plot(void);

void minimap(void)
{
    int me, i;

    if (v88ca0 == 0)
        return;
    spr_x = 0;
    spr_y = 0x3c;
    spr_w = 0x4e;
    spr_h = 0x32;
    sprptr = img7eb3c;
    spr_draw_opaque();
    me = 0;
    if (netgame && netgame != 1)
        me = 1;
    for (i = 0; i <= nplayers; i++) {
        if (i == me)
            ink = 0xff;
        else
            ink = 0x5a;
        if (netgame && nplayers > 1) {
            if (me == 0 && i == 1)
                ink = 0x54;
            if (me == 1 && i == 0)
                ink = 0x54;
        }
        spr_x = players[i].x - 0x400;
        spr_y = players[i].y - 0x400;
        if (spr_x < 0)
            spr_x = 0;
        else if (spr_x > 0x7ff)
            spr_x = 0x7ff;
        if (spr_y < 0)
            spr_y = 0;
        else if (spr_y > 0x7ff)
            spr_y = 0x7ff;
        spr_x = (unsigned char)arr802cc[spr_x];
        spr_y = (unsigned char)arr7faca[spr_y] + 0x3c;
        pixel_plot();
    }
}

/* ---- 0x2a618, 224 bytes: formats a race time t (tenths) as "MM:SS:T" into out (callers 0x2a9a4,
 * 0x2aa19 in 0x2a92c); a time over 0x8ca0 (one hour) shows as 0 and clears racetime.
 * MATCH (2026-12-23): `if (v) ;` leaves no code but ends the basic block, and 9.5b's scheduler works block
 * by block (findings/compiler.md "The scheduler's rule"). That the original had such a test is SPECULATIVE. 
 * Here t = 0 stays before the store to racetime (0x2a62b). 27 -> 2 rows before that: `buf[6]` (5 to 8 give the
 * frame) and `sec = t / 10; min = sec / 60; sec %= 60;`. */
void time_str(int t, char *out)
{
    char buf[6];                   /* 5 to 8 give the game's frame (0x10) */
    int sec, tenths, min;

    if (t > 0x8ca0) {
        t = 0;
        if (t)
            ;                       /* no code; cuts the block, see the note */
        racetime = 0;
    }
    tenths = t % 10;
    sec = t / 10;
    min = sec / 60;
    sec %= 60;
    strcpy(out, "00:00:0");
    itoa(min, buf, 10);
    if (buf[1] == 0) {
        buf[1] = buf[0];
        buf[0] = '0';
    }
    out[0] = buf[0];
    out[1] = buf[1];
    itoa(sec, buf, 10);
    if (buf[1] == 0) {
        buf[1] = buf[0];
        buf[0] = '0';
    }
    out[3] = buf[0];
    out[4] = buf[1];
    itoa(tenths, buf, 10);
    out[6] = buf[0];
}

/* ---- 0x2a6f8, 70 bytes: draws the 7 characters of s at (x, y) with the 7 x 9 font at 0x7d618
 * (indexed by character; callers 0x2a9c9, 0x2a9e4). */
extern char *font7d618[];
#pragma aux font7d618 "_arr7d618"

void time_draw(short x, short y, char *s)
{
    int i;

    spr_w = 7;
    spr_h = 9;
    spr_y = y;
    for (i = 0; i < 7; i++) {
        spr_x = x;
        sprptr = font7d618[(unsigned char)s[i]];
        spr_draw();
        x += 7;
    }
}

/* ---- 0x2a740, 491 bytes: the lap / finish banner for the two players (caller 0x2b15a in
 * 0x2a92c), outside v7d998 modes. While cars[i].fd4 (the banner, 1-based into sp7b210) runs: the
 * frame fe4 (0..3) of sp7b210[fd4 - 1] (0x688 bytes each), or with fe0 (finished) sp6a538[3 - fe4]
 * moved down 8; shown for split-screen players (the second one p2offset higher) or the viewers in
 * v7eb80; offset by the GIG.MOV path entry fe8 (0x7b548: x + 0xfa, y), which advances until fe0
 * is 1 and after v88b80 restarts with fe0 = 1. n is reused for the 3 - f index and the show flag
 * (one register in the game); 3 - f is written f + 3 - (f + f) for the game's lea/lea/sub. After frame 3 a finished banner ends (fd4/fdc 0, its sound stopped);
 * an ended sound (FX_SoundActive) calls car_finished first. */
struct gigpt { short x, y; };
extern struct gigpt gig7b548[];
#pragma aux gig7b548 "_arr7b548"
extern short viewer7eb80[];
#pragma aux viewer7eb80 "_v7eb80"
int FX_SoundActive(int handle);

void lap_banner(void)
{
    int i, n, f, k;

    if (v7d998)
        return;
    for (i = 0; i <= 1; i++) {
        n = cars[i].fd4;
        if (n == 0)
            continue;
        if (soundon && cars[i].ff0 && !FX_SoundActive(cars[i].fec))
            car_finished(i);
        n--;
        f = cars[i].fe4;
        if (cars[i].fe0)
        {
            n = f + 3 - (f + f);
            sprptr = sp6a538[n];
        }
        else
            sprptr = sp7b210[n] + f * 0x688;
        if (v88bde) {
            n = 1;
            if (i == 0)
                spr_y = 0x78;
            else
                spr_y = 0x78 - (short)p2offset;
        } else {
            spr_y = 0x78;
            if (viewer7eb80[i])
                n = 1;
            else
                n = 0;
        }
        if (n) {
            spr_w = 0x26;
            k = cars[i].fe8;
            if (cars[i].fe0) {
                spr_h = 0x1c;
                spr_y += 8;
            } else
                spr_h = 0x2c;
            spr_x = 0xfa + gig7b548[k].x;
            spr_y += gig7b548[k].y;
            spr_draw();
        }
        if (cars[i].fe0 != 1 && ++cars[i].fe8 > v88b80) {
            cars[i].fe8 = 0;
            cars[i].fe0 = 1;
            cars[i].fe4 = 0;
        }
        if (++f > 3) {
            f = 0;
            if (cars[i].fe0) {
                if (soundon && cars[i].ff0) {
                    FX_StopSound(cars[i].fec);
                    cars[i].ff0 = f;
                }
                cars[i].fd4 = 0;
                cars[i].fdc = 0;
            }
        }
        cars[i].fe4 = f;
    }
}

/* ---- 0x2a92c, 2370 bytes: the race overlay (callers 0x1367f, 0x2fb6e): the minimap; in a
 * one-player race the clock (racetime, v7eccc while v88c3c; reset unless v88c44 is 2) when
 * optclock or race_class 4; in a net game the countdown v7ec88 - racetime (v7ec84 set at 0) and the
 * count v7edb4; the v88c48 message; in two-player / split screen the second banner (cars[].fb0,
 * like lap_banner at x 0x8d, but shown where v7eb80 is clear); per player the engine pitch from the speed karts[].f26 and the
 * speedometer needle f28 (shown with optspeed: icon ic7ea84 and two digits of 0x7c118) easing
 * toward 2 * f26; the place icons (0x6e6ec); the pickup counts karts[].f6a; the blinking light
 * f96/f98 (lp6e720/lp6e724); in v7d998 modes 2/3 the ofont2 panel instead of the rest; else
 * lap_banner and LAP n / LAST LAP! / FINISHED! (v88c3c) while f94, unless banner fd4 runs.
 * MATCH (2026-12-23): the last loop counts with t, not i. With i in all six loops the allocator's ties fall the other way
 * in the place-icon loop (0x2af07), whatever the declaration order; a second counter turns them. That it is t and only the last loop
 * is one of several solutions, and the declaration order was found with tools/wcc95/slotsearch.py: neither is known to be
 * the 1994 text. The three self-copies are weight stand-ins without code. */
extern int v7eccc, v7ec88, v7ec84;
extern short v88c48, v88b66;
extern char str6aa18[];
#pragma aux str6aa18 "_arr6aa18"
extern char *font7c118[], *sp6e6ec[];
#pragma aux font7c118 "_arr7c118"
#pragma aux sp6e6ec "_arr6e6ec"
void gig_sound2(int i);
void FX_SetPitch(int handle, int pitchoffset);

void overlay_draw(void)
{
    int n;
    char buf[0xc];                    /* esp+0x14 */
    int t;                            /* a time, then the counter of the last loop (esp+0x28) */
    char str[0x14];
    int down;
    int s;
    int i;
    int one;                          /* esp+0x2c */
    int lim;                          /* esp+0x20 */
    int up;                           /* esp+0x30 */
    int k;
    int f;
    int v;

    minimap();
    one = 1;
    if (twoplayer || (v7d998 != 0 && v7d998 != 3) || netvoices)
        one = 0;
    if (one) {
        if (v88c44 != 2)
            racetime = 0;
        t = racetime;
        if (v88c3c)
            t = v7eccc;
        time_str(t, str);
        if (optclock || race_class == 4) {
            time_draw(0x108, 0x70, str);
            if (v88bde)
                time_draw(0x108, 0xc, str);
        }
    }
    if (netvoices) {
        t = racetime;
        t = v7ec88 - t;
        if (t <= 0) {
            v7ec84 = 1;
            t = 0;
        }
        time_str(t, str);
        time_draw(0x108, 0x70, str);
        spr_w = 0xa;
        spr_h = 9;
        itoa(v7edb4, buf, 10);
        if (buf[1] == 0) {
                buf[1] = buf[0];
                buf[2] = 0;
                buf[0] = '0';
        }
        spr_y = 0x20;
        spr_x = 0x1a;
        sprptr = font6e380[(unsigned char)buf[0]];
        spr_draw_opaque();
        spr_x += 0xa;
        sprptr = font6e380[(unsigned char)buf[1]];
        spr_draw_opaque();
        spr_x -= 0xa;
    }
    if (v88c48)
        print_at(v88b66, 0x64, str6aa18, 1);
    if (twoplayer || splitscreen) {
        spr_x = 0x8d;
        for (i = 0; i <= 1; i++) {
            n = cars[i].fb0;
            if (n == 0)
                continue;
            if (soundon && cars[i].fcc && !FX_SoundActive(cars[i].fc8))
                gig_sound2(i);
            --n;
            f = cars[i].fb8;
            if (cars[i].fb4)
            {
                int twice = f + f, ix;
                ix = f + 3;
                { int c_ = ix; ix = c_; }
                sprptr = sp6a538[ix - twice];
            }
            else
                sprptr = sp7b210[n] + f * 0x688;
            if (v88bde) {
                n = 1;
                if (0 == i)
                    spr_y = 0x78 - p2offset;
                else
                    spr_y = 0x78;
            } else {
                spr_y = 0x78;
                if (!viewer7eb80[i])
                    n = 1;
                else
                    n = 0;
            }
            if (n) {
                spr_w = 0x26;
                k = cars[i].fbc;
                if (cars[i].fb4) {
                    spr_h = 0x1c;
                    spr_y += 8;
                } else
                    spr_h = 0x2c;
                spr_x = 0x8d + gig7b548[k].x;
                spr_y += gig7b548[k].y;
                spr_draw();
            }
            if (cars[i].fb4 != 1 && ++cars[i].fbc > v88b80) {
                cars[i].fbc = 0;
                cars[i].fb4 = 1;
                cars[i].fb8 = 0;
            }
            if (++f > 3) {
                f = 0;
                if (cars[i].fb4) {
                    if (soundon && cars[i].fcc) {
                        FX_StopSound(cars[i].fc8);
                        cars[i].fcc = f;
                    }
                    cars[i].fb0 = 0;
                }
            }
            cars[i].fb8 = f;
        }
    }
    spr_y = 0xb5;
    if (twoplayer || splitscreen)
        lim = 1;
    else
        lim = 0;
    for (i = 0; i <= lim; i++) {
        if (v88c44 == 2) {
            up = 2;
            down = 4;
        } else {
            up = 4;
            down = 0xa;
        }
        if (soundon)
            FX_SetPitch(cars[i].sndhandle, karts[i].f26 * 0x14 - 0x708);
        if (viewer7eb80[i] && !netvoices && !twoplayer && !v7d998 && optspeed) {
            v = karts[i].f28;
            if (v > 0x63)
                v = 0x63;
            if (v88c44 != 2)
                v = 0;
            itoa(v, buf, 10);
            if (i == 1)
                spr_y -= p2offset;
            if (buf[1] == 0) {
                buf[1] = buf[0];
                buf[2] = 0;
                buf[0] = '0';
            }
            spr_x = 0;
            spr_w = 0x2a;
            sprptr = ic7ea84;
            spr_h = 0x13;
            spr_draw_opaque();
            spr_w = 0xa;
            spr_h = 0xf;
            spr_x += 3;
            sprptr = font7c118[(unsigned char)buf[0]];
            spr_y += 2;
            spr_draw_opaque();
            sprptr = font7c118[(unsigned char)buf[1]];
            spr_x += 0xc;
            spr_draw_opaque();
            spr_y -= 2;
        }
        s = karts[i].f26 + karts[i].f26;
        if (karts[i].f28 < s) {
            karts[i].f28 += up;
            if (karts[i].f28 > s)
                karts[i].f28 = s;
        } else if (karts[i].f28 > s) {
            karts[i].f28 -= down;
            if (karts[i].f28 < s)
                karts[i].f28 = s;
        }
    }
    { int c_ = one; one = c_; }
    { int c_ = one; one = c_; }
    if (one) {
        spr_w = 0x16;
        spr_h = 0x1d;
        spr_x = 0x19;
        if (v88bde)
            spr_y = 0x6f;
        else
            spr_y = 0xc;
        for (i = 0; i <= 1; i++) {
            if (viewer7eb80[i]) {
                sprptr = sp6e6ec[cars[i].place];
                if (i == 1)
                    spr_y -= p2offset;
                if (v88bde) {
                    spr_x = 4;
                    spr_draw();
                } else
                    spr_draw_opaque();
            }
        }
    }
    if (v88bde) {
        spr_x = 0x9a;
        spr_y = 0x64;
    } else {
        spr_x = 0xb5;
        spr_y = 0xb;
    }
    spr_w = 0xa;
    spr_h = 9;
    for (i = 0; i <= 1; i++) {
        if (viewer7eb80[i]) {
            itoa(karts[i].f6a, buf, 10);
            if (buf[1] == 0) {
                buf[1] = buf[0];
                buf[2] = 0;
                buf[0] = '0';
            }
            if (v7d998 == 0 || v7d998 == 3) {
                if (i == 1)
                    spr_y -= p2offset;
                sprptr = font6e380[(unsigned char)buf[0]];
                spr_draw_opaque();
                spr_x += 0xa;
                sprptr = font6e380[(unsigned char)buf[1]];
                spr_draw_opaque();
                spr_x -= 0xa;
            }
        }
    }
    if (twoplayer || netvoices)
        return;
    spr_w = 0x50;
    spr_h = 0x11;
    spr_x = 0x78;
    spr_y = 0xb6;
    for (i = 0; i <= 1; i++) {
        if (cars[i].f96) {
            if (cars[i].f98) {
                sprptr = lp6e724;
                cars[i].f98 = 0;
            } else {
                sprptr = lp6e720;
                cars[i].f98 = 1;
            }
            if (viewer7eb80[i]) {
                if (i == 1)
                    spr_y -= p2offset;
                if (v7d998 == 0)
                    spr_draw();
            }
        }
    }
    if (v7d998 == 2 || v7d998 == 3) {
        spr_y = 0x9b;
        spr_x = 4;
        spr_w = 0x5c;
        sprptr = ofont2;
        spr_h = 0x29;
        spr_draw();
        return;
    }
    lap_banner();
    spr_y = 0xa4;
    for (t = 0; t <= 1; t++) {
        if (cars[t].f94 == 0)
            continue;
        if (cars[t].lap >= nlaps) {
            if (v88c3c)
                strcpy(str, "FINISHED!");
            else
                strcpy(str, "LAST LAP!");
        } else {
            strcpy(str, "LAP ");
            itoa(cars[t].lap, buf, 10);
            strcat(str, buf);
        }
        if (viewer7eb80[t]) {
            spr_x = 4;
            if (1 == t)
                spr_y -= p2offset;
            if (cars[t].fd4 == 0)
                print_at(spr_x, spr_y, str, 0);
        }
    }
}

