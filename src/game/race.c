/* race.c: a race */

/* 0x2f408: the point ahead of the player, also as the place of player one. Nobody calls it */
void view_at_curpos(void)
{
    int x;

    vecp = (int *)(vectors + facing * 8);
    vec_k = 124;
    vec_x = *vecp++;
    vec_y = *vecp--;
    vec_scale();
    x = view_x;
    probe_x = vec_kx + x;
    probe_y = view_y + vec_ky;
    player1_x = probe_x;
    player1_y = probe_y;
}

/* 0x2f4a8: the keys of both players, over a link */
void net_input(void)
{
    unsigned char b5, b3, b2, b4;

    player_keys = keys_one;
    ctl_setup(0);
    buttons_poll();
    esc_now = last_scan_u == KEY_ESC;
    scan_now = last_scan_u;
    if (scan_now >= 0x3b && scan_now <= 0x40)
        gig_asked = scan_now - 0x3a;
    else
        gig_asked = 0;
    if (left_key_down)
        ctl_left = 1;
    if (right_key_down)
        ctl_right = 1;
    if (ctl_device && joy_updown) {
        if (ctl_down && !btn_brake)
            btn_brake = 1;
        if (ctl_up && !btn_hop)
            btn_hop = 1;
    }
    netkeys_pack();
    chat_out = gig_asked;
    net_error = net_key(keys_out, chat_out, 1);
    net_calls++;
    if (net_calls > 1) {
        net_calls = 2;
        noise_timeout = 680;
        byte_timeout = 22;
    }
    if (net_error) {
        screen_keep();
        msgbox("EXCESSIVE ERRORS ABORTING!!!", 0);
        ticks = 0;
        ticks2 = 0;
        while (ticks <= 300)
            ;
        screen_back();
        return;
    }
    b5 = 0x20 & keys_in;
    b4 = 0x10 & keys_in;
    b3 = keys_in & 8;
    b2 = keys_in & 4;
    if (netgame == HOST) {
        ctl_left2 = keys_in & 1;
        ctl_right2 = keys_in & 2;
        btn_go2 = b2;
        btn_fire2 = b3;
        btn_brake2 = b4;
        btn_hop2 = b5;
        gig_asked2 = chat_in;
    } else {
        ctl_left2 = ctl_left;
        ctl_right2 = ctl_right;
        btn_go2 = btn_go;
        btn_fire2 = btn_fire;
        btn_brake2 = btn_brake;
        btn_hop2 = btn_hop;
        gig_asked2 = gig_asked;
        ctl_left = keys_in_v & 1;
        ctl_right = keys_in_v & 2;
        btn_go = b2;
        btn_fire = b3;
        btn_brake = b4;
        btn_hop = b5;
        gig_asked = chat_in;
    }
    if (!esc_now)
        esc_now = keys_in & 0x40;
}

/* 0x2f720: draws what is in view of player one */
void view_sprites(void)
{
    view_done = 1;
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
}

void band_mirror(void);

