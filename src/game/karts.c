/* ---- 0x21310, 221 bytes: loads the sprites the level's entities use (callers 0x21504, 0x2152c in
 * ents_load 0x21490). For each SPRITE.ATR record i that some ents[j].id names, w*h*nframes bytes are
 * read from the DAT entry named at +0x10 into the running buffer v7eb4c (from v7eb20), and the first
 * kind-2 record (+0) is remembered in v7eda4.
 * MATCH (2026-12-23), no stand-ins: the id is a variable and indexes attrs throughout, not i, which is equal to it there.
 * It holds ESI across both calls, which is why `size` goes to the stack (0x21395); 9.5b then uses i for the index. */

void ent_sprites_load(void)
{
    extern struct attr attrs[];
    int i, j, size, id;

    v7eda4 = -1;
    v7eb4c = v7eb20;
    for (i = 0; i < nsprattr; i++) {
        for (j = 0; j < nents; j++) {
            id = ents[j].id;
            if (id == i) {
                size = attrs[id].w * attrs[id].h * attrs[id].nframes;
                attrs[id].data = v7eb4c;
                datfind(attrs[id].f10);
                fread(attrs[id].data, size, 1, datfile);
                if (attrs[id].kind == 2 && v7eda4 == -1)
                    v7eda4 = id;
                v7eb4c += size;
                break;
            }
        }
    }
}

/* ---- 0x213f0, 159 bytes: per-entity flags after loading a level (caller 0x301b6 in race_run). The
 * iterator is the global v7d7f4. ents[].f2 = -1 marks a kind >= 2 sprite in a one-player, off-line
 * KID MODE (race_class 4) race; with duck_shoot set, every kind > 2 entity becomes sprite v7eda4. */

void ents_flags(void)
{
    short i;
    short f;
    int k;

    v7d7f4 = ents;
    for (i = 0; i < nents; v7d7f4++, i++) {
        f = 0;
        if (shoot_out == 0 && v7d998 == 0 && duck_shoot == 0 && race_class == 4) {
            k = ((struct attr *)((char *)attrs))[v7d7f4->id].kind;
            if (k >= 2)
                f = -1;
        }
        if (duck_shoot != 0) {
            k = ((struct attr *)((char *)attrs))[v7d7f4->id].kind;
            if (k > 2)
                v7d7f4->id = v7eda4;
        }
        v7d7f4->touched = f;
    }
}

/* ---- 0x21490, 165 bytes: loads the level's entity list (caller 0x27f1d in 0x279e8): finds the DAT
 * entry named in entname (copied from 0x7d770 by the caller), reads nents and ents[], clears each
 * f2, moves x and y by 0x400, then loads their sprites. A missing entry is logged when v88bea is set. */

void ents_load(void)
{
    int i;

    v88bd6 = datfind(entname);
    if (v88bd6 == 0 && v88bea != 0)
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

/* ---- 0x21538, 27 bytes: swaps two shorts; no caller in WW.EXE (dead code). */
void swap16(short *a, short *b)
{
    short t;

    t = *a;
    *a = *b;
    *b = t;
}

/* ---- 0x21554, 330 bytes: Bresenham line from (lx0, ly0) to (lx1, ly1) (caller 0x28011 in 0x279e8).
 * Appends the (x, y) short pairs, both ends included, at linep and returns their count; lx0/ly0 end
 * at the far point. A steep line swaps dx/dy and sx/sy and runs the second loop.
 * Everything is short, the return value too (`mov eax,[n]` 0x2167d without movsx); t and u are two swap temporaries. */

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
    if (n) ;                        /* stand-in: weight only, no code */
    return n;
}

/* ---- 0x216a0, 516 bytes: what the kart at (lx0 + v88b68, ly0 + v88b6a) hits (callers in 0x21de0).
 * surface_at classifies the map point into surf_class: 10 on a kart whose f0a is clear sets f0a, clears f44
 * (and the player's f5c and the kart's f5a when f44 was set), plays voice 12 and sets f0c/f10 = 8,
 * f0e = 0x28, v88bae = 4; 3 sets v88bae = 1. Otherwise a kart with f0a clear touches the first live
 * entity (f2 != -1) within Manhattan distance 13 (v88bae 2), else any other player whose f02 is not
 * 2 (v88bae 3): curkart->f7c and the touched f2/f02 become 1. The iterators are the globals v7d7f4
 * and v7d800. */
void surface_at(void);

void kart_hit(void)
{
    short i;

    probe_x = lx0 + v88b68;
    probe_y = ly0 + v88b6a;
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
        v88bae = 4;
        curkart->jump_top = 0x28;
        return;
    }
    if (surf_class == 3) {
        v88bae = 1;
        return;
    }
    if (curkart->jump != 0)
        return;
    v7d7f4 = ents;
    for (i = 0; i < nents; i++) {
        if (v7d7f4->touched == -1) {
            v7d7f4++;
            continue;
        }
        if ((short)(abs(v7d7f4->x - probe_x) + abs(v7d7f4->y - probe_y)) < 0xe) {
            curkart->touched = 1;
            v88bae = 2;
            v7d7f4->touched = 1;
            return;
        }
        v7d7f4++;
    }
    if (v88bae != 0)
        return;
    v7d800 = players;
    for (i = 0; i <= nplayers; i++) {   /* <=: the game's bound (0x2189e jle) */
        if (i == cur_player || v7d800->touched == 2) {
            v7d800++;
            continue;
        }
        if ((short)(abs(v7d800->x - probe_x) + abs(v7d800->y - probe_y)) < 0xe) {
            curkart->touched = 1;
            v88bae = 3;
            v7d800->touched = 1;
            return;
        }
        v7d800++;
    }
}

