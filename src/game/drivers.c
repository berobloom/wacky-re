/* ---- 0x283a4, 168 bytes: the track pairs around the heading (callers in kart_move): v7d678's
 * pair -> (v7d614, v7d5e4); the one 0x12 steps behind curpos (wrapping at 0x780) -> (v7d618, v7d5e8),
 * its index v7d5cc; the one 0x12 ahead -> (v7d61c, v7d5ec), index v7d5c8; v7d690 left at the last
 * pair's second word. Same bytes as `(int *)(v7d6a0 + i * 8)`, but the int-pointer form puts the
 * curpos load after the first pair's stores, as the game does (0x283ca), and EBX/ECX the right way
 * round: 31 rows -> MATCH (iter 32). */
extern int v7d5c8, v7d5cc;

void track_around(void)
{
    v7d690 = (int *)v7d6a0 + v7d678 * 2;
    v7d614 = *v7d690++;
    v7d5e4 = *v7d690;
    v7d5cc = curpos - 0x12;
    if (v7d5cc < 0)
        v7d5cc += 0x780;
    v7d690 = (int *)v7d6a0 + v7d5cc * 2;
    v7d618 = *v7d690++;
    v7d5e8 = *v7d690;
    v7d5c8 = curpos + 0x12;
    if (v7d5c8 >= 0x780)
        v7d5c8 -= 0x780;
    v7d690 = (int *)v7d6a0 + v7d5c8 * 2;
    v7d61c = *v7d690++;
    v7d5ec = *v7d690;
}

/* ---- 0x2844c, 52 bytes: curpos's track pair -> (vec_x, vec_y), v7d690 pointing at it (caller
 * 0x305cd in 0x2fd8c). Index first and the int alias of v7d6a0: the char * form loads v7d6a0 first. */
void track_here(void)
{
    v7d690 = (int *)(curpos * 8 + a6a0);
    vec_x = *v7d690++;
    vec_y = *v7d690--;
}

/* ---- 0x28480, 488 bytes: the view box around the kart (callers 0x134ac, 0x135a4, 0x2de14,
 * 0x2f9b4): the track points 0xa0 steps behind (index v7d674) and ahead (v7d670), each scaled by
 * 0x462 through vec_scale and offset by the kart (view_x, view_y); the box (v88c16, v88c18) -
 * (v88c2a, v88c2c) holds both and the kart. Then curpos's pair into vec_x/vec_y and v7d614/v7d5e4. */
void view_box(void)
{
    short x1, x2, y1, y2;               /* this order (one of five of 24) gives the registers */

    v7d674 = curpos - 0xa0;
    if (v7d674 < 0)
        v7d674 += 0x780;
    v7d690 = (int *)(v7d6a0 + v7d674 * 8);
    vec_x = *v7d690++;
    vec_k = 0x462;
    vec_y = *v7d690;
    vec_scale();
    x1 = view_x + vec_kx;
    y1 = view_y + vec_ky;
    v7d670 = curpos + 0xa0;
    if (v7d670 >= 0x780)
        v7d670 -= 0x780;
    v7d690 = (int *)(v7d6a0 + v7d670 * 8);
    vec_x = *v7d690++;
    vec_k = 0x462;
    vec_y = *v7d690;
    vec_scale();
    x2 = view_x + vec_kx;
    y2 = view_y + vec_ky;
    v88c18 = y1;
    if (y1 > view_y)
        v88c18 = view_y;
    if (y2 < v88c18)
        v88c18 = y2;
    v88c16 = x1;
    if (x1 > view_x)
        v88c16 = view_x;
    if (x2 < v88c16)
        v88c16 = x2;
    v88c2c = y1;
    if (y1 < view_y)
        v88c2c = view_y;
    if (y2 > v88c2c)
        v88c2c = y2;
    v88c2a = x1;
    if (x1 < view_x)
        v88c2a = view_x;
    if (x2 > v88c2a)
        v88c2a = x2;
    v7d690 = (int *)(v7d6a0 + curpos * 8);
    vec_x = *v7d690++;
    vec_y = *v7d690--;
    v7d614 = vec_x;
    v7d5e4 = vec_y;
}

