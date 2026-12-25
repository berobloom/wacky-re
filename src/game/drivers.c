/* drivers.c: directions, the computer's drivers, and a frame of the player's kart */

/* 0x283a4: the direction ahead, and those a little to the left and right */
void track_around(void)
{
    vecp = (int *)vectors + move_heading * 2;
    dir_x = *vecp++;
    dir_y = *vecp;
    heading_minus = facing - 0x12;
    if (heading_minus < 0)
        heading_minus += 0x780;
    vecp = (int *)vectors + heading_minus * 2;
    dirr_x = *vecp++;
    dirr_y = *vecp;
    heading_plus = facing + 0x12;
    if (heading_plus >= 0x780)
        heading_plus -= 0x780;
    vecp = (int *)vectors + heading_plus * 2;
    dirl_x = *vecp++;
    dirl_y = *vecp;
}

/* 0x2844c: the direction ahead, in vec_x and vec_y */
void track_here(void)
{
    vecp = (int *)(facing * 8 + a6a0);
    vec_x = *vecp++;
    vec_y = *vecp--;
}

/* 0x28480: a box round everything that can be in view */
void view_box(void)
{
    short x1, x2, y1, y2;               /* this order (one of five of 24) gives the registers */

    sight_left = facing - 0xa0;
    if (sight_left < 0)
        sight_left += 0x780;
    vecp = (int *)(vectors + sight_left * 8);
    vec_x = *vecp++;
    vec_k = 0x462;
    vec_y = *vecp;
    vec_scale();
    x1 = view_x + vec_kx;
    y1 = view_y + vec_ky;
    sight_right = facing + 0xa0;
    if (sight_right >= 0x780)
        sight_right -= 0x780;
    vecp = (int *)(vectors + sight_right * 8);
    vec_x = *vecp++;
    vec_k = 0x462;
    vec_y = *vecp;
    vec_scale();
    x2 = view_x + vec_kx;
    y2 = view_y + vec_ky;
    sight_y1 = y1;
    if (y1 > view_y)
        sight_y1 = view_y;
    if (y2 < sight_y1)
        sight_y1 = y2;
    sight_x1 = x1;
    if (x1 > view_x)
        sight_x1 = view_x;
    if (x2 < sight_x1)
        sight_x1 = x2;
    sight_y2 = y1;
    if (y1 < view_y)
        sight_y2 = view_y;
    if (y2 > sight_y2)
        sight_y2 = y2;
    sight_x2 = x1;
    if (x1 < view_x)
        sight_x2 = view_x;
    if (x2 > sight_x2)
        sight_x2 = x2;
    vecp = (int *)(vectors + facing * 8);
    vec_x = *vecp++;
    vec_y = *vecp--;
    dir_x = vec_x;
    dir_y = vec_y;
}

void dac_put8(void);
void dac_put5(void);

/* 0x28668: the colours that move: water and so on */
void cycles_step(void)
{
    if (cycle_wait == 0)
        return;
    if (cycle4_wait >= cycle4_every) {
        if (++cycle4_step > 3)
            cycle4_step = 0;
        dac_src = cycle4_pal + cycle4_step * 12;
        dac_put8();
        cycle4_wait = 0;
    }
    if (cycle_step == 3 && cycle_wait >= cycle_rest) {
        cycle_step = 4;
        cycle_wait = 0;
        dac_src = cycle_pal + 0x3c;
        dac_put5();
    } else if (cycle_wait >= cycle_every && cycle_step != 3) {
        if (++cycle_step > 8)
            cycle_step = 0;
        cycle_wait = 0;
        dac_src = cycle_pal + cycle_step * 15;
        dac_put5();
    }
    cycle_wait++;
    cycle4_wait++;
}

