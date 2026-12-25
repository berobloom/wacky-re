/* ---- 0x248ac, 36 bytes: BIOS set video mode (caller 0x362f8). */
void setvmode(char mode)
{
    union REGS r;

    r.h.ah = 0;                       /* first: the order of the copies inlined in main (0x35dd0) */
    r.h.al = mode;
    int386(0x10, &r, &r);
}

/* ---- 0x248d0, 130 bytes: sets a video mode with BIOS default palette loading off (INT 10h AH=12h
 * BL=31h AL=1) around it, then on again, and sets the mode once more (callers 0x36711, 0x369dd). */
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

/* ---- 0x24954, 91 bytes, no callers (dead code): str7d7b8 = str7d770 followed by s. */

void path_join(char *s)
{
    strcpy(str7d7b8, str7d770);
    strcat(str7d7b8, s);
}

/* ---- 0x249b0, 86 bytes: integer square root, two bits per step for 16 steps, rounded to nearest
 * (callers 0x2572c, 0x25bc7, 0x26462). */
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

/* ---- 0x24a08, 148 bytes: is the slope (view_y - v88b22) / (view_x - v88b20), 16.16, inside the sector
 * between the slopes tbl6e858[v7d674] and tbl6e858[v7d670]? (callers 0x25664, 0x25b08, 0x263a0)
 * The early `test esi,esi` (0x24a31, above the four table loads) is the rest of `if (dx == 0) q = dy;`: the
 * store is dead, because both arms below set q again, and 9.5b drops it but keeps the test. */

