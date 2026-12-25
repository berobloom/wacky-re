/* projection.c: from the track to the screen: karts, things, shots and lights */

/* 0x248ac: sets a video mode */
void setvmode(char mode)
{
    union REGS r;

    r.h.ah = 0;
    r.h.al = mode;
    int386(0x10, &r, &r);
}

/* 0x248d0: the same, without changing the palette */
void setvmode_keep(char mode)
{
    union REGS r3, r1, r2;

    r2.h.al = 1;
    r2.h.ah = 18;
    r2.h.bl = 49;
    int386(0x10, &r2, &r2);
    r1.h.ah = 0;
    r1.h.al = mode;
    int386(0x10, &r1, &r1);
    r2.h.al = 0;
    r2.h.ah = 18;
    r2.h.bl = 49;
    int386(0x10, &r2, &r2);
    r3.h.ah = 0;
    r3.h.al = mode;
    int386(0x10, &r3, &r3);
}

/* 0x24954: file_name = track_name + s. Nobody calls it */
void path_join(char *s)
{
    strcpy(file_name, track_name);
    strcat(file_name, s);
}

/* 0x249b0: the square root, rounded */
int isqrt(int n)
{
    unsigned x, rem, root, d;
    short i;

    if (n <= 1)
        return n;
    x = n;
    rem = 0;
    i = 0;
    root = 0;
    do {
        rem = (rem << 2) | ((x >> 30) & 3);
        root += root;
        d = root + root + 1;
        x <<= 2;
        if (rem >= d) {
            root++;
            rem -= d;
        }
        i++;
    } while (i < 16);
    if (n - root * root >= root - 1)
        root++;
    return root;
}

/* 0x24a08: is (thing_x, thing_y) in front of the player */
short in_sector(void)
{
    int dy, a, b, q, r, dx;

    dx = view_x - thing_x;
    dy = view_y - thing_y;
    dy <<= 16;
    if (dx == 0)
        q = dy;                     /* dead: both arms below set q */
    a = slopes[sight_left];
    b = slopes[sight_right];
    if (dx)
        q = dy / dx;
    else
        q = dy;
    r = 1;
    if ((a > 0 && b > 0) || (a < 0 && b < 0)) {
        if (q < a || q > b)
            r = 0;
    } else if ((a < 0 && q < 0) || (a > 0 && q > 0)) {
        if (q < a)
            r = 0;
    } else if (q > b)
        r = 0;
    return r;
}

/* 0x24a9c: a mark above a kart. Nobody calls it */
void rec_marker(void)
{
    spr_x = CR->x + 5;
    spr_y = CR->y + 12;
    if (curkart->jump != 0)
        spr_y -= curkart->height;
    spr_w = 28;
    spr_h = 11;
    sprptr = mark_pic;
    spr_draw();
}

/* 0x24afc:: a small animation, twice side by side, above a kart; which of the three is the mode */
void marker_draw(short n, short y, short x, short frame, short mode)
{
    short ok;

    ok = 0;
    if (mode == 0) {
        if (n >= 0 && n <= 10) {
            sprptr = marker1_pics;
            ok = 1;
        }
    } else if (mode <= 1) {
        if (curkart->in_water == 0) {
            voice_check(V_BACKFIRE);
            if (voicebusy == 0)
                voice_play(V_BACKFIRE);
        }
        sprptr = marker2_pics;
        ok = 1;
    }
    if (n > 100) {
        sprptr = marker3_pics;
        ok = 1;
    }
    if (view_shown && ok) {
        spr_w = 18;
        spr_h = 13;
        spr_x = x + 5;
        spr_y = y + 11;
        sprptr += frame * 234;
        spr_draw();
        spr_x += 11;
        spr_draw();
    }
}

void drawsprite_clip(void);

