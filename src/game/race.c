/* ---- 0x2f408, 158 bytes (no caller found): the view point for the track position curpos
 * (as at the end of 0x288xx's track step): the path vector at v7d6a0[curpos] scaled to 0x7c
 * (vec_scale), plus the camera view_x / view_y, into probe_x / probe_y and the shorts at
 * 0x6aaa6 / 0x6aaa8.
 * MATCH (2026-12-23): view_x goes through a local read before the sum. The spill of view_y is the
 * compiler's own; a local for view_y, or for vec_kx, takes a second slot (iter 20 and 97). */

void view_at_curpos(void)
{
    int x;

    v7d690 = (int *)(v7d6a0 + curpos * 8);
    vec_k = 0x7c;
    vec_x = *v7d690++;
    vec_y = *v7d690--;
    vec_scale();
    x = view_x;                     /* read first, as the game does: its spill of view_y needs it */
    probe_x = vec_kx + x;
    probe_y = view_y + vec_ky;
    w6aaa6 = probe_x;
    w6aaa8 = probe_y;
}

/* ---- 0x2f4a8, 632 bytes (caller 0x3105d in the race loop): one frame's controls in a net
 * game. Reads the local controls, F1..F6 (scancodes 0x3b..0x40) give a gig 1..6 in v88ce0,
 * packs them (netkeys_pack) and swaps them with the other machine (net_key with drawing). After
 * the first two frames noise_timeout / byte_timeout get 0x2a8 / 0x16. Too many errors: the EXCESSIVE ERRORS
 * box. Player one (netgame 1) keeps its own controls and takes the peer's into key88cc3..cc7 /
 * v88cdf; player two moves its own there and takes the peer's as its kart controls, so both
 * machines drive kart 0 with player one's input. Esc (v88cec) also comes from the peer.
 * The own-controls branch reads keys_in plainly and the other through the volatile alias: with both plain, 9.5b
 * hoists the two masks they share. The game may have used two names or casts there. */

void net_input(void)
{
    unsigned char b5, b3, b2, b4;

    player_keys = keys_one;
    ctl_setup(0);
    buttons_poll();
    v88cec = last_scan_u == 1;
    v7ed90 = last_scan_u;
    if (v7ed90 >= 0x3b && v7ed90 <= 0x40)
        v88ce0 = v7ed90 - 0x3a;
    else
        v88ce0 = 0;
    if (v7b6d9)
        ctl_left = 1;
    if (v7b6db)
        ctl_right = 1;
    if (v7ee4a && w774e0) {
        if (ctl_down && !btn_brake)
            btn_brake = 1;
        if (ctl_up && !btn_hop)
            btn_hop = 1;
    }
    netkeys_pack();
    chat_out = v88ce0;
    net_error = net_key(keys_out, chat_out, 1);
    net_calls++;
    if (net_calls > 1) {
        net_calls = 2;
        noise_timeout = 0x2a8;
        byte_timeout = 0x16;
    }
    if (net_error) {
        screen_keep();
        msgbox("EXCESSIVE ERRORS ABORTING!!!", 0);
        ticks = 0;
        ticks2 = 0;
        while (ticks <= 0x12c)
            ;
        screen_back();
        return;
    }
    b5 = 0x20 & keys_in;
    b4 = 0x10 & keys_in;
    b3 = keys_in & 8;
    b2 = keys_in & 4;
    if (netgame == 1) {
        key88cc3 = keys_in & 1;
        key88ccc = keys_in & 2;
        key88cc4 = b2;
        key88cc5 = b3;
        key88cc6 = b4;
        key88cc7 = b5;
        v88cdf = chat_in;
    } else {
        key88cc3 = ctl_left;
        key88ccc = ctl_right;
        key88cc4 = btn_go;
        key88cc5 = btn_fire;
        key88cc6 = btn_brake;
        key88cc7 = btn_hop;
        v88cdf = v88ce0;
        ctl_left = keys_in_v & 1;
        ctl_right = keys_in_v & 2;
        btn_go = b2;
        btn_fire = b3;
        btn_brake = b4;
        btn_hop = b5;
        v88ce0 = chat_in;
    }
    if (!v88cec)
        v88cec = keys_in & 0x40;
}

/* ---- 0x2f720, 114 bytes (no caller found): view_box, the star field when view_on[0], then the
 * sprite list as in sprites_build; v7ed6c = 1. */
void view_sprites(void)
{
    v7ed6c = 1;
    view_box();
    if (view_on[0])
        floor_draw();
    v88bf4 = 0;
    v88b78 = 0;
    p7d86c = ((char *)crecs);
    players_frames();
    players_project();
    ents_project();
    self_project();
    if (v88c38)
        lights_project();
    shots_project();
    if (v88b78)
        sprites_draw();
}

/* ---- 0x2f794, 1528 bytes (callers net_key 0x2de3f while it waits, the race loop 0x310c0):
 * the rest of a race frame after the first view: cycles and turn bumps, the v88c8c curtain of
 * three bars (tb80ae8: 1 slides them in to 0x72/0x80/0x8e, 2 out to 0xc7/0xc7/0xb1 setting
 * v88c9e, 3 ends), the second view in split screen (view2_in .. view2_out, with the second
 * player's controls from the keyboard: F1..F6 = scancodes 2..7 as gigs in v88cdf), the
 * overlays, animations and faces, the crack, and the Pause key (scancode 0xc5) outside net
 * games and demos: palette dimmed, music paused, PAUSED until a key. */
