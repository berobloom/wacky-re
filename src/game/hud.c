/* hud.c: what is shown during a race */

void spr_draw_key(void);
void music_start_c(int song, int loop);
#pragma aux music_start_c "music_start_"

#define PAD2(b) { if ((b)[1] == 0) { c = (b)[0]; (b)[2] = 0; (b)[0] = '0'; (b)[1] = c; } }

/* 0x29e0c: the lives or the scores; also GAME OVER */
void hud_draw(void)
{
    char buf[4];
    char c;

    spr_w = 10;
    spr_h = 9;
    if (two_race && split_screen == 0)
        return;
    if (demo_state != 0 && demo_state != DEMO_IDLE)
        return;
    if (duck_shoot)
        return;
    if (split_screen == 0) {
        if (shoot_out == 0) {
            spr_x = 118;
            spr_y = 11;
            sprptr = lives_pics[view_on[0] ? (int)karts[0].lives : (int)karts[1].lives];
            spr_draw_opaque();
        } else {
            ink = '.';
            if (netgame == HOST)
                itoa(karts[0].wins, buf, 10);
            else
                itoa(karts[1].wins, buf, 10);
            spr_x = 118;
            spr_y = 11;
            PAD2(buf)
            spr_w = 10;
            sprptr = small_digits[(unsigned char)buf[0]];
            spr_h = 9;
            spr_draw_key();
            spr_x += 10;
            sprptr = small_digits[(unsigned char)buf[1]];
            spr_draw_key();
            if (netgame == HOST)
                itoa(karts[1].wins, buf, 10);
            else
                itoa(karts[0].wins, buf, 10);
            spr_x = 118;
            spr_y = status_y;
            PAD2(buf)
            sprptr = small_digits[(unsigned char)buf[0]];
            spr_draw_key();
            spr_x += 10;
            sprptr = small_digits[(unsigned char)buf[1]];
            spr_draw_key();
        }
    } else if (two_race) {
        border = '.';
        ink = '.';
        spr_y = 101;
        spr_x = 221;
        spr_w = 38;
        spr_h = 8;
        box_draw();
        spr_x = 221;
        spr_y = 1;
        box_draw();
    } else {
        border = '.';
        ink = '.';
        spr_y = 101;
        spr_x = 221;
        spr_w = 38;
        spr_h = 8;
        box_draw();
        print_at(spr_x, spr_y, "SCORE", 0);
        spr_w = 38;
        spr_h = 8;
        spr_x = 221;
        spr_y = 1;
        box_draw();
        print_at(spr_x, spr_y, "SCORE", 0);
        itoa(karts[0].wins, buf, 10);
        PAD2(buf)
        spr_w = 10;
        spr_h = 9;
        spr_y = 100;
        spr_x = 263;
        sprptr = small_digits[(unsigned char)buf[0]];
        spr_draw_opaque();
        spr_x += 10;
        sprptr = small_digits[(unsigned char)buf[1]];
        spr_draw_opaque();
        spr_x -= 10;
        spr_y -= 100;
        itoa(karts[1].wins, buf, 10);
        PAD2(buf)
        sprptr = small_digits[(unsigned char)buf[0]];
        spr_draw_opaque();
        spr_x += 10;
        sprptr = small_digits[(unsigned char)buf[1]];
        spr_draw_opaque();
        spr_x -= 10;
        spr_y -= 100;
    }
    if (!shoot_out && !two_race && curkart->lives == 0) {
        shadow_text("GAME OVER", 0);
        if (musicon) {
            music_start_c(song_over, 0);
            while (MUSIC_SongPlaying())
                ;
            music_start_c(menusong, 1);
        } else {
            ticks = 0;
            ticks2 = 0;
            while (ticks < 500)
                ;
        }
    }
}

void showlines_def(int n, int wait, int t);
#pragma aux showlines_def "showlines_"

/* 0x2a268: a box with n lines of netstats; wait: until a key, else t ticks. 1: Esc */
void showlines_def(int n, int wait, int t)
{
    int i;
    int y;
    int x;
    short h;

#ifdef __WATCOMC__
    {
        int k_x = x;

        x = k_x;
    }
#endif

    page_draw_kept = page_draw;
    page_from_kept = page_from;
    page_to_kept = page_to;
    page_to = PAGE_KEEP;
    page_from = page_draw = page_shown;
    page_copy();
    h = strlen(netstats[1]) * 8 + 8;
    spr_h = n * 9 + 8;
    spr_x = (320 - h) / 2;
    spr_y = (200 - spr_h) / 2;
    ink = 44;
    border = 38;
    spr_w = h;
    box_draw();
    y = spr_y + 4;
    x = spr_x + 4;
    i = 1;
    for (; i <= n; i++, y += 9)
        print_at((short)x, (short)y, netstats[i], 0);
    if (wait) {
        wait_release(0);
        escaped = wait_input(1);
        wait_release(0);
    } else {
        ticks = 0;
        while (ticks <= t)
            ;
    }
    page_from = PAGE_KEEP;
    page_to = page_draw = page_shown;
    page_copy();
    page_from = page_from_kept;
    page_to = page_to_kept;
    page_draw = page_draw_kept;
}