/* 0x24bcc: draws the player's kart: jumping, on fire, with dust, sparks and splashes */
void kart_draw(void)
{
    short two, side, i, j;

    two = 0;
    if (shoot_out || two_race)
        two = 1;
    spr_w = CR->w;
    spr_h = CR->h;
    spr_x = CR->x;
    spr_y = CR->y;
    scalep = CR->scaling;
    sprptr = (char *)CR->pic;
    if (cur_player && two)
        spr_y -= p2offset;
    clipy = CR->clip;
    if (curkart->jump != 0) {
        if (curkart->jump == 1) {
            curkart->height += 8;
            if (curkart->height > curkart->jump_top)
                curkart->height = curkart->jump_top;
            spr_y -= curkart->height;
        } else {
            curkart->height -= 8;
            if (curkart->height <= 0) {
                curkart->height = 0;
                curkart->jump = 3;
                voice_check(V_DROP);
                if (voicebusy == 0)
                    voice_play(V_DROP);
            }
            spr_y -= curkart->height;
        }
    }
    if (curkart->splash != 0 && curkart->crashed == 0) {
        if (curkart->splash == 1) {
            if (curkart->splash_frame >= 2 && view_shown)
                spr_draw_scaled();
        } else if (view_shown)
            spr_draw_scaled();
        spr_w = 38;
        spr_h = 28;
        spr_x = 141;
        spr_y = 168;
        if (cur_player && two)
            spr_y -= p2offset;
        sprptr = (char *)curkart->splash_pics + curkart->splash_frame * 1064;
        if (view_shown)
            spr_draw();
        curkart->splash_frame++;
        if (curkart->splash_frame == 4)
            curkart->splash = 0;
    } else if (view_shown)
        spr_draw_scaled();
    if (swipe_done != 0 && curkart->crashed == 0 && curkart->in_water == 0 && view_shown)
        rec_marker();
    if (curkart->jump == 0 && curkart->in_water == 0 && curkart->crashed == 0) {
        set_found = 0;
        cursurf = curkart->ground;
        if (cur_player == 0)
            sets = (struct sprset *)set_onep;
        else
            sets = (struct sprset *)set_twop;
        for (i = 0; i <= 5; i++) {
            if (sprptr == sets->spr) {
                set_found = 1;
                break;
            }
            sets++;
        }
        if (set_found) {
            if (cursurf->k1[track - 1] == 3) {
                side = curkart->dust_id;
                cursurf = curkart->dust;
            } else
                side = cursurf->dust_id;
            if (side != curkart->dust_id) {
                curkart->dust_frame = 0;
                sprptr = (char *)cursurf->dust_pics;
            } else {
                curkart->dust_frame++;
                if (curkart->dust_frame == cursurf->dust_frames)
                    curkart->dust_frame = 0;
                {
                    int frame = curkart->dust_frame;

                    sprptr = (char *)cursurf->dust_pics + cursurf->dust_size * frame;
                }
            }
            if (curkart->speed == 0) {
                curkart->dust_frame = 0;
            } else {
                spr_y = CR->y + 16;
                spr_x = CR->x + sets->dust_x;
                spr_w = cursurf->dust_w;
                {
                    short w = cursurf->dust_h;

                    spr_h = w;
                }
                if (cur_player && two)
                    spr_y -= p2offset;
                if (view_shown)
                    spr_draw();
            }
        } else {
            spr_x = CR->x;
            spr_y = CR->y;
            if (cur_player && two)
                spr_y -= p2offset;
            if (race_over == 0 && players[cur_player].hit == 0)
                marker_draw(curkart->throttle, spr_y, spr_x, players[cur_player].smoke_step, players[cur_player].smoke);
            if (*(cursurf->k2 + track - 1) == 3) {
                side = curkart->dust_id;
                cursurf = curkart->dust;
            } else
                side = cursurf->spray_id;
            if (side != curkart->dust_id) {
                curkart->dust_frame = 0;
                sprptr = (char *)cursurf->spray_pics;
            } else {
                curkart->dust_frame++;
                if (curkart->dust_frame == cursurf->spray_frames)
                    curkart->dust_frame = 0;
                sprptr = (char *)cursurf->spray_pics + curkart->dust_frame * cursurf->spray_size;
            }
            if (curkart->speed == 0) {
                curkart->dust_frame = 0;
            } else {
                spr_w = cursurf->spray_w;
                spr_h = cursurf->spray_h;
                if (spr_h == 24) {
                    voice_check(V_PLIP);
                    if (voicebusy == 0)
                        voice_play(V_PLIP);
                    spr_y = CR->y + 4;
                    spr_x = CR->x + 1;
                    if (cur_player && two)
                        spr_y -= p2offset;
                    if (race_state == RACE_ON && view_shown) {
                        spr_draw();
                        spr_x += 24;
                        spr_draw();
                    }
                } else {
                    spr_y = CR->y + 20;
                    spr_x = CR->x;
                    if (cur_player && two)
                        spr_y -= p2offset;
                    if (race_state == RACE_ON && view_shown) {
                        spr_draw();
                        spr_x += 28;
                        spr_draw();
                    }
                }
            }
        }
        curkart->dust_id = side;
        curkart->dust = cursurf;
        {
            struct surf *surf = cursurf;

            curkart->ground = surf;
        }
    }
    if (swipe_state != 0 && swipe_state != -1) {
        sprptr = swipe_pic;
        spr_w = 28;
        spr_h = 11;
        spr_x = CR->x + 5;
        if (view_shown)
            for (j = 0; j <= 2; j++) {
                spr_y = swipe_y[j];
                drawsprite_clip();
            }
    }
    if (curkart->spark != 0) {
        spr_y = CR->y + 16;
        if (cur_player && two)
            spr_y -= p2offset;
        if (curkart->spark == 3)
            spr_x = CR->x;
        else if (curkart->spark == 4)
            spr_x = CR->x + 30;
        else
            spr_x = (CR->w >> 1) - 1 + CR->x;
        spr_w = 10;
        spr_h = 9;
        {
            char *spark = curkart->spark_pic;

            sprptr = spark;
        }
        if (view_shown)
            spr_draw();
    }
    if (curkart->jump == 3)
        curkart->jump = 0;
}

