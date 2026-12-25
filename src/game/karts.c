/* karts.c: things on the track, what karts and shots hit, and how a kart moves */

/* 0x21310: loads the pictures of the things on this track */
void ent_sprites_load(void)
{
    extern struct attr attrs[];
    int i, j, size, id;

    weapon_ent = -1;
    ent_next = ent_mem;
    for (i = 0; i < nsprattr; i++) {
        for (j = 0; j < nents; j++) {
            id = ents[j].id;
            if (id == i) {
                size = attrs[id].w * attrs[id].h * attrs[id].nframes;
                attrs[id].data = ent_next;
                datfind(attrs[id].f10);
                fread(attrs[id].data, size, 1, datfile);
                if (attrs[id].kind == 2 && weapon_ent == -1)
                    weapon_ent = id;
                ent_next += size;
                break;
            }
        }
    }
}

/* 0x213f0: takes the weapons away in kid mode; in a duck shoot everything gives weapons */
void ents_flags(void)
{
    short i;
    short f;
    int k;

    curent = ents;
    for (i = 0; i < nents; curent++, i++) {
        f = 0;
        if (shoot_out == 0 && demo_state == 0 && duck_shoot == 0 && race_class == 4) {
            k = ((struct attr *)((char *)attrs))[curent->id].kind;
            if (k >= 2)
                f = -1;
        }
        if (duck_shoot != 0) {
            k = ((struct attr *)((char *)attrs))[curent->id].kind;
            if (k > 2)
                curent->id = weapon_ent;
        }
        curent->touched = f;
    }
}

/* 0x21490: loads the things on the track */
void ents_load(void)
{
    int i;

    file_found = datfind(entname);
    if (file_found == 0 && edited != 0)
        logerr(entname);
    fread(&nents, 2, 1, datfile);
    fread(ents, nents * 12, 1, datfile);
    for (i = 0; i < nents; i++) {
        ents[i].touched = 0;
        ents[i].x += 0x400;
        ents[i].y += 0x400;
    }
    ent_sprites_load();
}

/* 0x21538: swaps two numbers. Nobody calls it */
void swap16(short *a, short *b)
{
    short t;

    t = *a;
    *a = *b;
    *b = t;
}

/* 0x21554: the points of a line from (lx0, ly0) to (lx1, ly1), at linep; returns how many */
short line_points(void)
{
    short t, u, n = 0, err, sx, sy, dx, dy;

    dx = lx1 - lx0;
    dy = ly1 - ly0;
    if (dx < 0) {
        sx = -1;
        dx = -dx;
    } else
        sx = 1;
    if (dy < 0) {
        dy = -dy;
        sy = -1;
    } else
        sy = 1;
    if (dx > dy) {
        err = dx >> 1;
        while (lx0 != lx1) {
            *linep++ = lx0;
            *linep++ = ly0;
            n++;
            err += dy;
            if (err > dx) {
                ly0 += sy;
                err -= dx;
            }
            lx0 += sx;
        }
    } else {
        err = dy >> 1;
        t = dx;
        dx = dy;
        dy = t;
        u = sx;
        sx = sy;
        sy = u;
        while (ly0 != ly1) {
            *linep++ = lx0;
            *linep++ = ly0;
            n++;
            err += dy;
            if (err > dx) {
                lx0 += sy;
                err -= dx;
            }
            ly0 += sx;
        }
    }
    *linep++ = lx0;
    *linep++ = ly0;
    n++;
    if (n) ;
    return n;
}

void surface_at(void);

/* 0x216a0: what the kart hits at the point of the line: hit_what */
void kart_hit(void)
{
    short i;

    probe_x = lx0 + at_x;
    probe_y = ly0 + at_y;
    surface_at();
    if (surf_class == 10 && curkart->jump == 0) {
        if (curkart->in_water != 0) {
            curkart->in_water = 0;
            players[cur_player].in_water = 0;
            curkart->splash = 0;
        }
        curkart->jump = 1;
        voice_play(12);
        curkart->jump_frames = 8;
        curkart->height = 8;
        hit_what = 4;
        curkart->jump_top = 0x28;
        return;
    }
    if (surf_class == 3) {
        hit_what = 1;
        return;
    }
    if (curkart->jump != 0)
        return;
    curent = ents;
    for (i = 0; i < nents; i++) {
        if (curent->touched == -1) {
            curent++;
            continue;
        }
        if ((short)(abs(curent->x - probe_x) + abs(curent->y - probe_y)) < 0xe) {
            curkart->touched = 1;
            hit_what = 2;
            curent->touched = 1;
            return;
        }
        curent++;
    }
    if (hit_what != 0)
        return;
    curdriver = players;
    for (i = 0; i <= nplayers; i++) {   /* <=: the game's bound (0x2189e jle) */
        if (i == cur_player || curdriver->touched == 2) {
            curdriver++;
            continue;
        }
        if ((short)(abs(curdriver->x - probe_x) + abs(curdriver->y - probe_y)) < 0xe) {
            curkart->touched = 1;
            hit_what = 3;
            curdriver->touched = 1;
            return;
        }
        curdriver++;
    }
}

#pragma pack(1)
#pragma pack()