/* 0x2f794: the second half of a frame: colours, the fallen kart, and the view of player two */
void race_frame2(void)
{
    int u;

    rest_done = 1;
    cycles_step();
    bump_turn();
    if (swipe_state) {
        if (swipe_state == -1)
            swipe_state = 1;
        switch (swipe_state) {
        case 1:
            swipe_y[0] -= 30;
            if (swipe_y[0] < 114)
                swipe_y[0] = 114;
            swipe_y[1] -= 20;
            if (swipe_y[1] < 128)
                swipe_y[1] = 128;
            swipe_y[2] -= 10;
            if (swipe_y[2] < 142)
                swipe_y[2] = 142;
            if (swipe_y[0] == 114 && swipe_y[1] == 128 && swipe_y[2] == 142)
                swipe_state = 2;
            break;
        case 2:
            swipe_y[2] += 30;
            if (swipe_y[2] > 177)
                swipe_y[2] = 177;
            swipe_y[1] += 20;
            if (swipe_y[1] > 199)
                swipe_y[1] = 199;
            swipe_y[0] += 10;
            if (swipe_y[0] > 199)
                swipe_y[0] = 199;
            if (swipe_y[2] == 177)
                swipe_done = 1;
            if (swipe_y[2] == 177 && swipe_y[1] == 199 && swipe_y[0] == 199)
                swipe_state = 3;
            break;
        case 3:
            swipe_state = 0;
            break;
        }
    }
    players[0].pos = facing;
    if (shoot_out || two_race) {
        view2_in();
        view_box();
        if (view_on_two) {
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
        bump_turn();
        view2_x = view_x;
        view2_y = view_y;
        players[1].pos = facing;
        heading2 = facing;
        view2_out();
        if (!netgame) {
            player_keys = keys_two;
            ctl_setup(1);
            down2_kept = (unsigned char)ctl_down;
            up2_kept = (unsigned char)ctl_up;
            ctl_left2 = ctl_left;
            ctl_right2 = ctl_right;
            if (ctl_keys[1][K_LEFT].down)
                ctl_left2 = 1;
            if (ctl_keys[1][K_RIGHT].down)
                ctl_right2 = 1;
            scan_now = last_scan;
            if (scan_now >= 2 && scan_now <= 7)
                gig_asked2 = scan_now - 1;
            else
                gig_asked2 = 0;
            if (((short *)cfg_setup)[2]) {
                btn_go2 = ctl_keys[1][K_GO].down;
                btn_fire2 = ctl_keys[1][K_FIRE].down;
            }
            btn_brake2 = ctl_keys[1][K_BRAKE].down;
            btn_hop2 = ctl_keys[1][K_HOP].down;
        }
    }
    overlay_draw();
    anim_tick();
    if (duck_shoot)
        duck_check();
    if (shoot_out || two_race) {
        spr_y = 8800;
        for (drv = 0; drv <= 1; drv++) {
            if (drv == 1)
                spr_y -= p2offset * 80;
            if (karts[drv].reversed) {
                if (view_on[drv] && split_screen)
                    band_mirror();
                u = *(int *)((char *)&karts[drv] + 138);
                if (ticks2 - u >= 300)
                    karts[drv].reversed = 0;
            }
        }
    }
    weapons_draw();
    if (anikick)
        ani_draw();
    if (fall_state > 1) {
        if (!first_frame) {
            first_frame = 1;
            voice_play(V_GLASS);
        }
        crack_draw();
    }
    if (!netgame && !demo_state && last_scan == 0xc5) {
        page_draw_kept = page_draw;
        page_from_kept = page_from;
        page_to_kept = page_to;
        page_to = PAGE_KEEP;
        page_draw = page_shown;
        page_from = page_shown;
        page_copy();
        if (musicon)
            music_pause();
        voices_reset();
        msgbox("PAUSED", 0);
        if (last_scan == 0xc5)
            while (last_scan == 0xc5)
                ;
        last_scan = 0;
        if (last_scan == 0)
            while (last_scan == 0)
                ;
        page_from = PAGE_KEEP;
        page_draw = page_shown;
        page_to = page_shown;
        page_copy();
        page_from = page_from_kept;
        page_to = page_to_kept;
        page_draw = page_draw_kept;
        if (musicon)
            music_resume();
        engine_start();
    }
}

#pragma pack(1)
#pragma pack()
void horizon_upload(void);
void hud_draw_alias(void);
void track_setup_x(void);
#pragma aux track_setup_x "track_setup_"
void track_here_x(void);
#pragma aux track_here_x "track_here_"
void netkeys_in_x(void);
#pragma aux netkeys_in_x "netkeys_in_"

/* 0x2fd8c: a race, from the start to the end */
void race_run(void)
{
    char buf[40];
    short placed[10];
    int first;
    int oldclock;
    int go;
    int crash;
    int saverace;
    short i;
    short sel;
    struct surf * sp;
    int j;
    int k;

    duck_time = 1200;
    racetime = 0;
    time_up = 0;
    self_hidden = 0;
    duck_score = 0;
    net_calls = 0;
    byte_timeout = 1088;
    noise_timeout = 1088;
    if (!duck_shoot && !shoot_out && !two_race && race_class != TIME_TRIAL)
        self_hidden = 1;
    if (map_mode && (split_screen || demo_state == DEMO_PLAY || shoot_out || duck_shoot))
        map_mode = 0;
    first = 1;
    kart_one = karts;
    kart_two = &karts[1];
    curkart = kart_one;
    curkart->lives = 3;
    curkart++;
    curkart->lives = 3;
    engine_set();
    nplayers = 7;
    if (shoot_out)
        nplayers = 1;
    if (two_race) {
        if (two_race == 2)
            nplayers = 7;
        else
            nplayers = 1;
    }
    if (!shoot_out && !demo_state && race_class == TIME_TRIAL)
        nplayers = 0;
    if (duck_shoot)
        nplayers = 7;
    if (shoot_out || duck_shoot)
        music_start(race_song, 1);
    if (!shoot_out && !duck_shoot && !netgame && race_class != TIME_TRIAL) {
        k = two_race != 0;
        saved_games[k].myplayer = myplayer;
        saved_games[k].other = player_two;
        saved_games[k].laps = nlaps;
        saved_games[k].cls = race_class;
        saved_games[k].cup = race_cup;
        saved_games[k].track = cup_race;
        for (j = 0; j < 8; j++) {
            saved_games[k].points[j] = players[j].points;
            saved_games[k].seats[j] = grid[j];
        }
        saved_games[k].ammo0 = karts[0].ammo;
        saved_games[k].weapon0 = karts[0].weapon;
        saved_games[k].wins0 = karts[0].wins;
        saved_games[k].ammo1 = karts[1].ammo;
        saved_games[k].weapon1 = karts[1].weapon;
        saved_games[k].wins1 = karts[1].wins;
    }
restart:
    if (demo_state) {
        for (i = 0; i <= 1; i++) {
            karts[i].ammo = 0;
            karts[i].weapon = 0;
        }
    }
    if (self_hidden) {
        oldclock = optclock;
        optclock = 0;
    }
    total_time = 0;
    fill_ints(laptimes, 0, 6);
    anikick = 0;
    anitimer = 0;
    voices_reset();
    first_frame = 0;
    msg_shown = 0;
    shots_clear();
    karts[0].surface = 0;
    karts[1].surface = 0;
    swipe_done = 0;
    swipe_state = 0;
    cur_player = 0;
    curkart = kart_one;
    if (!shoot_out && !duck_shoot) {
        lights_shown = 1;
        light = 0;
        race_state = RACE_WAITS;
    } else {
        lights_shown = 0;
        race_state = RACE_ON;
    }
    for (drv = 0; drv <= 7; drv++)
        placed[drv] = 0;
    curkart = kart_one;
    for (drv = 0; drv <= 1; drv++) {
        ents_flags();
        curkart++;
    }
    finished = 0;
    curkart = kart_one;
    ticks = 0;
    ticks2 = 0;
    race_over = 0;
    fall_state = 0;
    track_setup_x();
    if (nplayers > 1) {
        karts[0].place = 8;
        karts[1].place = 8;
    } else {
        karts[0].place = 1;
        karts[1].place = 1;
    }
    for (drv = 0; drv <= 23; drv++) {
        if (shoot_out || two_race || duck_shoot) {
            karts[drv].ammo = 0;
            karts[drv].weapon = 0;
        }
        karts[drv].f86 = -1;
        karts[drv].progress = 0;
        karts[drv].rank_score = 0;
        karts[drv].fa2 = 0;
        karts[drv].boost = 0;
        karts[drv].lap = 0;
        karts[drv].banner = 0;
        karts[drv].backward = 0;
        karts[drv].wrong_way = 0;
        karts[drv].wrong_blink = 0;
        karts[drv].lap_note = 0;
        karts[drv].bumped = 0;
        karts[drv].fb8 = 0;
        karts[drv].gig_count = 0;
        karts[drv].gig = 0;
        karts[drv].gig_playing = 0;
        karts[drv].banner_playing = 0;
        karts[drv].fe8 = 0;
        karts[drv].banner_gig = 0;
        karts[drv].fire_time = 0;
        karts[drv].hop = 0;
        karts[drv].crashed = 0;
        karts[drv].rev_speed = 0;
        karts[drv].fire_held = 0;
        karts[drv].touched = 0;
        karts[drv].in_water = 0;
        karts[drv].splash = 0;
        karts[drv].splash_frame = 0;
        karts[drv].water_frame = 0;
        karts[drv].spark = 0;
        karts[drv].spark_frame = 0;
        karts[drv].spark_pic = sparkdata;
        karts[drv].jump = 0;
    }
    nplayers_all = 7;
    duck_level = 0;
    class_set();
    drivers_reset();
    facing = HEADINGS / 4;
    v88b62 = 0;
    v88b64 = 0;
    curkart = kart_one;
    for (drv = 0; drv <= 1; drv++) {
        cur_player = drv;
        curkart->anim_frame = 2;
        curkart->looking = 0;
        curkart->anim = 0;
        curkart->anim_end = 2;
        curkart->pic = turn_anim[curkart->anim_frame] + cur_player;
        curkart++;
    }
    cur_player = 0;
    curkart = kart_one;
    cycle_step = 0;
    cycle4_step = 0;
    cycle4_wait = 0;
{ int *t_ = (int *)vectors; t_ += facing * 2; vecp = t_; }
    vec_x = *vecp++;
    vec_y = *vecp--;
    curkart = kart_one;
    for (drv = 0; drv <= 1; drv++) {
        curkart->bob = 0;
        curkart->left_frames = 0;
        curkart->right_frames = 0;
        curkart->skid_after = 0;
        curkart->drag = 0;
        curkart->skid = 0;
        curkart->spin = 0;
        curkart->speed = 0;
        curkart->drift_right = 0;
        curkart->drift_left = 0;
        curkart->throttle = 0;
        curkart->speed = speeds[curkart->speed];
        curkart++;
    }
    curkart = kart_one;
    view_x = players[0].x;
    lights_x = view_x + 40;
    lights_y = players[0].y - 10;
    view2_y = players[1].y + 124;
    turn_left = 0;
    view2_x = players[1].x;
    turn_right = 0;
    view_y = players[0].y - 124;
    facing = HEADINGS / 4;
    if (two_race)
        heading2 = HEADINGS / 4;
    else
        heading2 = 1440;
    players[0].pos = facing;
    players[1].pos = heading2;
    facing = players[0].pos;
    track_here_x();
    vec_k = 124;
    vec_scale();
{ int t_ = view_x; t_ += vec_kx; probe_x = t_; }
    probe_y = view_y + vec_ky;
    players[0].x = probe_x;
    players[0].y = probe_y;
    if (two_race) {
        view2_x = view_x + 20;
        view2_y = view_y;
    }
    if (shoot_out || two_race) {
        facing = players[1].pos;
vecp = (int *)vectors + facing * 2;
        vec_k = 124;
        vec_x = *vecp++;
        vec_y = *vecp--;
        vec_scale();
probe_x = view2_x + vec_kx;
        probe_y = view2_y + vec_ky;
        players[1].x = probe_x;
        players[1].y = probe_y;
        facing = players[0].pos;
    }
    if (demo_state && first && demo_state != DEMO_IDLE) {
        palptr = screen_pal;
        getpalette();
        fade_out(screen_pal);
        page_draw = PAGE_ONE;
        page_show();
        if (key_f10) {
            screenshot();
            if (key_f10)
                while (key_f10)
                    ;
        }
    }
    if (self_hidden) {
        split_x = view_x + 132;
        split_y = view_y;
        facing = HEADINGS / 2;
        view_x = 1800;
        view_y = split_y + 132;
        if (demo_state != DEMO_PLAY)
            music_start(race_song, 1);
    }
    for (drv = 0; drv <= 1; drv++)
        if ((*(unsigned char *)&karts[drv].powers & 4) || (*(unsigned char *)&karts[drv].powers & 0x10) || (*(unsigned char *)&karts[drv].powers & 8))
            karts[drv].ammo = 99;
    frame_draw();
    if (demo_state && first) {
        first = 0;
        fade_in((unsigned char *)next_pal);
    }
    if (self_hidden) {
        go = 1;
        for (;;) {
            do {
                frame_began = ticks;
                race_state = RACE_WAITS;
                lights_start = 0;
                view_box();
                floor_draw();
                currec = (char *)crecs;
                bump_now = 0;
                ncrecs = 0;
                players_frames();
                players_project();
                ents_project();
                self_project();
                if (lights_shown)
                    lights_project();
                shots_project();
                if (ncrecs)
                    sprites_draw();
                cycles_step();
                overlay_draw();
                anim_tick();
                weapons_draw();
                page_show();
                if (key_f10) {
                    screenshot();
                    if (key_f10)
                        while (key_f10)
                            ;
                }
                if (page_draw)
                    page_draw = PAGE_ONE;
                else
                    page_draw = PAGE_TWO;
                if (frame_ticks)
                    while (ticks - frame_began <= frame_ticks)
                        ;
                if (go == 1) {
                    view_x -= 64;
                    if (view_x <= split_x) {
                        view_x = split_x;
                        go = 0;
                    }
                }
            } while (go);
            path_pt_scale();
            from_x = probe_x;
            from_y = probe_y;
            curkart->drift_left++;
            if (curkart->drift_left > 4)
                curkart->drift_left = 4;
            facing -= 40;
            if (facing <= HEADINGS / 4)
                break;
            path_pt_scale();
            step_x = from_x - probe_x;
            step_y = from_y - probe_y;
            view_x += step_x;
            view_y += step_y;
            sky_move(0);
        }
        curkart->drift_left = 0;
        view_x = split_x - 132;
        view_y = split_y;
        facing = HEADINGS / 4;
        optclock = oldclock;
    }
    btn_go = 0;
    key88cd1 = 0;
    v88ce1 = 0;
    gig_asked = 0;
    gig_asked2 = 0;
    if (shoot_out || two_race) {
        curkart = kart_two;
        facing = heading2;
        move_heading = facing;
vecp = (int *)vectors + facing * 2;
        vec_k = 124;
        vec_x = *vecp++;
        vec_y = *vecp--;
        vec_scale();
        if (j) ;
        probe_x = view2_x + vec_kx;
        probe_y = view2_y + vec_ky;
if (i) ;
        surface_at();
        at_x = probe_x;
        at_y = probe_y;
        curkart->cell = map_at(at_x, at_y);
        curkart->drag = surfs[surf_class].drag;
        curkart->skid_after = surfs[surf_class].skid_after;
        curkart->dust_id = -1;
        sp = &surfs[surf_class];
        curkart->ground = sp;
        curkart->dust = sp;
        curkart->surface = surf_class;
        cursurf = sp;
        curkart = kart_one;
    }
    if (shoot_out || two_race || duck_shoot)
        facing = HEADINGS / 4;
    move_heading = facing;
vecp = (int *)vectors + facing * 2;
    vec_k = 124;
    vec_x = *vecp++;
    vec_y = *vecp--;
    vec_scale();
    probe_x = view_x + vec_kx;
    { int t_ = view_y; t_ += vec_ky; probe_y = t_; }
    if (i) ;
    surface_at();
    at_x = probe_x;
    at_y = probe_y;
    curkart->cell = map_at(at_x, at_y);
    curkart->drag = surfs[surf_class].drag;
    curkart->skid_after = surfs[surf_class].skid_after;
    curkart->dust_id = -1;
    sp = &surfs[surf_class];
    curkart->ground = sp;
    cursurf = sp;
    surf_start = surf_class;
    curkart->dust = sp;
    curkart->surface = surf_class;
    if (!duck_shoot) {
for (drv = 0; drv <= nplayers; drv++) {
if (drv) {
players[drv].cell = map_at(players[drv].x, players[drv].y);
players[drv].fast_speed = speeds[players[drv].fast_speed];
players[drv].speed = speeds[players[drv].speed];
if (curkart->drag) {
players[drv].fast_speed -= curkart->drag * players[drv].fast_speed >> 16;
{ int t_ = players[drv].speed; t_ -= curkart->drag * t_ >> 16; players[drv].speed = t_; }
}
}
}
    }
    for (drv = 0; drv <= 1; drv++)
        karts[drv].lap = 0;
    curkart = kart_one;
    for (drv = 0; drv <= 1; drv++) {
        cur_player = drv;
        curkart->looking = 0;
        curkart->anim_frame = 2;
        curkart->anim = 0;
        curkart->anim_end = 2;
        { int a_ = curkart->anim_frame * 8; curkart->pic = (int *)((char *)turn_anim + a_) + cur_player; }
        curkart++;
    }
    cur_player = 0;
    curkart = kart_one;
    ticks = 0;
    ticks2 = 0;
    if (lights_shown) {
        race_state = RACE_LIGHTS;
        lights_start = 0;
    }
    for (drv = 0; drv <= 1; drv++) {
        cur_player = drv;
        curkart->looking = 0;
        curkart->anim_frame = 2;
        curkart->anim = 0;
        curkart->anim_end = 2;
        { int t_ = cur_player * 4; int a_ = curkart->anim_frame * 8 + (int)turn_anim; curkart->pic = (int *)(t_ + a_); }
        curkart++;
    }
    cur_player = 0;
    curkart = kart_one;
    if (!demo_state) {
        if (!shoot_out && !self_hidden && !duck_shoot)
            music_start(race_song, 1);
    } else {
        demo_start();
        if (demo_state == DEMO_PLAY && cursong != song_demo)
            music_start(song_demo, 1);
    }
    if (netgame)
        frame_ticks = 12;
    for (k = 0; k < 2; k++)
        karts[k].engine_sound = -1;
    engine_start();
    self_hidden = 0;
    ticks = 0;
    racetime = 0;
    overruns = 0;
loop:
    view_done = 0;
    rest_done = 0;
    if (race_state != RACE_ON)
        racetime = 0;
    frame_began = ticks;
    if (netgame) {
        net_input();
        if (net_error)
            goto out;
    } else if (last_scan == KEY_ESC)
        esc_now = 1;
    else
        esc_now = 0;
    if (!view_done) {
        view_done = 1;
        view_box();
        if (view_on[0])
            floor_draw();
        sprites_build_x();
    }
    if (!rest_done)
        race_frame2();
    page_show();
    if (key_f10_alias) {
        screenshot();
        if (key_f10_alias)
            while (key_f10_alias)
                ;
    }
    if (page_draw)
        page_draw = PAGE_ONE;
    else
        page_draw = PAGE_TWO;
    if (frame_ticks)
        while (ticks - frame_began < frame_ticks)
            ;
    if (time_up && page_draw == PAGE_TWO) {
        voices_reset();
        duck_screen(1);
        goto out;
    }
    ticks2++;
    if (!netgame) {
        player_keys = keys_one;
        ctl_setup(0);
        buttons_poll();
        if (shoot_out || two_race) {
            scan_now = last_scan_u;
            if (scan_now >= 0x3b && scan_now <= 0x40)
                gig_asked = scan_now - 0x3a;
            else
                gig_asked = 0;
            if (!netgame) {
                if (!no_joy2) {
                    btn_go2 = btn_brake;
                    btn_fire2 = btn_hop;
                } else if (pad_one)
                    goto keys;
                btn_brake = (unsigned char)brake_key_down;
                btn_hop = (unsigned char)hop_key_down;
            }
        }
    keys:
        if (left_key_down)
            ctl_left = 1;
        if (right_key_down)
            ctl_right = 1;
    }
    if ((shoot_out || two_race) && page_draw == PAGE_TWO) {
        crash = 0;
        if (karts[0].crashed || karts[1].crashed) {
            if (karts[0].crashed && karts[1].crashed) {
                if (two_race)
                    strcpy(buf, "WHAT A CRASH!");
                else
                    strcpy(buf, "THAT WAS A DOUBLE KILL!");
                if (players[0].fall_frame > 12 && players[1].fall_frame > 12)
                    crash = 1;
            } else {
                if (karts[0].crashed && players[0].fall_frame > 12) {
                    strcpy(buf, driver_names[myplayer]);
if (j) ;

                    strcat(buf, " HAS BEEN WAXED!");
                    crash = 1;
                }
                if (karts[1].crashed && players[1].fall_frame > 12) {
                    strcpy(buf, driver_names[player_two]);
if (i) ;
                    strcat(buf, " HAS BEEN WAXED!");
                    crash = 1;
                }
            }
            if (crash) {
                page_draw = PAGE_ONE;
                msgbox(buf, 0);
                ticks = 0;
                while (ticks <= 400)
                    ;
                ticks = 0;
                ticks2 = 0;
                page_draw = PAGE_TWO;
                if (two_race)
                    goto restart;
                if (karts[0].crashed)
                    karts[1].wins++;
                if (karts[1].crashed)
                    karts[0].wins++;
                if (karts[0].wins >= hits_target || karts[1].wins >= hits_target)
                    crash = 2;
                if (crash == 2) {
                    voices_reset();
                    overall_winner();
                    for (k = 0; k < 2; k++)
                        karts[k].wins = 0;
                    goto out;
                }
                karts[0].lives = 3;
                karts[1].lives = 3;
                goto restart;
            }
        }
    }
    if (fall_state == FALL_GONE && (j = fall_time, ticks2 - j) >= 13 && page_draw == PAGE_TWO) {
        page_from = PAGE_ONE;
        page_to = PAGE_TWO;
        page_copy();
        if (!demo_state)
            curkart->lives--;
        hud_draw_alias();
        if (!curkart->lives)
            goto out;
        goto restart;
    }
    if (two_race && (karts[0].lap == nlaps + 1 || karts[1].lap == nlaps + 1)) {
        if (cup_race == 5)
            race_next = 0;
        else
            race_next = 3;
        for (drv = 0; drv <= 767; drv++)
            work_pal[drv] = next_pal[drv];
        fade_pal = work_pal;
        voices_reset();
        for (drv = 0; drv <= nplayers; drv++)
            players[drv].points +=(karts[drv].place + 9) - (karts[drv].place + karts[drv].place);
        bonus_race = 0;
        race_results();
        return;
    }
    if (curkart->lap == nlaps + 1 && !race_over && !fall_state && !two_race) {
        if (race_class == TIME_TRIAL) {
            total_time = 0;
            for (race_over = 0; race_over <= 5; race_over++)
                total_time += laptimes[race_over];
        } else
            total_time = racetime;
        players[cur_player].in_water = 0;
        curkart->in_water = 0;
        curkart->right_frames = 0;
        curkart->left_frames = 0;
        curkart->skid = 0;
        curkart->spin = 0;
        race_over = 1;
        curkart->boost = 0;
        race_began = ticks;
        if ((short)players[0].place >= 1 && (short)players[0].place <= 3) {
            lose_pic = 0;
            end_anim = 10;
            curkart->pic = (int *)lose_anim_mem;
            cheers = 0;
            voice_play(V_SKID);
        } else {
            win_pic = 0;
            end_anim = 13;
            curkart->pic = (int *)win_anim_mem;
        }
        curkart->anim = end_anim;
        end_rounds = 0;
        curkart->anim_time = ticks2;
    }
    if (race_over) {
        switch (race_class) {
        case 1:
            pts_first = 9;
            pts_second = 6;
            pts_third = 3;
            break;
        case 2:
            pts_first = 12;
            pts_second = 9;
            pts_third = 6;
            break;
        case 3:
            pts_first = 15;
            pts_second = 12;
            pts_third = 9;
            break;
        }
        if (finished >= 3 || race_class == TIME_TRIAL) {
            if (race_over != 2) {
                for (drv = 0; drv <= 7; drv++) {
                    switch (players[drv].place) {
                    case 1:
                        placed[drv] = pts_first;
                        break;
                    case 2:
                        placed[drv] = pts_second;
                        break;
                    case 3:
                        placed[drv] = pts_third;
                        break;
                    }
                }
                if ((short)players[0].place >= 1 && (short)players[0].place <= 3)
                    result_msg();
                over_time = ticks;
                race_over = 2;
            } else if ((j = over_time, ticks - j) >= 800 && page_draw == PAGE_TWO) {
                if ((short)players[0].place > 3) {
                    race_next = 0;
                    curkart->lives--;
                    hud_draw_alias();
                    if (curkart->lives || (cup_race != 5 && !bonus_race)) {
                        if (!curkart->lives)
                            goto out;
                        page_from = PAGE_ONE;
                        page_to = PAGE_TWO;
                        page_copy();
                        ticks = 0;
                        ticks2 = 0;
                        resume_game = 0;
                        if (!netgame && race_class != TIME_TRIAL && !kid_mode && !bonus_race) {
                            strcpy(menu_rows[2], " LEAVE RACE     ");
                            strcpy(menu_rows[3], " SAVE AND QUIT  ");
                            resume_game = 1;
                        } else
                            strcpy(menu_rows[2], " LEAVE RACE     ");
                        if (cup_race != 5)
                            strcpy(menu_text, " TRY TO QUALIFY ");
                        else
                            strcpy(menu_text, " TRY AGAIN      ");
                        if (resume_game) {
                            short r_ = menu(3, 0, 1, 0);
                            net_calls = 2;
                            ctl_left2 = 0;
                            ctl_right2 = 0;
                            btn_go2 = 0;
                            btn_fire2 = 0;
                            btn_brake2 = 0;
                            btn_hop2 = 0;
                            gig_asked2 = 0;
                            gig_asked = 0;
sel = r_; if (i) ;
                            ctl_left = 0;
                            ctl_right = 0;
                            ctl_up = 0;
                            ctl_down = 0;
                            btn_go = 0;
                            btn_fire = 0;
                            btn_brake = 0;
                            btn_hop = 0;
                            esc_now = 0;
                            if (r_ == 3) {
                                if (two_race) {
                                    saved_two = two_race;
                                    saved2_engine = engine;
                                    saved2_on = 1;
                                    saved2_cups = cup_offset;
                                } else {
                                    saved1_engine = engine;
                                    saved1_on = 1;
                                    saved1_cups = cup_offset;
                                }
                                save_config(0);
                                return;
                            }
                            resume_game = 0;
                        } else {
                            sel = menu(2, 0, 1, 0);
                            net_calls = 2;
                            ctl_left2 = 0;
                            ctl_right2 = 0;
                            btn_go2 = 0;
                            btn_fire2 = 0;
                            btn_brake2 = 0;
                            btn_hop2 = 0;
                            if (sel) ;
                            ctl_left = 0;
                            ctl_right = 0;
                            ctl_up = 0;
                            ctl_down = 0;
                            btn_go = 0;
                            btn_fire = 0;
                            btn_brake = 0;
                            btn_hop = 0;
                            gig_asked = 0;
                            gig_asked2 = 0;
                            esc_now = 0;
                        }
                        sprptr = screen2;
                        spr_w = box_w;
                        spr_h = box_h;
                        page_draw = PAGE_ONE;
                        spr_x = box_x;
                        sprptr += 25600;
                        spr_y = box_y;
                        spr_draw_opaque();
                        page_show();
                        if (key_f10_alias) {
                            screenshot();
                            if (key_f10_alias)
                                while (key_f10_alias)
                                    ;
                        }
                        page_from = PAGE_ONE;
                        page_to = PAGE_TWO;
                        page_copy();
                        page_draw = PAGE_TWO;
                        if (!demo_state || demo_state == DEMO_IDLE) {
                            page_src = screen2;
                            horizon_upload();
                        }
                         MATCH_KEEP(short, sel); if (sel == 2)
                            goto out;
                        goto restart;
                    }
                }
                for (drv = 0; drv <= 7; drv++)
                    players[drv].points += placed[drv];
                page_from = PAGE_ONE;
                my_points = players[0].points;
                page_to = PAGE_TWO;
                page_copy();
                page_draw = PAGE_ONE;
                page_show();
                if (key_f10_alias) {
                    screenshot();
                    if (key_f10_alias)
                        while (key_f10_alias)
                            ;
                }
                page_draw = PAGE_TWO;
                voices_reset();
                if (race_class != TIME_TRIAL) {
                    if (bonus_race) {
                        cup_race = 5;
                        bonus_race = 2;
                    }
                    if (cup_race == 5)
                        race_next = 0;
                    else
                        race_next = 3;
                    for (drv = 0; drv <= 767; drv++)
                        work_pal[drv] = next_pal[drv];
                    fade_pal = work_pal;
                    race_results();
                    if (bonus_race == 2)
                        bonus_race = 0;
                    if (!bonus_race)
                        goto out;
                    cup_race = 4;
                    race_next = 3;
                    return;
                }
                if (shoot_out || two_race || demo_state || duck_shoot)
                    goto out;
                esc_now = 0;
                trial_book(race_cup + cup_offset, cup_race, 1);
                esc_now = 0;
                return;
            }
        }
    }
    if (demo_state) {
        if (demo_state == DEMO_RECORD) {
            netkeys_pack();
            demo_keys = keys_out;
            fwrite(&demo_keys, 1, 1, demo_out);
            if (esc_now) {
                demo_state = 0;
                fclose(demo_out);
                return;
            }
        } else {
            if (last_scan_u == KEY_ESC) {
                demo_quit = 1;
                return;
            }
            go = 0;
            if (demo_state == DEMO_PLAY) {
                if (key_down || ctl_down || key_select || btn_go || ctl_right) {
                    if (demo_no < demo_count) {
                        go = 1;
                        demo_no++;
                    }
                }
                if (key_up || ctl_up || ctl_left) {
                    if (demo_no > 1) {
                        go = 1;
                        demo_no--;
                    }
                }
                if (go) {
                    pcx_load((char *)&demo_pics[demo_no], 1);
                    pcx_skip = 0;
                    if (i) ;
                    pcx_src = back_pic;
                    sel = page_draw;
                    page_draw = PAGE_BACK;
                    pcx_blit();
                    page_draw = sel;
                }
            }
            demo_keys = keys_in = demo_runs[demo_at].k;
            netkeys_in_x();
            if (--demo_left <= 0) {
                demo_at++;
                demo_left = demo_runs[demo_at].n;
            }
            if (esc_now) {
                if (demo_state == DEMO_IDLE)
                    goto out;
                if (page_draw == PAGE_TWO)
                    goto restart;
                page_from = PAGE_TWO;
                page_to = PAGE_ONE;
                page_copy();
                page_show();
                if (key_f10_alias) {
                    screenshot();
                    if (key_f10_alias)
                        while (key_f10_alias)
                            ;
                }
                page_draw = PAGE_TWO;
                goto restart;
            }
        }
    }
    if (!demo_state && !netgame) {
        if (ctl_device && joy_updown) {
            if (ctl_down && !btn_brake)
                btn_brake = 1;
            if (ctl_up && !btn_hop)
                btn_hop = 1;
        }
        if ((shoot_out || (two_race && !netgame)) && joy_updown2 && !no_joy2) {
            if (down2_kept && !btn_brake2)
                btn_brake2 = 1;
            if (up2_kept && !btn_hop2)
                btn_hop2 = 1;
        }
    }
    if (esc_now && !race_over && !curkart->crashed && !fall_state && page_draw == PAGE_TWO) {
        race_next = 0;
        page_from = PAGE_ONE;
        page_to = PAGE_TWO;
        page_copy();
        saverace = racetime;
        ticks_kept = ticks;
        ticks2_kept = ticks2;
        ticks = 0;
        ticks2 = 0;
        resume_game = 0;
        if (!shoot_out && !duck_shoot) {
            strcpy(menu_text, " BACK TO RACE  ");
            if (!netgame && race_class != TIME_TRIAL && !kid_mode && !bonus_race) {
                strcpy(menu_rows[2], " LEAVE RACE    ");
                strcpy(menu_rows[3], " SAVE AND QUIT ");
                resume_game = 1;
            } else
                strcpy(menu_rows[2], " LEAVE RACE    ");
        } else {
            strcpy(menu_text, " BACK TO ZONE   ");
            strcpy(menu_rows[2], " LEAVE ZONE     ");
        }
        if (resume_game)
            strcpy(menu_rows[4], " RESTART RACE  ");
        else
            strcpy(menu_rows[3], " RESTART RACE  ");
        if (!shoot_out && !duck_shoot) {
            drv = (curkart->lives != 1) + 2;
            if (resume_game) {
                if (curkart->lives == 1)
                    drv = 3;
                else
                    drv = 4;
            }
        } else
            drv = 2;
        sel = menu(drv, 0, 1, 0);
        net_calls = 2;
        if (netgame && net_error) {
            screen_keep();
            msgbox("EXCESSIVE ERRORS!", 0);
            ticks = 0;
            ticks2 = 0;
            while (ticks <= 300)
                ;
            screen_back();
            return;
        }
        ctl_left = 0;
        ctl_right = 0;
        ctl_up = 0;
        ctl_down = 0;
        btn_go = 0;
        btn_fire = 0;
        btn_brake = 0;
        btn_hop = 0;
        ctl_left2 = 0;
        ctl_right2 = 0;
        btn_go2 = 0;
        btn_fire2 = 0;
        btn_brake2 = 0;
        btn_hop2 = 0;
        sprptr = screen2;
        gig_asked = 0;
        spr_w = box_w;
        gig_asked2 = 0;
        spr_h = box_h;
        esc_now = 0;
        page_draw = PAGE_ONE;
        spr_x = box_x;
        sprptr += 25600;
        spr_y = box_y;
        spr_draw_opaque();
        page_show();
        if (key_f10_alias) {
            screenshot();
            if (key_f10_alias)
                while (key_f10_alias)
                    ;
        }
        page_from = PAGE_ONE;
        page_to = PAGE_TWO;
        page_copy();
        page_draw = PAGE_TWO;
        if (!demo_state || demo_state == DEMO_IDLE) {
            page_src = screen2;
            horizon_upload();
        }
        if (resume_game) {
            if (sel == 3) {
                if (two_race) {
                    saved_two = two_race;
                    saved2_engine = engine;
                    saved2_on = 1;
                    saved2_cups = cup_offset;
                } else {
                    saved1_engine = engine;
                    saved1_on = 1;
                    saved1_cups = cup_offset;
                }
                save_config(0);
                return;
            }
            resume_game = 0;
        }
        if (sel == 2)
            goto out;
        if (sel == 3 || sel == 4) {
            if (!shoot_out && !two_race && !duck_shoot)
                curkart->lives--;
            hud_draw_alias();
            if (!curkart->lives)
                goto out;
            goto restart;
        }
        ticks = ticks_kept;
        ticks2 = ticks2_kept;
        if (i) ;
        racetime = saverace;
        engine_start();
    }
    kart_buttons();
    kart_frame();
    players[0].x = at_x;
    players[0].y = at_y;
    players[0].pos = facing;
    kart_fire();
    if (shoot_out || two_race) {
        view2_in();
        gig_asked = gig_asked2;
        if (i) ;
        ctl_left = ctl_left2;
        ctl_right = ctl_right2;
        btn_go = (unsigned char)btn_go2;
        btn_fire = (unsigned char)btn_fire2;
        btn_brake = (unsigned char)btn_brake2;
        btn_hop = (unsigned char)btn_hop2;
        kart_buttons();
        kart_frame();
        players[1].x = at_x;
        players[1].y = at_y;
        view2_save();
        kart_fire();
        view2_out();
        if (two_race && race_state == RACE_ON) {
            cpu_drive();
            car_laps();
        }
    } else if (race_state == RACE_ON) {
        cpu_drive();
        if (!duck_shoot)
            car_laps();
    }
    shots_move();
    goto loop;
out:
    ;
}