void rec_swap(void);

/* 0x253d8: sorts everything in view by distance and draws it, the far ones first */
void sprites_draw(void)
{
    short two, i, j, hide;

    view_shown = view_on[cur_player];
    swap_n = 10;
    if (shoot_out || two_race)
        two = 1;
    else
        two = 0;
    swap_tmp = crecs;
    for (i = 1; i <= ncrecs - 1; i++)
        for (j = i + 1; j <= ncrecs; j++)
            if (crecs[i].depth < crecs[j].depth) {
                swap_a = &crecs[i];
                swap_b = &crecs[j];
                rec_swap();
            }
    kart_bump();
    currec = (char *)&crecs[1];
    for (i = 1; i <= ncrecs; i++) {
        if (i == self_rec)
            kart_draw();
        else if (view_shown) {
            hide = 0;
            if (duck_shoot && CR->kind > 0) {
                curdriver = &players[CR->player];
                if (curdriver->duck_lives == 0) {
                    if (curdriver->duck_blink) {
                        hide = 1;
                        curdriver->duck_blink = 0;
                    } else
                        curdriver->duck_blink = 1;
                }
            }
            spr_w = CR->w;
            spr_h = CR->h;
            spr_x = CR->x;
            spr_y = CR->y;
            if (cur_player && two)
                spr_y -= p2offset;
            scalep = CR->scaling;
            sprptr = (char *)CR->pic;
            clipy = CR->clip;
            if (hide == 0)
                spr_draw_scaled();
        }
        currec += 40;
    }
    if (curkart->spark != 0) {
        curkart->spark_frame++;
        if (curkart->spark_frame == 4) {
            curkart->spark = 0;
            curkart->spark_pic = sparkdata;
        } else
            curkart->spark_pic += 90;
    }
}