/* 0x218a4: what the shot hits there, and what that does */
void shot_hit(void)
{
    short hit, ai, flag, kind, i;
    int k;
    int n;                      /* 0x21b11 lea edx,[eax*2]: f38's byte offset (shot_hit) */

    probe_x = lx0;
    probe_y = ly0;
    surface_at();
    if (surf_class == 3) {
        hit_what = 1;
        return;
    }
    curent = ents;
    for (i = 0; i < nents; i++) {
        if (curent->touched == -1) {
            ++curent;
            continue;
        }
        if ((short)(abs(curent->x - probe_x) + abs(curent->y - probe_y)) < 0xe) {
            hit_what = 2;
            return;
        }
        curent++;
    }
    if (hit_what)
        return;
    curdriver = players;
    for (i = 0; i <= nplayers; i += 1) {
        hit = 0;
        if (curdriver->touched == 2 || karts[i].jump != 0) {
            curdriver++;
            continue;
        }
        if ((short)(abs(curdriver->x - probe_x) + abs(curdriver->y - probe_y)) < 0x12)
            hit = 1;
        if (i == curshot->owner) {
            if (hit) {
                if (curshot->fresh != 0 || curshot->kind == 0 || curshot->kind == 5)
                    hit = 0;
            } else if (curshot->fresh != 0)
                curshot->fresh = 0;
        }
        if (hit) {
            if (curdriver->hit == 0 && curdriver->touched != 2) {
                curshot->x = curdriver->x;
                curshot->y = curdriver->y;
                ai = 1;
                if (shoot_out || two_race) {
                    ai = 0;
                    if (i > 1)
                        ai = 1;
                } else if (i == 0)
                    ai = 0;
                kind = curshot->kind;
                if ((shoot_out || duck_shoot) && kind == 5)
                    kind = 0;
                if (ai) {
                    if (5 != kind) {
                        flag = 1;
                        if (duck_shoot != 0) {   /* 0x21ab9 je: the block runs when v7ec74 != 0 */
                            voice_play(0xff);
                            if (curdriver->face == *(int *)&duck_face_alias) {
                                flag = 0;
                                curdriver->duck_blink = 1;
                                curdriver->duck_lives--;
                                if (curdriver->duck_lives < 0)
                                    flag = 1;
                            }
                        }
                        if (flag) {
                            if (duck_shoot == 0)
                                voice_play(0x11);
                            MATCH_KEEP(int, n);
                            n = cur_player * 2;
                            curdriver->hit_view = *(short *)((char *)curdriver + 0x38 + n);   /* read at 0x21b1d, above the f58 store */
                            curdriver->hit = 1;
                            curdriver->hit_time = ticks2;
                        }
                    } else {
                        curdriver->hit = 2;
                        curdriver->hit_time = ticks2;
                        voice_check(0x19);
                        if (voicebusy == 0)
                            voice_play(0x19);
                    }
                } else if (karts[i].crashed == 0) {
                    flag = 0;
                    if (shoot_out && kind <= 2)
                        flag = 1;
                    if (flag) {
                        voice_play(0xd);
                        curdriver->fall_frame = 0;
                        curdriver->hit = 0;
                        curdriver->in_water = 0;
                        k = i;
                        curdriver->touched = 2;
                        if (soundon) {
                            FX_StopSound(karts[k].engine_sound);
                            karts[k].engine_sound = -1;
                        }
                        karts[i].crashed = 1;
                        karts[i].in_water = 0;
                        karts[i].spin = 0;
                        karts[i].skid = 0;
                        karts[i].anim = 0;
                        karts[i].throttle = 0;
                    } else if (kind != 4) {
                        if (kind == 5) {
                            curdriver->hit = 2;
                            curdriver->hit_time = ticks2;
                            voice_check(0x19);
                            if (voicebusy == 0)
                                voice_play(0x19);
                        } else {
                            kart_kept = curkart;
                            cur_player_kept = cur_player;
                            cur_player = i;
                            curkart = &karts[i];
                            voice_play(0x11);
                            sfx_play(curdriver->face);
                            curkart->anim_frame = 7;
                            curkart->skid = 0;
                            curkart->spin = 1;
                            curkart->gripping = 0;
                            curkart->anim = 1;
                            curkart->pic = &tb7b448[curkart->anim_frame][cur_player];
                            curkart->anim_time = ticks2;
                            curkart = kart_kept;
                            cur_player = cur_player_kept;
                        }
                    } else {
                        if (karts[i].reversed == 0) {
                            karts[i].reversed = 1;
                            karts[i].reversed_time = ticks2;
                        }
                    }
                }
            }
            hit_what = 3;
            return;
        }
        curdriver++;
    }
}

/* 0x21de0: follows the line of a move until the kart hits something */
void kart_line(void)
{
    short dx, t, sy, sx, err, dy;     /* this order gives the game's BX/CX/SI/DI */

    dx = lx1 - lx0;
    dy = ly1 - ly0;
    if (dx < 0) {
        sx = -1;
        dx = -dx;
    } else
        sx = 1;
    if (dy < 0) {
        sy = -1;
        dy = -dy;
    } else
        sy = 1;
    if (dy < dx) {
        t = dx >> 1;                  /* through the swap temp: movsx eax/sar/mov edx,eax */
        err = t;
        while (lx0 != lx1) {
            kart_hit();
            if (hit_what != 0)
                return;
            err += dy;
            if (err > dx) {
                ly0 += sy;
                err -= dx;
            }
            lx0 += sx;
        }
    } else {
        t = dy >> 1;
        err = t;
        t = dx;
        dx = dy;
        dy = t;
        t = sx;
        sx = sy;
        sy = t;
        while (ly0 != ly1) {
            kart_hit();
            if (hit_what != 0)
                return;
            err += dy;
            if (err > dx) {
                lx0 += sy;
                err -= dx;
            }
            ly0 += sx;
        }
    }
    kart_hit();
}

void pixel_plot(void);

/* 0x21ee4: a dot at (lx0, ly0). Nobody calls it */
void line_plot(void)
{
    spr_x = lx0;
    spr_y = ly0;
    pixel_plot();
}