/* differs: near miss, 28 fndiff rows (13 of them masked-fixup pairs, so 2 rows are real). Cause 2
 * is FIXED here: the index as its own statement `n = cur_player * 2;` plus `(char *)v7d800 + 0x38 + n`
 * writes it in byte arithmetic and gives the game's `lea edx,[eax*2]` then `[edx+eax+0x38]`
 * (0x21b0a-0x21b1d); the f38 read sits above `f58 = 1` as the game's does (load 0x21b1d, store
 * 0x21b22). Remaining, both dead-end classes:
 * 1. the AI path's flag lives in EDX in the game (the dying `kind` register), EBX in ours, so
 *    `f66 = 1` stores BX instead of an immediate (0x21aad-0x21aee) and the function is 2 bytes
 *    short; 24 declaration orders, `kind` itself as the flag (much worse), a second flag local
 *    (much worse), a `(char *)+0x66` store (no change) and `flag = 1` above `kind = v7d874->kind`
 *    (25 rows, but the store lands at 0x21a7b, not the game's 0x21aad) all fail: the coin flip.
 * 2. the game hoists the karts[i] index conversion `movsx edx,cx` to 0x21be1, above the `f02 = 2`
 *    store; ours emits it inside the `soundon` arm. Iter 101 vbatch (.work/vbatch/shot_hit.py, 9
 *    spellings, control 2): a `struct kart *k = &karts[i]` local at that slot, after `voice_play`, or
 *    for the whole arm gives 52 / 57 / 79 rows (the shared pointer removes the game's second
 *    `movsx edx,cx` 0x21c16), `(char *)karts + i * 0x104` byte arithmetic 25, an `int` local holding the
 *    sign-extended index 2 (byte-identical: no local owns that `movsx`), `int flag` 6, and moving the
 *    `soundon` arm or the stores costs rows (f02-first 4, stores-rev 5, soundon-first 16). Nothing
 *    hoists the index.
 * Levers that mattered: `kind != 5` / `kind != 4` arms first, and every branch falling into one
 * `v88bae = 3; return;` (the compiler duplicates the tail; per-branch stores get scheduled early). */
/* ---- 0x218a4, 1338 bytes: what the shot at (lx0, ly0) hits (callers in 0x22230); v7d874 is the shot
 * (owner, kind, f08 armed flag, x, y). Map class 3: v88bae 1. A live entity within |dx|+|dy| < 14:
 * v88bae 2. Else the first player (i <= nplayers) not out (f02 != 2) whose kart f0a is clear, within
 * 18 - not the owner unless the shot is armed and of kind 1-4 - is hit (v88bae 3): the shot stops at
 * the player. Computer drivers (ai) spin (kind 5) or lose f64 / start f58; humans in a two-player race
 * with kind <= 2 are knocked out (f02 = 2, engine sound stopped), kind 4 sets kart f14, kind 5 spins,
 * and the rest run the hit animation on that player's kart (f1a = 7, table tb7b448).
 * The index is a named int (n = i) before the f02 store: `movsx edx,cx` 0x21be1. One self-copy of n is a weight
 * stand-in. */
#pragma pack(1)
#pragma pack()

void shot_hit(void)
{
    short hit, ai, flag, kind, i;
    int k;
    int n;                      /* 0x21b11 lea edx,[eax*2]: f38's byte offset (shot_hit) */

    probe_x = lx0;
    probe_y = ly0;
    surface_at();
    if (surf_class == 3) {
        v88bae = 1;
        return;
    }
    v7d7f4 = ents;
    for (i = 0; i < nents; i++) {
        if (v7d7f4->touched == -1) {
            ++v7d7f4;
            continue;
        }
        if ((short)(abs(v7d7f4->x - probe_x) + abs(v7d7f4->y - probe_y)) < 0xe) {
            v88bae = 2;
            return;
        }
        v7d7f4++;
    }
    if (v88bae)
        return;
    v7d800 = players;
    for (i = 0; i <= nplayers; i += 1) {
        hit = 0;
        if (v7d800->touched == 2 || karts[i].jump != 0) {
            v7d800++;
            continue;
        }
        if ((short)(abs(v7d800->x - probe_x) + abs(v7d800->y - probe_y)) < 0x12)
            hit = 1;
        if (i == v7d874->owner) {
            if (hit) {
                if (v7d874->fresh != 0 || v7d874->kind == 0 || v7d874->kind == 5)
                    hit = 0;
            } else if (v7d874->fresh != 0)
                v7d874->fresh = 0;
        }
        if (hit) {
            if (v7d800->hit == 0 && v7d800->touched != 2) {
                v7d874->x = v7d800->x;
                v7d874->y = v7d800->y;
                ai = 1;
                if (shoot_out || two_race) {
                    ai = 0;
                    if (i > 1)
                        ai = 1;
                } else if (i == 0)
                    ai = 0;
                kind = v7d874->kind;
                if ((shoot_out || duck_shoot) && kind == 5)
                    kind = 0;
                if (ai) {
                    if (5 != kind) {
                        flag = 1;
                        if (duck_shoot != 0) {   /* 0x21ab9 je: the block runs when v7ec74 != 0 */
                            voice_play(0xff);
                            if (v7d800->face == *(int *)&v7ec6c) {
                                flag = 0;
                                v7d800->duck_blink = 1;
                                v7d800->duck_lives--;
                                if (v7d800->duck_lives < 0)
                                    flag = 1;
                            }
                        }
                        if (flag) {
                            if (duck_shoot == 0)
                                voice_play(0x11);
                            { int c_ = n; n = c_; }
                            n = cur_player * 2;
                            v7d800->hit_view = *(short *)((char *)v7d800 + 0x38 + n);   /* read at 0x21b1d, above the f58 store */
                            v7d800->hit = 1;
                            v7d800->hit_time = ticks2;
                        }
                    } else {
                        v7d800->hit = 2;
                        v7d800->hit_time = ticks2;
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
                        v7d800->fall_frame = 0;
                        v7d800->hit = 0;
                        v7d800->in_water = 0;
                        k = i;
                        v7d800->touched = 2;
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
                            v7d800->hit = 2;
                            v7d800->hit_time = ticks2;
                            voice_check(0x19);
                            if (voicebusy == 0)
                                voice_play(0x19);
                        } else {
                            v7d5ac = curkart;
                            v88b02 = cur_player;
                            cur_player = i;
                            curkart = &karts[i];
                            voice_play(0x11);
                            sfx_play(v7d800->face);
                            curkart->anim_frame = 7;
                            curkart->skid = 0;
                            curkart->spin = 1;
                            curkart->gripping = 0;
                            curkart->anim = 1;
                            curkart->pic = &tb7b448[curkart->anim_frame][cur_player];
                            curkart->anim_time = ticks2;
                            curkart = v7d5ac;
                            cur_player = v88b02;
                        }
                    } else {
                        if (karts[i].reversed == 0) {
                            karts[i].reversed = 1;
                            karts[i].reversed_time = ticks2;
                        }
                    }
                }
            }
            v88bae = 3;
            return;
        }
        v7d800++;
    }
}

