/* race_screen.c: the first frame of a race, and the "dope" animation */

/* ---- status bar */

void spr_grab(void);

/* 0x12f80: what stays on the screen during a race: names, panels, the small map */
void draw_status(void)
{
    char buf[80];

    if (demo_state != 0 && demo_state != DEMO_IDLE)
        return;
    if (map_mode) {
        spr_x = 0;
        spr_y = 60;
        spr_w = 78;
        spr_h = 50;
        sprptr = medal_pic;
        spr_draw();
        if (map_mode == 1) {
            {
                char *img = map_pic;

                sprptr = img;
            }
            spr_grab();
            map_mode = 2;
        }
    }
    if (split_screen) {
        spr_x = 4;
        spr_y = 1;
        strcpy(buf, driver_names[player_two]);
        print_at(spr_x, spr_y, buf, 0);
        strcpy(buf, driver_names[myplayer]);
        spr_x = 4;
        spr_y = 101;
        print_at(spr_x, spr_y, buf, 0);
    } else {
        if (!shoot_out) {
            spr_x = 4;
            spr_y = 50;
            if (view_on[0])
                strcpy(buf, driver_names[myplayer]);
            else
                strcpy(buf, driver_names[player_two]);
            MATCH_CUT(shoot_out);
            {
                char *b = buf;

                print_at(spr_x, spr_y, b, 0);
            }
            spr_x = 17;
            spr_y = 6;
            spr_w = 38;
            spr_h = 41;
            sprptr = weapon_panel;
            spr_draw();
            if (duck_shoot) {
                spr_x = 26;
                spr_y = 14;
                spr_w = 19;
                spr_h = 14;
                sprptr = duck_panel;
                spr_draw();
            }
        }
        if (!two_race && !duck_shoot) {
            if (!shoot_out) {
                spr_x = 68;
                spr_y = 6;
                spr_w = 65;
                spr_h = 19;
                sprptr = lives_panel;
                spr_draw();
            } else {
                spr_x = 4;
                spr_y = 11;
                if (netgame == HOST)
                    strcpy(buf, driver_names[myplayer]);
                else
                    strcpy(buf, driver_names[player_two]);
                print_at(spr_x, spr_y, buf, 0);
                spr_x = 74;
                print_at(spr_x, spr_y, "SCORE", 0);
                spr_x = 4;
                spr_y += 30;
                if (netgame == HOST)
                    strcpy(buf, driver_names[player_two]);
                else
                    strcpy(buf, driver_names[myplayer]);
                print_at(spr_x, spr_y, buf, 0);
                status_y = spr_y;
                spr_x = 74;
                print_at(spr_x, spr_y, "SCORE", 0);
            }
        }
        spr_x = 146;
        spr_y = 6;
        spr_w = 61;
        spr_h = 19;
        sprptr = ammo_panel;
        spr_draw();
    }
    if (demo_state == DEMO_IDLE)
        print_at(232, 6, "DEMO MODE ", 0);
    if (!shoot_out && !two_race && !duck_shoot && race_class == TIME_TRIAL)
        print_at(232, 6, "TIME TRIAL", 0);
}

/* ---- one frame */

void getpalette(void);
void page_copy(void);
void pcx_load(char *name, int n);
void fade_out(char *p);
void pcx_blit(void);
void view_box(void);
void floor_draw(void);
void players_frames(void);
void players_project(void);
void ents_project(void);
void self_project(void);
void lights_project(void);
void shots_project(void);
void sprites_draw(void);
void floor_draw_upper(void);
void overlay_draw(void);
void hud_draw(void);
void anim_tick(void);
void page_show(void);
void fade_in(unsigned char *target);