/* 0x21f04: draws a line */
void line_draw(void)
{
    short dx, t, u, sy, sx, err, dy;

    dx = lx1 - lx0;
    dy = ly1 - ly0;
    if (dx < 0) {
        sx = -1;
        dx = -dx;
    } else
        sx = 1;
    if (dy < 0) {
        sy = -1;
        dy = -dy;
    } else
        sy = 1;
    if (dy < dx) {
        err = dx >> 1;
        while (lx0 != lx1) {
            spr_x = lx0;
            spr_y = ly0;
            pixel_plot();
            err += dy;
            if (err > dx) {
                ly0 += sy;
                err -= dx;
            }
            lx0 += sx;
        }
    } else {
        err = dy >> 1;
        t = dx;
        dx = dy;
        dy = t;
        u = sx;
        sx = sy;
        sy = u;
        while (ly0 != ly1) {
            spr_x = lx0;
            spr_y = ly0;
            pixel_plot();
            err += dy;
            if (err > dx) {
                lx0 += sy;
                err -= dx;
            }
            ly0 += sx;
        }
    }
    spr_x = lx0;
    spr_y = ly0;
    pixel_plot();
}

/* 0x22034: the cracked screen */
void crack_draw(void)
{
    int l[10][4];                     /* x0, x1, y0, y1 */
    int i;

    ink = 0x14;
    l[0][0] = 0x77;  l[0][2] = 0x5f;  l[0][1] = 0x16;  l[0][3] = 0x29;
    l[1][0] = 0xa8;  l[1][2] = 0x5a;  l[1][1] = 0xb9;  l[1][3] = 0x35;
    l[2][0] = 0xc6;  l[2][2] = 0x5d;  l[2][1] = 0xf7;  l[2][3] = 0x2b;
    l[3][0] = 0xf7;  l[3][2] = 0x2b;  l[3][1] = 0x128; l[3][3] = 0x38;
    l[4][0] = 0xc3;  l[4][2] = 0x91;  l[4][1] = 0xf1;  l[4][3] = 0xb2;
    l[5][0] = 0xf1;  l[5][2] = 0xb2;  l[5][1] = 0xd7;  l[5][3] = 0xc2;
    l[6][0] = 0x78;  l[6][2] = 0x86;  l[6][1] = 0x2c;  l[6][3] = 0xa9;
    spr_x = 0x76;
    spr_y = 0x5a;
    spr_w = 0x54;
    spr_h = 0x3e;
    sprptr = crackdata;
    spr_draw();
    for (i = 0; i < 7; i++) {
        lx0 = l[i][0];
        lx1 = l[i][1];
        ly0 = l[i][2];
        ly1 = l[i][3];
        line_draw();
    }
}

/* 0x22230: follows the line of a shot until it hits something */
void shot_line(void)
{
    short dx, t, sy, sx, err, dy;     /* this order gives the game's BX/CX/SI/DI */

    dx = lx1 - lx0;
    dy = ly1 - ly0;
    if (dx < 0) {
        sx = -1;
        dx = -dx;
    } else
        sx = 1;
    if (dy < 0) {
        sy = -1;
        dy = -dy;
    } else
        sy = 1;
    if (dy < dx) {
        t = dx >> 1;                  /* through the swap temp: movsx eax/sar/mov edx,eax */
        err = t;
        while (lx0 != lx1) {
            shot_hit();
            if (hit_what != 0)
                return;
            err += dy;
            if (err > dx) {
                ly0 += sy;
                err -= dx;
            }
            lx0 += sx;
        }
    } else {
        t = dy >> 1;
        err = t;
        t = dx;
        dx = dy;
        dy = t;
        t = sx;
        sx = sy;
        sy = t;
        while (ly0 != ly1) {
            shot_hit();
            if (hit_what != 0)
                return;
            err += dy;
            if (err > dx) {
                lx0 += sy;
                err -= dx;
            }
            ly0 += sx;
        }
    }
    shot_hit();
}

/* 0x22334: animation 2: back to normal */
void kart_anim2(void)
{
    curkart->anim_frame = 2;
    curkart->looking = 0;
    curkart->anim = 0;
    curkart->anim_end = 2;
    curkart->pic = &tb7b518[curkart->anim_frame][cur_player];
}

/* 0x22390: the same, and stops turning. Nobody calls it */
void kart_anim2r(void)
{
    turn_left = 0;
    curkart->anim_frame = 2;
    turn_right = 0;
    curkart->gripping = 1;
    curkart->spin = 0;
    curkart->left_frames = 0;
    curkart->right_frames = 0;
    curkart->throttle = 0;
    curkart->looking = 0;
    curkart->anim = 0;
    curkart->anim_end = 2;
    curkart->pic = &tb7b518[curkart->anim_frame][cur_player];
}

/* 0x2241c: animation 7 or 9: skids. Nobody calls it */
void kart_anim79(short which)
{
    curkart->gripping = 0;
    if (which) {
        curkart->anim = 1;
        curkart->anim_frame = 7;
    } else {
        curkart->anim = 2;
        curkart->anim_frame = 9;
    }
    curkart->pic = &tb7b448[curkart->anim_frame][cur_player];
    curkart->anim_time = ticks2;
}

/* 0x22494: animation 0: straight on. Nobody calls it */
void kart_anim0(void)
{
    curkart->anim_frame = 0;
    curkart->pic = &tb7b448[curkart->anim_frame][cur_player];
    curkart->anim = 0xe;
    curkart->anim_time = ticks2;
}

void kart_anim2_x(void);
#pragma aux kart_anim2_x "kart_anim2_"