/* ---- 0x21de0, 259 bytes: moves the kart along the Bresenham line (lx0, ly0) -> (lx1, ly1), calling
 * kart_hit at every point, the far end included; stops at the first point where v88bae is set
 * (caller 0x238ac in 0x237e4). lx0/ly0 end at the last point tested. */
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
            if (v88bae != 0)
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
            if (v88bae != 0)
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

/* ---- 0x21ee4, 29 bytes: plots the point (lx0, ly0) with pixel_plot; no caller in WW.EXE (dead code). The
 * call is a tail jump. */
void pixel_plot(void);

void line_plot(void)
{
    spr_x = lx0;
    spr_y = ly0;
    pixel_plot();
}

/* Source shape (iter 100, MATCH): the else arm reads the major half BEFORE the rotation
 * (`err = dy >> 1;` first; the game's `movsx edx,cx` 0x21fad sits before the rotation moves
 * 0x21fb0-0x21fb4, `sar edx,1` lands late at 0x21fc2, interleaved with the loop-test load) and the
 * two rotations use two temps (`t` for dx/dy, `u` for sx/sy). err stays a short local (the game's
 * `cmp dx,bx` 0x21f87); with one shared temp 9.5b sinks the movsx after the rotation, where the
 * value it reads is in the other register (2 rows). */
/* ---- 0x21f04, 303 bytes: draws the Bresenham line (lx0, ly0) -> (lx1, ly1) point by point with
 * pixel_plot, the far end included (callers 0x22182, 0x221b2 in 0x22034). kart_line's walk with
 * line_plot's body written out. */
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
        err = dy >> 1;                /* the major half, read before the rotation: movsx edx,cx 0x21fad */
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

/* ---- 0x22034, 505 bytes: the cracked-screen effect (caller 0x2fc75 in 0x2f794): ink = 20, the
 * crack sprite at (0x76, 0x5a), then seven straight cracks drawn with line_draw. The plain for loop
 * is right: 9.5b peels pass 0 and unrolls the other six by three itself. */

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

/* ---- 0x22230, 260 bytes: kart_line for a shot - shot_hit at every point of the line (lx0, ly0) ->
 * (lx1, ly1) until v88bae is set (caller 0x25fd6 in 0x25e6c). */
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
            if (v88bae != 0)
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
            if (v88bae != 0)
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

/* ---- 0x22334-0x224eb: four kart animation starters (animation f1a, phase f18, frame pointer f4e into
 * a table of int[2] rows indexed by the player). Each keeps only EDX and builds f4e through two
 * stack temporaries. */

/* 0x22334 (callers 0x22609, 0x22659 in 0x224ec): animation 2 of tb7b518, f1c = 2. */
void kart_anim2(void)
{
    curkart->anim_frame = 2;
    curkart->looking = 0;
    curkart->anim = 0;
    curkart->anim_end = 2;
    curkart->pic = &tb7b518[curkart->anim_frame][cur_player];
}

