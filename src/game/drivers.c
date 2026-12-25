/* ---- 0x283a4, 168 bytes: the track pairs around the heading (callers in kart_move): v7d678's
 * pair -> (v7d614, v7d5e4); the one 0x12 steps behind curpos (wrapping at 0x780) -> (v7d618, v7d5e8),
 * its index v7d5cc; the one 0x12 ahead -> (v7d61c, v7d5ec), index v7d5c8; v7d690 left at the last
 * pair's second word. Same bytes as `(int *)(v7d6a0 + i * 8)`, but the int-pointer form puts the
 * curpos load after the first pair's stores, as the game does (0x283ca), and EBX/ECX the right way
 * round: 31 rows -> MATCH (iter 32). */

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
    v7d800->direction = dirfr7d328[a];
}

/* ---- 0x287ec, 426 bytes: each player's sprite frame as seen by viewer cur_player (callers 0x134dc,
 * 0x135e5, 0x289b4): v88c30 is the viewer's direction class from curpos (as kart_dirframe); per
 * player (v7d800, v88b72; in two-player or the first two of split screen kart_dirframe first)
 * f38[viewer] = dirtab706a0[v88c30][f1a]; with f28[viewer] clear, f30[viewer] is set for frames
 * 0/2/4/6 of the other karts in a net game, else for frame 4 with f5c clear. */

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
        if (shoot_out || (two_race && v88b72 < 2))
            kart_dirframe();
        v = v7d800->view[cur_player] = dirtab706a0[v88c30][v7d800->direction];
        if (v7d800->glance[cur_player] == 0) {
            if (duck_shoot && v88b72 > 0) {
                v7d800->may_glance[cur_player] = 0;
                if (v == 0 || v == 2 || v == 4 || v == 6)
                    v7d800->may_glance[cur_player] = 1;
            } else if (v7d800->view[cur_player] == 4 && v7d800->in_water == 0)
                v7d800->may_glance[cur_player] = 1;
            else
                v7d800->may_glance[cur_player] = 0;
        }
    }
}

/* ---- 0x28998, 84 bytes: builds the frame's sprite list for viewer cur_player: clears v88bf4 and the
 * count v88b78, starts the records at arr79a28, sets the player frames, projects players, ents,
 * the own kart, the start lights (while v88c38) and shots, and draws the list if it has any. */