/* 0x224ec: turns, skids and spins the player's kart, each frame */
void kart_state(void)
{
    short f;
    int pl, t;

    pl = cur_player;
    f = 0;
    if (players[pl].hit != 0 || race_state != 2)
        return;
    if (curkart->hop != 0) {
        if (curkart->hop == 1) {
            turn_left = 0x78;
            turn_right = f;
        } else {
            turn_right = 0x78;
            turn_left = f;
        }
        if (++curkart->hop_frames > 4) {
            curkart->hop = 0;
            curkart->skid = 0;
        }
        return;
    }
    if (curkart->spin != 0) {
        turn_left = f;
        turn_right = f;
        t = curkart->anim_time;
        if (ticks2 - t >= 1) {
            curkart->anim_time = ticks2;
            if (curkart->spin == 1) {
                turn_left = turn_hop;
                if (--curkart->anim_frame < 0) {
                    curkart->gripping = 1;
                    curkart->spin = 0;
                    curkart->left_frames = 0;
                    turn_left = 0;
                    curkart->right_frames = 0;
                    turn_right = 0;
                    curkart->throttle = 0;
                    kart_anim2_x();
                    goto decay;
                }
                t = curkart->anim_frame * 8;         /* 8 bytes a row: &tb7b448[f1a][pl] */
                curkart->pic = (int *)((char *)tb7b448 + t) + pl;
            } else {
                turn_right = turn_hop;
                if (++curkart->anim_frame > 0x10) {
                    curkart->gripping = 1;
                    curkart->spin = 0;
                    curkart->left_frames = 0;
                    turn_left = 0;
                    curkart->right_frames = 0;
                    turn_right = 0;
                    curkart->throttle = 0;
                    kart_anim2_x();
                    goto decay;
                }
                t = curkart->anim_frame * 8;         /* 8 bytes a row: &tb7b448[f1a][pl] */
                curkart->pic = (int *)((char *)tb7b448 + t) + pl;
            }
        }
    decay:
        if (curkart->speed > 0 && curkart->drag != 0)
            curkart->speed -= (curkart->drag * curkart->speed) >> 16;
        if (curkart->speed <= 0 && curkart->gripping != 0) {
            curkart->gripping = 1;
            curkart->spin = 0;
            curkart->left_frames = 0;
            turn_left = 0;
            curkart->right_frames = 0;
            turn_right = 0;
            curkart->throttle = 0;
            kart_anim2_x();
        }
        return;
    }
    if (curkart->skid != 0) {
        if (curkart->skid_after != 0)
            curkart->spin_after = curkart->skid_after * 2;
        else
            curkart->spin_after = f;
        turn_left = 0;
        turn_right = 0;
        if (steer_left != 0) {
            turn_left = turn_slow;
            if (curkart->skid == 2) {
                turn_left = 0;
                if (curkart->left_frames >= 2 && curkart->skid_after != 0) {
                    curkart->skid = 0;
                    return;
                }
            }
        }
        if (steer_right != 0) {
            turn_right = turn_slow;
            if (curkart->skid == 1) {
                turn_right = 0;
                if (curkart->right_frames >= 2 && curkart->skid_after != 0) {
                    curkart->skid = 0;
                    return;
                }
            }
        }
        if (curkart->skid == 1) {
            if (curkart->left_frames >= curkart->spin_after) {
                voice_play(0x11);
                curkart->anim_frame = 7;
                curkart->skid = 0;
                curkart->spin = 1;
                curkart->gripping = 0;
                curkart->anim = 1;
                curkart->pic = &tb7b448[curkart->anim_frame][cur_player];
                curkart->anim_time = ticks2;
                f = turn_hop;
                turn_left = f;
            }
        } else {
            if (curkart->right_frames >= curkart->spin_after) {
                voice_play(0x11);
                curkart->anim_frame = 9;
                curkart->skid = 0;
                curkart->spin = 2;
                curkart->gripping = 0;
                curkart->anim = 2;
                curkart->pic = &tb7b448[curkart->anim_frame][cur_player];
                curkart->anim_time = ticks2;
                turn_right = turn_hop;
            }
        }
        curkart->skid_left -= 10;
        if (curkart->skid_left < 0)
            curkart->skid = 0;
        if (curkart->speed > 0 && curkart->drag != 0)
            curkart->speed -= (curkart->drag * curkart->speed) >> 16;
        if (curkart->speed > 0 && curkart->skid != 0)
            return;
        if (curkart->spin == 0) {
            turn_left = 0;
            turn_right = 0;
        }
        curkart->left_frames = 0;
        curkart->right_frames = 0;
        curkart->skid = 0;
        curkart->speed = 0;
        return;
    }
    if (curkart->speed > 0 && curkart->drag != 0) {
        curkart->speed -= (curkart->drag * curkart->speed) >> 16;
        if (curkart->speed < 0)
            curkart->speed = f;
    }
    if (curkart->throttle >= 100 && curkart->in_water == 0 && shoot_out == 0 && duck_shoot == 0 && surf_class != 2)
        f = 1;
    if (steer_left != 0)
        turn_left = turn_fast;
    else
        turn_left = 0;
    if (steer_right != 0) {
        turn_left = 0;
        turn_right = turn_fast;
    } else
        turn_right = 0;
    curkart->skid = 0;
    curkart->spin = 0;
    if (f == 0)
        return;
    if (curkart->left_frames >= curkart->skid_after) {
        voice_play(0x11);
        turn_left = 0;
        turn_right = 0;
        if (steer_left != 0)
            turn_left = turn_slow;
        curkart->skid = 1;
        curkart->anim = 3;
        curkart->anim_frame = 0;
        curkart->skid_left = 0x78;
        curkart->anim_time = ticks2;
        curkart->right_frames = 0;
        curkart->left_frames = 0;
        curkart->pic = &tb7b4d8[cur_player];
        if (curkart->skid_after == 0) {
            voice_play(0x11);
            curkart->skid = 0;
            turn_right = 0;
            curkart->spin = 1;
            curkart->anim_frame = 7;
            curkart->gripping = 0;
            curkart->anim = 1;
            turn_left = 0;
            curkart->pic = &tb7b448[curkart->anim_frame][cur_player];
            curkart->anim_time = ticks2;
        }
    } else if (curkart->right_frames >= curkart->skid_after) {
        voice_play(0x11);
        turn_left = 0;
        turn_right = 0;
        if (steer_right != 0)
            turn_right = turn_slow;
        curkart->anim_frame = 6;
        curkart->anim = 4;
        curkart->right_frames = 0;
        curkart->anim_time = ticks2;
        curkart->left_frames = 0;
        curkart->skid = 2;
        curkart->skid_left = 0x78;
        curkart->pic = &tb7b508[cur_player];
        if (curkart->skid_after == 0) {
            voice_play(0x11);
            curkart->skid = 0;
            turn_right = 0;
            curkart->spin = 2;
            curkart->anim_frame = 9;
            curkart->gripping = 0;
            curkart->anim = 2;
            turn_left = 0;
            curkart->pic = &tb7b448[curkart->anim_frame][cur_player];
            curkart->anim_time = ticks2;
        }
    }
}