/* 0x2a414: a box with a text; y 0: in the middle */
void msgbox(char *s, int y)
{
    short h;
    int row;

    h = strlen(s) * 8 + 8;
    spr_x = (320 - h) / 2;
    spr_h = 16;
    spr_w = h;
    if ((short)y == 0) {
        row = 92;
        spr_y = row;
    } else
        spr_y = y;
    ink = 44;
    border = 38;
    box_draw();
    print_at((short)(spr_x + 4), (short)(spr_y + 4), s, 0);
}

void pixel_plot(void);

/* 0x2a4ac: the small map, with a dot for each driver */
void minimap(void)
{
    int me, i;

    if (map_mode == 0)
        return;
    spr_x = 0;
    spr_y = 60;
    spr_w = 78;
    spr_h = 50;
    sprptr = map_pic;
    spr_draw_opaque();
    me = 0;
    if (netgame && netgame != HOST)
        me = 1;
    for (i = 0; i <= nplayers; i++) {
        if (i == me)
            ink = 255;
        else
            ink = 90;
        if (netgame && nplayers > 1) {
            if (me == 0 && i == 1)
                ink = 84;
            if (me == 1 && i == 0)
                ink = 84;
        }
        spr_x = players[i].x - 1024;
        spr_y = players[i].y - 1024;
        if (spr_x < 0)
            spr_x = 0;
        else if (spr_x > 2047)
            spr_x = 2047;
        if (spr_y < 0)
            spr_y = 0;
        else if (spr_y > 2047)
            spr_y = 2047;
        spr_x = (unsigned char)map_dot_x[spr_x];
        spr_y = (unsigned char)map_dot_y[spr_y] + 60;
        pixel_plot();
    }
}

/* 0x2a618: a time in tenths of a second as "MM:SS:T" */
void time_str(int t, char *out)
{
    char buf[6];
    int sec, tenths, min;

    if (t > 36000) {
        t = 0;
        MATCH_CUT(t);
        racetime = 0;
    }
    tenths = t % 10;
    sec = t / 10;
    min = sec / 60;
    sec %= 60;
    strcpy(out, "00:00:0");
    itoa(min, buf, 10);
    if (buf[1] == 0) {
        buf[1] = buf[0];
        buf[0] = '0';
    }
    out[0] = buf[0];
    out[1] = buf[1];
    itoa(sec, buf, 10);
    if (buf[1] == 0) {
        buf[1] = buf[0];
        buf[0] = '0';
    }
    out[3] = buf[0];
    out[4] = buf[1];
    itoa(tenths, buf, 10);
    out[6] = buf[0];
}

/* 0x2a6f8: draws such a time */
void time_draw(short x, short y, char *s)
{
    int i;

    spr_w = 7;
    spr_h = 9;
    spr_y = y;
    for (i = 0; i < 7; i++) {
        spr_x = x;
        sprptr = time_digits[(unsigned char)s[i]];
        spr_draw();
        x += 7;
    }
}

int FX_SoundActive(int handle);