/* ---- 0x28668, 259 bytes: steps the two colour cycles while v88b60 runs (callers 0x2f7a0,
 * 0x308e8): every v88b4c frames v88b38 (0..3) picks v7d6d0 + 12 * it for dac_put8; v88b3a (0..8)
 * picks v7d758 + 15 * it for dac_put5 every v88b5a ticks of v88b60, but at 3 it waits v88b4e and
 * jumps to 4. */
extern short v88b38, v88b3a, v88b50;
extern char *dac_src, *v7d758, *v7d6d0;
void dac_put8(void);
void dac_put5(void);

void cycles_step(void)
{
    if (v88b60 == 0)
        return;
    if (v88b50 >= v88b4c) {
        if (++v88b38 > 3)
            v88b38 = 0;
        dac_src = v7d6d0 + v88b38 * 12;
        dac_put8();
        v88b50 = 0;
    }
    if (v88b3a == 3 && v88b60 >= v88b4e) {
        v88b3a = 4;
        v88b60 = 0;
        dac_src = v7d758 + 0x3c;
        dac_put5();
    } else if (v88b60 >= v88b5a && v88b3a != 3) {
        if (++v88b3a > 8)
            v88b3a = 0;
        v88b60 = 0;
        dac_src = v7d758 + v88b3a * 15;
        dac_put5();
    }
    v88b60++;
    v88b50++;
}

/* ---- 0x2876c, 128 bytes: v7d800's direction frame from its track position (caller 0x288bc in
 * 0x287ec): v88c0e = pos / 0xf0, frame = v88c0e & 7, moved one on (wrapping 0..7) in the second
 * half of a 0xf0 step - up when pos > v88c0e, else down; f1a = dirfr7d328[frame]. */
extern short v88c0e, dirfr7d328[];
#pragma aux dirfr7d328 "_arr7d328"

void kart_dirframe(void)
{
    int pos;
    short a, r;

    pos = v7d800->pos;
    v88c0e = pos / 0xf0;
    r = pos % 0xf0;
    a = v88c0e & 7;
    if (r >= 0x78) {
        if (pos > v88c0e) {
            if (++a > 7)
                a = 0;
        } else if (--a < 0)
            a = 7;
    }
    v7d800->f1a = dirfr7d328[a];
}

/* ---- 0x287ec, 426 bytes: each player's sprite frame as seen by viewer v88b7e (callers 0x134dc,
 * 0x135e5, 0x289b4): v88c30 is the viewer's direction class from curpos (as kart_dirframe); per
 * player (v7d800, v88b72; in two-player or the first two of split screen kart_dirframe first)
 * f38[viewer] = dirtab706a0[v88c30][f1a]; with f28[viewer] clear, f30[viewer] is set for frames
 * 0/2/4/6 of the other karts in a net game, else for frame 4 with f5c clear. */
extern short v88c30, dirtab706a0[][8];
#pragma aux dirtab706a0 "_arr706a0"

void players_frames(void)
{
    short r, v;

    v88c0e = curpos / 0xf0;
    r = curpos % 0xf0;
    v88c30 = v88c0e & 7;
    if (r >= 0x78) {
        if (v88c0e < curpos) {
            if (++v88c30 > 7)
                v88c30 = 0;
        } else if (--v88c30 < 0)
            v88c30 = 7;
    }
    v7d800 = players;
    for (v88b72 = 0; v88b72 <= nplayers; v88b72++, v7d800++) {
        if (twoplayer || (splitscreen && v88b72 < 2))
            kart_dirframe();
        v = v7d800->f38[v88b7e] = dirtab706a0[v88c30][v7d800->f1a];
        if (v7d800->f28[v88b7e] == 0) {
            if (netvoices && v88b72 > 0) {
                v7d800->f30[v88b7e] = 0;
                if (v == 0 || v == 2 || v == 4 || v == 6)
                    v7d800->f30[v88b7e] = 1;
            } else if (v7d800->f38[v88b7e] == 4 && v7d800->f5c == 0)
                v7d800->f30[v88b7e] = 1;
            else
                v7d800->f30[v88b7e] = 0;
        }
    }
}