short in_sector(void)
{
    int dy, a, b, q, r, dx;

    dx = view_x - v88b20;
    dy = view_y - v88b22;
    dy <<= 16;
    if (dx == 0)
        q = dy;                     /* dead: both arms below set q */
    a = tbl6e858[v7d674];
    b = tbl6e858[v7d670];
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

/* ---- 0x24a9c, 93 bytes, no callers (dead code): draws gn7c528 (11x28) above the arr79a28 record
 * p7d86c, lifted by f10 while the kart's f0a is set. */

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

/* ---- 0x24afc, 208 bytes: draws a two-cell marker (13x18 frames of 0xea bytes) at (x+5, y+11) and
 * 11 to the right when v88be0 is set (caller 0x25086 in 0x24bcc): mode 0 with n 0..10 hm7d724,
 * mode 1 hm7d720 (voice 0x18 unless curkart->f44), n > 100 hm7d71c. */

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
    if (v88be0 && ok) {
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

/* ---- 0x24bcc, 2060 bytes: draws curkart from its arr79a28 record p7d86c (caller 0x254b0 in 0x253d8):
 * the kart lifted by f10 while f0a (1 up to f0e, 2 down, then 3 and voice 0x17), the 4-frame flash
 * f5a/f5c from f60 at (0x8d,0xa8), rec_marker (inlined), the surface animations: v7d868 walks the six
 * 8-byte sprite sets of v7d884/v7d888 for the kart's sprite; found: surface animation 1 (f100, frames
 * f126, f108 bytes apart, f112 of them) at +0x10, else marker_draw and animation 2 (f104/f12a/f114/f11e,
 * 0x18 wide ones twice with voice 0x10); k1/k2[track-1] == 3 keeps the previous one (f6e/f72). Then
 * the three tb80ae8 markers and the sparks f46/f4a. p2offset lifts everything for player 2.
 * MATCH (2026-12-23), no stand-ins: spr_h, f76, the spark pointer and the first product's frame number go through block
 * locals (LIKELY their order of creation decides the later registers, 0x2536c), the second product is f7a * f114 with f7a first,
 * and the track test is *(k2 + track - 1), which loads v7d89c before track (0x2508b). */
void drawsprite_clip(void);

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
    v7d878 = CR->clip;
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
            if (curkart->splash_frame >= 2 && v88be0)
                spr_draw_scaled();
        } else if (v88be0)
            spr_draw_scaled();
        spr_w = 0x26;
        spr_h = 0x1c;
        spr_x = 0x8d;
        spr_y = 0xa8;
        if (cur_player && two)
            spr_y -= p2offset;
        sprptr = (char *)curkart->splash_pics + curkart->splash_frame * 0x428;
        if (v88be0)
            spr_draw();
        curkart->splash_frame++;
        if (curkart->splash_frame == 4)
            curkart->splash = 0;
    } else if (v88be0)
        spr_draw_scaled();
    if (v88c9e != 0 && curkart->crashed == 0 && curkart->in_water == 0 && v88be0)
        rec_marker();
    if (curkart->jump == 0 && curkart->in_water == 0 && curkart->crashed == 0) {
        v88bfa = 0;
        v7d89c = curkart->ground;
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
            if (v7d89c->k1[track - 1] == 3) {
                side = curkart->dust_id;
                v7d89c = curkart->dust;
            } else
                side = v7d89c->dust_id;
            if (side != curkart->dust_id) {
                curkart->dust_frame = 0;
                sprptr = (char *)v7d89c->dust_pics;
            } else {
                curkart->dust_frame++;
                if (curkart->dust_frame == v7d89c->dust_frames)
                    curkart->dust_frame = 0;
                {
                    int frame = curkart->dust_frame;

                    sprptr = (char *)v7d89c->dust_pics + v7d89c->dust_size * frame;
                }
            }
            if (curkart->speed == 0) {
                curkart->dust_frame = 0;
            } else {
                spr_y = CR->y + 0x10;
                spr_x = CR->x + sets->f04;
                spr_w = v7d89c->dust_w;
                {
                    short w = v7d89c->dust_h;

                    spr_h = w;
                }
                if (cur_player && two)
                    spr_y -= p2offset;
                if (v88be0)
                    spr_draw();
            }
        } else {
            spr_x = CR->x;
            spr_y = CR->y;
            if (cur_player && two)
                spr_y -= p2offset;
            if (v88c3c == 0 && players[cur_player].hit == 0)
                marker_draw(curkart->throttle, spr_y, spr_x, players[cur_player].smoke_step, players[cur_player].smoke);
            if (*(v7d89c->k2 + track - 1) == 3) {
                side = curkart->dust_id;
                v7d89c = curkart->dust;
            } else
                side = v7d89c->spray_id;
            if (side != curkart->dust_id) {
                curkart->dust_frame = 0;
                sprptr = (char *)v7d89c->spray_pics;
            } else {
                curkart->dust_frame++;
                if (curkart->dust_frame == v7d89c->spray_frames)
                    curkart->dust_frame = 0;
                sprptr = (char *)v7d89c->spray_pics + curkart->dust_frame * v7d89c->spray_size;
            }
            if (curkart->speed == 0) {
                curkart->dust_frame = 0;
            } else {
                spr_w = v7d89c->spray_w;
                spr_h = v7d89c->spray_h;
                if (spr_h == 0x18) {
                    voice_check(0x10);
                    if (voicebusy == 0)
                        voice_play(0x10);
                    spr_y = CR->y + 4;
                    spr_x = CR->x + 1;
                    if (cur_player && two)
                        spr_y -= p2offset;
                    if (v88c44 == 2 && v88be0) {
                        spr_draw();
                        spr_x += 0x18;
                        spr_draw();
                    }
                } else {
                    spr_y = CR->y + 0x14;
                    spr_x = CR->x;
                    if (cur_player && two)
                        spr_y -= p2offset;
                    if (v88c44 == 2 && v88be0) {
                        spr_draw();
                        spr_x += 0x1c;
                        spr_draw();
                    }
                }
            }
        }
        curkart->dust_id = side;
        curkart->dust = v7d89c;
        {
            struct surf *surf = v7d89c;

            curkart->ground = surf;
        }
    }
    if (v88c8c != 0 && v88c8c != -1) {
        sprptr = gn7c52c;
        spr_w = 0x1c;
        spr_h = 0xb;
        spr_x = CR->x + 5;
        if (v88be0)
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
        if (v88be0)
            spr_draw();
    }
    if (curkart->jump == 3)
        curkart->jump = 0;
}

/* ---- 0x253d8, 506 bytes: draws the scene's sprite records (callers 0x1350e, 0x13617 in frame_draw;
 * 0x289e4 jumps here): v88be0 = draw flag of player cur_player (v7eb80/v7eb82), bubble sort of records
 * 1..v88b78 by f10 through rec_swap (swaps *swap_a and *swap_b), kart_bump, then each record: record
 * v88c12 is curkart (kart_draw); the others drawn plainly, except that with duck_shoot a kart record's
 * player f66 toggles and a set f66 hides it. Then the spark animation f46/f48/f4a of curkart. */
void rec_swap(void);