/* 0x2a740: the giggles that jump up when a lap is done */
void lap_banner(void)
{
    int i, n, f, k;

    if (demo_state)
        return;
    for (i = 0; i <= 1; i++) {
        n = karts[i].banner;
        if (n == 0)
            continue;
        if (soundon && karts[i].banner_playing && !FX_SoundActive(karts[i].banner_sound))
            car_finished(i);
        n--;
        f = karts[i].banner_frame;
        if (karts[i].banner_there)
        {
            n = f + 3 - (f + f);
            sprptr = puff_pics[n];
        }
        else
            sprptr = giggle_pics[n] + f * 1672;
        if (split_screen) {
            n = 1;
            if (i == 0)
                spr_y = 120;
            else
                spr_y = 120 - (short)p2offset;
        } else {
            spr_y = 120;
            if (view_on[i])
                n = 1;
            else
                n = 0;
        }
        if (n) {
            spr_w = 38;
            k = karts[i].banner_step;
            if (karts[i].banner_there) {
                spr_h = 28;
                spr_y += 8;
            } else
                spr_h = 44;
            spr_x = 250 + banner_path[k].x;
            spr_y += banner_path[k].y;
            spr_draw();
        }
        if (karts[i].banner_there != 1 && ++karts[i].banner_step > banner_steps) {
            karts[i].banner_step = 0;
            karts[i].banner_there = 1;
            karts[i].banner_frame = 0;
        }
        if (++f > 3) {
            f = 0;
            if (karts[i].banner_there) {
                if (soundon && karts[i].banner_playing) {
                    FX_StopSound(karts[i].banner_sound);
                    karts[i].banner_playing = f;
                }
                karts[i].banner = 0;
                karts[i].banner_gig = 0;
            }
        }
        karts[i].banner_frame = f;
    }
}

void gig_sound2(int i);
void FX_SetPitch(int handle, int pitchoffset);