/* 0x2876c: in which of 8 directions the driver goes */
void kart_dirframe(void)
{
    int pos;
    short a, r;

    pos = curdriver->pos;
    octant = pos / 0xf0;
    r = pos % 0xf0;
    a = octant & 7;
    if (r >= 0x78) {
        if (pos > octant) {
            if (++a > 7)
                a = 0;
        } else if (--a < 0)
            a = 7;
    }
    curdriver->direction = octant_view[a];
}

/* 0x287ec: which side of each kart the player sees */
void players_frames(void)
{
    short r, v;

    octant = facing / 0xf0;
    r = facing % 0xf0;
    v88c30 = octant & 7;
    if (r >= 0x78) {
        if (octant < facing) {
            if (++v88c30 > 7)
                v88c30 = 0;
        } else if (--v88c30 < 0)
            v88c30 = 7;
    }
    curdriver = players;
    for (drv = 0; drv <= nplayers; drv++, curdriver++) {
        if (shoot_out || (two_race && drv < 2))
            kart_dirframe();
        v = curdriver->view[cur_player] = dirtab706a0[v88c30][curdriver->direction];
        if (curdriver->glance[cur_player] == 0) {
            if (duck_shoot && drv > 0) {
                curdriver->may_glance[cur_player] = 0;
                if (v == 0 || v == 2 || v == 4 || v == 6)
                    curdriver->may_glance[cur_player] = 1;
            } else if (curdriver->view[cur_player] == 4 && curdriver->in_water == 0)
                curdriver->may_glance[cur_player] = 1;
            else
                curdriver->may_glance[cur_player] = 0;
        }
    }
}

/* 0x28998: makes and draws the list of everything in view */
void sprites_build(void)
{
    v88bf4 = 0;
    ncrecs = 0;
    currec = ((char *)crecs);
    players_frames();
    players_project();
    ents_project();
    self_project();
    if (lights_shown)
        lights_project();
    shots_project();
    if (ncrecs)
        sprites_draw();
}

/* 0x289ec: a driver was shot: how long it stands still */
void hit_timer(void)
{
    int lim, v, m;

    if (curdriver->hit == 1)
        lim = 0x21;
    else
        lim = 0x32;
    if (duck_shoot)
        lim = 4;
    if (lim == 0x32) {
        switch (curdriver->hit) {
        case 2:
            v = 0x19;
            break;
        case 3:
            v = 0x18;
            break;
        }
        voice_check(v);
        if (voicebusy == 0) {
            if (curdriver->hit == 2)
                curdriver->hit = 3;
            else
                curdriver->hit = 2;
            v = (curdriver->hit == 2) + 0x18;
            voice_check(v);
            if (voicebusy == 0)
                voice_play(v);
        }
    }
    if ((m = curdriver->hit_time, ticks2 - m) >= lim) {   /* the inlined since2() shape */
        curdriver->hit = 0;
        if (duck_shoot) {
            voice_play(0xd);
            curdriver->fall_frame = 0;
            curdriver->hit = 0;
            curdriver->in_water = 0;
            curdriver->touched = 2;
            if (curdriver->face == duck_face)
                duck_score += 2;
            else
                duck_score++;
            if (duck_score > 0x63)
                duck_score = 0x63;
        }
    }
}

/* 0x28b20: the computer's drivers that fall behind go faster */
void kart_catchup(int n)
{
    int gap, d;

    if (!two_race && !duck_shoot && !kid_mode) {
        gap = karts[0].progress - karts[n].progress;
        if (n >= 4 && curdriver->pace != 1 && 0 != curdriver->pace) {
            if (7 - n + catch_up <= gap) {
                if (curdriver->pace != 3) {
                    d = speeds[cpu_top];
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
                    curdriver->pace = 3;
                    curdriver->fast_speed = d;
                    curdriver->fast_frames = 0x7d00;
                    cpu_steps = curdriver->fast_speed;
                }
            } else if (curdriver->pace == 3)
                curdriver->pace = 2;
            if (n >= 5 && curkart->place <= 3) {
                switch (curkart->place) {
                case 1:
                    if (n == 7)
                        cpu_steps += 5;
                    if (n == 6)
                        cpu_steps += 4;
                    if (n == 5)
                        cpu_steps += 3;
                    break;
                case 2:
                    if (n == 7)
                        cpu_steps = cpu_steps + 1;
                    if (n == 6)
                        cpu_steps += 2;
                    if (n == 5)
                        cpu_steps += 3;
                    break;
                case 3:
                    if (n == 6)
                        cpu_steps++;
                    if (n == 5)
                        cpu_steps += 2;
                    break;
                }
            }
        }
    }
}