#define CR ((struct crec *)currec)

/* 0x22bf4: the player's kart meets the others and the things on the track: horns, bumps, weapons */
void kart_bump(void)
{
    short pk;
    int m;
    short ox;
    short first;                    /* the first frame of the face animation */
    short k;                        /* the last frame of the face animation, then the kind of the entity */
    short n;
    short sy;
    short hit;
    short sx;
    int a;
    short oy;                       /* first the counter of the first loop, last that of the loop over the two karts */

    currec = ((char *)crecs) + 0x28;
    v88bf6 = 0;
    v88c12 = 0;
    for (oy = 1; oy <= ncrecs; oy++) {
        if (CR->kind == 0) {
            sy = CR->h - 1 + CR->y;
            sx = (CR->w >> 1) - 1 + CR->x;
            v88c12 = oy;
            break;
        }
        currec += 0x28;
    }
    if (curkart->crashed != 0 || race_over != 0)
        return;
    currec = ((char *)crecs) + 0x28;
    for (n = 1; n <= ncrecs; n++, currec += 0x28) {
        if (n == v88c12)
            continue;
        { short z = CR->h - 1 + CR->y; oy = z; }
        ox = CR->x + ((CR->w >> 1) - 1);
        if (oy > sy)
            CR->row = 2;
        else if (oy == sy)
            CR->row = 3;
        else
            CR->row = 1;
        if (ox >= sx - 4 && ox <= sx + 4)
            CR->side = 3;
        else if (ox > sx)
            CR->side = 5;
        else
            CR->side = 4;
        if (CR->kind > 0) {
            curdriver = &players[CR->player];
            if (curdriver->may_glance[cur_player] != 0 && CR->size <= 2 && curdriver->hit == 0 && curdriver->in_water == 0
                && curkart->crashed == 0 && curdriver->touched != 2 && (CR->row == 3 || CR->row == 1)) {
                if (race_state == 2) {
                    if (duck_shoot) {
                        voice_check(curdriver->face);
                        if (voicebusy == 0)
                            voice_play(curdriver->face);
                    } else {
                        voice_check(curdriver->face);
                        if (voicebusy == 0) {
                            if (voice_plays[curdriver->face].n >= 4) {
                                voicebusy = sfx_busy(curdriver->face);
                                if (voicebusy == 0) {
                                    sfx_play(curdriver->face);
                                    if (sfx_plays[curdriver->face].n > 1) {
                                        sfx_plays[curdriver->face].n = 0;
                                        voice_plays[curdriver->face].n = 0;
                                    }
                                }
                            } else
                                voice_play(curdriver->face);
                        }
                    }
                }
                curdriver->may_glance[cur_player] = 0;
                if (duck_shoot == 0)
                    curdriver->glance[cur_player] = 1;
                if (CR->side == 4) {
                    curdriver->glance_side[cur_player] = 5;
                    curdriver->glance_frame[cur_player] = 2;
                } else {
                    curdriver->glance_side[cur_player] = 4;
                    curdriver->glance_frame[cur_player] = 0;
                }
            }
            if (curkart->looking == 0 && curkart->in_water == 0 && (CR->row == 3 || CR->row == 2)) {
                if (duck_shoot) {
                    voice_check(8);
                    if (voicebusy == 0 && race_state == 2)
                        voice_play(8);
                } else if (race_state == 2) {
                    voice_check(8);
                    if (voicebusy == 0)
                        voice_play(8);
                    if (voice_plays[8].n > 4) {
                        voicebusy = sfx_busy(players[cur_player].face);
                        if (voicebusy == 0) {
                            sfx_play(players[cur_player].face);
                            if (sfx_plays[players[cur_player].face].n > 3) {
                                voice_plays[8].n = 0;
                                sfx_plays[players[cur_player].face].n = 0;
                            }
                        }
                    }
                }
                if (curkart->jump == 0) {
                    curkart->anim_time = ticks2;
                    curkart->looking = 1;
                    if (CR->side == 4 || CR->side == 3) {
                        curkart->anim = 6;
                        curkart->anim_frame = 1;
                    } else {
                        curkart->anim = 7;
                        curkart->anim_frame = 3;
                    }
                    curkart->pic = &tb7b418[curkart->anim_frame][cur_player];
                    crecs[v88c12].pic = *curkart->pic;
                }
            }
            if (curdriver->glance[cur_player] != 0) {
                if (curdriver->glance_side[cur_player] == 4) {
                    k = 1;
                    first = 0;
                } else {
                    k = 3;
                    first = 2;
                }
                m = cur_player;
                { int q_ = curdriver->glance_frame[m]; CR->pic = (int)faces[curdriver->face].img[8 + q_]; }
                switch (curdriver->glance[m]) {
                case 1:
                    curdriver->glance_frame[m] += 1;
                    if (curdriver->glance_frame[m] == k) {
                        curdriver->glance[m] = 2;
                        curdriver->glance_time[m] = ticks2;
                    }
                    break;
                case 2:
                    { int y = ticks2, z = curdriver->glance_time[m]; if (y - z >= 3) curdriver->glance[m] = 3; }
                    break;
                case 3:
                    curdriver->glance_frame[m]--;
                    if (curdriver->glance_frame[m] < first)
                        curdriver->glance[m] = 0;
                    break;
                }
            }
        }
        if (CR->touched == 0 || curkart->touched == 0)
            continue;
        hit = 1;
        if (CR->kind == -1) {
            curent = &ents[CR->thing];
            k = ((struct attr *)((char *)attrs))[curent->id].kind;
            /* these six emit nothing; they stand in for uses that set the order of the stack slots */
            MATCH_KEEP(short, sy);
            MATCH_KEEP(short, sy);
            MATCH_KEEP(short, sy);
            MATCH_KEEP(short, sy);
            MATCH_KEEP(short, sx);
            MATCH_KEEP(short, n);
            if (k > 0) {
                if (k != 1) {
                    if (curkart->ammo < 0x63) {
                        pk = 0;
                        if (curkart->weapon == 0 || k == 2)
                            pk = 1;
                        if (pk) {
                            voice_play(myplayer);
                            hit = 0;
                            curent->touched = -1;
                            if (k != 2)
                                curkart->weapon = k;
                            else {
                                curkart->ammo += 4;
                                if (curkart->ammo > 0x63)
                                    curkart->ammo = 0x63;
                            }
                        }
                    }
                } else if (v88c8c == 0 && two_race == 0) {
                    voice_play(0x16);
                    hit = 0;
                    curent->touched = -1;
                    v88c8c = -1;
                    spr_y = CR->y;
                    for (v88c9e = 0; v88c9e <= 2; v88c9e++) {
                        tb80ae8[v88c9e] = spr_y;
                        spr_y += 0xb;
                    }
                    v88c9e = 0;
                }
            } else if (curkart->crashed == 0 && curkart->jump == 0 && curkart->in_water == 0 && shoot_out == 0
                       && two_race == 0 && duck_shoot == 0 && kid_mode == 0 && curkart->throttle >= 100
                       && CR->side == 3) {
                voice_play(0xd);
                engine_stop(cur_player);
                curkart->crashed = 1;
                curkart->spin = 0;
                curkart->skid = 0;
                curkart->anim = 0;
                curkart->throttle = 0;
                curkart->in_water = 0;
                fall_state = 1;
                fall_pic = 0;
                fall_y = crecs[v88c12].y;
            }
        }
        if (hit == 0)
            continue;
        v88bf4 = 1;
        if (CR->kind > 0) {
            v88bf6 = 1;
            if (curkart->throttle >= 100 && curkart->crashed == 0) {
                a = 1;
                if ((shoot_out || two_race) && CR->player > 1)
                    a = 0;
                if (duck_shoot || kid_mode)
                    a = 0;
                if (a) {
                    if (((short *)curdriver)[28 + cur_player] == 0 || curdriver->view[cur_player] == 1 || curdriver->view[cur_player] == 7)
                        a = 1;
                    else
                        a = 0;
                }
                if (a && curkart->in_water == 0 && curkart->jump == 0) {
                    voice_play(0xd);
                    curdriver->fall_frame = 0;
                    curdriver->touched = 2;
                    curdriver->hit = 0;
                    curkart->spin = 0;
                    curkart->skid = 0;
                    curkart->anim = 0;
                    curkart->throttle = 0;
                    curkart->crashed = 1;
                    engine_stop(cur_player);
                    if (shoot_out == 0 && two_race == 0 && duck_shoot == 0) {
                        fall_state = 1;
                        fall_pic = 0;
                        fall_y = crecs[v88c12].y;
                    } else {
                        for (oy = 0; oy <= 1; oy++) {
                            engine_stop(oy);
                            karts[oy].crashed = 1;
                            karts[oy].spin = 0;
                            karts[oy].skid = 0;
                            karts[oy].anim = 0;
                            karts[oy].throttle = 0;
                            karts[oy].in_water = 0;
                            players[oy].fall_frame = 0;
                            players[oy].touched = 2;
                            players[oy].hit = 0;
                        }
                    }
                }
            }
        }
        if (curkart->skid != 0) {
            curkart->skid = 0;
            curkart->throttle = 0;
        }
        if (curkart->spin != 0) {
            curkart->spin = 0;
            curkart->throttle = 0;
        }
        if (v88bf6 == 0)
            voice_play(0x15);
        else
            voice_play(0x16);
        curkart->spark_pic = sparkdata;
        curkart->spark_frame = 0;
        v88bfc = CR->row;
        v88bfe = CR->side;
        switch (CR->side) {
        case 4:
            curkart->spark = 3;
            break;
        case 5:
            curkart->spark = 4;
            break;
        case 3:
            curkart->spark = 3;
            break;
        }
    }
}