/* 0x133d8: the first frame of a race, on all pages, with fades */
void frame_draw(void)
{
    if (demo_state == DEMO_PLAY)
        pcx_load(demo_pics[demo_no].name, 1);
    for (drv = 0; drv <= 1; drv++) {
        karts[drv].wrong_way = 0;
        karts[drv].wrong_blink = 0;
        karts[drv].lap_note = 0;
    }
    if (!demo_state) {
        palptr = screen_pal;
        getpalette();
        fade_out(screen_pal);
    }
    pcx_skip = 0;
    page_draw = PAGE_TWO;
    pcx_src = back_pic;
    pcx_blit();
    page_draw = PAGE_TWO;
    if (demo_state != 0 && demo_state != DEMO_IDLE) {
        page_from = PAGE_TWO;
        page_to = PAGE_BACK;
        page_copy();
    }
    view_box();
    if (view_on[0])
        floor_draw();
    bump_now = 0;
    ncrecs = 0;
    currec = (char *)crecs;
    players_frames();
    players_project();
    ents_project();
    self_project();
    if (lights_shown)
        lights_project();
    shots_project();
    if (ncrecs)
        sprites_draw();
    if (shoot_out || two_race) {
        view2_in();
        view_box();
        if (view_on[1]) {
            if (split_screen)
                floor_draw_upper();
            else
                floor_draw();
        }
        bump_now = 0;
        ncrecs = 0;
        currec = (char *)crecs;
        players_frames();
        players_project();
        ents_project();
        self_project();
        if (lights_shown)
            lights_project();
        shots_project();
        if (ncrecs)
            sprites_draw();
        view2_out();
    }
    if (map_mode)
        map_mode = 1;
    draw_status();
    overlay_draw();
    hud_draw();
    anim_tick();
    weapons_draw();
    page_show();
    if (key_f10) {
        screenshot();
        while (key_f10)
            ;
    }
    if (!demo_state)
        fade_in((unsigned char *)next_pal);
    page_draw = PAGE_ONE;
    page_from = PAGE_TWO;
    page_to = PAGE_ONE;
    page_copy();
}

/* ---- the giggles / dope animations */

void ani_dope(void);

/* 0x136f8: loads the animations of the giggles */
void ani_giggles(void)
{
    datfind("GIGGLES.SP");
    readdat(anidata, 46816);
    if (soundon) {
        datfind("QUACK.VOC");
        readdat(sfx2data, 3642);
    }
    anidope = 0;
}

/* 0x1375c: starts the "dope" animation when it is time */
void ani_tick(void)
{
    if (anitimer >= 54) {
        anikick = 1;
        ani_dope();
        anitimer = 0;
    }
}

/* 0x13780: loads the "dope" animation, unless it is there, and starts it */
void ani_dope(void)
{
    if (!anidope) {
        datfind("DOPE.SP");
        readdat(anidata, 11895);
        if (soundon) {
            datfind("BELCH.VOC");
            readdat(sfx2data, 3481);
        }
    }
    aniphase = 0;
    aniframe = 0;
    ani_y = 199;
    ani_x = 120;
    burp_on = 0;
    anip1 = anidata;
    burp_x = 176;
    anip2 = anidata + 11520;
    anidope = 1;
    anistart = ticks2;
}

void drawsprite_clip(void);

/* 0x13858: draws a frame of it and makes a step: up, wait, burp, down */
void ani_draw(void)
{
    sprptr = anip1 + aniframe * (72 * 80);
    spr_x = ani_x;
    spr_h = 72;
    spr_y = ani_y;
    spr_w = 80;
    if (spr_y <= 199)
        drawsprite_clip();
    if (burp_on) {
        sprptr = anip2;
        spr_x = burp_x;
        spr_w = 25;
        spr_y = burp_y;
        spr_h = 15;
        if (burp_on == 1) {
            burp_on = 2;
            spr_x++;
        } else {
            burp_on = 1;
            spr_x--;
        }
        if (spr_y <= 199)
            drawsprite_clip();
        if (burp_y == 110) {
            burp_on = 0;
        } else {
            burp_y -= 2;
            if (burp_y < 110)
                burp_y = 110;
        }
    }
    switch (aniphase) {
    case 0:
        ani_y -= 8;
        if (ani_y <= 112) {
            ani_y = 112;
            aniphase = 1;
            anistart = ticks2;
        }
        break;
    case 1:
        if (since2(anistart) >= 16) {
            aniphase = 2;
            anistart = ticks2;
            aniframe = 1;
            burp_on = 1;
            burp_y = ani_y + 37;
            sfx_play2();
        }
        break;
    case 2:
        if (since2(anistart) >= 20) {
            aniphase = 3;
            aniframe = 0;
        }
        break;
    case 3:
        ani_y += 4;
        if (ani_y > 199)
            anikick = 0;
        break;
    }
}