/* 0x28cac: moves the computer's drivers along the line */
void cpu_drive(void)
{
    short dir, x, step, y, k;           /* this order (of 120) gives the game's registers */
    int lim, gap, j;

    curdriver = players;
    for (drv = 0; drv <= nplayers; drv++) {
        if (curdriver->hit)
            hit_timer();
        else {
            if (duck_shoot && curdriver->touched == 2) {
                curdriver++;
                continue;
            }
            if ((!two_race && !shoot_out || drv != 1) && drv != 0) {
                switch (curdriver->pace) {
                case 0:
                    cpu_steps = curdriver->start_speed;
                    if (--curdriver->start_frames <= 0)
                        curdriver->pace = 1;
                    break;
                case 1:
                    cpu_steps = curdriver->fast_speed;
                    if (--curdriver->fast_frames <= 0)
                        curdriver->pace = 2;
                    break;
                case 2:
                    cpu_steps = curdriver->speed;
                    kart_catchup(drv);
                    break;
                case 3:
                    gap = karts[0].progress - karts[drv].progress;
                    cpu_steps = curdriver->fast_speed;
                    if (--curdriver->fast_frames <= 0 || gap <= 7 - drv + catch_up)
                        curdriver->pace = 2;
                    break;
                }
                dir = 0;
                if (curdriver->to_line) {
                    if (curdriver->to_line == 3)
                        dir = -curdriver->line_off;
                    else
                        dir = curdriver->line_off;
                    curdriver->line_off -= 4;
                    if (curdriver->line_off <= 0)
                        curdriver->to_line = 0;
                }
                if (curdriver->to_line == 0 && curdriver->pace == 2 && !duck_shoot) {
                    x = curdriver->x;
                    y = curdriver->y;
                    for (k = 7; k >= 1; k--) {
                        if (k == drv)
                            continue;
                        if (abs(players[k].x - x) + abs(players[k].y - y) < 0x14) {
                            cpu_steps += 0x3c;
                            break;
                        }
                    }
                }
                if (kid_mode && race_over == 0) {
                    cpu_steps -= 0xc;
                    if (cpu_steps <= 4)
                        cpu_steps = 4;
                }
                for (step = 1; step <= cpu_steps; step++) {
                    curdriver->x = *(short *)curdriver->line_at;
                    if (dir)
                        curdriver->x += dir;
                    curdriver->line_at += 2;
                    curdriver->y = *(short *)curdriver->line_at;
                    curdriver->line_at += 2;
                    if (--curdriver->line_left == 0) {
                        if (++curdriver->line_part > nlines)
                            curdriver->line_part = 0;
                        curline = &trklines[curdriver->line_part];
                        curdriver->direction = curline->f06;
                        curdriver->line_at = (int)curline->pts;
                        curdriver->line_left = curline->n;
                    }
                    if (shoot_out || two_race)
                        lim = 1;
                    else
                        lim = 0;
                    for (j = 0; j <= lim; j++) {
                        if (karts[j].jump == 0 && karts[j].crashed == 0 && race_over == 0
                            && abs(curdriver->x - players[j].x) + abs(curdriver->y - players[j].y) < 0xe) {
                            curdriver->touched = 1;
                            karts[j].touched = 1;
                        }
                    }
                }
            }
        }
        curdriver++;
    }
}