/* 0x2a92c: the clock, the speed, the place, the weapon's count and messages */
void overlay_draw(void)
{
    int n;
    char buf[0xc];
    int t;
    char str[20];
    int down;
    int s;
    int i;
    int one;
    int lim;
    int up;
    int k;
    int f;
    int v;

    minimap();
    one = 1;
    if (shoot_out || (demo_state != 0 && demo_state != DEMO_IDLE) || duck_shoot)
        one = 0;
    if (one) {
        if (race_state != RACE_ON)
            racetime = 0;
        t = racetime;
        if (race_over)
            t = total_time;
        time_str(t, str);
        if (optclock || race_class == TIME_TRIAL) {
            time_draw(264, 112, str);
            if (split_screen)
                time_draw(264, 12, str);
        }
    }
    if (duck_shoot) {
        t = racetime;
        t = duck_time - t;
        if (t <= 0) {
            time_up = 1;
            t = 0;
        }
        time_str(t, str);
        time_draw(264, 112, str);
        spr_w = 10;
        spr_h = 9;
        itoa(duck_score, buf, 10);
        if (buf[1] == 0) {
                buf[1] = buf[0];
                buf[2] = 0;
                buf[0] = '0';
        }
        spr_y = 32;
        spr_x = 26;
        sprptr = small_digits[(unsigned char)buf[0]];
        spr_draw_opaque();
        spr_x += 10;
        sprptr = small_digits[(unsigned char)buf[1]];
        spr_draw_opaque();
        spr_x -= 10;
    }
    if (msg_shown)
        print_at(msg_x, 100, msg_text, 1);
    if (shoot_out || two_race) {
        spr_x = 141;
        for (i = 0; i <= 1; i++) {
            n = karts[i].gig;
            if (n == 0)
                continue;
            if (soundon && karts[i].gig_playing && !FX_SoundActive(karts[i].gig_sound))
                gig_sound2(i);
            --n;
            f = karts[i].gig_frame;
            if (karts[i].gig_there)
            {
                int twice = f + f, ix;
                ix = f + 3;
                MATCH_KEEP(int, ix);
                sprptr = puff_pics[ix - twice];
            }
            else
                sprptr = giggle_pics[n] + f * 1672;
            if (split_screen) {
                n = 1;
                if (0 == i)
                    spr_y = 120 - p2offset;
                else
                    spr_y = 120;
            } else {
                spr_y = 120;
                if (!view_on[i])
                    n = 1;
                else
                    n = 0;
            }
            if (n) {
                spr_w = 38;
                k = karts[i].gig_step;
                if (karts[i].gig_there) {
                    spr_h = 28;
                    spr_y += 8;
                } else
                    spr_h = 44;
                spr_x = 141 + banner_path[k].x;
                spr_y += banner_path[k].y;
                spr_draw();
            }
            if (karts[i].gig_there != 1 && ++karts[i].gig_step > banner_steps) {
                karts[i].gig_step = 0;
                karts[i].gig_there = 1;
                karts[i].gig_frame = 0;
            }
            if (++f > 3) {
                f = 0;
                if (karts[i].gig_there) {
                    if (soundon && karts[i].gig_playing) {
                        FX_StopSound(karts[i].gig_sound);
                        karts[i].gig_playing = f;
                    }
                    karts[i].gig = 0;
                }
            }
            karts[i].gig_frame = f;
        }
    }
    spr_y = 181;
    if (shoot_out || two_race)
        lim = 1;
    else
        lim = 0;
    for (i = 0; i <= lim; i++) {
        if (race_state == RACE_ON) {
            up = 2;
            down = 4;
        } else {
            up = 4;
            down = 10;
        }
        if (soundon)
            FX_SetPitch(karts[i].engine_sound, karts[i].speed * 20 - 1800);
        if (view_on[i] && !duck_shoot && !shoot_out && !demo_state && optspeed) {
            v = karts[i].rev_speed;
            if (v > 99)
                v = 99;
            if (race_state != RACE_ON)
                v = 0;
            itoa(v, buf, 10);
            if (i == 1)
                spr_y -= p2offset;
            if (buf[1] == 0) {
                buf[1] = buf[0];
                buf[2] = 0;
                buf[0] = '0';
            }
            spr_x = 0;
            spr_w = 42;
            sprptr = speed_panel;
            spr_h = 19;
            spr_draw_opaque();
            spr_w = 10;
            spr_h = 15;
            spr_x += 3;
            sprptr = speed_digits[(unsigned char)buf[0]];
            spr_y += 2;
            spr_draw_opaque();
            sprptr = speed_digits[(unsigned char)buf[1]];
            spr_x += 12;
            spr_draw_opaque();
            spr_y -= 2;
        }
        s = karts[i].speed + karts[i].speed;
        if (karts[i].rev_speed < s) {
            karts[i].rev_speed += up;
            if (karts[i].rev_speed > s)
                karts[i].rev_speed = s;
        } else if (karts[i].rev_speed > s) {
            karts[i].rev_speed -= down;
            if (karts[i].rev_speed < s)
                karts[i].rev_speed = s;
        }
    }
    MATCH_KEEP(int, one);
    MATCH_KEEP(int, one);
    if (one) {
        spr_w = 22;
        spr_h = 29;
        spr_x = 25;
        if (split_screen)
            spr_y = 111;
        else
            spr_y = 12;
        for (i = 0; i <= 1; i++) {
            if (view_on[i]) {
                sprptr = place_pics[karts[i].place];
                if (i == 1)
                    spr_y -= p2offset;
                if (split_screen) {
                    spr_x = 4;
                    spr_draw();
                } else
                    spr_draw_opaque();
            }
        }
    }
    if (split_screen) {
        spr_x = 154;
        spr_y = 100;
    } else {
        spr_x = 181;
        spr_y = 11;
    }
    spr_w = 10;
    spr_h = 9;
    for (i = 0; i <= 1; i++) {
        if (view_on[i]) {
            itoa(karts[i].ammo, buf, 10);
            if (buf[1] == 0) {
                buf[1] = buf[0];
                buf[2] = 0;
                buf[0] = '0';
            }
            if (demo_state == 0 || demo_state == DEMO_IDLE) {
                if (i == 1)
                    spr_y -= p2offset;
                sprptr = small_digits[(unsigned char)buf[0]];
                spr_draw_opaque();
                spr_x += 10;
                sprptr = small_digits[(unsigned char)buf[1]];
                spr_draw_opaque();
                spr_x -= 10;
            }
        }
    }
    if (shoot_out || duck_shoot)
        return;
    spr_w = 80;
    spr_h = 17;
    spr_x = 120;
    spr_y = 182;
    for (i = 0; i <= 1; i++) {
        if (karts[i].wrong_way) {
            if (karts[i].wrong_blink) {
                sprptr = wrong_way2;
                karts[i].wrong_blink = 0;
            } else {
                sprptr = wrong_way1;
                karts[i].wrong_blink = 1;
            }
            if (view_on[i]) {
                if (i == 1)
                    spr_y -= p2offset;
                if (demo_state == 0)
                    spr_draw();
            }
        }
    }
    if (demo_state == DEMO_PLAY || demo_state == DEMO_IDLE) {
        spr_y = 155;
        spr_x = 4;
        spr_w = 92;
        sprptr = ofont2;
        spr_h = 41;
        spr_draw();
        return;
    }
    lap_banner();
    spr_y = 164;
    for (t = 0; t <= 1; t++) {
        if (karts[t].lap_note == 0)
            continue;
        if (karts[t].lap >= nlaps) {
            if (race_over)
                strcpy(str, "FINISHED!");
            else
                strcpy(str, "LAST LAP!");
        } else {
            strcpy(str, "LAP ");
            itoa(karts[t].lap, buf, 10);
            strcat(str, buf);
        }
        if (view_on[t]) {
            spr_x = 4;
            if (1 == t)
                spr_y -= p2offset;
            if (karts[t].banner == 0)
                print_at(spr_x, spr_y, str, 0);
        }
    }
}

