/* ---- 0x2d3fc, 255 bytes: a pending turn bump (v88bf4; callers 0x2f7a5, 0x2fa2c in 0x2f794):
 * curpos turns by 0x12 (left with v88bfe 5, else right) in 0..0x780, the move vector is
 * applied, and on v88bfc 2 / 1 with v88bf6 curkart->f42 rises / falls by 0x28 within 0..0xbe. */
void bump_turn(void)
{
    if (v88bf4 == 0)
        return;
    if (v88bfe == 5) {
        curpos -= 0x12;
        if (curpos < 0)
            curpos += 0x780;
    } else {
        curpos += 0x12;
        if (curpos >= 0x780)
            curpos -= 0x780;
    }
    v7d678 = curpos;
    track_around();
    VEC(v7d614, v7d5e4, 1);
    view_x += vec_kx;
    view_y += vec_ky;
    if (v88bfc == 2 && v88bf6) {
        curkart->f42 += 0x28;
        if (curkart->f42 > 0xbe)
            curkart->f42 = 0xbe;
    } else if (v88bfc == 1 && v88bf6) {
        curkart->f42 -= 0x28;
        if (curkart->f42 < 0)
            curkart->f42 = 0;
    }
    v88bf4 = 0;
}

/* ---- 0x2d4fc, 73 bytes: clears cars[0..1].f02/f04 and every shot's live flag f04 (caller
 * 0x300fb); v7d874 is left past the table.
 * MATCH (iter 94): the shot pointer is the global v7d874 walked in place - there is no local for it,
 * and the game's EBX is the compiler's cached global (`mov ebx,0x7f2b0` 0x2d4fe, one store
 * `mov [v7d874],ebx` 0x2d53c); a local `p` gives EBX to the counter instead. */
void shots_clear(void)
{
    short i;

    v7d874 = shots;
    for (i = 0; i <= 1; i++) {
        cars[i].f02 = 0;
        cars[i].f04 = 0;
    }
    for (i = 0; i <= 0x3c; i++) {
        (v7d874++)->f04 = 0;
    }
}

/* ---- 0x2d548, 223 bytes: launches a shot of kind for player (callers in 0x24364): the
 * first free slot (f04 0) gets speed 0x10 for kinds 1 and 6 (else 0xa), range 0x3e8, the
 * direction v7eb9c and position (v88b68, v88b6a); shot_step(0) moves it off the kart, then
 * the animation (v7eb04, v88bc0 frames of 0xea). v7d874 ends on the shot (or past the table).
 * MATCH (iter 37): the loop walks the global v7d874 itself (the game caches it in EDX, stores it
 * before shot_step, reloads it after - GOTCHAS cached-global lever), and v7d5d0 = curpos sits
 * after the y store (found by tools/wc/permute.py, round 1). */
void shot_fire(short kind, short player)
{
    short i;

    v7d874 = shots;
    for (i = 0; i <= 0x3c; i++, v7d874++) {
        if (v7d874->f04 == 0) {
            if (kind == 1)
                v7d874->speed = 0x10;
            else
                v7d874->speed = 0xa;
            if (kind == 6)
                v7d874->speed = 0x10;
            v7d874->f08 = 1;
            v7d874->f06 = 0;
            v7d874->f04 = 1;
            v7d874->range = 0x3e8;
            v7d874->kind = kind;
            v7d874->owner = player;
            v7d874->dir = v7eb9c;
            v7d874->x = v88b68;
            v7d874->y = v88b6a;
            v7d5d0 = curpos;
            shot_step(0);
            v7d874->dist = 0;
            v7d874->frame = 0;
            v7d874->fsize = 0xea;
            v7d874->spr = v7eb04;
            v7d874->nframes = v88bc0;
            return;
        }
    }
}

/* ---- 0x2d628 / 0x2d67c, 81 bytes each: the GIG sound of a car's banner (gigs[n - 1] at sfxvol, n-- kept apart,
 * priority 0x22): gig_sound2 for the second banner fb0 (handle fc8, playing flag fcc; overlay_draw),
 * car_finished for the lap banner fdc (handle fec, flag ff0; car_laps, lap_banner). */
void gig_sound2(int i)
{
    int n;

    n = cars[i].fb0;
    n--;
    cars[i].fc8 = FX_PlayVOC(gigs[n], 0, sfxvol, sfxvol, sfxvol, 0x22, 0);
    if (cars[i].fc8 > 0)
        cars[i].fcc = 1;
}

void car_finished(int i)
{
    int n;

    n = cars[i].fdc;
    n--;
    cars[i].fec = FX_PlayVOC(gigs[n], 0, sfxvol, sfxvol, sfxvol, 0x22, 0);
    if (cars[i].fec > 0)
        cars[i].ff0 = 1;
}

/* ---- 0x2d6d0, 634 bytes: the human kart's special buttons (callers in 0x30aae). Outside race
 * state 2 only fire stays; in two-player / split screen a pending v88ce0 starts the second
 * banner (fbc counts them, voice 0x1a from the sixth) with its GIG sound. Keys and buttons are
 * dropped while the kart is busy (f20, f7e, f06, v88c3c) or players[].f58 runs. Outside v7d998
 * modes, buttons 2 + 1 with ability bit 1 start a boost (fb4, f42 0xa0, speed tbl7e730), and
 * 2 + 0 with bit 2 a jump (f0a; ends a f44 state). */
extern unsigned char v88ce0;

void kart_buttons(void)
{
    if (v88c44 != 2) {
        joy88b42 = 0;
        joy88b44 = 0;
        joy88b46 = 0;
    }
    if (twoplayer || splitscreen) {
        if (v88ce0 && curkart->fbc >= 6) {
            v88ce0 = 0;
            voice_play(0x1a);
        }
        if (v88ce0 && curkart->fc0 == 0) {
            curkart->fc4 = 0;
            curkart->fc8 = 0;
            curkart->fcc = 0;
            curkart->fbc++;
            curkart->fc0 = v88ce0;
            if (soundon) {
                if (curkart->fdc) {
                    FX_StopSound(curkart->fd8);
                    curkart->fdc = 0;
                }
                gig_sound2(v88b7e);
            }
        }
    }
    if (curkart->f20 || v88c3c || curkart->f7e || curkart->f06 || players[v88b7e].f58) {
        key88cd3 = 0;
        key88cd5 = 0;
        key88cdd = 0;
        joy88b40 = 0;
        joy88b42 = 0;
        joy88b44 = 0;
        joy88b46 = 0;
    }
    if (v7d998)
        return;
    if (joy88b44 && joy88b42 && (curkart->fe0 & 1)) {
        if (curkart->fb4 == 0) {
            curkart->fb4 = 1;
            curkart->f42 = 0xa0;
            curkart->fb6 = 0x10;
            curkart->f26 = tbl7e730[curkart->f42];
            voice_play(0xc);
        }
        joy88b44 = 0;
        joy88b46 = 0;
        return;
    }
    if (joy88b44 && joy88b40 && (curkart->fe0 & 2)) {
        if (curkart->f0a == 0) {
            if (curkart->f44) {
                curkart->f44 = 0;
                players[v88b7e].f5c = 0;
                curkart->f5a = 0;
            }
            curkart->f0a = 1;
            voice_play(0xc);
            curkart->f0c = 8;
            curkart->f10 = 8;
            v88bae = 4;
            curkart->f0e = 0x28;
        }
        joy88b44 = 0;
        joy88b40 = 0;
    }
}