/* 0x255d4: the other karts: where they are on the screen, and how large */
void players_project(void)
{
    short sy, dy, k, sx, n, c, h;
    int d, side, m, t, r, a;

    for (curdriver = players, drv = 0; drv <= nplayers; drv++) {
        if (self_hidden == 0 && drv == cur_player)
            {curdriver++; continue; }
        thing_x = curdriver->x;
        thing_y = curdriver->y;
        if (thing_x < sight_x1 || thing_x > sight_x2 || thing_y < sight_y1 || thing_y > sight_y2)
            goto next;
        if (in_sector() == 0)
            goto next;
        sx = thing_x - view_x;
        sy = thing_y;
        MATCH_KEEP(short, sy);
        dy = sy - view_y;
        MATCH_KEEP(short, sx); MATCH_KEEP(short, sx);
        r = (dir_x * sx + dir_y * dy) >> 16;
        MATCH_KEEP(int, r);
        side = (dy * dir_x - sx * dir_y) >> 16;
        MATCH_KEEP(short, dy);
        MATCH_KEEP(int, side);
        a = r * 0x93cd >> 16;
        d = r;
        MATCH_KEEP(int, d);
        MATCH_KEEP(int, d);
        MATCH_KEEP(int, d);
        if (dy < sy)
            a = -a;
        c = 160;
        if ((short)a != 0)
            c = 160 - side * 160 / (short)a;
        if (c < 0 || c > 319)
            goto next;
        r = isqrt(side * side + d * d);
        m = lens[c];
        t = r;
        MATCH_KEEP(int, r);
        if (m) {
            t = m * r;
            r = t >> 14;
            if (t - (r << 14) >= 0x1fa0)
                r++;
        }
        MATCH_KEEP(int, r);
        d = r;
        if (d < 0x50 || d > 0x462)
            {curdriver++; continue; }
        k = (d - 124) / 70;
        if (k < 0)
            k = 0;
        if (k > 9)
            k = 9;
        spr_y = ground_y[d];
        scalep = scales[k];
        if (curdriver->touched == 2) {
            if (curdriver->fall_frame > 3)
                {curdriver++; continue; }
            sprptr = boom_pics[curdriver->fall_frame];
        } else if (curdriver->hit == 0 || curdriver->hit > 1)
            sprptr = faces[curdriver->face].img[curdriver->view[cur_player]];
        else
            sprptr = faces[curdriver->face].img[curdriver->hit_view];
        if ((shoot_out || two_race) && karts[drv].in_water && karts[drv].crashed == 0) {
            scalep = scales_ent[k];
            sprptr = *(char **)&karts[drv].water_pics + karts[drv].water_frame * 768;
        }
        scale_size = scalep;
        h = *scale_size++;
        scalep += 2;
        spr_h = *scale_size;
        spr_y -= spr_h;
        spr_w = h;
        if (karts[drv].jump) {
            spr_y -= karts[drv].height;
            if (spr_y < 110)
                spr_y = 110;
        }
        if (spr_y > 199)
            {curdriver++; continue; }
        c -= spr_w >> 1;
        clipy = 0;
        if (c < 0) {
            c = -c;
            spr_w -= c;
            if (spr_w <= 0)
                {curdriver++; continue; }
            c *= spr_h + 1;
            c <<= 2;
            *(char **)&scalep += c;
            c = 0;
        } else if (c + (spr_w - 1) > 319) {
            n = spr_w - 1 + c - 319;
            spr_w -= n;
            if (spr_w <= 0)
                {curdriver++; continue; }
        }
        if (spr_h - 1 + spr_y > 199) {
            n = spr_h - 1 + spr_y - 199;
            spr_h -= n;
            if (spr_h <= 0)
                {curdriver++; continue; }
            clipy = 4 * n;
        }
        currec += 40;
        CR->kind = 1;
        CR->player = drv;
        CR->touched = curdriver->touched;
        CR->w = spr_w;
        CR->h = spr_h;
        CR->x = c;
        CR->depth = d;
        CR->y = spr_y;
        CR->scaling = scalep;
        CR->pic = (int)sprptr;
        ncrecs++;
        CR->clip = clipy;
        CR->size = k;
    next:
        curdriver++;
    }
}

