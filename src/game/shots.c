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
        curkart->throttle += 0x28;
        if (curkart->throttle > 0xbe)
            curkart->throttle = 0xbe;
    } else if (v88bfc == 1 && v88bf6) {
        curkart->throttle -= 0x28;
        if (curkart->throttle < 0)
            curkart->throttle = 0;
    }
    v88bf4 = 0;
}

/* ---- 0x2d4fc, 73 bytes: clears karts[0..1].f12/f04 and every shot's live flag f04 (caller
 * 0x300fb); v7d874 is left past the table.
 * MATCH (iter 94): the shot pointer is the global v7d874 walked in place - there is no local for it,
 * and the game's EBX is the compiler's cached global (`mov ebx,0x7f2b0` 0x2d4fe, one store
 * `mov [v7d874],ebx` 0x2d53c); a local `p` gives EBX to the counter instead. */
void shots_clear(void)
{
    short i;

    v7d874 = shots;
    for (i = 0; i <= 1; i++) {
        karts[i].f12 = 0;
        karts[i].reversed = 0;
    }
    for (i = 0; i <= 0x3c; i++) {
        (v7d874++)->on = 0;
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
        if (v7d874->on == 0) {
            if (kind == 1)
                v7d874->speed = 0x10;
            else
                v7d874->speed = 0xa;
            if (kind == 6)
                v7d874->speed = 0x10;
            v7d874->fresh = 1;
            v7d874->end = 0;
            v7d874->on = 1;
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

    n = karts[i].gig;
    n--;
    karts[i].gig_sound = FX_PlayVOC(gigs[n], 0, sfxvol, sfxvol, sfxvol, 0x22, 0);
    if (karts[i].gig_sound > 0)
        karts[i].gig_playing = 1;
}

void car_finished(int i)
{
    int n;

    n = karts[i].banner_gig;
    n--;
    karts[i].banner_sound = FX_PlayVOC(gigs[n], 0, sfxvol, sfxvol, sfxvol, 0x22, 0);
    if (karts[i].banner_sound > 0)
        karts[i].banner_playing = 1;
}

/* ---- 0x2d6d0, 634 bytes: the human kart's special buttons (callers in 0x30aae). Outside race
 * state 2 only fire stays; in two-player / split screen a pending v88ce0 starts the second
 * banner (fbc counts them, voice 0x1a from the sixth) with its GIG sound. Keys and buttons are
 * dropped while the kart is busy (f20, f7e, f06, v88c3c) or players[].f58 runs. Outside v7d998
 * modes, buttons 2 + 1 with ability bit 1 start a boost (fb4, f42 0xa0, speed tbl7e730), and
 * 2 + 0 with bit 2 a jump (f0a; ends a f44 state). */

void kart_buttons(void)
{
    if (v88c44 != 2) {
        btn_fire = 0;
        btn_brake = 0;
        btn_hop = 0;
    }
    if (shoot_out || two_race) {
        if (v88ce0 && curkart->gig_count >= 6) {
            v88ce0 = 0;
            voice_play(0x1a);
        }
        if (v88ce0 && curkart->gig == 0) {
            curkart->gig_there = 0;
            curkart->gig_frame = 0;
            curkart->gig_step = 0;
            curkart->gig_count++;
            curkart->gig = v88ce0;
            if (soundon) {
                if (curkart->gig_playing) {
                    FX_StopSound(curkart->gig_sound);
                    curkart->gig_playing = 0;
                }
                gig_sound2(cur_player);
            }
        }
    }
    if (curkart->spin || v88c3c || curkart->crashed || curkart->hop || players[cur_player].hit) {
        ctl_down = 0;
        ctl_left = 0;
        ctl_right = 0;
        btn_go = 0;
        btn_fire = 0;
        btn_brake = 0;
        btn_hop = 0;
    }
    if (v7d998)
        return;
    if (btn_brake && btn_fire && (curkart->powers & 1)) {
        if (curkart->boost == 0) {
            curkart->boost = 1;
            curkart->throttle = 0xa0;
            curkart->boost_frames = 0x10;
            curkart->speed = tbl7e730[curkart->throttle];
            voice_play(0xc);
        }
        btn_brake = 0;
        btn_hop = 0;
        return;
    }
    if (btn_brake && btn_go && (curkart->powers & 2)) {
        if (curkart->jump == 0) {
            if (curkart->in_water) {
                curkart->in_water = 0;
                players[cur_player].in_water = 0;
                curkart->splash = 0;
            }
            curkart->jump = 1;
            voice_play(0xc);
            curkart->jump_frames = 8;
            curkart->height = 8;
            v88bae = 4;
            curkart->jump_top = 0x28;
        }
        btn_brake = 0;
        btn_go = 0;
    }
}