/* ---- 0x28998, 84 bytes: builds the frame's sprite list for viewer v88b7e: clears v88bf4 and the
 * count v88b78, starts the records at arr79a28, sets the player frames, projects players, ents,
 * the own kart, the start lights (while v88c38) and shots, and draws the list if it has any. */
void sprites_build(void)
{
    v88bf4 = 0;
    v88b78 = 0;
    p7d86c = arr79a28;
    players_frames();
    players_project();
    ents_project();
    self_project();
    if (v88c38)
        lights_project();
    shots_project();
    if (v88b78)
        sprites_draw();
}

/* ---- 0x289ec, 289 bytes: v7d800's hit timer (caller 0x28ce7 in 0x28cac). The limit is 0x21 ticks
 * for f58 1, else 0x32 (4 in a net game). At 0x32 the hit voice alternates: f58 2 <-> 3 with
 * voices 0x19 / 0x18 when the voice channel is free (the first voice_check gets 0x19 for 2, 0x18
 * for 3, the uninitialised value otherwise). When ticks2 - f4c reaches the limit f58 is cleared;
 * in a net game voice 0xd plays, f56/f58/f5c clear, f02 = 2 and v7edb4 rises by 2 for the kart
 * whose face is v7ec6c, else by 1, capped at 0x63. */
extern int i7ec6c, v7edb4;
#pragma aux i7ec6c "_v7ec6c"

void hit_timer(void)
{
    int lim, v, m;

    if (v7d800->f58 == 1)
        lim = 0x21;
    else
        lim = 0x32;
    if (netvoices)
        lim = 4;
    if (lim == 0x32) {
        switch (v7d800->f58) {
        case 2:
            v = 0x19;
            break;
        case 3:
            v = 0x18;
            break;
        }
        voice_check(v);
        if (voicebusy == 0) {
            if (v7d800->f58 == 2)
                v7d800->f58 = 3;
            else
                v7d800->f58 = 2;
            v = (v7d800->f58 == 2) + 0x18;
            voice_check(v);
            if (voicebusy == 0)
                voice_play(v);
        }
    }
    if ((m = v7d800->f4c, ticks2 - m) >= lim) {   /* the inlined since2() shape */
        v7d800->f58 = 0;
        if (netvoices) {
            voice_play(0xd);
            v7d800->f56 = 0;
            v7d800->f58 = 0;
            v7d800->f5c = 0;
            v7d800->f02 = 2;
            if (v7d800->face == i7ec6c)
                v7edb4 += 2;
            else
                v7edb4++;
            if (v7edb4 > 0x63)
                v7edb4 = 0x63;
        }
    }
}

/* ---- 0x28b20, 380 bytes: catch-up for the computer kart in place n (caller 0x28da9 in 0x28cac),
 * single-player races only (not split screen, net voices or kid_mode). From place 4 on, while
 * v7d800->f04 is not 0 or 1: a kart more than 7 - n + v7ece0 behind karts[0] (f2e) goes to state
 * 3 with f0e 0x7d00 and speed f0a = tbl7e730[v88b84] + 0x10/0x1c/0x24/0x28 for places 4..7; a
 * close one leaves state 3 for 2. From place 5 on, curkart->fac 1..3 adds to v88c24.
 * Written on v88c24 directly: the game holds it in CX for the whole function (and our build does
 * the same); d is an int (movsx load).
 * differs (near-miss, 1 real block): after `f0a = d` the game reloads `mov cx,[ebx+0xa]` for
 * v88c24, ours copies EDX. Tried: a local c (6 declaration orders, register), short d, chained
 * assignment, volatile read, a local struct pointer, a different lvalue for the read; iter 31
 * `(volatile short *)&v7d800->f0a` on the read - 9.5b still forwards the word store into
 * `mov ecx,edx` (GOTCHAS). The other 20 fndiff rows are 3 masked-fixup `[ebx-@]/[ebx+@]` fakes
 * and 17 alignment-epilogue rows (ours 396 bytes vs the game 380, LAYOUT-class). */