/* 0x25a78: the same for the things on the track */
void ents_project(void)
{
    int d, r, t;
    short sx;
    int m;
    short n;
    int side, a;
    short k, id, dy, sy, i, c;

    for (curent = ents, i = 0; i < nents; i++) {
        if (curent->touched == -1) {
            curent++;
            continue;
        }
        thing_x = curent->x;
        thing_y = curent->y;
        id = curent->id;
        if (thing_x < sight_x1 || thing_x > sight_x2 || thing_y < sight_y1 || thing_y > sight_y2)
            goto next;
        if (in_sector() == 0)
            goto next;
        sx = thing_x - view_x;
        sy = thing_y;
        dy = sy - view_y;
        d = t = (dir_x * sx + dir_y * dy) >> 16;
        side = (dy * dir_x - sx * dir_y) >> 16;
        a = t * 0x93cd >> 16;
        if (dy < sy)
            a = -a;
        c = 160;
        if ((short)a != 0) {
            int q = side * 160 / (short)a;
            c = 160 - q;
        }
        if (c < 0 || c > 319)
           goto next;
        t = r = isqrt(d * d + side * side);
        m = lens[c];
        r = t;
        if (m) {
            t *= m;
            r = t >> 14;
            if (t - (r << 14) >= 0x1fa0)
                r++;
        }
        d = r;
        if (d < 0x50 || d > 0x462) {
            curent++;
            continue;
        }
        k = (d - 124) / 70;
        if (k < 0)
            k = 0;
        if (k > 9)
            k = 9;
        spr_y = ground_y[d];
        scalep = ((short *(*)[20])scales)[attrs[id].size_class][k];
        n = attrs[id].w * attrs[id].h;
        { int f = curent->frame; sprptr = attrs[id].data + f * n; }
        scale_size = scalep;
        scalep += 2;
        spr_w = *scale_size++;
        spr_h = *scale_size;
        spr_y -= spr_h;
        if (spr_y > 199) {
            curent++;
            continue;
        }
        c -= spr_w >> 1;
        clipy = 0;
        if (c < 0) {
            c = -c;
            spr_w -= c;
            if (spr_w <= 0) {
                curent++;
                continue;
            }
            c *= spr_h + 1;
            c <<= 2;
            *(char **)&scalep += c;
            c = 0;
        } else if (c + (spr_w - 1) > 319) {
            n = spr_w - 1 + c - 319;
            spr_w -= n;
            if (spr_w <= 0) {
                curent++;
                continue;
            }
        }
        if (spr_y + (spr_h - 1) > 199) {
            n = spr_h - 1 + spr_y - 199;
            spr_h -= n;
            if (spr_h <= 0) {
                curent++;
                continue;
            }
            { int skip = n * 4; clipy = skip; }
        }
        currec += 40;
        CR->touched = curent->touched;
        CR->kind = -1;
        CR->player = -1;
        CR->size = k;
        CR->x = c;
        CR->depth = d;
        CR->w = spr_w;
        CR->h = spr_h;
        CR->y = spr_y;
        CR->scaling = scalep;
        CR->pic = (int)sprptr;
        ncrecs++;
        CR->clip = clipy;
        CR->thing = i;
    next:
        curent++;
    }
}

/* 0x25e6c: one step of a shot; move: it can hit something */
void shot_step(short move)
{
    short stay;
    int t;

    stay = 0;
    if (curshot->kind >= 1 && curshot->kind != 5) {
        if (curshot->kind > 1)
            stay = 1;
        shot_heading = curshot->dir;
    } else
        switch (curshot->dir) {
        case 0:
            shot_heading = shot_from;
            break;
        case 1:
            shot_heading = shot_from - 30;
            if (shot_heading < 0)
                shot_heading += HEADINGS;
            break;
        case 2:
            shot_heading = shot_from + 30;
            if (shot_heading >= HEADINGS)
                shot_heading -= HEADINGS;
            break;
        }
    if (move && stay) {
        lx0 = curshot->x;
        lx1 = lx0;
        ly0 = curshot->y;
        ly1 = ly0;
    } else {
        t = shot_heading * 8;
        MATCH_CUT(t);
        vecp = (int *)(t + vectors);
        vec_x = *vecp++;
        vec_y = *vecp;
        lx0 = curshot->x;
        ly0 = curshot->y;
        vec_k = curshot->speed;
        vec_scale();
        lx1 = lx0 + vec_kx;
        ly1 = ly0 + vec_ky;
    }
    if (move) {
        surf_class = 0;
        hit_what = 0;
        shot_line();
        if (hit_what != HIT_DRIVER || curshot->kind != 1) {
            curshot->x = lx0;
            curshot->y = ly0;
            return;
        }
        curshot->x = lx1;
        curshot->y = ly1;
        return;
    }
    curshot->x = lx1;
    curshot->y = ly1;
}