#define KEEP_CURKART() { struct kart *c = curkart; curkart = c; }

/* 0x290a0: a frame of the player's kart: the keys, the speed, turning and moving */
void kart_frame(void)
{
    turn_left = 0;
    turn_right = 0;
    if (fall_state) {
        if (fall_state == 1) {
            vecp = (int *)(vectors + facing * 8);
            vec_k = 0x40;
            vec_x = *vecp;
            vecp++;
            vec_y = *vecp;
            vecp--;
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
            at_x = view_x + vec_kx;
            at_y = view_y + vec_ky;
        }
    } else {
        if (curkart->jump) {
            curkart->speed = hop_speed;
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
            steer_left = 0;
            steer_right = 0;
            if (--curkart->jump_frames <= 4)
                curkart->jump = 2;
        } else {
            if (ctl_right == 0 && ctl_left == 0 && (curkart->anim == 0 || curkart->anim == 5)
                && curkart->anim_frame != 2) {
                curkart->anim = 5;
                curkart->anim_end = 2;
            }
            steer_right = ctl_right != 0;
            if (ctl_left) steer_left = 1; else steer_left = 0;
            if (curkart->reversed) {
                if (steer_left) {
                    steer_left = 0;
                    steer_right = 1;
                } else if (steer_right) {
                    steer_left = 1;
                    steer_right = 0;
                }
            }
            if (curkart->jump) {
                steer_left = 0;
                steer_right = 0;
            }
            if (demo_state) {
                if (steer_right && curkart->speed == 0) {
                    steer_right = 0;
                    if (curkart->anim == 0 || curkart->anim == 5) {
                        curkart->anim_end = 3;
                        curkart->anim = 5;
                    }
                }
                if (steer_left && curkart->speed == 0) {
                    steer_left = 0;
                    { struct kart *c = curkart;
                        if (curkart->anim == 0 || curkart->anim == 5) {
                            c->anim_end = 1;
                            c->anim = 5;
                        }
                        curkart = c;
                    }
                }
            }
            if (steer_left) {
                if (curkart->speed == 0 && lights_shown)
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
            if (steer_right) {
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
                if (btn_brake && lights_shown) {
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
                curkart->speed = speeds[curkart->throttle];
            }
            if (btn_go == 0 && players[cur_player].smoke > 2)
                players[cur_player].smoke = 0;
            if (kid_mode && race_over == 0)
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
            curkart->speed = speeds[curkart->throttle];
            if (curkart->jump == 0 && curkart->skid == 0 && curkart->spin == 0 && curkart->throttle
                && btn_hop && curkart->hop == 0) {
                voice_play(0x11);
                { struct kart *c = curkart;
                    curkart->hop_frames = 1;
                    curkart->hop = (steer_right != 0) + 1;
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
        move_speed = curkart->speed;
        move_heading = facing;
        kart_move();
        if (surf_class == 2 && curkart->boost == 0) {
            curkart->boost = 1;
            curkart->boost = in_zone();
            if (curkart->boost) {
                voice_play(0xc);
                curkart->throttle = 0xa0;
                curkart->boost_frames = 0x10;
                curkart->speed = speeds[curkart->throttle];
            }
        } else if (curkart->throttle <= 0)
            curkart->boost = 0;
        if (curkart->jump)
            return;
        if (race_over)
            curkart->anim = end_anim;
        if ((curkart->anim && since2(curkart->anim_time) >= 1) || curkart->anim == 5) {
            curkart->anim_time = ticks2;
            MATCH_KEEP(short, curkart->anim);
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
                if (++lose_pic == lose_pics) {
                    lose_pic = 5;
                    v88c3a++;
                }
                curkart->pic = (int *)kd7b378 + lose_pic;
                break;
            case 13:
                if (++win_pic == win_pics) {
                    win_pic = 0;
                    v88c3a++;
                }
                curkart->pic = kd7b238[win_pic];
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