void sprites_build(void)
{
    v88bf4 = 0;
    v88b78 = 0;
    p7d86c = ((char *)crecs);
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

void hit_timer(void)
{
    int lim, v, m;

    if (v7d800->hit == 1)
        lim = 0x21;
    else
        lim = 0x32;
    if (duck_shoot)
        lim = 4;
    if (lim == 0x32) {
        switch (v7d800->hit) {
        case 2:
            v = 0x19;
            break;
        case 3:
            v = 0x18;
            break;
        }
        voice_check(v);
        if (voicebusy == 0) {
            if (v7d800->hit == 2)
                v7d800->hit = 3;
            else
                v7d800->hit = 2;
            v = (v7d800->hit == 2) + 0x18;
            voice_check(v);
            if (voicebusy == 0)
                voice_play(v);
        }
    }
    if ((m = v7d800->hit_time, ticks2 - m) >= lim) {   /* the inlined since2() shape */
        v7d800->hit = 0;
        if (duck_shoot) {
            voice_play(0xd);
            v7d800->fall_frame = 0;
            v7d800->hit = 0;
            v7d800->in_water = 0;
            v7d800->touched = 2;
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
 * close one leaves state 3 for 2. From place 5 on, curkart->place 1..3 adds to v88c24.
 * Written on v88c24 directly: the game holds it in CX for the whole function (and our build does
 * the same); d is an int (movsx load).
 * differs (near-miss, 1 real block): after `f0a = d` the game reloads `mov cx,[ebx+0xa]` for
 * v88c24, ours copies EDX. Tried: a local c (6 declaration orders, register), short d, chained
 * assignment, volatile read, a local struct pointer, a different lvalue for the read; iter 31
 * `(volatile short *)&v7d800->f0a` on the read - 9.5b still forwards the word store into
 * `mov ecx,edx` (GOTCHAS). The other 20 fndiff rows are 3 masked-fixup `[ebx-@]/[ebx+@]` fakes
 * and 17 alignment-epilogue rows (ours 396 bytes vs the game 380, LAYOUT-class). */

void kart_catchup(int n)
{
    int gap, d;

    if (!two_race && !duck_shoot && !kid_mode) {
        gap = karts[0].progress - karts[n].progress;
        if (n >= 4 && v7d800->pace != 1 && 0 != v7d800->pace) {
            if (7 - n + v7ece0 <= gap) {
                if (v7d800->pace != 3) {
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
                    v7d800->pace = 3;
                    v7d800->fast_speed = d;
                    v7d800->fast_frames = 0x7d00;
                    v88c24 = v7d800->fast_speed;
                }
            } else if (v7d800->pace == 3)
                v7d800->pace = 2;
            if (n >= 5 && curkart->place <= 3) {
                switch (curkart->place) {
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

void cpu_drive(void)
{
    short dir, x, step, y, k;           /* this order (of 120) gives the game's registers */
    int lim, gap, j;

    v7d800 = players;
    for (v88b72 = 0; v88b72 <= nplayers; v88b72++) {
        if (v7d800->hit)
            hit_timer();
        else {
            if (duck_shoot && v7d800->touched == 2) {
                v7d800++;
                continue;
            }
            if ((!two_race && !shoot_out || v88b72 != 1) && v88b72 != 0) {
                switch (v7d800->pace) {
                case 0:
                    v88c24 = v7d800->start_speed;
                    if (--v7d800->start_frames <= 0)
                        v7d800->pace = 1;
                    break;
                case 1:
                    v88c24 = v7d800->fast_speed;
                    if (--v7d800->fast_frames <= 0)
                        v7d800->pace = 2;
                    break;
                case 2:
                    v88c24 = v7d800->speed;
                    kart_catchup(v88b72);
                    break;
                case 3:
                    gap = karts[0].progress - karts[v88b72].progress;
                    v88c24 = v7d800->fast_speed;
                    if (--v7d800->fast_frames <= 0 || gap <= 7 - v88b72 + v7ece0)
                        v7d800->pace = 2;
                    break;
                }
                dir = 0;
                if (v7d800->to_line) {
                    if (v7d800->to_line == 3)
                        dir = -v7d800->line_off;
                    else
                        dir = v7d800->line_off;
                    v7d800->line_off -= 4;
                    if (v7d800->line_off <= 0)
                        v7d800->to_line = 0;
                }
                if (v7d800->to_line == 0 && v7d800->pace == 2 && !duck_shoot) {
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
                    v7d800->x = *(short *)v7d800->line_at;
                    if (dir)
                        v7d800->x += dir;
                    v7d800->line_at += 2;
                    v7d800->y = *(short *)v7d800->line_at;
                    v7d800->line_at += 2;
                    if (--v7d800->line_left == 0) {
                        if (++v7d800->line_part > v88b7a)
                            v7d800->line_part = 0;
                        v7d7f8 = &trklines[v7d800->line_part];
                        v7d800->direction = v7d7f8->f06;
                        v7d800->line_at = (int)v7d7f8->pts;
                        v7d800->line_left = v7d7f8->n;
                    }
                    if (shoot_out || two_race)
                        lim = 1;
                    else
                        lim = 0;
                    for (j = 0; j <= lim; j++) {
                        if (karts[j].jump == 0 && karts[j].crashed == 0 && v88c3c == 0
                            && abs(v7d800->x - players[j].x) + abs(v7d800->y - players[j].y) < 0xe) {
                            v7d800->touched = 1;
                            karts[j].touched = 1;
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
        if (curkart->jump) {
            curkart->speed = v7e85c;
            if (curkart->jump_frames > 4 && curkart->jump_frames <= 6 && curkart->anim != 0xe) {
                curkart->anim_frame = 0;
                curkart->anim = 0xe;
                curkart->pic = &tb7b448[curkart->anim_frame][cur_player];
                curkart->anim_time = ticks2;
            }
            if (curkart->anim == 0xe) {
                if (++curkart->anim_frame >= 8)
                    kart_anim2();
                else
                    curkart->pic = &tb7b448[curkart->anim_frame][cur_player];
            }
            v88b8c = 0;
            v88b98 = 0;
            if (--curkart->jump_frames <= 4)
                curkart->jump = 2;
        } else {
            if (ctl_right == 0 && ctl_left == 0 && (curkart->anim == 0 || curkart->anim == 5)
                && curkart->anim_frame != 2) {
                curkart->anim = 5;
                curkart->anim_end = 2;
            }
            v88b98 = ctl_right != 0;
            if (ctl_left) v88b8c = 1; else v88b8c = 0;
            if (curkart->reversed) {
                if (v88b8c) {
                    v88b8c = 0;
                    v88b98 = 1;
                } else if (v88b98) {
                    v88b8c = 1;
                    v88b98 = 0;
                }
            }
            if (curkart->jump) {
                v88b8c = 0;
                v88b98 = 0;
            }
            if (v7d998) {
                if (v88b98 && curkart->speed == 0) {
                    v88b98 = 0;
                    if (curkart->anim == 0 || curkart->anim == 5) {
                        curkart->anim_end = 3;
                        curkart->anim = 5;
                    }
                }
                if (v88b8c && curkart->speed == 0) {
                    v88b8c = 0;
                    { struct kart *c = curkart;
                        if (curkart->anim == 0 || curkart->anim == 5) {
                            c->anim_end = 1;
                            c->anim = 5;
                        }
                        curkart = c;
                    }
                }
            }
            if (v88b8c) {
                if (curkart->speed == 0 && v88c38)
                    anitimer++;
                else
                    anitimer = 0;
                curkart->right_frames = 0;
                curkart->left_frames++;
                if (curkart->anim == 0 || curkart->anim == 5) {
                    curkart->anim_end = 0;
                    curkart->anim = 5;
                }
            } else {
                anitimer = 0;
                curkart->left_frames = 0;
            }
            if (v88b98) {
                KEEP_CURKART()
                if (cur_player) ;
                curkart->left_frames = 0;
                curkart->right_frames++;
                if (curkart->anim == 0 || curkart->anim == 5) {
                    curkart->anim_end = 4;
                    curkart->anim = 5;
                }
            } else
                curkart->right_frames = 0;
            if (btn_go)
                anitimer = 0;
            if (btn_go && curkart->boost)
                btn_go = 0;
            if (!shoot_out && !two_race && !duck_shoot) {
                if (btn_brake && v88c38) {
                    if (anikick == 0 && anitimer >= 0x36) {
                        anikick = 1;
                        ani_dope();
                        anitimer = 0;
                    }
                } else
                    anitimer = 0;
            }
            if (btn_brake && curkart->throttle > 0) {
                btn_go = 0;
                voice_check(0x11);
                if (voicebusy == 0)
                    voice_play(0x11);
                curkart->throttle -= 8;
                if (curkart->throttle < 0)
                    curkart->throttle = 0;
                curkart->speed = tbl7e730[curkart->throttle];
            }
            if (btn_go == 0 && players[cur_player].smoke > 2)
                players[cur_player].smoke = 0;
            if (kid_mode && v88c3c == 0)
                btn_go = 1;
            if (btn_go || curkart->boost) {
                if (curkart->boost == 0) {
                    if (kid_mode == 0) {
                        if (shoot_out || duck_shoot)
                            curkart->throttle += 6;
                        else
                            curkart->throttle += 0xa;
                    } else
                        curkart->throttle = 0x36;
                    if (curkart->throttle > 0x64)
                        curkart->throttle = 0x64;
                    if (players[cur_player].smoke == 0) {
                        players[cur_player].smoke = 1;
                        players[cur_player].smoke_step = 0;
                    }
                } else if (--curkart->boost_frames <= 0)
                    curkart->boost = 0;
            } else {
                curkart->throttle -= 4;
                if (curkart->throttle < 0)
                    curkart->throttle = 0;
            }
            curkart->speed = tbl7e730[curkart->throttle];
            if (curkart->jump == 0 && curkart->skid == 0 && curkart->spin == 0 && curkart->throttle
                && btn_hop && curkart->hop == 0) {
                voice_play(0x11);
                { struct kart *c = curkart;
                    curkart->hop_frames = 1;
                    curkart->hop = (v88b98 != 0) + 1;
                    curkart->anim_time = ticks2;
                    curkart = c;
                }
                if (curkart->hop == 1) {
                    { struct kart *c = curkart; struct kart *d = c; curkart = d; }
                    curkart->skid = 1;
                    curkart->anim = 3;
                    curkart->anim_frame = 0;
                    curkart->pic = &kd7b4d8[0][cur_player];
                } else {
                    curkart->anim_frame = 6;
                    curkart->anim = 4;
                    curkart->skid = 2;
                    curkart->pic = &kd7b4d8[6][cur_player];
                }
            }
            if (curkart->jump == 0 && surf_class != 0xa)
                kart_state();
        }
        v88b94 = curkart->speed;
        v7d678 = curpos;
        kart_move();
        if (surf_class == 2 && curkart->boost == 0) {
            curkart->boost = 1;
            curkart->boost = in_zone();
            if (curkart->boost) {
                voice_play(0xc);
                curkart->throttle = 0xa0;
                curkart->boost_frames = 0x10;
                curkart->speed = tbl7e730[curkart->throttle];
            }
        } else if (curkart->throttle <= 0)
            curkart->boost = 0;
        if (curkart->jump)
            return;
        if (v88c3c)
            curkart->anim = v88c36;
        if ((curkart->anim && since2(curkart->anim_time) >= 1) || curkart->anim == 5) {
            curkart->anim_time = ticks2;
            { short v_ = curkart->anim; curkart->anim = v_; }
            switch (curkart->anim) {
            case 1:
                if (curkart->spin)
                    return;
                if (--curkart->anim_frame <= 6)
                    { KEEP_CURKART() kart_anim2(); }
                else
                    curkart->pic = &tb7b448[curkart->anim_frame][cur_player];
                break;
            case 2:
                if (curkart->spin)
                    return;
                KEEP_CURKART()
                if (++curkart->anim_frame >= 6)
                    kart_anim2();
                else
                    curkart->pic = &tb7b448[curkart->anim_frame][cur_player];
                break;
            case 3:
                if (curkart->skid)
                    return;
                if (++curkart->anim_frame >= 3)
                    kart_anim2();
                else
                    curkart->pic = kd7b4d8[curkart->anim_frame] + cur_player;
                break;
            case 4:
                if (curkart->skid)
                    return;
                if (--curkart->anim_frame <= 3)
                    kart_anim2();
                else
                    curkart->pic = &kd7b4d8[curkart->anim_frame][cur_player];
                break;
            case 6:
                if (curkart->anim_frame != 0) {
                    if (--curkart->anim_frame == 0)
                        *(int *)&curkart->f02 = ticks2;
                } else if (since2(*(int *)&curkart->f02) >= 3)
                    curkart->anim = 8;
                curkart->pic = &tb7b418[curkart->anim_frame][cur_player];
                break;
            case 7:
                if (curkart->anim_frame != 4) {
                    if (++curkart->anim_frame == 4)
                        *(int *)&curkart->f02 = ticks2;
                } else if (since2(*(int *)&curkart->f02) >= 3)
                    curkart->anim = 9;
                curkart->pic = &tb7b418[curkart->anim_frame][cur_player];
                break;
            case 8:
                if (++curkart->anim_frame >= 2) {
                    curkart->looking = 0; curkart->anim = 0; curkart->anim_frame = 2; curkart->anim_end = 2;
                    { int j = curkart->anim_frame; int i = cur_player; curkart->pic = &tb7b518[j][i]; }
                } else
                    curkart->pic = &tb7b418[curkart->anim_frame][cur_player];
                break;
            case 9:
                if (--curkart->anim_frame <= 2) {
                    curkart->looking = 0; curkart->anim = 0; curkart->anim_frame = 2; curkart->anim_end = 2; curkart->pic = &tb7b518[curkart->anim_frame][cur_player];
                } else
                    curkart->pic = &tb7b418[curkart->anim_frame][cur_player];
                break;
            case 5:
                if (curkart->anim_frame < curkart->anim_end)
                    curkart->anim_frame++;
                else if (curkart->anim_frame > curkart->anim_end)
                    curkart->anim_frame--;
                if (curkart->anim_frame == curkart->anim_end)
                    curkart->anim = 0;
                curkart->pic = &tb7b518[curkart->anim_frame][cur_player];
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
                curkart->pic = (int *)kd7b378 + v88c5c;
                break;
            case 13:
                if (++v88c5a == v88c50) {
                    v88c5a = 0;
                    v88c3a++;
                }
                curkart->pic = kd7b238[v88c5a];
                break;
            case 14:
                if (++curkart->anim_frame >= 8)
                    kart_anim2();
                else
                    curkart->pic = &tb7b448[curkart->anim_frame][cur_player];
                break;
            }
        }
    }
}

