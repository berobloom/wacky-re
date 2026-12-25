/* projection.c: from the track to the screen: karts, things, shots and lights */

/* 0x248ac: sets a video mode */
void setvmode(char mode)
{
    union REGS r;

    r.h.ah = 0;                       /* first: the order of the copies inlined in main (0x35dd0) */
    r.h.al = mode;
    int386(0x10, &r, &r);
}

/* 0x248d0: the same, without changing the palette */
void setvmode_keep(char mode)
{
    union REGS r3, r1, r2;

    r2.h.al = 1;
    r2.h.ah = 0x12;
    r2.h.bl = 0x31;
    int386(0x10, &r2, &r2);
    r1.h.ah = 0;
    r1.h.al = mode;
    int386(0x10, &r1, &r1);
    r2.h.al = 0;
    r2.h.ah = 0x12;
    r2.h.bl = 0x31;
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
    spr_y = CR->y + 0xc;
    if (curkart->jump != 0)
        spr_y -= curkart->height;
    spr_w = 0x1c;
    spr_h = 0xb;
    sprptr = gn7c528;
    spr_draw();
}

/* 0x24afc: the digits above a kart: what it gives, or what it costs */
void marker_draw(short n, short y, short x, short frame, short mode)
{
    short ok;

    ok = 0;
    if (mode == 0) {
        if (n >= 0 && n <= 10) {
            sprptr = hm7d724;
            ok = 1;
        }
    } else if (mode <= 1) {
        if (curkart->in_water == 0) {
            voice_check(0x18);
            if (voicebusy == 0)
                voice_play(0x18);
        }
        sprptr = hm7d720;
        ok = 1;
    }
    if (n > 100) {
        sprptr = hm7d71c;
        ok = 1;
    }
    if (view_shown && ok) {
        spr_w = 0x12;
        spr_h = 0xd;
        spr_x = x + 5;
        spr_y = y + 0xb;
        sprptr += frame * 0xea;
        spr_draw();
        spr_x += 0xb;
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
    p7d838 = CR->scaling;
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
                voice_check(0x17);
                if (voicebusy == 0)
                    voice_play(0x17);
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
        spr_w = 0x26;
        spr_h = 0x1c;
        spr_x = 0x8d;
        spr_y = 0xa8;
        if (cur_player && two)
            spr_y -= p2offset;
        sprptr = (char *)curkart->splash_pics + curkart->splash_frame * 0x428;
        if (view_shown)
            spr_draw();
        curkart->splash_frame++;
        if (curkart->splash_frame == 4)
            curkart->splash = 0;
    } else if (view_shown)
        spr_draw_scaled();
    if (v88c9e != 0 && curkart->crashed == 0 && curkart->in_water == 0 && view_shown)
        rec_marker();
    if (curkart->jump == 0 && curkart->in_water == 0 && curkart->crashed == 0) {
        v88bfa = 0;
        cursurf = curkart->ground;
        if (cur_player == 0)
            sets = (struct sprset *)v7d884;
        else
            sets = (struct sprset *)v7d888;
        for (i = 0; i <= 5; i++) {
            if (sprptr == sets->spr) {
                v88bfa = 1;
                break;
            }
            sets++;
        }
        if (v88bfa) {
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
                spr_y = CR->y + 0x10;
                spr_x = CR->x + sets->f04;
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
                if (spr_h == 0x18) {
                    voice_check(0x10);
                    if (voicebusy == 0)
                        voice_play(0x10);
                    spr_y = CR->y + 4;
                    spr_x = CR->x + 1;
                    if (cur_player && two)
                        spr_y -= p2offset;
                    if (race_state == 2 && view_shown) {
                        spr_draw();
                        spr_x += 0x18;
                        spr_draw();
                    }
                } else {
                    spr_y = CR->y + 0x14;
                    spr_x = CR->x;
                    if (cur_player && two)
                        spr_y -= p2offset;
                    if (race_state == 2 && view_shown) {
                        spr_draw();
                        spr_x += 0x1c;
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
    if (v88c8c != 0 && v88c8c != -1) {
        sprptr = gn7c52c;
        spr_w = 0x1c;
        spr_h = 0xb;
        spr_x = CR->x + 5;
        if (view_shown)
            for (j = 0; j <= 2; j++) {
                spr_y = tb80ae8[j];
                drawsprite_clip();
            }
    }
    if (curkart->spark != 0) {
        spr_y = CR->y + 0x10;
        if (cur_player && two)
            spr_y -= p2offset;
        if (curkart->spark == 3)
            spr_x = CR->x;
        else if (curkart->spark == 4)
            spr_x = CR->x + 0x1e;
        else
            spr_x = (CR->w >> 1) - 1 + CR->x;
        spr_w = 0xa;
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
        if (i == v88c12)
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
            p7d838 = CR->scaling;
            sprptr = (char *)CR->pic;
            clipy = CR->clip;
            if (hide == 0)
                spr_draw_scaled();
        }
        currec += 0x28;
    }
    if (curkart->spark != 0) {
        curkart->spark_frame++;
        if (curkart->spark_frame == 4) {
            curkart->spark = 0;
            curkart->spark_pic = sparkdata;
        } else
            curkart->spark_pic += 0x5a;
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
        c = 0xa0;
        if ((short)a != 0)
            c = 0xa0 - side * 0xa0 / (short)a;
        if (c < 0 || c > 0x13f)
            goto next;
        r = isqrt(side * side + d * d);
        m = tb6b7f8[c];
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
        k = (d - 0x7c) / 0x46;
        if (k < 0)
            k = 0;
        if (k > 9)
            k = 9;
        spr_y = tb6bd00[d];
        p7d838 = tab6e470[k];
        if (curdriver->touched == 2) {
            if (curdriver->fall_frame > 3)
                {curdriver++; continue; }
            sprptr = gnspr[curdriver->fall_frame];
        } else if (curdriver->hit == 0 || curdriver->hit > 1)
            sprptr = faces[curdriver->face].img[curdriver->view[cur_player]];
        else
            sprptr = faces[curdriver->face].img[curdriver->hit_view];
        if ((shoot_out || two_race) && karts[drv].in_water && karts[drv].crashed == 0) {
            p7d838 = tab6e560[k];
            sprptr = *(char **)&karts[drv].water_pics + karts[drv].water_frame * 0x300;
        }
        p7d764 = p7d838;
        h = *p7d764++;
        p7d838 += 2;
        spr_h = *p7d764;
        spr_y -= spr_h;
        spr_w = h;
        if (karts[drv].jump) {
            spr_y -= karts[drv].height;
            if (spr_y < 0x6e)
                spr_y = 0x6e;
        }
        if (spr_y > 0xc7)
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
            *(char **)&p7d838 += c;
            c = 0;
        } else if (c + (spr_w - 1) > 0x13f) {
            n = spr_w - 1 + c - 0x13f;
            spr_w -= n;
            if (spr_w <= 0)
                {curdriver++; continue; }
        }
        if (spr_h - 1 + spr_y > 0xc7) {
            n = spr_h - 1 + spr_y - 0xc7;
            spr_h -= n;
            if (spr_h <= 0)
                {curdriver++; continue; }
            clipy = 4 * n;
        }
        currec += 0x28;
        CR->kind = 1;
        CR->player = drv;
        CR->touched = curdriver->touched;
        CR->w = spr_w;
        CR->h = spr_h;
        CR->x = c;
        CR->depth = d;
        CR->y = spr_y;
        CR->scaling = p7d838;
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
        c = 0xa0;
        if ((short)a != 0) {
            int q = side * 0xa0 / (short)a;
            c = 0xa0 - q;
        }
        if (c < 0 || c > 0x13f)
           goto next;
        t = r = isqrt(d * d + side * side);
        m = tb6b7f8[c];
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
        k = (d - 0x7c) / 0x46;
        if (k < 0)
            k = 0;
        if (k > 9)
            k = 9;
        spr_y = tb6bd00[d];
        p7d838 = ((short *(*)[20])tab6e470)[attrs[id].f0c][k];
        n = attrs[id].w * attrs[id].h;
        { int f = curent->frame; sprptr = attrs[id].data + f * n; }
        p7d764 = p7d838;
        p7d838 += 2;
        spr_w = *p7d764++;
        spr_h = *p7d764;
        spr_y -= spr_h;
        if (spr_y > 0xc7) {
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
            *(char **)&p7d838 += c;
            c = 0;
        } else if (c + (spr_w - 1) > 0x13f) {
            n = spr_w - 1 + c - 0x13f;
            spr_w -= n;
            if (spr_w <= 0) {
                curent++;
                continue;
            }
        }
        if (spr_y + (spr_h - 1) > 0xc7) {
            n = spr_h - 1 + spr_y - 0xc7;
            spr_h -= n;
            if (spr_h <= 0) {
                curent++;
                continue;
            }
            { int skip = n * 4; clipy = skip; }
        }
        currec += 0x28;
        CR->touched = curent->touched;
        CR->kind = -1;
        CR->player = -1;
        CR->size = k;
        CR->x = c;
        CR->depth = d;
        CR->w = spr_w;
        CR->h = spr_h;
        CR->y = spr_y;
        CR->scaling = p7d838;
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
            shot_heading = shot_from - 0x1e;
            if (shot_heading < 0)
                shot_heading += 0x780;
            break;
        case 2:
            shot_heading = shot_from + 0x1e;
            if (shot_heading >= 0x780)
                shot_heading -= 0x780;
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
        if (hit_what != 3 || curshot->kind != 1) {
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

    for (curshot = shots, i = 0; i <= 0x3c; curshot++, i++) {
        if (curshot->on == 0)
            continue;
        curshot->frame++;
        if (curshot->frame >= curshot->nframes) {
            curshot->frame = 0;
            if (curshot->end == 0xff)
                curshot->on = 0;
        }
        if (curshot->end == 0xff)
            continue;
        shot_from = players[curshot->owner].pos;
        shot_step(1);
        if (curshot->kind != 1) {
            if (curshot->kind == 0 || curshot->kind == 5) {
                curshot->speed = 100;
                curshot->dist += vec_k;
                if (curshot->dist >= curshot->range)
                    hit_what = 1;
            }
        } else {
            if (hit_what == 2 || hit_what == 1) {
                curshot->dir += 0x3c0;
                if (curshot->dir >= 0x780)
                    curshot->dir -= 0x780;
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
            voice_play(0x12);
            n = curshot->owner;
            players[n].shots_out--;
            if (players[curshot->owner].shots_out < 0)
                players[curshot->owner].shots_out = 0;
            curshot->end = 0xff;
            curshot->nframes = 3;
            curshot->fsize = 0xea;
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

    for (curshot = shots, i = 0; i <= 0x3c; i++) {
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
        c = 0xa0;
        if ((short)a != 0)
            c = 0xa0 - side * 0xa0 / (short)a;
        if (c < 0 || c > 0x13f)
           goto next;
        t = isqrt(d * d + side * side);
        MATCH_KEEP(int, t);
        m = tb6b7f8[c];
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
        k = (d - 0x7c) / 0x46;
        if (k < 0)
            k = 0;
        if (k > 9)
            k = 9;
        spr_y = tb6bd00[d];
        p7d838 = tab6e600[k];
        p7d764 = p7d838;
        p7d838 += 2;
        spr_w = *p7d764++;
        spr_h = *p7d764;
        spr_y -= spr_h;
        if (spr_y > 0xc7) {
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
            *(char **)&p7d838 += c;
            c = 0;
        } else if (c + (spr_w - 1) > 0x13f) {
            n = spr_w - 1 + c - 0x13f;
            spr_w -= n;
            if (spr_w <= 0) {
                curshot++;
                continue;
            }
        }
        if (spr_h - 1 + spr_y > 0xc7) {
            n = spr_h - 1 + spr_y - 0xc7;
            spr_h -= n;
            if (spr_h <= 0) {
                curshot++;
                continue;
            }
            clipy = n * 4;
        }
        currec += 0x28;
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
        CR->scaling = p7d838;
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
        if (t >= 0x22) {
            race_state = 2;
            light = 2;
            voice_play(10);
        } else if (t >= 0x11)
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
    c = 0xa0;
    if (a != 0)
        c = 0xa0 - side * 0xa0 / a;
    if (c < 0 || c > 0x13f)
        return;
    t = isqrt(side * side + d * d);
    m = tb6b7f8[c];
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
    k = (d - 0x7c) / 0x46;
    if (k < 0)
        k = 0;
    if (k > 9)
        k = 9;
    spr_y = tb6bd00[d];
    p7d838 = tab6e470[k];
    p7d764 = p7d838;
    p7d838 += 2;
    spr_w = *p7d764++;
    spr_h = *p7d764;
    spr_y -= spr_h;
    if (spr_y > 0xc7)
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
        *(char **)&p7d838 += c;
        c = 0;
    } else if (spr_w - 1 + c > 0x13f) {
        n = spr_w - 1 + c - 0x13f;
        spr_w -= n;
        if (spr_w <= 0)
            return;
    }
    if (spr_h - 1 + spr_y > 0xc7) {
        n = spr_h - 1 + spr_y - 0xc7;
        spr_h -= n;
        if (spr_h <= 0)
            return;
        clipy = n * 4;
    }
    currec += 0x28;
    CR->touched = 0;
    CR->kind = -1;
    CR->player = -1;
    CR->size = k;
    CR->x = c;
    CR->depth = d;
    CR->w = spr_w;
    CR->h = spr_h;
    CR->y = spr_y;
    CR->scaling = p7d838;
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

    if (fall_state == 4 || self_hidden)
        return;
    if ((shoot_out || two_race || duck_shoot) && curkart->crashed && players[cur_player].fall_frame > 3) {
        players[cur_player].fall_frame++;
        return;
    }
    clipy = 0;
    x = 0xa0;
    if (curkart->in_water) {
        voice_check(0xe);
        if (voicebusy == 0)
            voice_play(0xe);
        p7d838 = tab6e560[0];
        sprptr = (char *)curkart->water_pics + curkart->water_frame * 0x300;
        spr_y = tb6bd00[0x7c];
        curkart->water_frame++;
        if (curkart->water_frame == 8)
            curkart->water_frame = 0;
        if (curkart->surface != 3 && water_kind != curkart->surface) {
            players[cur_player].in_water = 0;
            curkart->in_water = 0;
            curkart->splash_frame = 0;
            curkart->splash = 2;
            voice_play(0xf);
        }
    } else {
        p7d838 = tab6e470[0];
        spr_y = tb6bd00[0x7c];
        if (fall_state) {
            n = fall_pic + 1;
            k = fall_state;
            switch (k) {
            case 1:
                curkart->pic = &tb7b328[fall_pic];
                fall_pic = n;
                if (n == 8)
                    fall_pic = 0;
                fall_y -= 6;
                if (fall_y <= 0x72) {
                    fall_y = 0x72;
                    fall_state = 2;
                    curkart->pic = tb7b2d8;
                    fall_pic = 0;
                    fall_time = ticks2;
                }
                break;
            case 2:
                curkart->pic = &tb7b2d8[fall_pic];
                if ((m = fall_time, ticks2 - m) >= 0xb)
                    fall_state = 3;
                break;
            case 3:
                fall_pic = n;
                if (n == fall_pics)
                    fall_pic = 0;
                curkart->pic = &tb7b2d8[fall_pic];
                fall_y += 4;
                if (fall_y > 0xc7) {
                    fall_y = 0xc7;
                    fall_state = 4;
                    fall_time = ticks2;
                }
                break;
            }
        }
        sprptr = (char *)*curkart->pic;
    }
    if (curkart->crashed && fall_state == 0) {
        curkart->in_water = 0;
        p7d838 = tab6e470[0];
        sprptr = gnspr[players[cur_player].fall_frame];
        players[cur_player].fall_frame++;
    }
    p7d764 = p7d838;
    spr_w = *p7d764++;
    spr_h = *p7d764;
    spr_y -= spr_h;
    p7d838 += 2;
    if (curkart->speed > 0 && curkart->in_water == 0 && curkart->crashed == 0 && race_state == 2) {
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
            if ((spr_h - 1) + spr_y > 0xc7) {
                n = spr_h - 1 + spr_y - 0xc7;
                spr_h -= n;
                skip = n * 4;
                clipy = skip;
            }
        } else if (curkart->speed == 0 && curkart->surface == 5) {
            clipy = 0x10;
            spr_h -= 4;
            spr_y += 4;
        }
    }
    currec += 0x28;
    CR->touched = 0;
    CR->kind = 0;
    CR->depth = 0x7c;
    CR->player = cur_player;
    CR->x = x;
    CR->y = spr_y;
    CR->w = spr_w;
    CR->h = spr_h;
    CR->scaling = p7d838;
    CR->pic = (int)sprptr;
    ncrecs++;
    CR->clip = clipy;
}

