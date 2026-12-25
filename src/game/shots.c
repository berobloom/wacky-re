/* shots.c: shots, bumps and the player's special buttons */

/* 0x2d3fc: turns the kart after a bump */
void bump_turn(void)
{
    if (v88bf4 == 0)
        return;
    if (v88bfe == 5) {
        facing -= 0x12;
        if (facing < 0)
            facing += 0x780;
    } else {
        facing += 0x12;
        if (facing >= 0x780)
            facing -= 0x780;
    }
    move_heading = facing;
    track_around();
    VEC(dir_x, dir_y, 1);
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

/* 0x2d4fc: there are no shots */
void shots_clear(void)
{
    short i;

    curshot = shots;
    for (i = 0; i <= 1; i++) {
        karts[i].f12 = 0;
        karts[i].reversed = 0;
    }
    for (i = 0; i <= 0x3c; i++) {
        (curshot++)->on = 0;
    }
}

/* 0x2d548: starts a shot of the player */
void shot_fire(short kind, short player)
{
    short i;

    curshot = shots;
    for (i = 0; i <= 0x3c; i++, curshot++) {
        if (curshot->on == 0) {
            if (kind == 1)
                curshot->speed = 0x10;
            else
                curshot->speed = 0xa;
            if (kind == 6)
                curshot->speed = 0x10;
            curshot->fresh = 1;
            curshot->end = 0;
            curshot->on = 1;
            curshot->range = 0x3e8;
            curshot->kind = kind;
            curshot->owner = player;
            curshot->dir = shot_heading;
            curshot->x = at_x;
            curshot->y = at_y;
            shot_from = facing;
            shot_step(0);
            curshot->dist = 0;
            curshot->frame = 0;
            curshot->fsize = 0xea;
            curshot->spr = shot_pic;
            curshot->nframes = shot_frames;
            return;
        }
    }
}

/* 0x2d628: the sound of a giggle that a player asked for */
void gig_sound2(int i)
{
    int n;

    n = karts[i].gig;
    n--;
    karts[i].gig_sound = FX_PlayVOC(gigs[n], 0, sfxvol, sfxvol, sfxvol, 0x22, 0);
    if (karts[i].gig_sound > 0)
        karts[i].gig_playing = 1;
}

/* 0x2d67c: the sound of the giggle for a lap */
void car_finished(int i)
{
    int n;

    n = karts[i].banner_gig;
    n--;
    karts[i].banner_sound = FX_PlayVOC(gigs[n], 0, sfxvol, sfxvol, sfxvol, 0x22, 0);
    if (karts[i].banner_sound > 0)
        karts[i].banner_playing = 1;
}

/* 0x2d6d0: giggles, jumping, and no keys while the kart cannot react */
void kart_buttons(void)
{
    if (race_state != 2) {
        btn_fire = 0;
        btn_brake = 0;
        btn_hop = 0;
    }
    if (shoot_out || two_race) {
        if (gig_asked && curkart->gig_count >= 6) {
            gig_asked = 0;
            voice_play(0x1a);
        }
        if (gig_asked && curkart->gig == 0) {
            curkart->gig_there = 0;
            curkart->gig_frame = 0;
            curkart->gig_step = 0;
            curkart->gig_count++;
            curkart->gig = gig_asked;
            if (soundon) {
                if (curkart->gig_playing) {
                    FX_StopSound(curkart->gig_sound);
                    curkart->gig_playing = 0;
                }
                gig_sound2(cur_player);
            }
        }
    }
    if (curkart->spin || race_over || curkart->crashed || curkart->hop || players[cur_player].hit) {
        ctl_down = 0;
        ctl_left = 0;
        ctl_right = 0;
        btn_go = 0;
        btn_fire = 0;
        btn_brake = 0;
        btn_hop = 0;
    }
    if (demo_state)
        return;
    if (btn_brake && btn_fire && (curkart->powers & 1)) {
        if (curkart->boost == 0) {
            curkart->boost = 1;
            curkart->throttle = 0xa0;
            curkart->boost_frames = 0x10;
            curkart->speed = speeds[curkart->throttle];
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
            hit_what = 4;
            curkart->jump_top = 0x28;
        }
        btn_brake = 0;
        btn_go = 0;
    }
}