extern short v88c24;

void kart_catchup(int n)
{
    int gap, d;

    if (!splitscreen && !netvoices && !kid_mode) {
        gap = karts[0].f2e - karts[n].f2e;
        if (n >= 4 && v7d800->f04 != 1 && 0 != v7d800->f04) {
            if (7 - n + v7ece0 <= gap) {
                if (v7d800->f04 != 3) {
                    d = tbl7e730[v88b84];
                    switch (n) {
                    case 7:
                        d += 0x28;
                        break;
                    case 6:
                        d += 0x24;
                        break;
                    case 5:
                        d += 0x1c;
                        break;
                    case 4:
                        d += 0x10;
                        break;
                    }
                    v7d800->f04 = 3;
                    v7d800->f0a = d;
                    v7d800->f0e = 0x7d00;
                    v88c24 = v7d800->f0a;
                }
            } else if (v7d800->f04 == 3)
                v7d800->f04 = 2;
            if (n >= 5 && curkart->fac <= 3) {
                switch (curkart->fac) {
                case 1:
                    if (n == 7)
                        v88c24 += 5;
                    if (n == 6)
                        v88c24 += 4;
                    if (n == 5)
                        v88c24 += 3;
                    break;
                case 2:
                    if (n == 7)
                        v88c24 = v88c24 + 1;
                    if (n == 6)
                        v88c24 += 2;
                    if (n == 5)
                        v88c24 += 3;
                    break;
                case 3:
                    if (n == 6)
                        v88c24++;
                    if (n == 5)
                        v88c24 += 2;
                    break;
                }
            }
        }
    }
}

/* ---- 0x28cac, 954 bytes: drives the computer karts for one frame (callers 0x3277c, 0x3278d in
 * 0x30aae). Per player (v7d800, v88b72; not the human ones: 0, and 1 in two-player or split
 * screen; f58 set runs hit_timer instead; net games skip f02 == 2): the f04 state sets the step
 * count v88c24 - 0: f0c steps for f06 frames, then 1; 1: f0a steps for f0e frames, then 2; 2: f08
 * steps and kart_catchup; 3: f0a steps until f0e runs out or the gap to karts[0] closes, then 2.
 * A spin (f00, 3 = the other way) pushes x by f14, which falls by 4 a frame. In state 2 a kart
 * within 0x14 (x + y distance) of another adds 0x3c steps; kid_mode without v88c3c takes 0xc off
 * (at least 4). Each step reads the next (x, y) of the track line at f5e (x + the push), moving to
 * the next trklines[] entry (f1c, wrapping after v88b7a) when f10 runs out, and checks the human
 * karts: within 0xe sets f02 = 1 and that kart's f7c. */
extern short v88c3c;
extern struct trkline *v7d7f8;