/* 0x2602c: moves all shots, and lets them explode */
void shots_move(void)
{
    short i;
    int x, n;

    for (curshot = shots, i = 0; i <= 60; curshot++, i++) {
        if (curshot->on == 0)
            continue;
        curshot->frame++;
        if (curshot->frame >= curshot->nframes) {
            curshot->frame = 0;
            if (curshot->end == 255)
                curshot->on = 0;
        }
        if (curshot->end == 255)
            continue;
        shot_from = players[curshot->owner].pos;
        shot_step(1);
        if (curshot->kind != 1) {
            if (curshot->kind == 0 || curshot->kind == 5) {
                curshot->speed = 100;
                curshot->dist += vec_k;
                if (curshot->dist >= curshot->range)
                    hit_what = HIT_WALL;
            }
        } else {
            if (hit_what == HIT_ENT || hit_what == HIT_WALL) {
                curshot->dir += HEADINGS / 2;
                if (curshot->dir >= HEADINGS)
                    curshot->dir -= HEADINGS;
                vecp = (int *)vectors + curshot->dir * 2;
                x = *vecp++;
                vec_y = *vecp;
                vec_x = x;
                vec_k = curshot->speed;
                vec_scale();
                curshot->x = curshot->x + vec_kx;
                curshot->y = curshot->y + vec_ky;
                hit_what = 0;
            }
        }
        if (hit_what) {
            voice_play(V_PUF);
            n = curshot->owner;
            players[n].shots_out--;
            if (players[curshot->owner].shots_out < 0)
                players[curshot->owner].shots_out = 0;
            curshot->end = 255;
            curshot->nframes = 3;
            curshot->fsize = 234;
            curshot->frame = 0;
            curshot->spr = hogdata;
        }
    }
}

/* 0x261fc: the next picture of everything that moves by itself */
void anim_tick(void)
{
    short on, i;

    curent = ents;
    for (i = 0; i < nents; i++) {
        if (curent->touched == -1) {
            curent++;
            continue;
        }
        curent->touched = 0;
        curent->frame++;
        if (curent->frame == attrs[curent->id].nframes)
            curent->frame = 0;
        curent++;
    }
    for (curdriver = players, i = 1; i <= 8; curdriver++, i++) {
        on = 1;
        if (i == 1)
            on = 0;
        if (shoot_out || two_race && i == 2)
            on = 0;
        if (on) {
            if (curdriver->touched == 2) {
                if (curdriver->fall_frame <= 3 && shoot_out == 0 && two_race == 0)
                    curdriver->fall_frame++;
            } else if (curdriver->hit == 1) {
                curdriver->hit_view++;
                if (curdriver->hit_view > 7)
                    curdriver->hit_view = 0;
            }
        }
        if (curdriver->touched != 2)
            curdriver->touched = 0;
        curdriver->smoke_step++;
        if (curdriver->smoke_step > 3) {
            curdriver->smoke_step = 0;
            if (curdriver->smoke)
                curdriver->smoke++;
        }
    }
    karts[0].touched = 0;
    karts[1].touched = 0;
}