/* 0x237a8: walls on both sides are the same as none */
void pair_reset(void)
{
    if ((wall_right && wall_left) || (!wall_right && !wall_left)) {
        wall_right = 0;
        wall_left = 0;
    }
}

void track_around(void);
void vec_scale(void);
void path_pt_scale(void);
void sky_move(int side);

#define VEC(a, b, n) { vec_x = a; vec_k = n; vec_y = b; vec_scale(); }

/* 0x237e4: moves the player's kart one frame: walls, turning, and the surface it comes on */
void kart_move(void)
{
    int t, hit;
    short k;
    struct surf *sp;

    curkart->bumped = 0;
    if (race_state != 2)
        move_speed = 0;
    track_around();
    VEC(dir_x, dir_y, 0x7c);
    at_x = vec_kx;
    at_y = vec_ky;
    lx0 = view_x;
    ly0 = view_y;
    vec_k = move_speed;
    vec_scale();
    lx1 = lx0 + vec_kx;
    surf_class = 0;
    ly1 = ly0 + vec_ky;
    hit_what = 0;
    kart_line();
    view_x = lx0;
    view_y = ly0;
    if (hit_what != 0 && curkart->jump != 0) {
        if (hit_what == 1)
            curkart->jump = 0;
        else
            hit_what = 0;
    }
    if (hit_what != 0 || curkart->skid != 0)
        curkart->bumped = 1;
    hit = hit_what;
    if (hit_what == 1) {
        if (curkart->skid != 0) {
            curkart->skid = 0;
            curkart->throttle = 0;
        }
        if (curkart->spin != 0) {
            curkart->spin = 0;
            curkart->throttle = 0;
        }
        move_heading += 0x3c0;
        if (move_heading >= 0x780)
            move_heading -= 0x780;
        track_around();
        VEC(dir_x, dir_y, 0x20);
        view_x += vec_kx;
        wall_left = 0;
        view_y += vec_ky;
        wall_right = 0;
        VEC(dirl_x, dirl_y, 0x7c);
        probe_x = view_x + vec_kx;
        probe_y = view_y + vec_ky;
        surface_at();
        if (surf_class == 3)
            wall_left = 1;
        VEC(dirr_x, dirr_y, 0x7c);
        probe_x = view_x + vec_kx;
        probe_y = view_y + vec_ky;
        surface_at();
        if (surf_class == 3)
            wall_right = 1;
        if (hit == 1)
            pair_reset();
        if (wall_left) {
            if (curkart->spark == 0) {
                voice_play(0x15);
                curkart->spark = 4;
                curkart->spark_frame = 0;
                curkart->spark_pic = sparkdata;
            }
            facing -= 0x12;
            if (facing < 0)
                facing += 0x780;
            move_heading = facing;
            track_around();
            VEC(dir_x, dir_y, 1);
            view_x += vec_kx;
            view_y += vec_ky;
        }
        if (wall_right) {
            if (curkart->spark == 0) {
                voice_play(0x15);
                curkart->spark = 3;
                curkart->spark_frame = 0;
                curkart->spark_pic = sparkdata;
            }
            facing += 0x12;
            if (facing >= 0x780)
                facing -= 0x780;
            move_heading = facing;
            track_around();
            VEC(dir_x, dir_y, 1);
            view_x += vec_kx;
            view_y += vec_ky;
        }
        curkart->throttle = 0;
    } else {
        if (turn_left > 0) {
            path_pt_scale();
            from_x = probe_x;
            from_y = probe_y;
            if (curkart->hop != 0)
                curkart->drift_left = 0x10;
            else {
                curkart->drift_left++;
                if (curkart->drift_left > 4)
                    curkart->drift_left = 4;
            }
            facing -= turn_left;
            if (facing < 0)
                facing += 0x780;
            vecp = (int *)(vectors + facing * 8);
            vec_x = *vecp++;
            vec_y = *vecp--;
            path_pt_scale();
            step_x = from_x - probe_x;
            step_y = from_y - probe_y;
            from_x = probe_x;
            from_y = probe_y;
            view_x += step_x;
            view_y += step_y;
            sky_move(0);
        } else {
            curkart->drift_left--;
            if (curkart->drift_left < 0)
                curkart->drift_left = 0;
        }
        if (turn_right > 0) {
            path_pt_scale();
            from_x = probe_x;
            from_y = probe_y;
            if (curkart->hop != 0)
                curkart->drift_right = 0x10;
            else {
                curkart->drift_right++;
                if (curkart->drift_right > 4)
                    curkart->drift_right = 4;
            }
            facing += turn_right;
            if (facing >= 0x780)
                facing -= 0x780;
            vecp = (int *)(vectors + facing * 8);
            vec_x = *vecp++;
            vec_y = *vecp--;
            path_pt_scale();
            step_x = from_x - probe_x;
            step_y = from_y - probe_y;
            from_x = probe_x;
            from_y = probe_y;
            view_x += step_x;
            view_y += step_y;
            sky_move(1);
        } else {
            curkart->drift_right--;
            if (curkart->drift_right < 0)
                curkart->drift_right = 0;
        }
        wall_left = 0;
        wall_right = 0;
        track_around();
        VEC(dirl_x, dirl_y, 0x7c);
        probe_x = view_x + vec_kx;
        probe_y = view_y + vec_ky;
        surface_at();
        if (surf_class == 3)
            wall_left = 1;
        VEC(dirr_x, dirr_y, 0x7c);
        probe_x = view_x + vec_kx;
        probe_y = view_y + vec_ky;
        surface_at();
        if (surf_class == 3)
            wall_right = 1;
        if (hit == 1)
            pair_reset();
        if (wall_left) {
            if (curkart->spark == 0) {
                voice_play(0x15);
                curkart->spark = 4;
                curkart->spark_frame = 0;
                curkart->spark_pic = sparkdata;
            }
            facing -= 0x12;
            if (facing < 0)
                facing += 0x780;
            move_heading = facing;
            track_around();
            VEC(dir_x, dir_y, 1);
            view_x += vec_kx;
            view_y += vec_ky;
        }
        if (wall_right) {
            if (curkart->spark == 0) {
                voice_play(0x15);
                curkart->spark = 3;
                curkart->spark_frame = 0;
                curkart->spark_pic = sparkdata;
            }
            facing += 0x12;
            if (facing >= 0x780)
                facing -= 0x780;
            move_heading = facing;
            track_around();
            VEC(dir_x, dir_y, 1);
            view_x += vec_kx;
            view_y += vec_ky;
        }
    }
    vecp = (int *)(facing * 8 + vectors);
    vec_k = 0x7c;
    vec_x = *vecp++;
    vec_y = *vecp--;
    vec_scale();
    t = view_x;
    probe_x = t + vec_kx;
    t = vec_ky;
    probe_y = view_y + t;
    surface_at();
    at_x = probe_x;
    at_y = probe_y;
    curkart->surface = surf_class;
    sp = &surfs[surf_class];
    curkart->ground = sp;
    curkart->drag = sp->drag;
    cursurf = sp;
    curkart->skid_after = sp->skid_after;
    if ((surf_class == 6 || surf_class == 0xf) && curkart->jump == 0 && curkart->in_water == 0
        && curkart->crashed == 0) {
        voice_play(0xf);
        k = surf_class;
        water_kind = k;
        players[cur_player].in_water = 1;
        players[cur_player].glance[0] = 0;
        players[cur_player].glance[1] = 0;
        curkart->splash = 1;
        curkart->splash_frame = 0;
        curkart->water_frame = 0;
        curkart->in_water = 1;
        water_surf = &surfs[k];
        curkart->splash_pics = water_surf->dust_pics;
        curkart->water_pics = water_surf->spray_pics;
    }
}