void sprites_draw(void)
{
    short two, i, j, hide;

    v88be0 = (&v7eb80)[cur_player];
    swap_n = 10;
    if (shoot_out || two_race)
        two = 1;
    else
        two = 0;
    swap_tmp = crecs;
    for (i = 1; i <= v88b78 - 1; i++)
        for (j = i + 1; j <= v88b78; j++)
            if (crecs[i].depth < crecs[j].depth) {
                swap_a = &crecs[i];
                swap_b = &crecs[j];
                rec_swap();
            }
    kart_bump();
    p7d86c = (char *)&crecs[1];
    for (i = 1; i <= v88b78; i++) {
        if (i == v88c12)
            kart_draw();
        else if (v88be0) {
            hide = 0;
            if (duck_shoot && CR->kind > 0) {
                v7d800 = &players[CR->player];
                if (v7d800->duck_lives == 0) {
                    if (v7d800->duck_blink) {
                        hide = 1;
                        v7d800->duck_blink = 0;
                    } else
                        v7d800->duck_blink = 1;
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
            v7d878 = CR->clip;
            if (hide == 0)
                spr_draw_scaled();
        }
        p7d86c += 0x28;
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
/* ---- 0x255d4, 1186 bytes: adds a sprite record for every other player in view (callers frame_draw
 * 0x134e1, 0x135ea; 0x289b9): inside the box v88c16..v88c2a x v88c18..v88c2c and in_sector, rotated
 * by v7d614/v7d5e4 into depth and side, screen x 160 - side*160/(depth*tan 30), distance scaled by
 * tb6b7f8[x] picks the size step (tab6e470, 10 steps) and screen y tb6bd00[d]; sprite from the face
 * (f38 per viewer, f5a while f58 == 1) or gn7c7f0[f56] for kind 2; the split-screen car frame
 * override; clipped to 320x200. v7d800 walks players[].
 * MATCH (2026-12-23): as in shots_project the skips step the global pointer themselves; r is the working variable, and the
 * record is stored f1c, f00, f02, f04, f10, f06 .. f1a (f10 after f04: 0x259f2, 0x259f6; stored any earlier in the source, the
 * f10 store comes out before f1c's load). Stand-ins, no code: the self-copies `{ T c_ = v; v = c_; }` give sy, sx, r, dy, side and
 * d the weight they had in 1994; what gave it there is open. */

void players_project(void)
{
    short sy, dy, k, sx, n, c, h;
    int d, side, m, t, r, a;

    for (v7d800 = players, v88b72 = 0; v88b72 <= nplayers; v88b72++) {
        if (v88ca8 == 0 && v88b72 == cur_player)
            {v7d800++; continue; }
        v88b20 = v7d800->x;
        v88b22 = v7d800->y;
        if (v88b20 < v88c16 || v88b20 > v88c2a || v88b22 < v88c18 || v88b22 > v88c2c)
            goto next;
        if (in_sector() == 0)
            goto next;
        sx = v88b20 - view_x;
        sy = v88b22;
        { short c_ = sy; sy = c_; }
        dy = sy - view_y;
        { short c_ = sx; sx = c_; } { short c_ = sx; sx = c_; }
        r = (v7d614 * sx + v7d5e4 * dy) >> 16;
        { int c_ = r; r = c_; }
        side = (dy * v7d614 - sx * v7d5e4) >> 16;
        { short c_ = dy; dy = c_; }
        { int c_ = side; side = c_; }
        a = r * 0x93cd >> 16;
        d = r;
        { int c_ = d; d = c_; }
        { int c_ = d; d = c_; }
        { int c_ = d; d = c_; }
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
        { int c_ = r; r = c_; }
        if (m) {
            t = m * r;
            r = t >> 14;
            if (t - (r << 14) >= 0x1fa0)
                r++;
        }
        { int c_ = r; r = c_; }
        d = r;
        if (d < 0x50 || d > 0x462)
            {v7d800++; continue; }
        k = (d - 0x7c) / 0x46;
        if (k < 0)
            k = 0;
        if (k > 9)
            k = 9;
        spr_y = tb6bd00[d];
        p7d838 = tab6e470[k];
        if (v7d800->touched == 2) {
            if (v7d800->fall_frame > 3)
                {v7d800++; continue; }
            sprptr = gnspr[v7d800->fall_frame];
        } else if (v7d800->hit == 0 || v7d800->hit > 1)
            sprptr = faces[v7d800->face].img[v7d800->view[cur_player]];
        else
            sprptr = faces[v7d800->face].img[v7d800->hit_view];
        if ((shoot_out || two_race) && karts[v88b72].in_water && karts[v88b72].crashed == 0) {
            p7d838 = tab6e560[k];
            sprptr = *(char **)&karts[v88b72].water_pics + karts[v88b72].water_frame * 0x300;
        }
        p7d764 = p7d838;
        h = *p7d764++;
        p7d838 += 2;
        spr_h = *p7d764;
        spr_y -= spr_h;
        spr_w = h;
        if (karts[v88b72].jump) {
            spr_y -= karts[v88b72].height;
            if (spr_y < 0x6e)
                spr_y = 0x6e;
        }
        if (spr_y > 0xc7)
            {v7d800++; continue; }
        c -= spr_w >> 1;
        v7d878 = 0;
        if (c < 0) {
            c = -c;
            spr_w -= c;
            if (spr_w <= 0)
                {v7d800++; continue; }
            c *= spr_h + 1;
            c <<= 2;
            *(char **)&p7d838 += c;
            c = 0;
        } else if (c + (spr_w - 1) > 0x13f) {
            n = spr_w - 1 + c - 0x13f;
            spr_w -= n;
            if (spr_w <= 0)
                {v7d800++; continue; }
        }
        if (spr_h - 1 + spr_y > 0xc7) {
            n = spr_h - 1 + spr_y - 0xc7;
            spr_h -= n;
            if (spr_h <= 0)
                {v7d800++; continue; }
            v7d878 = 4 * n;
        }
        p7d86c += 0x28;
        CR->kind = 1;
        CR->player = v88b72;
        CR->touched = v7d800->touched;
        CR->w = spr_w;
        CR->h = spr_h;
        CR->x = c;
        CR->depth = d;
        CR->y = spr_y;
        CR->scaling = p7d838;
        CR->pic = (int)sprptr;
        v88b78++;
        CR->clip = v7d878;
        CR->size = k;
    next:
        v7d800++;
    }
}

/* ---- 0x25a78, 1011 bytes: the same projection for the ents (callers frame_draw 0x134e6, 0x135ef;
 * 0x289be): every ent with f2 != -1 in the view box and in_sector gets a sprite record (f24 = f18 =
 * -1, f1c = f2, f22 = its index); sprite sprattr[id].data + frame * w*h, size tab6e470[f0c*20 + step].
 * MATCH since 2026-12-24, without stand-ins. The body is shots_project's. What it took: the f1c store plain, the quotient in a
 * name of its own, `t = r = isqrt()`, and then a declaration order that gives both the frame and the registers.
 * The names q, f and skip and the order are what matches, not proof of the author's. findings/compiler.md. */

void ents_project(void)
{
    int d, r, t;
    short sx;
    int m;
    short n;
    int side, a;
    short k, id, dy, sy, i, c;

    for (v7d7f4 = ents, i = 0; i < nents; i++) {
        if (v7d7f4->touched == -1) {
            v7d7f4++;
            continue;
        }
        v88b20 = v7d7f4->x;
        v88b22 = v7d7f4->y;
        id = v7d7f4->id;
        if (v88b20 < v88c16 || v88b20 > v88c2a || v88b22 < v88c18 || v88b22 > v88c2c)
            goto next;
        if (in_sector() == 0)
            goto next;
        sx = v88b20 - view_x;
        sy = v88b22;
        dy = sy - view_y;
        d = t = (v7d614 * sx + v7d5e4 * dy) >> 16;
        side = (dy * v7d614 - sx * v7d5e4) >> 16;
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
            v7d7f4++;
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
        { int f = v7d7f4->frame; sprptr = attrs[id].data + f * n; }
        p7d764 = p7d838;
        p7d838 += 2;
        spr_w = *p7d764++;
        spr_h = *p7d764;
        spr_y -= spr_h;
        if (spr_y > 0xc7) {
            v7d7f4++;
            continue;
        }
        c -= spr_w >> 1;
        v7d878 = 0;
        if (c < 0) {
            c = -c;
            spr_w -= c;
            if (spr_w <= 0) {
                v7d7f4++;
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
                v7d7f4++;
                continue;
            }
        }
        if (spr_y + (spr_h - 1) > 0xc7) {
            n = spr_h - 1 + spr_y - 0xc7;
            spr_h -= n;
            if (spr_h <= 0) {
                v7d7f4++;
                continue;
            }
            { int skip = n * 4; v7d878 = skip; }
        }
        p7d86c += 0x28;
        CR->touched = v7d7f4->touched;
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
        v88b78++;
        CR->clip = v7d878;
        CR->thing = i;
    next:
        v7d7f4++;
    }
}

/* ---- 0x25e6c, 447 bytes: moves the shot v7d874 one step (callers 0x26090 in 0x2602c, 0x2d5d3):
 * heading v7eb9c = its dir for kinds 1-4, for kinds < 1 and 5 v7d5d0 turned by dir (0 straight,
 * 1 left, 2 right by 0x1e of 0x780); a kind > 1 that does not move stays put; else the step
 * v7d6a0[v7eb9c] * speed through vec_scale gives lx1/ly1. With move, shot_line tests the segment and the
 * shot stops at lx0/ly0 unless it is a kind 1 that hit (v88bae == 3).
 * MATCH (2026-12-23): `if (v) ;` ends the block between t and its use, so t is loaded before v7d6a0
 * (0x25f46) and gets the game's slot; it replaces a `volatile int t` (findings/compiler.md "The scheduler's
 * rule"). That the original had such a test is SPECULATIVE. */

void shot_step(short move)
{
    short stay;
    int t;

    stay = 0;
    if (v7d874->kind >= 1 && v7d874->kind != 5) {
        if (v7d874->kind > 1)
            stay = 1;
        v7eb9c = v7d874->dir;
    } else
        switch (v7d874->dir) {
        case 0:
            v7eb9c = v7d5d0;
            break;
        case 1:
            v7eb9c = v7d5d0 - 0x1e;
            if (v7eb9c < 0)
                v7eb9c += 0x780;
            break;
        case 2:
            v7eb9c = v7d5d0 + 0x1e;
            if (v7eb9c >= 0x780)
                v7eb9c -= 0x780;
            break;
        }
    if (move && stay) {
        lx0 = v7d874->x;
        lx1 = lx0;
        ly0 = v7d874->y;
        ly1 = ly0;
    } else {
        t = v7eb9c * 8;
        if (t)
            ;                       /* no code; cuts the block, see the note */
        v7d690 = (int *)(t + v7d6a0);
        vec_x = *v7d690++;
        vec_y = *v7d690;
        lx0 = v7d874->x;
        ly0 = v7d874->y;
        vec_k = v7d874->speed;
        vec_scale();
        lx1 = lx0 + vec_kx;
        ly1 = ly0 + vec_ky;
    }
    if (move) {
        surf_class = 0;
        v88bae = 0;
        shot_line();
        if (v88bae != 3 || v7d874->kind != 1) {
            v7d874->x = lx0;
            v7d874->y = ly0;
            return;
        }
        v7d874->x = lx1;
        v7d874->y = ly1;
        return;
    }
    v7d874->x = lx1;
    v7d874->y = ly1;
}

/* ---- 0x2602c, 462 bytes: moves the active shots (caller 0x327a0): animation f0e of f10 frames
 * (an exploding shot, f06 == 0xff, ends with it), shot_step from the owner's track position;
 * kind 1 bounces back (dir + 0x3c0) on v88bae 1 or 2, kinds 0 and 5 run out after range. A hit
 * (v88bae) plays voice 0x12, releases one of the owner's shots (players[].f12) and turns the shot
 * into the 3-frame hogdata explosion. v7d874 is kept in ECX (by our build too).
 * MATCH (2026-12-23): the pair is `x = *v7d690++; y = *v7d690;` with vec_x stored last (6 -> 3 rows), and
 * the f12-- indexes through a local `n = owner` (3 -> 0, the value the allocator oracle named). */
void shots_move(void)
{
    short i;
    int x, n;

    for (v7d874 = shots, i = 0; i <= 0x3c; v7d874++, i++) {
        if (v7d874->on == 0)
            continue;
        v7d874->frame++;
        if (v7d874->frame >= v7d874->nframes) {
            v7d874->frame = 0;
            if (v7d874->end == 0xff)
                v7d874->on = 0;
        }
        if (v7d874->end == 0xff)
            continue;
        v7d5d0 = players[v7d874->owner].pos;
        shot_step(1);
        if (v7d874->kind != 1) {
            if (v7d874->kind == 0 || v7d874->kind == 5) {
                v7d874->speed = 100;
                v7d874->dist += vec_k;
                if (v7d874->dist >= v7d874->range)
                    v88bae = 1;
            }
        } else {
            if (v88bae == 2 || v88bae == 1) {
                v7d874->dir += 0x3c0;
                if (v7d874->dir >= 0x780)
                    v7d874->dir -= 0x780;
                v7d690 = (int *)v7d6a0 + v7d874->dir * 2;
                x = *v7d690++;
                vec_y = *v7d690;
                vec_x = x;
                vec_k = v7d874->speed;
                vec_scale();
                v7d874->x = v7d874->x + vec_kx;
                v7d874->y = v7d874->y + vec_ky;
                v88bae = 0;
            }
        }
        if (v88bae) {
            voice_play(0x12);
            n = v7d874->owner;
            players[n].shots_out--;
            if (players[v7d874->owner].shots_out < 0)
                players[v7d874->owner].shots_out = 0;
            v7d874->end = 0xff;
            v7d874->nframes = 3;
            v7d874->fsize = 0xea;
            v7d874->frame = 0;
            v7d874->spr = hogdata;
        }
    }
}

/* ---- 0x261fc, 302 bytes: one animation tick (callers frame_draw 0x13689, 0x2fb73, 0x308f2): each
 * ent with f2 != -1 gets f2 = 0 and its frame stepped through sprattr nframes; players 2-8 (and the
 * first unless split) step the kind-2 sprite f56 up to 4 or the face frame f5a (0-7) while f58 == 1;
 * f02 other than 2 drops to 0, f54 counts 0-3 and f62 steps when set; cars 0/1 f8c cleared.
 * The game keeps shoot_out in DI (written back at the exit), v7d7f4 in EBX, v7d800 in EDX; so do we.
 * The ents loop is a guard clause with the pointer step at its tail (the game's `je 0x26247` targets
 * `add ebx,0xc`, the counter step sits after it): see GOTCHAS "a for tail reschedules". */
void anim_tick(void)
{
    short on, i;

    v7d7f4 = ents;
    for (i = 0; i < nents; i++) {
        if (v7d7f4->touched == -1) {
            v7d7f4++;
            continue;
        }
        v7d7f4->touched = 0;
        v7d7f4->frame++;
        if (v7d7f4->frame == attrs[v7d7f4->id].nframes)
            v7d7f4->frame = 0;
        v7d7f4++;
    }
    for (v7d800 = players, i = 1; i <= 8; v7d800++, i++) {
        on = 1;
        if (i == 1)
            on = 0;
        if (shoot_out || two_race && i == 2)
            on = 0;
        if (on) {
            if (v7d800->touched == 2) {
                if (v7d800->fall_frame <= 3 && shoot_out == 0 && two_race == 0)
                    v7d800->fall_frame++;
            } else if (v7d800->hit == 1) {
                v7d800->hit_view++;
                if (v7d800->hit_view > 7)
                    v7d800->hit_view = 0;
            }
        }
        if (v7d800->touched != 2)
            v7d800->touched = 0;
        v7d800->smoke_step++;
        if (v7d800->smoke_step > 3) {
            v7d800->smoke_step = 0;
            if (v7d800->smoke)
                v7d800->smoke++;
        }
    }
    karts[0].touched = 0;
    karts[1].touched = 0;
}

/* ---- 0x2632c, 891 bytes: the same projection for the active shots (callers frame_draw 0x134ff,
 * 0x13608; 0x289d7): size tab6e600[step], sprite spr + frame * fsize, record f1c = 0, f24 = f18 = -1.
 * MATCH 2026-12-23: the loop pointer is v7d874 itself and the three late skips step it themselves (0x26529, 0x2655e,
 * 0x265ae); t is the working variable, as in lights_project. Stand-ins, no code: the self-copies `{ T c_ = v; v = c_; }`
 * give t, r, c, d and k the weight they had in 1994. */

void shots_project(void)
{
    short sy, dy, k, sx, n, c, i;
    int d, side, m, t, r, a;

    for (v7d874 = shots, i = 0; i <= 0x3c; i++) {
        if (v7d874->on == 0) {
            v7d874++;
            continue;
        }
        v88b20 = v7d874->x;
        v88b22 = v7d874->y;
        if (v88b20 < v88c16 || v88b20 > v88c2a || v88b22 < v88c18 || v88b22 > v88c2c)
           goto next;
        if (in_sector() == 0)
           goto next;
        sx = v88b20 - view_x;
        { short v_ = v88b22; sy = v_; }
        dy = sy - view_y;
        t = (v7d5e4 * dy + v7d614 * sx) >> 16;
        d = t;
        side = (dy * v7d614 - sx * v7d5e4) >> 16;
        a = t * 0x93cd >> 16;
        if (dy < sy)
            a = -a;
        { short c_ = c; c = c_; }
        c = 0xa0;
        if ((short)a != 0)
            c = 0xa0 - side * 0xa0 / (short)a;
        if (c < 0 || c > 0x13f)
           goto next;
        t = isqrt(d * d + side * side);
        { int c_ = t; t = c_; }
        m = tb6b7f8[c];
        r = t;
        { int c_ = r; r = c_; }
        if (m) {
            { int c_ = t; t = c_; }
            t *= m;
            r = t >> 14;
            if (t - (r << 14) >= 0x1fa0)
                r++;
        }
        d = r;
        { int c_ = d; d = c_; }
        if (d < 0x50 || d > 0x462) {
            v7d874++;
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
            v7d874++;
            continue;
        }
        c -= spr_w >> 1;
        v7d878 = 0;
        if (c < 0) {
            { short v_ = -c; c = v_; }
            spr_w -= c;
            if (spr_w <= 0) {
                v7d874++;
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
                v7d874++;
                continue;
            }
        }
        if (spr_h - 1 + spr_y > 0xc7) {
            n = spr_h - 1 + spr_y - 0xc7;
            spr_h -= n;
            if (spr_h <= 0) {
                v7d874++;
                continue;
            }
            v7d878 = n * 4;
        }
        p7d86c += 0x28;
        CR->touched = 0;
        CR->kind = -1;
        CR->player = -1;
        { short c_ = k; k = c_; }
        CR->size = k;
        { short c_ = k; k = c_; }
        CR->x = c;
        CR->depth = d;
        CR->w = spr_w;
        CR->h = spr_h;
        CR->y = spr_y;
        CR->scaling = p7d838;
        CR->clip = v7d878;
        v88b78++;
        CR->pic = (int)(v7d874->spr + v7d874->fsize * v7d874->frame);
    next:
        v7d874++;
    }
}

/* ---- 0x266a8, 916 bytes: the start lights (callers frame_draw 0x134fa, 0x13603 while v88c38;
 * 0x289d2): during the countdown (v88c44 == 1) the frame v88c5e goes to 1 after 0x11 ticks of ticks2
 * since v7eba8 and to 2 after 0x22, which also starts the race (v88c44 = 2) with voice 10; then the
 * lights at (v88c4a, v88c4c) are projected like a shot (tab6e470 sizes, gn7eb40[v88c5e]) and
 * v88c38 stays set only while they are on screen. LIKELY: "lights" from the 3 frames and the timing.
 * MATCH 2026-12-23, no stand-ins. One working variable t from the first product to the distance (d and a are copies
 * of it), `side * side + d * d`, and `case 2: break;` for the game's `jb`/`ja` (any second case above 1 gives that; which
 * one stood there is SPECULATIVE). */

void lights_project(void)
{
    short sy, dy, k, sx, n, c, h, a;
    int d, side, m, t, r;            /* t: the value being worked on, all the way */

    if (v88c44)
        v88c38 = 0;
    switch (v88c44) {
    case 1:
        t = (m = v7eba8, ticks2 - m);
        if (t >= 0x22) {
            v88c44 = 2;
            v88c5e = 2;
            voice_play(10);
        } else if (t >= 0x11)
            v88c5e = 1;
        break;
    case 2:
        break;
    }
    v88b20 = v88c4a;
    v88b22 = v88c4c;
    if (v88b20 < v88c16 || v88b20 > v88c2a || v88b22 < v88c18 || v88b22 > v88c2c)
        return;
    if (in_sector() == 0)
        return;
    sx = v88b20 - view_x;
    sy = v88b22;
    dy = sy - view_y;
    t = (v7d614 * sx + v7d5e4 * dy) >> 16;
    d = t;
    a = t * 0x93cd >> 16;
    side = (dy * v7d614 - sx * v7d5e4) >> 16;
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
    v7d878 = 0;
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
        v7d878 = n * 4;
    }
    p7d86c += 0x28;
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
    CR->clip = v7d878;
    v88c38 = 1;
    v88b78++;
    CR->pic = (int)lights[v88c5e];
}

/* ---- 0x26a3c, 1158 bytes: the sprite record of the viewer's own kart at the bottom centre (caller
 * frame_draw 0x134fa..; between ents_project and lights_project): nothing while v88c42 == 4 or
 * v88ca8; a kind-2 viewer in a split/net game only steps its sprite f56; while f44 (engine trouble?)
 * the 8-frame f64 animation with voice 0xe until f56 changes (then voice 0xf, f5a = 2); else the
 * kart frame from f4e, and the v88c42 intro: 1 drives in (tb7b328 frames, v88c1a down by 6 to 0x72),
 * 2 waits 11 ticks, 3 drives out (tb7b2d8 frames, v88c1a up by 4 to 0xc7), 4 done. The kart bobs a
 * pixel every other frame while racing. The game keeps the global spr_y in CX throughout (so do we).
 * differs (near-miss, 233 vs 233 insns, 1 real block + fixup noise): the bottom-clip test - the game
 * puts spr_h - 1 in EDX and spr_y in EAX, ours the other way round; six forms of the sum tried.
 * Iter 22 adds one more: `spr_y + spr_h - 1` (the spelling the four other project functions use at
 * src/ww.c 11036, 11136, 11417, 11532) puts the sum in EAX from spr_h as before and costs a row,
 * 10 -> 11, so it is not the game's form here. Game 0x26df2-0x26dfc is `movsx edx,[spr_h]`,
 * `movsx eax,cx`, `dec edx`, `add eax,edx`: the sum starts from spr_y. GOTCHAS "Which pseudo gets
 * EAX is a coin flip" - the only 3 real rows of this 1160-byte function are that swap.
 * Iter 95 (vbatch, 6 spellings: noparen-cond, y-first-paren, both-y-first, body-y-first, w-temp,
 * reuse-k): `(spr_h - 1) + spr_y`, `spr_h - 1 + spr_y` and `spr_y + (spr_h - 1)` compile BYTE-IDENTICAL
 * (3 rows each), so the operand order and parentheses of this sum never reach the codegen - which
 * addend gets EAX is decided after parsing. A `w = spr_h - 1` local is 31 (it removes the game's
 * second `mov ax,[spr_h]` 0x26e06), reusing the switch local `k` 17, the y-first body 21.
 * Found: `k = v88c42; switch (k)` (else the n/v88c42 registers swap), `(m = v7e72c, ticks2 - m)` for
 * the inlined since2(), `sprptr = gnspr[f56]; f56++;`, and f56 > 3 (not <= 3) for the kind-2 step. */

void self_project(void)
{
    short x, n, k;
    int m;
    int skip;           /* the clip's byte offset goes through an int (iter 107 astperm: 3 -> 0) */

    if (v88c42 == 4 || v88ca8)
        return;
    if ((shoot_out || two_race || duck_shoot) && curkart->crashed && players[cur_player].fall_frame > 3) {
        players[cur_player].fall_frame++;
        return;
    }
    v7d878 = 0;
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
        if (curkart->surface != 3 && v88bd8 != curkart->surface) {
            players[cur_player].in_water = 0;
            curkart->in_water = 0;
            curkart->splash_frame = 0;
            curkart->splash = 2;
            voice_play(0xf);
        }
    } else {
        p7d838 = tab6e470[0];
        spr_y = tb6bd00[0x7c];
        if (v88c42) {
            n = v88c32 + 1;
            k = v88c42;
            switch (k) {
            case 1:
                curkart->pic = &tb7b328[v88c32];
                v88c32 = n;
                if (n == 8)
                    v88c32 = 0;
                v88c1a -= 6;
                if (v88c1a <= 0x72) {
                    v88c1a = 0x72;
                    v88c42 = 2;
                    curkart->pic = tb7b2d8;
                    v88c32 = 0;
                    v7e72c = ticks2;
                }
                break;
            case 2:
                curkart->pic = &tb7b2d8[v88c32];
                if ((m = v7e72c, ticks2 - m) >= 0xb)
                    v88c42 = 3;
                break;
            case 3:
                v88c32 = n;
                if (n == v88c4e)
                    v88c32 = 0;
                curkart->pic = &tb7b2d8[v88c32];
                v88c1a += 4;
                if (v88c1a > 0xc7) {
                    v88c1a = 0xc7;
                    v88c42 = 4;
                    v7e72c = ticks2;
                }
                break;
            }
        }
        sprptr = (char *)*curkart->pic;
    }
    if (curkart->crashed && v88c42 == 0) {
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
    if (curkart->speed > 0 && curkart->in_water == 0 && curkart->crashed == 0 && v88c44 == 2) {
        if (curkart->bob) {
            spr_y--;
            curkart->bob = 0;
        } else
            curkart->bob = 1;
    }
    x -= spr_w >> 1;
    if (curkart->in_water == 0) {
        if (v88c42) {
            spr_y = v88c1a;
            if ((spr_h - 1) + spr_y > 0xc7) {
                n = spr_h - 1 + spr_y - 0xc7;
                spr_h -= n;
                skip = n * 4;
                v7d878 = skip;
            }
        } else if (curkart->speed == 0 && curkart->surface == 5) {
            v7d878 = 0x10;
            spr_h -= 4;
            spr_y += 4;
        }
    }
    p7d86c += 0x28;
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
    v88b78++;
    CR->clip = v7d878;
}