void band_mirror(void);

void race_frame2(void)
{
    int u;

    v7ed74 = 1;
    cycles_step();
    bump_turn();
    if (v88c8c) {
        if (v88c8c == -1)
            v88c8c = 1;
        switch (v88c8c) {
        case 1:
            tb80ae8[0] -= 0x1e;
            if (tb80ae8[0] < 0x72)
                tb80ae8[0] = 0x72;
            tb80ae8[1] -= 0x14;
            if (tb80ae8[1] < 0x80)
                tb80ae8[1] = 0x80;
            tb80ae8[2] -= 0xa;
            if (tb80ae8[2] < 0x8e)
                tb80ae8[2] = 0x8e;
            if (tb80ae8[0] == 0x72 && tb80ae8[1] == 0x80 && tb80ae8[2] == 0x8e)
                v88c8c = 2;
            break;
        case 2:
            tb80ae8[2] += 0x1e;
            if (tb80ae8[2] > 0xb1)
                tb80ae8[2] = 0xb1;
            tb80ae8[1] += 0x14;
            if (tb80ae8[1] > 0xc7)
                tb80ae8[1] = 0xc7;
            tb80ae8[0] += 0xa;
            if (tb80ae8[0] > 0xc7)
                tb80ae8[0] = 0xc7;
            if (tb80ae8[2] == 0xb1)
                v88c9e = 1;
            if (tb80ae8[2] == 0xb1 && tb80ae8[1] == 0xc7 && tb80ae8[0] == 0xc7)
                v88c8c = 3;
            break;
        case 3:
            v88c8c = 0;
            break;
        }
    }
    players[0].pos = curpos;
    if (shoot_out || two_race) {
        view2_in();
        view_box();
        if (v7eb82) {
            if (v88bde)
                floor_draw_upper();
            else
                floor_draw();
        }
        v88bf4 = 0;
        v88b78 = 0;
        p7d86c = ((char *)crecs);
        players_frames();
        players_project();
        ents_project();
        self_project();
        if (v88c38)
            lights_project();
        shots_project();
        if (v88b78)
            sprites_draw();
        bump_turn();
        v88ca2 = view_x;
        v88ca6 = view_y;
        players[1].pos = curpos;
        v7d5dc = curpos;
        view2_out();
        if (!netgame) {
            player_keys = keys_two;
            ctl_setup(1);
            v7ed70 = (unsigned char)ctl_down;
            v7ed88 = (unsigned char)ctl_up;
            key88cc3 = ctl_left;
            key88ccc = ctl_right;
            if (ctl_keys[1][K_LEFT].down)
                key88cc3 = 1;
            if (ctl_keys[1][K_RIGHT].down)
                key88ccc = 1;
            v7ed90 = last_scan;
            if (v7ed90 >= 2 && v7ed90 <= 7)
                v88cdf = v7ed90 - 1;
            else
                v88cdf = 0;
            if (((short *)cfg77128)[2]) {
                key88cc4 = ctl_keys[1][K_GO].down;
                key88cc5 = ctl_keys[1][K_FIRE].down;
            }
            key88cc6 = ctl_keys[1][K_BRAKE].down;
            key88cc7 = ctl_keys[1][K_HOP].down;
        }
    }
    overlay_draw();
    anim_tick();
    if (duck_shoot)
        fn_16eac();
    if (shoot_out || two_race) {
        spr_y = 0x2260;
        for (v88b72 = 0; v88b72 <= 1; v88b72++) {
            if (v88b72 == 1)
                spr_y -= p2offset * 0x50;
            if (karts[v88b72].reversed) {
                if (view_on[v88b72] && v88bde)
                    band_mirror();
                u = *(int *)((char *)&karts[v88b72] + 0x8a);
                if (ticks2 - u >= 0x12c)
                    karts[v88b72].reversed = 0;
            }
        }
    }
    weapons_draw();
    if (anikick)
        ani_draw();
    if (v88c42 > 1) {
        if (!v88c56) {
            v88c56 = 1;
            voice_play(0xb);
        }
        crack_draw();
    }
    if (!netgame && !v7d998 && last_scan == 0xc5) {
        page_draw_kept = page_draw;
        page_from_kept = page_from;
        page_to_kept = page_to;
        page_to = 0xbb80;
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
        page_from = 0xbb80;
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

/* ---- 0x2fd8c, 10834 bytes: one race session (callers demo_mode 0x1e5d0, main_menu 0x20028 /
 * 0x202ea / 0x204fd). Sets up the karts and views, then restarts at `restart` for every try
 * (crash in split screen, lost life, menu "restart"), runs the frame loop at `loop` until the
 * race is decided, and leaves through `out`. Single-player races outside time trials (v88ca8)
 * start with the camera fly-in along the track; time trials end in trial_book; championship races add the placings to the scores
 * (placed[], 9/6/3 .. 15/12/9 points by class race_class) and go to race_results; a kart that fails
 * to qualify (place > 3) loses a life (f6c) and gets the TRY AGAIN menu. Demo record (v7d998 1)
 * and playback (2, 3; v88c8e picks the shown record) are inlined (demo_rec, demo_play). Esc
 * gives the in-race menu (BACK TO RACE / LEAVE RACE / SAVE AND QUIT / RESTART RACE).
 * MATCH since 2026-12-24. The lines `if (i) ;`, `if (j) ;`, `if (sel) ;` and `sel = sel` are stand-ins without code: they change the
 * order of equal values in the compiler's sort (findings/compiler.md "race_run"), which picks EAX or EDX in the camera sum
 * 0x30b0c, the lap compare 0x3161d and the path walk. What the author had there instead is not known. `placed[10]` is sized from the frame:
 * its base is [esp+0x28] at 0x30192, the two scalar slots are [esp+0x3c] and [esp+0x40]. */
#pragma pack(1)
#pragma pack()
void horizon_upload(void);
void f29e0c(void);
void track_setup_x(void);
#pragma aux track_setup_x "track_setup_"
void track_here_x(void);
#pragma aux track_here_x "track_here_"
void netkeys_in_x(void);
#pragma aux netkeys_in_x "netkeys_in_"

void race_run(void)
{
    char buf[0x28];
    short placed[10];           /* [esp+0x28]; frame 0x44 with two slots from 0x3c (0x2fe4d) */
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

    v7ec88 = 0x4b0;
    racetime = 0;
    v7ec84 = 0;
    v88ca8 = 0;
    v7edb4 = 0;
    net_calls = 0;
    byte_timeout = 0x440;
    noise_timeout = 0x440;
    if (!duck_shoot && !shoot_out && !two_race && race_class != 4)
        v88ca8 = 1;
    if (v88ca0 && (v88bde || v7d998 == 2 || shoot_out || duck_shoot))
        v88ca0 = 0;
    first = 1;
    kart7d5c0 = karts;
    kart7d5bc = &karts[1];
    curkart = kart7d5c0;
    curkart->lives = 3;
    curkart++;
    curkart->lives = 3;
    fn_16ca0();
    nplayers = 7;
    if (shoot_out)
        nplayers = 1;
    if (two_race) {
        if (two_race == 2)
            nplayers = 7;
        else
            nplayers = 1;
    }
    if (!shoot_out && !v7d998 && race_class == 4)
        nplayers = 0;
    if (duck_shoot)
        nplayers = 7;
    if (shoot_out || duck_shoot)
        music_start(v7eb00, 1);
    if (!shoot_out && !duck_shoot && !netgame && race_class != 4) {
        k = two_race != 0;
        saved_games[k].myplayer = myplayer;
        saved_games[k].other = v88c6a;
        saved_games[k].laps = nlaps;
        saved_games[k].cls = race_class;
        saved_games[k].cup = race_cup;
        saved_games[k].track = v88b88;
        for (j = 0; j < 8; j++) {
            saved_games[k].points[j] = players[j].points;
            saved_games[k].seats[j] = v70720[j];
        }
        saved_games[k].ammo0 = karts[0].ammo;
        saved_games[k].weapon0 = karts[0].weapon;
        saved_games[k].wins0 = karts[0].wins;
        saved_games[k].ammo1 = karts[1].ammo;
        saved_games[k].weapon1 = karts[1].weapon;
        saved_games[k].wins1 = karts[1].wins;
    }
restart:
    if (v7d998) {
        for (i = 0; i <= 1; i++) {
            karts[i].ammo = 0;
            karts[i].weapon = 0;
        }
    }
    if (v88ca8) {
        oldclock = optclock;
        optclock = 0;
    }
    v7eccc = 0;
    fn_430f7(laptimes, 0, 6);
    anikick = 0;
    anitimer = 0;
    voices_reset();
    v88c56 = 0;
    v88c48 = 0;
    shots_clear();
    karts[0].surface = 0;
    karts[1].surface = 0;
    v88c9e = 0;
    v88c8c = 0;
    cur_player = 0;
    curkart = kart7d5c0;
    if (!shoot_out && !duck_shoot) {
        v88c38 = 1;
        v88c5e = 0;
        v88c44 = 0;
    } else {
        v88c38 = 0;
        v88c44 = 2;
    }
    for (v88b72 = 0; v88b72 <= 7; v88b72++)
        placed[v88b72] = 0;
    curkart = kart7d5c0;
    for (v88b72 = 0; v88b72 <= 1; v88b72++) {
        ents_flags();
        curkart++;
    }
    finished = 0;
    curkart = kart7d5c0;
    ticks = 0;
    ticks2 = 0;
    v88c3c = 0;
    v88c42 = 0;
    track_setup_x();
    if (nplayers > 1) {
        karts[0].place = 8;
        karts[1].place = 8;
    } else {
        karts[0].place = 1;
        karts[1].place = 1;
    }
    for (v88b72 = 0; v88b72 <= 0x17; v88b72++) {
        if (shoot_out || two_race || duck_shoot) {
            karts[v88b72].ammo = 0;
            karts[v88b72].weapon = 0;
        }
        karts[v88b72].f86 = -1;
        karts[v88b72].progress = 0;
        karts[v88b72].rank_score = 0;
        karts[v88b72].fa2 = 0;
        karts[v88b72].boost = 0;
        karts[v88b72].lap = 0;
        karts[v88b72].banner = 0;
        karts[v88b72].backward = 0;
        karts[v88b72].wrong_way = 0;
        karts[v88b72].wrong_blink = 0;
        karts[v88b72].lap_note = 0;
        karts[v88b72].bumped = 0;
        karts[v88b72].fb8 = 0;
        karts[v88b72].gig_count = 0;
        karts[v88b72].gig = 0;
        karts[v88b72].gig_playing = 0;
        karts[v88b72].banner_playing = 0;
        karts[v88b72].fe8 = 0;
        karts[v88b72].banner_gig = 0;
        karts[v88b72].fire_time = 0;
        karts[v88b72].hop = 0;
        karts[v88b72].crashed = 0;
        karts[v88b72].rev_speed = 0;
        karts[v88b72].fire_held = 0;
        karts[v88b72].touched = 0;
        karts[v88b72].in_water = 0;
        karts[v88b72].splash = 0;
        karts[v88b72].splash_frame = 0;
        karts[v88b72].water_frame = 0;
        karts[v88b72].spark = 0;
        karts[v88b72].spark_frame = 0;
        karts[v88b72].spark_pic = sparkdata;
        karts[v88b72].jump = 0;
    }
    iv7ecb0 = 7;
    v7eca4 = 0;
    fn_19db8();
    fn_16f90();
    curpos = 0x1e0;
    v88b62 = 0;
    v88b64 = 0;
    curkart = kart7d5c0;
    for (v88b72 = 0; v88b72 <= 1; v88b72++) {
        cur_player = v88b72;
        curkart->anim_frame = 2;
        curkart->looking = 0;
        curkart->anim = 0;
        curkart->anim_end = 2;
        curkart->pic = tb7b518[curkart->anim_frame] + cur_player;
        curkart++;
    }
    cur_player = 0;
    curkart = kart7d5c0;
    v88b3a = 0;
    v88b38 = 0;
    v88b50 = 0;
{ int *t_ = (int *)v7d6a0; t_ += curpos * 2; v7d690 = t_; }
    vec_x = *v7d690++;
    vec_y = *v7d690--;
    curkart = kart7d5c0;
    for (v88b72 = 0; v88b72 <= 1; v88b72++) {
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
        curkart->speed = tbl7e730[curkart->speed];
        curkart++;
    }
    curkart = kart7d5c0;
    view_x = players[0].x;
    v88c4a = view_x + 0x28;
    v88c4c = players[0].y - 10;
    v88ca6 = players[1].y + 0x7c;
    v88b92 = 0;
    v88ca2 = players[1].x;
    v88b90 = 0;
    view_y = players[0].y - 0x7c;
    curpos = 0x1e0;
    if (two_race)
        v7d5dc = 0x1e0;
    else
        v7d5dc = 0x5a0;
    players[0].pos = curpos;
    players[1].pos = v7d5dc;
    curpos = players[0].pos;
    track_here_x();
    vec_k = 0x7c;
    vec_scale();
{ int t_ = view_x; t_ += vec_kx; probe_x = t_; }
    probe_y = view_y + vec_ky;
    players[0].x = probe_x;
    players[0].y = probe_y;
    if (two_race) {
        v88ca2 = view_x + 0x14;
        v88ca6 = view_y;
    }
    if (shoot_out || two_race) {
        curpos = players[1].pos;
v7d690 = (int *)v7d6a0 + curpos * 2;
        vec_k = 0x7c;
        vec_x = *v7d690++;
        vec_y = *v7d690--;
        vec_scale();
probe_x = v88ca2 + vec_kx;
        probe_y = v88ca6 + vec_ky;
        players[1].x = probe_x;
        players[1].y = probe_y;
        curpos = players[0].pos;
    }
    if (v7d998 && first && v7d998 != 3) {
        palptr = pal7d850;
        getpalette();
        fade_out(pal7d850);
        page_draw = 0;
        page_show();
        if (key_f10) {
            screenshot();
            if (key_f10)
                while (key_f10)
                    ;
        }
    }
    if (v88ca8) {
        v88c92 = view_x + 0x84;
        v88c94 = view_y;
        curpos = 0x3c0;
        view_x = 0x708;
        view_y = v88c94 + 0x84;
        if (v7d998 != 2)
            music_start(v7eb00, 1);
    }
    for (v88b72 = 0; v88b72 <= 1; v88b72++)
        if ((*(unsigned char *)&karts[v88b72].powers & 4) || (*(unsigned char *)&karts[v88b72].powers & 0x10) || (*(unsigned char *)&karts[v88b72].powers & 8))
            karts[v88b72].ammo = 0x63;
    frame_draw();
    if (v7d998 && first) {
        first = 0;
        fade_in((unsigned char *)p7d718);
    }
    if (v88ca8) {
        go = 1;
        for (;;) {
            do {
                v7e724 = ticks;
                v88c44 = 0;
                v7eba8 = 0;
                view_box();
                floor_draw();
                p7d86c = ((char *)crecs);
                v88bf4 = 0;
                v88b78 = 0;
                players_frames();
                players_project();
                ents_project();
                self_project();
                if (v88c38)
                    lights_project();
                shots_project();
                if (v88b78)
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
                    page_draw = 0;
                else
                    page_draw = 0x3e80;
                if (v7ea5c)
                    while (ticks - v7e724 <= v7ea5c)
                        ;
                if (go == 1) {
                    view_x -= 0x40;
                    if (view_x <= v88c92) {
                        view_x = v88c92;
                        go = 0;
                    }
                }
            } while (go);
            path_pt_scale();
            v7d798 = probe_x;
            v7d79c = probe_y;
            curkart->drift_left++;
            if (curkart->drift_left > 4)
                curkart->drift_left = 4;
            curpos -= 0x28;
            if (curpos <= 0x1e0)
                break;
            path_pt_scale();
            v7d768 = v7d798 - probe_x;
            v7d76c = v7d79c - probe_y;
            view_x += v7d768;
            view_y += v7d76c;
            f24834(0);
        }
        curkart->drift_left = 0;
        view_x = v88c92 - 0x84;
        view_y = v88c94;
        curpos = 0x1e0;
        optclock = oldclock;
    }
    btn_go = 0;
    key88cd1 = 0;
    v88ce1 = 0;
    v88ce0 = 0;
    v88cdf = 0;
    if (shoot_out || two_race) {
        curkart = kart7d5bc;
        curpos = v7d5dc;
        v7d678 = curpos;
v7d690 = (int *)v7d6a0 + curpos * 2;
        vec_k = 0x7c;
        vec_x = *v7d690++;
        vec_y = *v7d690--;
        vec_scale();
        if (j) ;
        probe_x = v88ca2 + vec_kx;
        probe_y = v88ca6 + vec_ky;
if (i) ;
        surface_at();
        v88b68 = probe_x;
        v88b6a = probe_y;
        curkart->cell = map_at(v88b68, v88b6a);
        curkart->drag = surfs[surf_class].drag;
        curkart->skid_after = surfs[surf_class].skid_after;
        curkart->dust_id = -1;
        sp = &surfs[surf_class];
        curkart->ground = sp;
        curkart->dust = sp;
        curkart->surface = surf_class;
        v7d89c = sp;
        curkart = kart7d5c0;
    }
    if (shoot_out || two_race || duck_shoot)
        curpos = 0x1e0;
    v7d678 = curpos;
v7d690 = (int *)v7d6a0 + curpos * 2;
    vec_k = 0x7c;
    vec_x = *v7d690++;
    vec_y = *v7d690--;
    vec_scale();
    probe_x = view_x + vec_kx;
    { int t_ = view_y; t_ += vec_ky; probe_y = t_; }
    if (i) ;
    surface_at();
    v88b68 = probe_x;
    v88b6a = probe_y;
    curkart->cell = map_at(v88b68, v88b6a);
    curkart->drag = surfs[surf_class].drag;
    curkart->skid_after = surfs[surf_class].skid_after;
    curkart->dust_id = -1;
    sp = &surfs[surf_class];
    curkart->ground = sp;
    v7d89c = sp;
    v7ed18 = surf_class;
    curkart->dust = sp;
    curkart->surface = surf_class;
    if (!duck_shoot) {
for (v88b72 = 0; v88b72 <= nplayers; v88b72++) {
if (v88b72) {
players[v88b72].cell = map_at(players[v88b72].x, players[v88b72].y);
players[v88b72].fast_speed = tbl7e730[players[v88b72].fast_speed];
players[v88b72].speed = tbl7e730[players[v88b72].speed];
if (curkart->drag) {
players[v88b72].fast_speed -= curkart->drag * players[v88b72].fast_speed >> 16;
{ int t_ = players[v88b72].speed; t_ -= curkart->drag * t_ >> 16; players[v88b72].speed = t_; }
}
}
}
    }
    for (v88b72 = 0; v88b72 <= 1; v88b72++)
        karts[v88b72].lap = 0;
    curkart = kart7d5c0;
    for (v88b72 = 0; v88b72 <= 1; v88b72++) {
        cur_player = v88b72;
        curkart->looking = 0;
        curkart->anim_frame = 2;
        curkart->anim = 0;
        curkart->anim_end = 2;
        { int a_ = curkart->anim_frame * 8; curkart->pic = (int *)((char *)tb7b518 + a_) + cur_player; }
        curkart++;
    }
    cur_player = 0;
    curkart = kart7d5c0;
    ticks = 0;
    ticks2 = 0;
    if (v88c38) {
        v88c44 = 1;
        v7eba8 = 0;
    }
    for (v88b72 = 0; v88b72 <= 1; v88b72++) {
        cur_player = v88b72;
        curkart->looking = 0;
        curkart->anim_frame = 2;
        curkart->anim = 0;
        curkart->anim_end = 2;
        { int t_ = cur_player * 4; int a_ = curkart->anim_frame * 8 + (int)tb7b518; curkart->pic = (int *)(t_ + a_); }
        curkart++;
    }
    cur_player = 0;
    curkart = kart7d5c0;
    if (!v7d998) {
        if (!shoot_out && !v88ca8 && !duck_shoot)
            music_start(v7eb00, 1);
    } else {
        demo_start();
        if (v7d998 == 2 && cursong != v7c654)
            music_start(v7c654, 1);
    }
    if (netgame)
        v7ea5c = 0xc;
    for (k = 0; k < 2; k++)
        karts[k].engine_sound = -1;
    engine_start();
    v88ca8 = 0;
    ticks = 0;
    racetime = 0;
    overruns = 0;
loop:
    v7ed6c = 0;
    v7ed74 = 0;
    if (v88c44 != 2)
        racetime = 0;
    v7e724 = ticks;
    if (netgame) {
        net_input();
        if (net_error)
            goto out;
    } else if (last_scan == 1)
        v88cec = 1;
    else
        v88cec = 0;
    if (!v7ed6c) {
        v7ed6c = 1;
        view_box();
        if (view_on[0])
            floor_draw();
        sprites_build_x();
    }
    if (!v7ed74)
        race_frame2();
    page_show();
    if (key88ccd) {
        screenshot();
        if (key88ccd)
            while (key88ccd)
                ;
    }
    if (page_draw)
        page_draw = 0;
    else
        page_draw = 0x3e80;
    if (v7ea5c)
        while (ticks - v7e724 < v7ea5c)
            ;
    if (v7ec84 && page_draw == 0x3e80) {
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
            v7ed90 = last_scan_u;
            if (v7ed90 >= 0x3b && v7ed90 <= 0x40)
                v88ce0 = v7ed90 - 0x3a;
            else
                v88ce0 = 0;
            if (!netgame) {
                if (!cfg7712c) {
                    key88cc4 = btn_brake;
                    key88cc5 = btn_hop;
                } else if (cfg77128w)
                    goto keys;
                btn_brake = (unsigned char)v7b6e1;
                btn_hop = (unsigned char)v7b6e3;
            }
        }
    keys:
        if (v7b6d9)
            ctl_left = 1;
        if (v7b6db)
            ctl_right = 1;
    }
    if ((shoot_out || two_race) && page_draw == 0x3e80) {
        crash = 0;
        if (karts[0].crashed || karts[1].crashed) {
            if (karts[0].crashed && karts[1].crashed) {
                if (two_race)
                    strcpy(buf, "WHAT A CRASH!");
                else
                    strcpy(buf, "THAT WAS A DOUBLE KILL!");
                if (players[0].fall_frame > 0xc && players[1].fall_frame > 0xc)
                    crash = 1;
            } else {
                if (karts[0].crashed && players[0].fall_frame > 0xc) {
                    strcpy(buf, driver_names[myplayer]);
if (j) ;
                    
                    strcat(buf, " HAS BEEN WAXED!");
                    crash = 1;
                }
                if (karts[1].crashed && players[1].fall_frame > 0xc) {
                    strcpy(buf, driver_names[v88c6a]);
if (i) ;
                    strcat(buf, " HAS BEEN WAXED!");
                    crash = 1;
                }
            }
            if (crash) {
                page_draw = 0;
                msgbox(buf, 0);
                ticks = 0;
                while (ticks <= 0x190)
                    ;
                ticks = 0;
                ticks2 = 0;
                page_draw = 0x3e80;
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
    if (v88c42 == 4 && (j = v7e72c, ticks2 - j) >= 0xd && page_draw == 0x3e80) {
        page_from = 0;
        page_to = 0x3e80;
        page_copy();
        if (!v7d998)
            curkart->lives--;
        f29e0c();
        if (!curkart->lives)
            goto out;
        goto restart;
    }
    if (two_race && (karts[0].lap == nlaps + 1 || karts[1].lap == nlaps + 1)) {
        if (v88b88 == 5)
            w88c08 = 0;
        else
            w88c08 = 3;
        for (v88b72 = 0; v88b72 <= 0x2ff; v88b72++)
            v7d858[v88b72] = p7d718[v88b72];
        v7d854 = v7d858;
        voices_reset();
        for (v88b72 = 0; v88b72 <= nplayers; v88b72++)
            players[v88b72].points +=(karts[v88b72].place + 9) - (karts[v88b72].place + karts[v88b72].place);
        v7ec80 = 0;
        race_results();
        return;
    }
    if (curkart->lap == nlaps + 1 && !v88c3c && !v88c42 && !two_race) {
        if (race_class == 4) {
            v7eccc = 0;
            for (v88c3c = 0; v88c3c <= 5; v88c3c++)
                v7eccc += laptimes[v88c3c];
        } else
            v7eccc = racetime;
        players[cur_player].in_water = 0;
        curkart->in_water = 0;
        curkart->right_frames = 0;
        curkart->left_frames = 0;
        curkart->skid = 0;
        curkart->spin = 0;
        v88c3c = 1;
        curkart->boost = 0;
        v7ea64 = ticks;
        if ((short)players[0].place >= 1 && (short)players[0].place <= 3) {
            v88c5c = 0;
            v88c36 = 0xa;
            curkart->pic = (int *)lit7b378;
            v88c9c = 0;
            voice_play(0x11);
        } else {
            v88c5a = 0;
            v88c36 = 0xd;
            curkart->pic = (int *)lit7b238;
        }
        curkart->anim = v88c36;
        v88c3a = 0;
        curkart->anim_time = ticks2;
    }
    if (v88c3c) {
        switch (race_class) {
        case 1:
            v7ed58 = 9;
            v7ed54 = 6;
            v7ed50 = 3;
            break;
        case 2:
            v7ed58 = 0xc;
            v7ed54 = 9;
            v7ed50 = 6;
            break;
        case 3:
            v7ed58 = 0xf;
            v7ed54 = 0xc;
            v7ed50 = 9;
            break;
        }
        if (finished >= 3 || race_class == 4) {
            if (v88c3c != 2) {
                for (v88b72 = 0; v88b72 <= 7; v88b72++) {
                    switch (players[v88b72].place) {
                    case 1:
                        placed[v88b72] = v7ed58;
                        break;
                    case 2:
                        placed[v88b72] = v7ed54;
                        break;
                    case 3:
                        placed[v88b72] = v7ed50;
                        break;
                    }
                }
                if ((short)players[0].place >= 1 && (short)players[0].place <= 3)
                    result_msg();
                v7ea6c = ticks;
                v88c3c = 2;
            } else if ((j = v7ea6c, ticks - j) >= 0x320 && page_draw == 0x3e80) {
                if ((short)players[0].place > 3) {
                    w88c08 = 0;
                    curkart->lives--;
                    f29e0c();
                    if (curkart->lives || (v88b88 != 5 && !v7ec80)) {
                        if (!curkart->lives)
                            goto out;
                        page_from = 0;
                        page_to = 0x3e80;
                        page_copy();
                        ticks = 0;
                        ticks2 = 0;
                        w88c98 = 0;
                        if (!netgame && race_class != 4 && !kid_mode && !v7ec80) {
                            strcpy(menu_rows[2], " LEAVE RACE     ");
                            strcpy(menu_rows[3], " SAVE AND QUIT  ");
                            w88c98 = 1;
                        } else
                            strcpy(menu_rows[2], " LEAVE RACE     ");
                        if (v88b88 != 5)
                            strcpy(menu_text, " TRY TO QUALIFY ");
                        else
                            strcpy(menu_text, " TRY AGAIN      ");
                        if (w88c98) {
                            short r_ = menu(3, 0, 1, 0);
                            net_calls = 2;
                            key88cc3 = 0;
                            key88ccc = 0;
                            key88cc4 = 0;
                            key88cc5 = 0;
                            key88cc6 = 0;
                            key88cc7 = 0;
                            v88cdf = 0;
                            v88ce0 = 0;
sel = r_; if (i) ;
                            ctl_left = 0;
                            ctl_right = 0;
                            ctl_up = 0;
                            ctl_down = 0;
                            btn_go = 0;
                            btn_fire = 0;
                            btn_brake = 0;
                            btn_hop = 0;
                            v88cec = 0;
                            if (r_ == 3) {
                                if (two_race) {
                                    ctl775cc = two_race;
                                    ctl775d8 = engine;
                                    ctl77558 = 1;
                                    ctl775dc = cup_offset;
                                } else {
                                    ctl775d6 = engine;
                                    ctl774e4 = 1;
                                    ctl775da = cup_offset;
                                }
                                save_config(0);
                                return;
                            }
                            w88c98 = 0;
                        } else {
                            sel = menu(2, 0, 1, 0);
                            net_calls = 2;
                            key88cc3 = 0;
                            key88ccc = 0;
                            key88cc4 = 0;
                            key88cc5 = 0;
                            key88cc6 = 0;
                            key88cc7 = 0;
                            if (sel) ;
                            ctl_left = 0;
                            ctl_right = 0;
                            ctl_up = 0;
                            ctl_down = 0;
                            btn_go = 0;
                            btn_fire = 0;
                            btn_brake = 0;
                            btn_hop = 0;
                            v88ce0 = 0;
                            v88cdf = 0;
                            v88cec = 0;
                        }
                        sprptr = screen2;
                        spr_w = box_w;
                        spr_h = box_h;
                        page_draw = 0;
                        spr_x = box_x;
                        sprptr += 0x6400;
                        spr_y = box_y;
                        spr_draw_opaque();
                        page_show();
                        if (key88ccd) {
                            screenshot();
                            if (key88ccd)
                                while (key88ccd)
                                    ;
                        }
                        page_from = 0;
                        page_to = 0x3e80;
                        page_copy();
                        page_draw = 0x3e80;
                        if (!v7d998 || v7d998 == 3) {
                            v7eb54 = screen2;
                            horizon_upload();
                        }
                         { short c_ = sel; sel = c_; } if (sel == 2)
                            goto out;
                        goto restart;
                    }
                }
                for (v88b72 = 0; v88b72 <= 7; v88b72++)
                    players[v88b72].points += placed[v88b72];
                page_from = 0;
                v7ed5c = players[0].points;
                page_to = 0x3e80;
                page_copy();
                page_draw = 0;
                page_show();
                if (key88ccd) {
                    screenshot();
                    if (key88ccd)
                        while (key88ccd)
                            ;
                }
                page_draw = 0x3e80;
                voices_reset();
                if (race_class != 4) {
                    if (v7ec80) {
                        v88b88 = 5;
                        v7ec80 = 2;
                    }
                    if (v88b88 == 5)
                        w88c08 = 0;
                    else
                        w88c08 = 3;
                    for (v88b72 = 0; v88b72 <= 0x2ff; v88b72++)
                        v7d858[v88b72] = p7d718[v88b72];
                    v7d854 = v7d858;
                    race_results();
                    if (v7ec80 == 2)
                        v7ec80 = 0;
                    if (!v7ec80)
                        goto out;
                    v88b88 = 4;
                    w88c08 = 3;
                    return;
                }
                if (shoot_out || two_race || v7d998 || duck_shoot)
                    goto out;
                v88cec = 0;
                trial_book(race_cup + cup_offset, v88b88, 1);
                v88cec = 0;
                return;
            }
        }
    }
    if (v7d998) {
        if (v7d998 == 1) {
            netkeys_pack();
            v88cca = keys_out;
            fwrite(&v88cca, 1, 1, v7eb68);
            if (v88cec) {
                v7d998 = 0;
                fclose(v7eb68);
                return;
            }
        } else {
            if (last_scan_u == 1) {
                v7ec68 = 1;
                return;
            }
            go = 0;
            if (v7d998 == 2) {
                if (key_down || ctl_down || key_select || btn_go || ctl_right) {
                    if (v88c8e < w88c9a) {
                        go = 1;
                        v88c8e++;
                    }
                }
                if (key_up || ctl_up || ctl_left) {
                    if (v88c8e > 1) {
                        go = 1;
                        v88c8e--;
                    }
                }
                if (go) {
                    pcx_load((char *)&rec7c208[v88c8e], 1);
                    pcx_skip = 0;
                    if (i) ;
                    pcx_src = p6a97c;
                    sel = page_draw;
                    page_draw = 0x7d00;
                    pcx_blit();
                    page_draw = sel;
                }
            }
            v88cca = keys_in = demo7d9a0[v7d994].k;
            netkeys_in_x();
            if (--v7e564 <= 0) {
                v7d994++;
                v7e564 = demo7d9a0[v7d994].n;
            }
            if (v88cec) {
                if (v7d998 == 3)
                    goto out;
                if (page_draw == 0x3e80)
                    goto restart;
                page_from = 0x3e80;
                page_to = 0;
                page_copy();
                page_show();
                if (key88ccd) {
                    screenshot();
                    if (key88ccd)
                        while (key88ccd)
                            ;
                }
                page_draw = 0x3e80;
                goto restart;
            }
        }
    }
    if (!v7d998 && !netgame) {
        if (v7ee4a && w774e0) {
            if (ctl_down && !btn_brake)
                btn_brake = 1;
            if (ctl_up && !btn_hop)
                btn_hop = 1;
        }
        if ((shoot_out || (two_race && !netgame)) && w774e2 && !cfg7712c) {
            if (v7ed70 && !key88cc6)
                key88cc6 = 1;
            if (v7ed88 && !key88cc7)
                key88cc7 = 1;
        }
    }
    if (v88cec && !v88c3c && !curkart->crashed && !v88c42 && page_draw == 0x3e80) {
        w88c08 = 0;
        page_from = 0;
        page_to = 0x3e80;
        page_copy();
        saverace = racetime;
        v7ec4c = ticks;
        v7ebac = ticks2;
        ticks = 0;
        ticks2 = 0;
        w88c98 = 0;
        if (!shoot_out && !duck_shoot) {
            strcpy(menu_text, " BACK TO RACE  ");
            if (!netgame && race_class != 4 && !kid_mode && !v7ec80) {
                strcpy(menu_rows[2], " LEAVE RACE    ");
                strcpy(menu_rows[3], " SAVE AND QUIT ");
                w88c98 = 1;
            } else
                strcpy(menu_rows[2], " LEAVE RACE    ");
        } else {
            strcpy(menu_text, " BACK TO ZONE   ");
            strcpy(menu_rows[2], " LEAVE ZONE     ");
        }
        if (w88c98)
            strcpy(menu_rows[4], " RESTART RACE  ");
        else
            strcpy(menu_rows[3], " RESTART RACE  ");
        if (!shoot_out && !duck_shoot) {
            v88b72 = (curkart->lives != 1) + 2;
            if (w88c98) {
                if (curkart->lives == 1)
                    v88b72 = 3;
                else
                    v88b72 = 4;
            }
        } else
            v88b72 = 2;
        sel = menu(v88b72, 0, 1, 0);
        net_calls = 2;
        if (netgame && net_error) {
            screen_keep();
            msgbox("EXCESSIVE ERRORS!", 0);
            ticks = 0;
            ticks2 = 0;
            while (ticks <= 0x12c)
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
        key88cc3 = 0;
        key88ccc = 0;
        key88cc4 = 0;
        key88cc5 = 0;
        key88cc6 = 0;
        key88cc7 = 0;
        sprptr = screen2;
        v88ce0 = 0;
        spr_w = box_w;
        v88cdf = 0;
        spr_h = box_h;
        v88cec = 0;
        page_draw = 0;
        spr_x = box_x;
        sprptr += 0x6400;
        spr_y = box_y;
        spr_draw_opaque();
        page_show();
        if (key88ccd) {
            screenshot();
            if (key88ccd)
                while (key88ccd)
                    ;
        }
        page_from = 0;
        page_to = 0x3e80;
        page_copy();
        page_draw = 0x3e80;
        if (!v7d998 || v7d998 == 3) {
            v7eb54 = screen2;
            horizon_upload();
        }
        if (w88c98) {
            if (sel == 3) {
                if (two_race) {
                    ctl775cc = two_race;
                    ctl775d8 = engine;
                    ctl77558 = 1;
                    ctl775dc = cup_offset;
                } else {
                    ctl775d6 = engine;
                    ctl774e4 = 1;
                    ctl775da = cup_offset;
                }
                save_config(0);
                return;
            }
            w88c98 = 0;
        }
        if (sel == 2)
            goto out;
        if (sel == 3 || sel == 4) {
            if (!shoot_out && !two_race && !duck_shoot)
                curkart->lives--;
            f29e0c();
            if (!curkart->lives)
                goto out;
            goto restart;
        }
        ticks = v7ec4c;
        ticks2 = v7ebac;
        if (i) ;
        racetime = saverace;
        engine_start();
    }
    kart_buttons();
    kart_frame();
    players[0].x = v88b68;
    players[0].y = v88b6a;
    players[0].pos = curpos;
    kart_fire();
    if (shoot_out || two_race) {
        view2_in();
        v88ce0 = v88cdf;
        if (i) ;
        ctl_left = key88cc3;
        ctl_right = key88ccc;
        btn_go = (unsigned char)key88cc4;
        btn_fire = (unsigned char)key88cc5;
        btn_brake = (unsigned char)key88cc6;
        btn_hop = (unsigned char)key88cc7;
        kart_buttons();
        kart_frame();
        players[1].x = v88b68;
        players[1].y = v88b6a;
        view2_save();
        kart_fire();
        view2_out();
        if (two_race && v88c44 == 2) {
            cpu_drive();
            car_laps();
        }
    } else if (v88c44 == 2) {
        cpu_drive();
        if (!duck_shoot)
            car_laps();
    }
    shots_move();
    goto loop;
out:
    ;
}