void cpu_drive(void)
{
    short dir, x, step, y, k;           /* this order (of 120) gives the game's registers */
    int lim, gap, j;

    v7d800 = players;
    for (v88b72 = 0; v88b72 <= nplayers; v88b72++) {
        if (v7d800->f58)
            hit_timer();
        else {
            if (netvoices && v7d800->f02 == 2) {
                v7d800++;
                continue;
            }
            if ((!splitscreen && !twoplayer || v88b72 != 1) && v88b72 != 0) {
                switch (v7d800->f04) {
                case 0:
                    v88c24 = v7d800->f0c;
                    if (--v7d800->f06 <= 0)
                        v7d800->f04 = 1;
                    break;
                case 1:
                    v88c24 = v7d800->f0a;
                    if (--v7d800->f0e <= 0)
                        v7d800->f04 = 2;
                    break;
                case 2:
                    v88c24 = v7d800->f08;
                    kart_catchup(v88b72);
                    break;
                case 3:
                    gap = karts[0].f2e - karts[v88b72].f2e;
                    v88c24 = v7d800->f0a;
                    if (--v7d800->f0e <= 0 || gap <= 7 - v88b72 + v7ece0)
                        v7d800->f04 = 2;
                    break;
                }
                dir = 0;
                if (v7d800->f00) {
                    if (v7d800->f00 == 3)
                        dir = -v7d800->f14;
                    else
                        dir = v7d800->f14;
                    v7d800->f14 -= 4;
                    if (v7d800->f14 <= 0)
                        v7d800->f00 = 0;
                }
                if (v7d800->f00 == 0 && v7d800->f04 == 2 && !netvoices) {
                    x = v7d800->x;
                    y = v7d800->y;
                    for (k = 7; k >= 1; k--) {
                        if (k == v88b72)
                            continue;
                        if (abs(players[k].x - x) + abs(players[k].y - y) < 0x14) {
                            v88c24 += 0x3c;
                            break;
                        }
                    }
                }
                if (kid_mode && v88c3c == 0) {
                    v88c24 -= 0xc;
                    if (v88c24 <= 4)
                        v88c24 = 4;
                }
                for (step = 1; step <= v88c24; step++) {
                    v7d800->x = *(short *)v7d800->f5e;
                    if (dir)
                        v7d800->x += dir;
                    v7d800->f5e += 2;
                    v7d800->y = *(short *)v7d800->f5e;
                    v7d800->f5e += 2;
                    if (--v7d800->f10 == 0) {
                        if (++v7d800->f1c > v88b7a)
                            v7d800->f1c = 0;
                        v7d7f8 = &trklines[v7d800->f1c];
                        v7d800->f1a = v7d7f8->f06;
                        v7d800->f5e = (int)v7d7f8->pts;
                        v7d800->f10 = v7d7f8->n;
                    }
                    if (twoplayer || splitscreen)
                        lim = 1;
                    else
                        lim = 0;
                    for (j = 0; j <= lim; j++) {
                        if (karts[j].f0a == 0 && karts[j].f7e == 0 && v88c3c == 0
                            && abs(v7d800->x - players[j].x) + abs(v7d800->y - players[j].y) < 0xe) {
                            v7d800->f02 = 1;
                            karts[j].f7c = 1;
                        }
                    }
                }
            }
        }
        v7d800++;
    }
}

/* ---- 0x290a0, 3436 bytes: the human kart's frame (curkart; callers 0x325b7, 0x326cf in 0x30aae).
 * v88c42 1: the kart is pushed 0x40 back along the track pair at curpos, kept in 0x400..0xbfe,
 * and (v88b68, v88b6a) is 0x7c further. v88c42 0: while knocked out (f0a) the hit animation
 * (f18 0xe, f1a 0..7, tb7b448/tb7b518) and f0c count down; otherwise the steer keys (ctl_right
 * right -> v88b98, ctl_left left -> v88b8c, swapped while f14) pick the lean animation f1c, btn_go
 * accelerates (f42 up to 0x64, +6 in two-player/net, 0x36 under kid_mode), btn_brake brakes (f42 - 8,
 * voice 0x11) and its hold drives the dope animation, btn_hop hops (f06, voice 0x11), f42 maps to
 * the speed f26 through tbl7e730; then kart_state, kart_move and the boost zone (surf_class 2:
 * in_zone, voice 0xc, f42 0xa0). Every frame f18 > 0 (one tick since f32) steps animation f18:
 * 1/2/14 the hit frames, 3/4 the hop, 5 lean f1a toward f1c, 6/7 tb7b418 frames with a 3-tick hold
 * into 8/9 (the stamp is the dword at +2), 10 the win voice and tb7b378, 13 the tb7b238 loop.
 * Animation resets go to f18 0, f1a 2, f1c 2, f00 0 with tb7b518.
 * MATCH. The game holds curkart in EDX and copies it into EAX at twenty places. KEEP_CURKART (a store of the pointer to
 * itself through a local) makes 9.5b do the same, and so does a local copy that is alive over a few statements (the f06 lines,
 * and f1c/f18 after a left turn at a standstill). What the original had there is not known. The self-copy of f18 in front of the
 * switch, the double copy before f3c = 1 and the empty if before f22 = 0 make no code: they only order the register
 * allocator's list. */