/* 0x24298: the kart takes a ramp. Nobody calls it: kart_hit has the same */
void kart_class10(void)
{
    if (curkart->in_water != 0) {
        curkart->in_water = 0;
        players[cur_player].in_water = 0;
        curkart->splash = 0;
    }
    curkart->jump = 1;
    voice_play(12);
    curkart->jump_frames = 8;
    curkart->height = 8;
    hit_what = 4;
    curkart->jump_top = 0x28;
}

/* 0x242fc: the kart takes a boost. Nobody calls it */
void kart_boost(void)
{
    if (curkart->boost == 0) {
        curkart->boost = 1;
        curkart->throttle = 0xa0;
        curkart->boost_frames = 0x10;
        curkart->speed = speeds[curkart->throttle];
        voice_play(12);
    }
}

void shot_fire(short kind, short player);

/* 0x24364: fires the weapon of the player's kart */
void kart_fire(void)
{
    short k, i, v, a;
    int t;

    if (btn_fire != 0 && curkart->crashed != 0)
        return;
    if (btn_fire == 0)
        curkart->fire_time = ticks2;
    if (btn_fire == 0 && curkart->fire_held != 0)
        curkart->fire_held = 0;
    if (btn_fire != 0) {
        if (curkart->fire_held == 0) {
            curkart->fire_held = 1;
            { int now = ticks2; curkart->fire_time = now; }
        } else
            btn_fire = 0;
        if (ticks2 - (t = curkart->fire_time) >= 0x14) {
            curkart->fire_time = ticks2;
            if (curkart->weapon != 8 && upgrade_lock == 0) {
                voice_play(myplayer);
                curkart->weapon = 8;
            }
            btn_fire = 0;
        }
    }
    if (btn_fire == 0 || curkart->jump != 0 || players[cur_player].shots_out != 0)
        return;
    a = 0;
    MATCH_KEEP(int, t);
    if (curkart->weapon != 0 || curkart->ammo != 0)
        a = 1;
    if (a != 0) {
        k = curkart->weapon;
        if (k == 0) {
            if (curkart->powers & 4)
                k = 0;
            if (curkart->powers & 0x10)
                k = 3;
            if (curkart->powers & 8)
                k = 8;
        }
        switch (k) {
        case 0:
            shot_frames = 3;
            shot_pic = hm7d740;
            shot_heading = 0;
            shot_fire(0, cur_player);
            players[cur_player].shots_out = 1;
            v = 0x14;
            break;
        case 3:
            shot_frames = 1;
            shot_pic = hm7d73c;
            shot_heading = 0;
            shot_fire(0, cur_player);
            shot_frames = 1;
            shot_heading = 1;
            { char *w = hm7d73c; shot_pic = w; }
            shot_fire(0, cur_player);
            shot_heading = 2;
            shot_fire(0, cur_player);
            players[cur_player].shots_out = 3;
            v = 0x13;
            break;
        case 4:
            v = 0x17;
            for (i = 1; i <= 2; i++) {
                shot_heading = facing;
                if (i == 1) {
                    shot_heading += 0x1e0;
                    if (shot_heading >= 0x780)
                        shot_heading -= 0x780;
                } else {
                    shot_heading -= 0x1e0;
                    if (shot_heading < 0)
                        shot_heading += 0x780;
                }
                shot_frames = 1;
                shot_pic = hm7d738;
                shot_fire(1, cur_player);
            }
            players[cur_player].shots_out = 0;
            break;
        case 5:
            v = 0x17;
            shot_heading = facing + 0x3c0;
            if (shot_heading >= 0x780)
                shot_heading = facing - 0x3c0;
            shot_frames = 1;
            shot_pic = hm7d734;
            shot_fire(2, cur_player);
            players[cur_player].shots_out = 0;
            break;
        case 6:
            v = 0x17;
            shot_heading = facing + 0x3c0;
            if (shot_heading >= 0x780)
                shot_heading = facing - 0x3c0;
            shot_frames = 1;
            { char *w = hm7d730; shot_pic = w; }
            shot_fire(3, cur_player);
            players[cur_player].shots_out = 0;
            break;
        case 7:
            v = 0x17;
            shot_heading = facing + 0x3c0;
            if (shot_heading >= 0x780)
                shot_heading = facing - 0x3c0;
            shot_frames = 1;
            { char *w = hm7d72c; shot_pic = w; }
            shot_fire(4, cur_player);
            players[cur_player].shots_out = 0;
            break;
        case 8:
            shot_frames = 3;
            shot_pic = hm7d728;
            shot_heading = 0;
            shot_fire(5, cur_player);
            v = 0x14;
            players[cur_player].shots_out = 0;
            break;
        }
        voice_check(v);
        if (voicebusy == 0)
            voice_play(v);
        if (curkart->weapon == 0)
            curkart->ammo--;
        else
            curkart->weapon = 0;
    } else {
        voice_check(0x1a);
        if (voicebusy == 0)
            voice_play(0x1a);
    }
}

/* 0x24834: the horizon moves with the steering: side 0 left, 1 right */
void sky_move(int side)
{
    if (demo_state == 0 || demo_state == 3) {
        if ((short)side) {
            if (sky_at == sky_last)
                sky_at = sky_from_last;
            sky_at += curkart->drift_right;
            if (sky_at > sky_last)
                sky_at = sky_last;
        } else {
            if (sky_at == sky_first)
                sky_at = sky_from_first;
            sky_at -= curkart->drift_left;
            if (sky_at < sky_first)
                sky_at = sky_first;
        }
    }
}