/* 0x2632c: the same as players_project, for the shots */
void shots_project(void)
{
    short sy, dy, k, sx, n, c, i;
    int d, side, m, t, r, a;

    for (curshot = shots, i = 0; i <= 60; i++) {
        if (curshot->on == 0) {
            curshot++;
            continue;
        }
        thing_x = curshot->x;
        thing_y = curshot->y;
        if (thing_x < sight_x1 || thing_x > sight_x2 || thing_y < sight_y1 || thing_y > sight_y2)
           goto next;
        if (in_sector() == 0)
           goto next;
        sx = thing_x - view_x;
        { short v_ = thing_y; sy = v_; }
        dy = sy - view_y;
        t = (dir_y * dy + dir_x * sx) >> 16;
        d = t;
        side = (dy * dir_x - sx * dir_y) >> 16;
        a = t * 0x93cd >> 16;
        if (dy < sy)
            a = -a;
        MATCH_KEEP(short, c);
        c = 160;
        if ((short)a != 0)
            c = 160 - side * 160 / (short)a;
        if (c < 0 || c > 319)
           goto next;
        t = isqrt(d * d + side * side);
        MATCH_KEEP(int, t);
        m = lens[c];
        r = t;
        MATCH_KEEP(int, r);
        if (m) {
            MATCH_KEEP(int, t);
            t *= m;
            r = t >> 14;
            if (t - (r << 14) >= 0x1fa0)
                r++;
        }
        d = r;
        MATCH_KEEP(int, d);
        if (d < 0x50 || d > 0x462) {
            curshot++;
            continue;
        }
        k = (d - 124) / 70;
        if (k < 0)
            k = 0;
        if (k > 9)
            k = 9;
        spr_y = ground_y[d];
        scalep = scales_shot[k];
        scale_size = scalep;
        scalep += 2;
        spr_w = *scale_size++;
        spr_h = *scale_size;
        spr_y -= spr_h;
        if (spr_y > 199) {
            curshot++;
            continue;
        }
        c -= spr_w >> 1;
        clipy = 0;
        if (c < 0) {
            { short v_ = -c; c = v_; }
            spr_w -= c;
            if (spr_w <= 0) {
                curshot++;
                continue;
            }
            c *= spr_h + 1;
            c <<= 2;
            *(char **)&scalep += c;
            c = 0;
        } else if (c + (spr_w - 1) > 319) {
            n = spr_w - 1 + c - 319;
            spr_w -= n;
            if (spr_w <= 0) {
                curshot++;
                continue;
            }
        }
        if (spr_h - 1 + spr_y > 199) {
            n = spr_h - 1 + spr_y - 199;
            spr_h -= n;
            if (spr_h <= 0) {
                curshot++;
                continue;
            }
            clipy = n * 4;
        }
        currec += 40;
        CR->touched = 0;
        CR->kind = -1;
        CR->player = -1;
        MATCH_KEEP(short, k);
        CR->size = k;
        MATCH_KEEP(short, k);
        CR->x = c;
        CR->depth = d;
        CR->w = spr_w;
        CR->h = spr_h;
        CR->y = spr_y;
        CR->scaling = scalep;
        CR->clip = clipy;
        ncrecs++;
        CR->pic = (int)(curshot->spr + curshot->fsize * curshot->frame);
    next:
        curshot++;
    }
}

/* 0x266a8: the same for the starting lights; they also start the race */
void lights_project(void)
{
    short sy, dy, k, sx, n, c, h, a;
    int d, side, m, t, r;            /* t: the value being worked on, all the way */

    if (race_state)
        lights_shown = 0;
    switch (race_state) {
    case 1:
        t = (m = lights_start, ticks2 - m);
        if (t >= 34) {
            race_state = RACE_ON;
            light = 2;
            voice_play(V_START);
        } else if (t >= 17)
            light = 1;
        break;
    case 2:
        break;
    }
    thing_x = lights_x;
    thing_y = lights_y;
    if (thing_x < sight_x1 || thing_x > sight_x2 || thing_y < sight_y1 || thing_y > sight_y2)
        return;
    if (in_sector() == 0)
        return;
    sx = thing_x - view_x;
    sy = thing_y;
    dy = sy - view_y;
    t = (dir_x * sx + dir_y * dy) >> 16;
    d = t;
    a = t * 0x93cd >> 16;
    side = (dy * dir_x - sx * dir_y) >> 16;
    if (dy < sy)
        a = -a;
    c = 160;
    if (a != 0)
        c = 160 - side * 160 / a;
    if (c < 0 || c > 319)
        return;
    t = isqrt(side * side + d * d);
    m = lens[c];
    r = t;
    if (m) {
        t *= m;
        r = t >> 14;
        if (t - (r << 14) >= 0x1fa0)
            r++;
    }
    d = r;
    if (d < 0x50 || d > 0x462)
        return;
    k = (d - 124) / 70;
    if (k < 0)
        k = 0;
    if (k > 9)
        k = 9;
    spr_y = ground_y[d];
    scalep = scales[k];
    scale_size = scalep;
    scalep += 2;
    spr_w = *scale_size++;
    spr_h = *scale_size;
    spr_y -= spr_h;
    if (spr_y > 199)
        return;
    c -= spr_w >> 1;
    clipy = 0;
    if (c < 0) {
        c = -c;
        spr_w -= c;
        if (spr_w <= 0)
            return;
        c *= spr_h + 1;
        c <<= 2;
        *(char **)&scalep += c;
        c = 0;
    } else if (spr_w - 1 + c > 319) {
        n = spr_w - 1 + c - 319;
        spr_w -= n;
        if (spr_w <= 0)
            return;
    }
    if (spr_h - 1 + spr_y > 199) {
        n = spr_h - 1 + spr_y - 199;
        spr_h -= n;
        if (spr_h <= 0)
            return;
        clipy = n * 4;
    }
    currec += 40;
    CR->touched = 0;
    CR->kind = -1;
    CR->player = -1;
    CR->size = k;
    CR->x = c;
    CR->depth = d;
    CR->w = spr_w;
    CR->h = spr_h;
    CR->y = spr_y;
    CR->scaling = scalep;
    CR->clip = clipy;
    lights_shown = 1;
    ncrecs++;
    CR->pic = (int)lights[light];
}