extern short v7e85c, v88b92, v88b90, v88c9c, v88c5c, v88c3a, v88c5a, v88c36;
extern int kd7b4d8[][2], kd7b378[], kd7b238[][2];
#pragma aux kd7b4d8 "_tb7b4d8"
#pragma aux kd7b378 "_arr7b378"
#pragma aux kd7b238 "_arr7b238"
extern int i7d610, i7d620;
#pragma aux i7d610 "_v7d610"
#pragma aux i7d620 "_v7d620"

#define KEEP_CURKART() { struct kart *c = curkart; curkart = c; }

void kart_frame(void)
{
    v88b92 = 0;
    v88b90 = 0;
    if (v88c42) {
        if (v88c42 == 1) {
            v7d690 = (int *)(v7d6a0 + curpos * 8);
            vec_k = 0x40;
            vec_x = *v7d690;
            v7d690++;
            vec_y = *v7d690;
            v7d690--;
            vec_scale();
            i7d610 = -i7d610;
            i7d620 = -i7d620;
            view_x += i7d610;
            view_y += i7d620;
            if (view_x > 0xbfe)
                view_x = 0xbfe;
            if (view_y > 0xbfe)
                view_y = 0xbfe;
            if (view_x < 0x400)
                view_x = 0x400;
            if (view_y < 0x400)
                view_y = 0x400;
            vec_k = 0x7c;
            vec_scale();
            v88b68 = view_x + vec_kx;
            v88b6a = view_y + vec_ky;
        }
    } else {
        if (curkart->f0a) {
            curkart->f26 = v7e85c;
            if (curkart->f0c > 4 && curkart->f0c <= 6 && curkart->f18 != 0xe) {
                curkart->f1a = 0;
                curkart->f18 = 0xe;
                curkart->f4e = &tb7b448[curkart->f1a][v88b7e];
                curkart->f32 = ticks2;
            }
            if (curkart->f18 == 0xe) {
                if (++curkart->f1a >= 8)
                    kart_anim2();
                else
                    curkart->f4e = &tb7b448[curkart->f1a][v88b7e];
            }
            v88b8c = 0;
            v88b98 = 0;
            if (--curkart->f0c <= 4)
                curkart->f0a = 2;
        } else {
            if (ctl_right == 0 && ctl_left == 0 && (curkart->f18 == 0 || curkart->f18 == 5)
                && curkart->f1a != 2) {
                curkart->f18 = 5;
                curkart->f1c = 2;
            }
            v88b98 = ctl_right != 0;
            if (ctl_left) v88b8c = 1; else v88b8c = 0;
            if (curkart->f14) {
                if (v88b8c) {
                    v88b8c = 0;
                    v88b98 = 1;
                } else if (v88b98) {
                    v88b8c = 1;
                    v88b98 = 0;
                }
            }
            if (curkart->f0a) {
                v88b8c = 0;
                v88b98 = 0;
            }
            if (v7d998) {
                if (v88b98 && curkart->f26 == 0) {
                    v88b98 = 0;
                    if (curkart->f18 == 0 || curkart->f18 == 5) {
                        curkart->f1c = 3;
                        curkart->f18 = 5;
                    }
                }
                if (v88b8c && curkart->f26 == 0) {
                    v88b8c = 0;
                    { struct kart *c = curkart;
                        if (curkart->f18 == 0 || curkart->f18 == 5) {
                            c->f1c = 1;
                            c->f18 = 5;
                        }
                        curkart = c;
                    }
                }
            }
            if (v88b8c) {
                if (curkart->f26 == 0 && v88c38)
                    anitimer++;
                else
                    anitimer = 0;
                curkart->f24 = 0;
                curkart->f22++;
                if (curkart->f18 == 0 || curkart->f18 == 5) {
                    curkart->f1c = 0;
                    curkart->f18 = 5;
                }
            } else {
                anitimer = 0;
                curkart->f22 = 0;
            }
            if (v88b98) {
                KEEP_CURKART()
                if (v88b7e) ;
                curkart->f22 = 0;
                curkart->f24++;
                if (curkart->f18 == 0 || curkart->f18 == 5) {
                    curkart->f1c = 4;
                    curkart->f18 = 5;
                }
            } else
                curkart->f24 = 0;
            if (btn_go)
                anitimer = 0;
            if (btn_go && curkart->fb4)
                btn_go = 0;
            if (!twoplayer && !splitscreen && !netvoices) {
                if (btn_brake && v88c38) {
                    if (anikick == 0 && anitimer >= 0x36) {
                        anikick = 1;
                        ani_dope();
                        anitimer = 0;
                    }
                } else
                    anitimer = 0;
            }
            if (btn_brake && curkart->f42 > 0) {
                btn_go = 0;
                voice_check(0x11);
                if (voicebusy == 0)
                    voice_play(0x11);
                curkart->f42 -= 8;
                if (curkart->f42 < 0)
                    curkart->f42 = 0;
                curkart->f26 = tbl7e730[curkart->f42];
            }
            if (btn_go == 0 && players[v88b7e].f62 > 2)
                players[v88b7e].f62 = 0;
            if (kid_mode && v88c3c == 0)
                btn_go = 1;
            if (btn_go || curkart->fb4) {
                if (curkart->fb4 == 0) {
                    if (kid_mode == 0) {
                        if (twoplayer || netvoices)
                            curkart->f42 += 6;
                        else
                            curkart->f42 += 0xa;
                    } else
                        curkart->f42 = 0x36;
                    if (curkart->f42 > 0x64)
                        curkart->f42 = 0x64;
                    if (players[v88b7e].f62 == 0) {
                        players[v88b7e].f62 = 1;
                        players[v88b7e].f54 = 0;
                    }
                } else if (--curkart->fb6 <= 0)
                    curkart->fb4 = 0;
            } else {
                curkart->f42 -= 4;
                if (curkart->f42 < 0)
                    curkart->f42 = 0;
            }
            curkart->f26 = tbl7e730[curkart->f42];
            if (curkart->f0a == 0 && curkart->f3c == 0 && curkart->f20 == 0 && curkart->f42
                && btn_hop && curkart->f06 == 0) {
                voice_play(0x11);
                { struct kart *c = curkart;
                    curkart->f08 = 1;
                    curkart->f06 = (v88b98 != 0) + 1;
                    curkart->f32 = ticks2;
                    curkart = c;
                }
                if (curkart->f06 == 1) {
                    { struct kart *c = curkart; struct kart *d = c; curkart = d; }
                    curkart->f3c = 1;
                    curkart->f18 = 3;
                    curkart->f1a = 0;
                    curkart->f4e = &kd7b4d8[0][v88b7e];
                } else {
                    curkart->f1a = 6;
                    curkart->f18 = 4;
                    curkart->f3c = 2;
                    curkart->f4e = &kd7b4d8[6][v88b7e];
                }
            }
            if (curkart->f0a == 0 && surf_class != 0xa)
                kart_state();
        }
        v88b94 = curkart->f26;
        v7d678 = curpos;
        kart_move();
        if (surf_class == 2 && curkart->fb4 == 0) {
            curkart->fb4 = 1;
            curkart->fb4 = in_zone();
            if (curkart->fb4) {
                voice_play(0xc);
                curkart->f42 = 0xa0;
                curkart->fb6 = 0x10;
                curkart->f26 = tbl7e730[curkart->f42];
            }
        } else if (curkart->f42 <= 0)
            curkart->fb4 = 0;
        if (curkart->f0a)
            return;
        if (v88c3c)
            curkart->f18 = v88c36;
        if ((curkart->f18 && since2(curkart->f32) >= 1) || curkart->f18 == 5) {
            curkart->f32 = ticks2;
            { short v_ = curkart->f18; curkart->f18 = v_; }
            switch (curkart->f18) {
            case 1:
                if (curkart->f20)
                    return;
                if (--curkart->f1a <= 6)
                    { KEEP_CURKART() kart_anim2(); }
                else
                    curkart->f4e = &tb7b448[curkart->f1a][v88b7e];
                break;
            case 2:
                if (curkart->f20)
                    return;
                KEEP_CURKART()
                if (++curkart->f1a >= 6)
                    kart_anim2();
                else
                    curkart->f4e = &tb7b448[curkart->f1a][v88b7e];
                break;
            case 3:
                if (curkart->f3c)
                    return;
                if (++curkart->f1a >= 3)
                    kart_anim2();
                else
                    curkart->f4e = kd7b4d8[curkart->f1a] + v88b7e;
                break;
            case 4:
                if (curkart->f3c)
                    return;
                if (--curkart->f1a <= 3)
                    kart_anim2();
                else
                    curkart->f4e = &kd7b4d8[curkart->f1a][v88b7e];
                break;
            case 6:
                if (curkart->f1a != 0) {
                    if (--curkart->f1a == 0)
                        *(int *)&curkart->f02 = ticks2;
                } else if (since2(*(int *)&curkart->f02) >= 3)
                    curkart->f18 = 8;
                curkart->f4e = &tb7b418[curkart->f1a][v88b7e];
                break;
            case 7:
                if (curkart->f1a != 4) {
                    if (++curkart->f1a == 4)
                        *(int *)&curkart->f02 = ticks2;
                } else if (since2(*(int *)&curkart->f02) >= 3)
                    curkart->f18 = 9;
                curkart->f4e = &tb7b418[curkart->f1a][v88b7e];
                break;
            case 8:
                if (++curkart->f1a >= 2) {
                    curkart->f00 = 0; curkart->f18 = 0; curkart->f1a = 2; curkart->f1c = 2;
                    { int j = curkart->f1a; int i = v88b7e; curkart->f4e = &tb7b518[j][i]; }
                } else
                    curkart->f4e = &tb7b418[curkart->f1a][v88b7e];
                break;
            case 9:
                if (--curkart->f1a <= 2) {
                    curkart->f00 = 0; curkart->f18 = 0; curkart->f1a = 2; curkart->f1c = 2; curkart->f4e = &tb7b518[curkart->f1a][v88b7e];
                } else
                    curkart->f4e = &tb7b418[curkart->f1a][v88b7e];
                break;
            case 5:
                if (curkart->f1a < curkart->f1c)
                    curkart->f1a++;
                else if (curkart->f1a > curkart->f1c)
                    curkart->f1a--;
                if (curkart->f1a == curkart->f1c)
                    curkart->f18 = 0;
                curkart->f4e = &tb7b518[curkart->f1a][v88b7e];
                break;
            case 10:
                if (v88c9c <= 3) {
                    voice_check(myplayer);
                    if (voicebusy == 0) {
                        voice_play(myplayer);
                        v88c9c++;
                    }
                }
                if (++v88c5c == v88c52) {
                    v88c5c = 5;
                    v88c3a++;
                }
                curkart->f4e = (int *)kd7b378 + v88c5c;
                break;
            case 13:
                if (++v88c5a == v88c50) {
                    v88c5a = 0;
                    v88c3a++;
                }
                curkart->f4e = kd7b238[v88c5a];
                break;
            case 14:
                if (++curkart->f1a >= 8)
                    kart_anim2();
                else
                    curkart->f4e = &tb7b448[curkart->f1a][v88b7e];
                break;
            }
        }
    }
}