/* 0x22390 (no caller found): the same after clearing v88b90/v88b92 and the kart's f1e-f24, f42. */
void kart_anim2r(void)
{
    v88b92 = 0;
    curkart->anim_frame = 2;
    v88b90 = 0;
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

/* 0x2241c (no caller found): animation 7 (phase 1) when `which` is set, else 9 (phase 2), of tb7b448. */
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

/* 0x22494 (no caller found): animation 0 of tb7b448, phase 0xe. */
void kart_anim0(void)
{
    curkart->anim_frame = 0;
    curkart->pic = &tb7b448[curkart->anim_frame][cur_player];
    curkart->anim = 0xe;
    curkart->anim_time = ticks2;
}

/* MATCH (2026-12-23), from 18 rows, no stand-ins: the f4e statement stands in both arms of `if (f20 == 1)` (9.5b shares
 * the tail and computes pl * 4 once above the branch, 0x225ab), and the row offset goes through t, like the tick test,
 * so both spills are one variable and one slot (0x22582, 0x2266b). `f = v88c54; v88b92 = f;` in the f3c == 1 arm: a grind
 * run, 39 -> 18. kart_anim2 is called through an aux alias (-oe would inline it); pl keeps cur_player in EDX. */
/* ---- 0x224ec, 1799 bytes: per-frame kart state (caller 0x297c9 in 0x290a0); runs only while the
 * player's f58 is clear and v88c44 == 2. f06 counts a short spin (v88b90/v88b92 = 0x78 one side);
 * f20 steps animation 7 (f20 1) or 9 (f20 2) back or on each tick until it ends in kart_anim2;
 * f3c is the charge phase (1 or 2, by f22/f24 against f3e, f40 counting down 10 per call); with
 * neither, a charge starts when f42 >= 100 (one-player, off-line, map class not 2). f26 decays by
 * f36 (16.16) on every path. v88b8c / v88b98 select which side's value goes to v88b92 / v88b90. */

void kart_anim2_x(void);              /* kart_anim2 under another name: -oe cannot inline a body it
                                       * does not see, and the game calls it (0x22609) */
#pragma aux kart_anim2_x "kart_anim2_"

void kart_state(void)
{
    short f;
    int pl, t;

    pl = cur_player;
    f = 0;
    if (players[pl].hit != 0 || v88c44 != 2)
        return;
    if (curkart->hop != 0) {
        if (curkart->hop == 1) {
            v88b92 = 0x78;
            v88b90 = f;
        } else {
            v88b90 = 0x78;
            v88b92 = f;
        }
        if (++curkart->hop_frames > 4) {
            curkart->hop = 0;
            curkart->skid = 0;
        }
        return;
    }
    if (curkart->spin != 0) {
        v88b92 = f;
        v88b90 = f;
        t = curkart->anim_time;
        if (ticks2 - t >= 1) {
            curkart->anim_time = ticks2;
            if (curkart->spin == 1) {
                v88b92 = v88c54;
                if (--curkart->anim_frame < 0) {
                    curkart->gripping = 1;
                    curkart->spin = 0;
                    curkart->left_frames = 0;
                    v88b92 = 0;
                    curkart->right_frames = 0;
                    v88b90 = 0;
                    curkart->throttle = 0;
                    kart_anim2_x();
                    goto decay;
                }
                t = curkart->anim_frame * 8;         /* 8 bytes a row: &tb7b448[f1a][pl] */
                curkart->pic = (int *)((char *)tb7b448 + t) + pl;
            } else {
                v88b90 = v88c54;
                if (++curkart->anim_frame > 0x10) {
                    curkart->gripping = 1;
                    curkart->spin = 0;
                    curkart->left_frames = 0;
                    v88b92 = 0;
                    curkart->right_frames = 0;
                    v88b90 = 0;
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
            v88b92 = 0;
            curkart->right_frames = 0;
            v88b90 = 0;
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
        v88b92 = 0;
        v88b90 = 0;
        if (v88b8c != 0) {
            v88b92 = v88c7a;
            if (curkart->skid == 2) {
                v88b92 = 0;
                if (curkart->left_frames >= 2 && curkart->skid_after != 0) {
                    curkart->skid = 0;
                    return;
                }
            }
        }
        if (v88b98 != 0) {
            v88b90 = v88c7a;
            if (curkart->skid == 1) {
                v88b90 = 0;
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
                f = v88c54;          /* through f: 39 -> 18 rows; the v88b90 twin below is direct */
                v88b92 = f;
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
                v88b90 = v88c54;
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
            v88b92 = 0;
            v88b90 = 0;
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
    if (v88b8c != 0)
        v88b92 = v88c7c;
    else
        v88b92 = 0;
    if (v88b98 != 0) {
        v88b92 = 0;
        v88b90 = v88c7c;
    } else
        v88b90 = 0;
    curkart->skid = 0;
    curkart->spin = 0;
    if (f == 0)
        return;
    if (curkart->left_frames >= curkart->skid_after) {
        voice_play(0x11);
        v88b92 = 0;
        v88b90 = 0;
        if (v88b8c != 0)
            v88b92 = v88c7a;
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
            v88b90 = 0;
            curkart->spin = 1;
            curkart->anim_frame = 7;
            curkart->gripping = 0;
            curkart->anim = 1;
            v88b92 = 0;
            curkart->pic = &tb7b448[curkart->anim_frame][cur_player];
            curkart->anim_time = ticks2;
        }
    } else if (curkart->right_frames >= curkart->skid_after) {
        voice_play(0x11);
        v88b92 = 0;
        v88b90 = 0;
        if (v88b98 != 0)
            v88b90 = v88c7a;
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
            v88b90 = 0;
            curkart->spin = 2;
            curkart->anim_frame = 9;
            curkart->gripping = 0;
            curkart->anim = 2;
            v88b92 = 0;
            curkart->pic = &tb7b448[curkart->anim_frame][cur_player];
            curkart->anim_time = ticks2;
        }
    }
}

/* ---- 0x22bf4, 2993 bytes: the viewing kart against the other records of arr79a28 (0x28 bytes each,
 * p7d86c from [1], v88b78 of them; caller 0x25486 in 0x253d8). v88c12 = the first record with
 * f24 == 0 (the viewing kart's own). Each other record gets its side f1e (1 ahead, 2 behind, 3 level)
 * and lane f20 (3 within 4, 4 left, 5 right); for a kart record (f24 > 0) the driver's horn/voice and
 * per-viewer state f28-f34 run, and a touch (f1c with curkart->f7c) on an entity record (f24 == -1)
 * picks it up, a bump (f24 > 0) can knock karts out; then sparks (f46-f4a) and voice 0x15/0x16.
 * The compiler keeps v88c9e and spr_y in CX/SI for the whole function, writing them back before calls.
 * The soundon/FX_StopSound blocks are engine_stop() inlined (index loaded before the soundon test).
 * MATCH. Levers: `if (v88bf6 == 0)` 0x15 first, the f20 arms ordered 4, 5, 3, `m = cur_player` below the f28/f2c tests, `y - z`
 * with the clock read first in case 2 (0x231ae), the picture's f34 through an int. oy and k each serve more than one purpose; that
 * sharing gives the bytes, which does not prove it is the author's. The six self-copies emit no code; what the original had in
 * their place is not known. */
#define CR ((struct crec *)p7d86c)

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

    p7d86c = ((char *)crecs) + 0x28;
    v88bf6 = 0;
    v88c12 = 0;
    for (oy = 1; oy <= v88b78; oy++) {
        if (CR->kind == 0) {
            sy = CR->h - 1 + CR->y;
            sx = (CR->w >> 1) - 1 + CR->x;
            v88c12 = oy;
            break;
        }
        p7d86c += 0x28;
    }
    if (curkart->crashed != 0 || v88c3c != 0)
        return;
    p7d86c = ((char *)crecs) + 0x28;
    for (n = 1; n <= v88b78; n++, p7d86c += 0x28) {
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
            v7d800 = &players[CR->player];
            if (v7d800->may_glance[cur_player] != 0 && CR->size <= 2 && v7d800->hit == 0 && v7d800->in_water == 0
                && curkart->crashed == 0 && v7d800->touched != 2 && (CR->row == 3 || CR->row == 1)) {
                if (v88c44 == 2) {
                    if (duck_shoot) {
                        voice_check(v7d800->face);
                        if (voicebusy == 0)
                            voice_play(v7d800->face);
                    } else {
                        voice_check(v7d800->face);
                        if (voicebusy == 0) {
                            if (s7a9dc[v7d800->face].n >= 4) {
                                voicebusy = sfx_busy(v7d800->face);
                                if (voicebusy == 0) {
                                    sfx_play(v7d800->face);
                                    if (s7b100[v7d800->face].n > 1) {
                                        s7b100[v7d800->face].n = 0;
                                        s7a9dc[v7d800->face].n = 0;
                                    }
                                }
                            } else
                                voice_play(v7d800->face);
                        }
                    }
                }
                v7d800->may_glance[cur_player] = 0;
                if (duck_shoot == 0)
                    v7d800->glance[cur_player] = 1;
                if (CR->side == 4) {
                    v7d800->glance_side[cur_player] = 5;
                    v7d800->glance_frame[cur_player] = 2;
                } else {
                    v7d800->glance_side[cur_player] = 4;
                    v7d800->glance_frame[cur_player] = 0;
                }
            }
            if (curkart->looking == 0 && curkart->in_water == 0 && (CR->row == 3 || CR->row == 2)) {
                if (duck_shoot) {
                    voice_check(8);
                    if (voicebusy == 0 && v88c44 == 2)
                        voice_play(8);
                } else if (v88c44 == 2) {
                    voice_check(8);
                    if (voicebusy == 0)
                        voice_play(8);
                    if (s7a9dc[8].n > 4) {
                        voicebusy = sfx_busy(players[cur_player].face);
                        if (voicebusy == 0) {
                            sfx_play(players[cur_player].face);
                            if (s7b100[players[cur_player].face].n > 3) {
                                s7a9dc[8].n = 0;
                                s7b100[players[cur_player].face].n = 0;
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
            if (v7d800->glance[cur_player] != 0) {
                if (v7d800->glance_side[cur_player] == 4) {
                    k = 1;
                    first = 0;
                } else {
                    k = 3;
                    first = 2;
                }
                m = cur_player;
                { int q_ = v7d800->glance_frame[m]; CR->pic = (int)faces[v7d800->face].img[8 + q_]; }
                switch (v7d800->glance[m]) {
                case 1:
                    v7d800->glance_frame[m] += 1;
                    if (v7d800->glance_frame[m] == k) {
                        v7d800->glance[m] = 2;
                        v7d800->glance_time[m] = ticks2;
                    }
                    break;
                case 2:
                    { int y = ticks2, z = v7d800->glance_time[m]; if (y - z >= 3) v7d800->glance[m] = 3; }
                    break;
                case 3:
                    v7d800->glance_frame[m]--;
                    if (v7d800->glance_frame[m] < first)
                        v7d800->glance[m] = 0;
                    break;
                }
            }
        }
        if (CR->touched == 0 || curkart->touched == 0)
            continue;
        hit = 1;
        if (CR->kind == -1) {
            v7d7f4 = &ents[CR->thing];
            k = ((struct attr *)((char *)attrs))[v7d7f4->id].kind;
            /* these six emit nothing; they stand in for uses that set the order of the stack slots */
            { short k_ = sy; sy = k_; }
            { short k_ = sy; sy = k_; }
            { short k_ = sy; sy = k_; }
            { short k_ = sy; sy = k_; }
            { short k_ = sx; sx = k_; }
            { short k_ = n; n = k_; }
            if (k > 0) {
                if (k != 1) {
                    if (curkart->ammo < 0x63) {
                        pk = 0;
                        if (curkart->weapon == 0 || k == 2)
                            pk = 1;
                        if (pk) {
                            voice_play(myplayer);
                            hit = 0;
                            v7d7f4->touched = -1;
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
                    v7d7f4->touched = -1;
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
                v88c42 = 1;
                v88c32 = 0;
                v88c1a = crecs[v88c12].y;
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
                    if (((short *)v7d800)[28 + cur_player] == 0 || v7d800->view[cur_player] == 1 || v7d800->view[cur_player] == 7)
                        a = 1;
                    else
                        a = 0;
                }
                if (a && curkart->in_water == 0 && curkart->jump == 0) {
                    voice_play(0xd);
                    v7d800->fall_frame = 0;
                    v7d800->touched = 2;
                    v7d800->hit = 0;
                    curkart->spin = 0;
                    curkart->skid = 0;
                    curkart->anim = 0;
                    curkart->throttle = 0;
                    curkart->crashed = 1;
                    engine_stop(cur_player);
                    if (shoot_out == 0 && two_race == 0 && duck_shoot == 0) {
                        v88c42 = 1;
                        v88c32 = 0;
                        v88c1a = crecs[v88c12].y;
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

/* ---- 0x237a8, 57 bytes, no callers (dead code): both of v7e56c/v7e570 set, or both clear, clears both. */

void pair_reset(void)
{
    if ((v7e56c && v7e570) || (!v7e56c && !v7e570)) {
        v7e56c = 0;
        v7e570 = 0;
    }
}

/* ---- 0x237e4, 2740 bytes: moves curkart for one frame (caller 0x297e8 in 0x290a0). The asm track
 * code works through globals: f283a4 sets the heading for v7d678, vec_scale scales the vector
 * (vec_x, vec_y) by vec_k into (vec_kx, vec_ky), surface_at classifies the map point (probe_x, probe_y)
 * into surf_class, path_pt_scale maps the track pair at v7d690 to a point (v7d798/v7d79c, probe_x/probe_y).
 * The kart line from (view_x, view_y) by speed v88b94 goes through kart_line; a wall (v88bae 1)
 * bounces the heading by half a turn and probes both sides (v7e570/v7e56c, cleared together by
 * the inlined pair_reset when both or neither hit) to push the kart 0x12 track steps off the wall
 * with sparks; otherwise v88b92/v88b90 drift it along the track. Ends with the surface record.
 * The push-off tail is written in both branches: the game has two copies (2740 bytes, one copy 2351).
 * MATCH (2026-12-23): the "movsx eax,X; mov [esp],eax; mov ebx,[esp]" spills are the compiler's own and share one slot
 * only when no named temporary stands in their places: the probes and both drifts are plain sums. A named t in any one of
 * them took a second slot (frame 8, not 4). Only the last probe works through t (0x24152-0x24177: view_x, then vec_ky). */
void track_around(void);
void vec_scale(void);
void path_pt_scale(void);
void f24834(int side);

#define VEC(a, b, n) { vec_x = a; vec_k = n; vec_y = b; vec_scale(); }

void kart_move(void)
{
    int t, hit;
    short k;
    struct surf *sp;

    curkart->bumped = 0;
    if (v88c44 != 2)
        v88b94 = 0;
    track_around();
    VEC(v7d614, v7d5e4, 0x7c);
    v88b68 = vec_kx;
    v88b6a = vec_ky;
    lx0 = view_x;
    ly0 = view_y;
    vec_k = v88b94;
    vec_scale();
    lx1 = lx0 + vec_kx;
    surf_class = 0;
    ly1 = ly0 + vec_ky;
    v88bae = 0;
    kart_line();
    view_x = lx0;
    view_y = ly0;
    if (v88bae != 0 && curkart->jump != 0) {
        if (v88bae == 1)
            curkart->jump = 0;
        else
            v88bae = 0;
    }
    if (v88bae != 0 || curkart->skid != 0)
        curkart->bumped = 1;
    hit = v88bae;
    if (v88bae == 1) {
        if (curkart->skid != 0) {
            curkart->skid = 0;
            curkart->throttle = 0;
        }
        if (curkart->spin != 0) {
            curkart->spin = 0;
            curkart->throttle = 0;
        }
        v7d678 += 0x3c0;
        if (v7d678 >= 0x780)
            v7d678 -= 0x780;
        track_around();
        VEC(v7d614, v7d5e4, 0x20);
        view_x += vec_kx;
        v7e570 = 0;
        view_y += vec_ky;
        v7e56c = 0;
        VEC(v7d61c, v7d5ec, 0x7c);
        probe_x = view_x + vec_kx;
        probe_y = view_y + vec_ky;
        surface_at();
        if (surf_class == 3)
            v7e570 = 1;
        VEC(v7d618, v7d5e8, 0x7c);
        probe_x = view_x + vec_kx;
        probe_y = view_y + vec_ky;
        surface_at();
        if (surf_class == 3)
            v7e56c = 1;
        if (hit == 1)
            pair_reset();
        if (v7e570) {
            if (curkart->spark == 0) {
                voice_play(0x15);
                curkart->spark = 4;
                curkart->spark_frame = 0;
                curkart->spark_pic = sparkdata;
            }
            curpos -= 0x12;
            if (curpos < 0)
                curpos += 0x780;
            v7d678 = curpos;
            track_around();
            VEC(v7d614, v7d5e4, 1);
            view_x += vec_kx;
            view_y += vec_ky;
        }
        if (v7e56c) {
            if (curkart->spark == 0) {
                voice_play(0x15);
                curkart->spark = 3;
                curkart->spark_frame = 0;
                curkart->spark_pic = sparkdata;
            }
            curpos += 0x12;
            if (curpos >= 0x780)
                curpos -= 0x780;
            v7d678 = curpos;
            track_around();
            VEC(v7d614, v7d5e4, 1);
            view_x += vec_kx;
            view_y += vec_ky;
        }
        curkart->throttle = 0;
    } else {
        if (v88b92 > 0) {
            path_pt_scale();
            v7d798 = probe_x;
            v7d79c = probe_y;
            if (curkart->hop != 0)
                curkart->drift_left = 0x10;
            else {
                curkart->drift_left++;
                if (curkart->drift_left > 4)
                    curkart->drift_left = 4;
            }
            curpos -= v88b92;
            if (curpos < 0)
                curpos += 0x780;
            v7d690 = (int *)(v7d6a0 + curpos * 8);
            vec_x = *v7d690++;
            vec_y = *v7d690--;
            path_pt_scale();
            v7d768 = v7d798 - probe_x;
            v7d76c = v7d79c - probe_y;
            v7d798 = probe_x;
            v7d79c = probe_y;
            view_x += v7d768;
            view_y += v7d76c;
            f24834(0);
        } else {
            curkart->drift_left--;
            if (curkart->drift_left < 0)
                curkart->drift_left = 0;
        }
        if (v88b90 > 0) {
            path_pt_scale();
            v7d798 = probe_x;
            v7d79c = probe_y;
            if (curkart->hop != 0)
                curkart->drift_right = 0x10;
            else {
                curkart->drift_right++;
                if (curkart->drift_right > 4)
                    curkart->drift_right = 4;
            }
            curpos += v88b90;
            if (curpos >= 0x780)
                curpos -= 0x780;
            v7d690 = (int *)(v7d6a0 + curpos * 8);
            vec_x = *v7d690++;
            vec_y = *v7d690--;
            path_pt_scale();
            v7d768 = v7d798 - probe_x;
            v7d76c = v7d79c - probe_y;
            v7d798 = probe_x;
            v7d79c = probe_y;
            view_x += v7d768;
            view_y += v7d76c;
            f24834(1);
        } else {
            curkart->drift_right--;
            if (curkart->drift_right < 0)
                curkart->drift_right = 0;
        }
        v7e570 = 0;
        v7e56c = 0;
        track_around();
        VEC(v7d61c, v7d5ec, 0x7c);
        probe_x = view_x + vec_kx;
        probe_y = view_y + vec_ky;
        surface_at();
        if (surf_class == 3)
            v7e570 = 1;
        VEC(v7d618, v7d5e8, 0x7c);
        probe_x = view_x + vec_kx;
        probe_y = view_y + vec_ky;
        surface_at();
        if (surf_class == 3)
            v7e56c = 1;
        if (hit == 1)
            pair_reset();
        if (v7e570) {
            if (curkart->spark == 0) {
                voice_play(0x15);
                curkart->spark = 4;
                curkart->spark_frame = 0;
                curkart->spark_pic = sparkdata;
            }
            curpos -= 0x12;
            if (curpos < 0)
                curpos += 0x780;
            v7d678 = curpos;
            track_around();
            VEC(v7d614, v7d5e4, 1);
            view_x += vec_kx;
            view_y += vec_ky;
        }
        if (v7e56c) {
            if (curkart->spark == 0) {
                voice_play(0x15);
                curkart->spark = 3;
                curkart->spark_frame = 0;
                curkart->spark_pic = sparkdata;
            }
            curpos += 0x12;
            if (curpos >= 0x780)
                curpos -= 0x780;
            v7d678 = curpos;
            track_around();
            VEC(v7d614, v7d5e4, 1);
            view_x += vec_kx;
            view_y += vec_ky;
        }
    }
    v7d690 = (int *)(curpos * 8 + v7d6a0);
    vec_k = 0x7c;
    vec_x = *v7d690++;
    vec_y = *v7d690--;
    vec_scale();
    t = view_x;
    probe_x = t + vec_kx;
    t = vec_ky;
    probe_y = view_y + t;
    surface_at();
    v88b68 = probe_x;
    v88b6a = probe_y;
    curkart->surface = surf_class;
    sp = &surfs[surf_class];
    curkart->ground = sp;
    curkart->drag = sp->drag;
    v7d89c = sp;
    curkart->skid_after = sp->skid_after;
    if ((surf_class == 6 || surf_class == 0xf) && curkart->jump == 0 && curkart->in_water == 0
        && curkart->crashed == 0) {
        voice_play(0xf);
        k = surf_class;
        v88bd8 = k;
        players[cur_player].in_water = 1;
        players[cur_player].glance[0] = 0;
        players[cur_player].glance[1] = 0;
        curkart->splash = 1;
        curkart->splash_frame = 0;
        curkart->water_frame = 0;
        curkart->in_water = 1;
        v7d8a0 = &surfs[k];
        curkart->splash_pics = v7d8a0->dust_pics;
        curkart->water_pics = v7d8a0->spray_pics;
    }
}

/* ---- 0x24298, 99 bytes, no callers (dead code): kart_hit's map-class-10 block on its own. */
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
    v88bae = 4;
    curkart->jump_top = 0x28;
}

/* ---- 0x242fc, 68 bytes, no callers (dead code): starts a boost once (fb4): f42 = 0xa0, fb6 = 0x10,
 * speed f26 = tbl7e730[f42], voice 12. */

void kart_boost(void)
{
    if (curkart->boost == 0) {
        curkart->boost = 1;
        curkart->throttle = 0xa0;
        curkart->boost_frames = 0x10;
        curkart->speed = tbl7e730[curkart->throttle];
        voice_play(12);
    }
}

/* ---- 0x24364, 1232 bytes: fires curkart's weapon (callers 0x325de, 0x32718 in 0x30aae). btn_fire is
 * the fire key: held for 20 ticks2 without a weapon it makes the driver's call and sets weapon 8.
 * The weapon is f16 (0: from the fe0 bits) or the ammo count f6a; nothing: voice 0x1a. Each kind
 * sets the shot sprite v7eb04, its mode v88bc0 and the shot's track position v7eb9c (read by
 * shot_fire from memory) and launches shot_fire(kind, player); then the weapon voice and f16 = 0 or
 * f6a--. players[].f12 blocks firing until the shot is gone.
 * jt_24340 slots 7 and 8 are the same target, the default 0x247c4.
 * MATCH (2026-12-23), from 61 rows. What the source says: case 4 sets v7eb9c = curpos before the i test and adds or
 * subtracts in place (0x24613); that is what puts v7eb9c in ECX everywhere, with its reloads before the exits; the tick
 * test keeps f8e in t (0x2440c). Stand-ins for the allocator: the self-copy of t and the four one-line temps. */
void shot_fire(short kind, short player);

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
            if (curkart->weapon != 8 && v7e574 == 0) {
                voice_play(myplayer);
                curkart->weapon = 8;
            }
            btn_fire = 0;
        }
    }
    if (btn_fire == 0 || curkart->jump != 0 || players[cur_player].shots_out != 0)
        return;
    a = 0;
    { int c = t; t = c; }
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
            v88bc0 = 3;
            v7eb04 = hm7d740;
            v7eb9c = 0;
            shot_fire(0, cur_player);
            players[cur_player].shots_out = 1;
            v = 0x14;
            break;
        case 3:
            v88bc0 = 1;
            v7eb04 = hm7d73c;
            v7eb9c = 0;
            shot_fire(0, cur_player);
            v88bc0 = 1;
            v7eb9c = 1;
            { char *w = hm7d73c; v7eb04 = w; }
            shot_fire(0, cur_player);
            v7eb9c = 2;
            shot_fire(0, cur_player);
            players[cur_player].shots_out = 3;
            v = 0x13;
            break;
        case 4:
            v = 0x17;
            for (i = 1; i <= 2; i++) {
                v7eb9c = curpos;
                if (i == 1) {
                    v7eb9c += 0x1e0;
                    if (v7eb9c >= 0x780)
                        v7eb9c -= 0x780;
                } else {
                    v7eb9c -= 0x1e0;
                    if (v7eb9c < 0)
                        v7eb9c += 0x780;
                }
                v88bc0 = 1;
                v7eb04 = hm7d738;
                shot_fire(1, cur_player);
            }
            players[cur_player].shots_out = 0;
            break;
        case 5:
            v = 0x17;
            v7eb9c = curpos + 0x3c0;
            if (v7eb9c >= 0x780)
                v7eb9c = curpos - 0x3c0;
            v88bc0 = 1;
            v7eb04 = hm7d734;
            shot_fire(2, cur_player);
            players[cur_player].shots_out = 0;
            break;
        case 6:
            v = 0x17;
            v7eb9c = curpos + 0x3c0;
            if (v7eb9c >= 0x780)
                v7eb9c = curpos - 0x3c0;
            v88bc0 = 1;
            { char *w = hm7d730; v7eb04 = w; }
            shot_fire(3, cur_player);
            players[cur_player].shots_out = 0;
            break;
        case 7:
            v = 0x17;
            v7eb9c = curpos + 0x3c0;
            if (v7eb9c >= 0x780)
                v7eb9c = curpos - 0x3c0;
            v88bc0 = 1;
            { char *w = hm7d72c; v7eb04 = w; }
            shot_fire(4, cur_player);
            players[cur_player].shots_out = 0;
            break;
        case 8:
            v88bc0 = 3;
            v7eb04 = hm7d728;
            v7eb9c = 0;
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

/* ---- 0x24834, 118 bytes: shifts the view offset v7d860 after a track drift (kart_move side 0 left,
 * 1 right, and 0x30a09 in race_run), only when v7d998 is 0 or 3. Left: from the left stop v7d824 jump
 * to v7d82c, subtract f52, clamp at v7d824; right: from v7d830 jump to v7d828, add f54, clamp at
 * v7d830. */

void f24834(int side)
{
    if (v7d998 == 0 || v7d998 == 3) {
        if ((short)side) {
            if (v7d860 == v7d830)
                v7d860 = v7d828;
            v7d860 += curkart->drift_right;
            if (v7d860 > v7d830)
                v7d860 = v7d830;
        } else {
            if (v7d860 == v7d824)
                v7d860 = v7d82c;
            v7d860 -= curkart->drift_left;
            if (v7d860 < v7d824)
                v7d860 = v7d824;
        }
    }
}