/* 0x26a3c: the player's own kart, at the bottom in the middle, also when it falls */
void self_project(void)
{
    short x, n, k;
    int m;
    int skip;

    if (fall_state == FALL_GONE || self_hidden)
        return;
    if ((shoot_out || two_race || duck_shoot) && curkart->crashed && players[cur_player].fall_frame > 3) {
        players[cur_player].fall_frame++;
        return;
    }
    clipy = 0;
    x = 160;
    if (curkart->in_water) {
        voice_check(V_HORN);
        if (voicebusy == 0)
            voice_play(V_HORN);
        scalep = scales_ent[0];
        sprptr = (char *)curkart->water_pics + curkart->water_frame * 768;
        spr_y = ground_y[124];
        curkart->water_frame++;
        if (curkart->water_frame == 8)
            curkart->water_frame = 0;
        if (curkart->surface != SURF_WALL && water_kind != curkart->surface) {
            players[cur_player].in_water = 0;
            curkart->in_water = 0;
            curkart->splash_frame = 0;
            curkart->splash = 2;
            voice_play(V_SPLASH);
        }
    } else {
        scalep = scales[0];
        spr_y = ground_y[124];
        if (fall_state) {
            n = fall_pic + 1;
            k = fall_state;
            switch (k) {
            case 1:
                curkart->pic = &up_anim[fall_pic];
                fall_pic = n;
                if (n == 8)
                    fall_pic = 0;
                fall_y -= 6;
                if (fall_y <= 114) {
                    fall_y = 114;
                    fall_state = FALL_TOP;
                    curkart->pic = fall_anim;
                    fall_pic = 0;
                    fall_time = ticks2;
                }
                break;
            case 2:
                curkart->pic = &fall_anim[fall_pic];
                if ((m = fall_time, ticks2 - m) >= 11)
                    fall_state = FALL_DOWN;
                break;
            case 3:
                fall_pic = n;
                if (n == fall_pics)
                    fall_pic = 0;
                curkart->pic = &fall_anim[fall_pic];
                fall_y += 4;
                if (fall_y > 199) {
                    fall_y = 199;
                    fall_state = FALL_GONE;
                    fall_time = ticks2;
                }
                break;
            }
        }
        sprptr = (char *)*curkart->pic;
    }
    if (curkart->crashed && fall_state == 0) {
        curkart->in_water = 0;
        scalep = scales[0];
        sprptr = boom_pics[players[cur_player].fall_frame];
        players[cur_player].fall_frame++;
    }
    scale_size = scalep;
    spr_w = *scale_size++;
    spr_h = *scale_size;
    spr_y -= spr_h;
    scalep += 2;
    if (curkart->speed > 0 && curkart->in_water == 0 && curkart->crashed == 0 && race_state == RACE_ON) {
        if (curkart->bob) {
            spr_y--;
            curkart->bob = 0;
        } else
            curkart->bob = 1;
    }
    x -= spr_w >> 1;
    if (curkart->in_water == 0) {
        if (fall_state) {
            spr_y = fall_y;
            if ((spr_h - 1) + spr_y > 199) {
                n = spr_h - 1 + spr_y - 199;
                spr_h -= n;
                skip = n * 4;
                clipy = skip;
            }
        } else if (curkart->speed == 0 && curkart->surface == 5) {
            clipy = 16;
            spr_h -= 4;
            spr_y += 4;
        }
    }
    currec += 40;
    CR->touched = 0;
    CR->kind = 0;
    CR->depth = 124;
    CR->player = cur_player;
    CR->x = x;
    CR->y = spr_y;
    CR->w = spr_w;
    CR->h = spr_h;
    CR->scaling = scalep;
    CR->pic = (int)sprptr;
    ncrecs++;
    CR->clip = clipy;
}

