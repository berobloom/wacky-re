/* ---- 0x2f408, 158 bytes (no caller found): the view point for the track position curpos
 * (as at the end of 0x288xx's track step): the path vector at v7d6a0[curpos] scaled to 0x7c
 * (vec_scale), plus the camera view_x / view_y, into probe_x / probe_y and the shorts at
 * 0x6aaa6 / 0x6aaa8.
 * MATCH (2026-12-23): view_x goes through a local read before the sum. The spill of view_y is the
 * compiler's own; a local for view_y, or for vec_kx, takes a second slot (iter 20 and 97). */
extern short w6aaa6, w6aaa8;
#pragma aux w6aaa6 "_v6aaa6"
#pragma aux w6aaa8 "_v6aaa8"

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
 * the first two frames v7ed1c / v7ed20 get 0x2a8 / 0x16. Too many errors: the EXCESSIVE ERRORS
 * box. Player one (netgame 1) keeps its own controls and takes the peer's into key88cc3..cc7 /
 * v88cdf; player two moves its own there and takes the peer's as its kart controls, so both
 * machines drive kart 0 with player one's input. Esc (v88cec) also comes from the peer.
 * The own-controls branch reads v88cef plainly and the other through the volatile alias: with both plain, 9.5b
 * hoists the two masks they share. The game may have used two names or casts there. */
extern int v7ed90;
extern unsigned char v88cdf;
extern short w774e0;
#pragma aux w774e0 "_v774e0"
extern volatile unsigned char ukey88cd0;
#pragma aux ukey88cd0 "_key88cd0"

extern volatile unsigned char vv88cef;
#pragma aux vv88cef "_v88cef"

void net_input(void)
{
    unsigned char b5, b3, b2, b4;

    v7d8a4 = v7d8ac;
    ctl_setup(0);
    buttons_poll();
    v88cec = ukey88cd0 == 1;
    v7ed90 = ukey88cd0;
    if (v7ed90 >= 0x3b && v7ed90 <= 0x40)
        v88ce0 = v7ed90 - 0x3a;
    else
        v88ce0 = 0;
    if (v7b6d9)
        key88cd5 = 1;
    if (v7b6db)
        key88cdd = 1;
    if (v7ee4a && w774e0) {
        if (key88cd3 && !joy88b44)
            joy88b44 = 1;
        if (key88cd6 && !joy88b46)
            joy88b46 = 1;
    }
    netkeys_pack();
    v88cf3 = v88ce0;
    net88c14 = net_key(v88cf0, v88cf3, 1);
    v7ecc4++;
    if (v7ecc4 > 1) {
        v7ecc4 = 2;
        v7ed1c = 0x2a8;
        v7ed20 = 0x16;
    }
    if (net88c14) {
        fn_1c068();
        msgbox("EXCESSIVE ERRORS ABORTING!!!", 0);
        ticks = 0;
        ticks2 = 0;
        while (ticks <= 0x12c)
            ;
        fn_1c0ac();
        return;
    }
    b5 = 0x20 & v88cef;
    b4 = 0x10 & v88cef;
    b3 = v88cef & 8;
    b2 = v88cef & 4;
    if (netgame == 1) {
        key88cc3 = v88cef & 1;
        key88ccc = v88cef & 2;
        key88cc4 = b2;
        key88cc5 = b3;
        key88cc6 = b4;
        key88cc7 = b5;
        v88cdf = v88cf2;
    } else {
        key88cc3 = key88cd5;
        key88ccc = key88cdd;
        key88cc4 = joy88b40;
        key88cc5 = joy88b42;
        key88cc6 = joy88b44;
        key88cc7 = joy88b46;
        v88cdf = v88ce0;
        key88cd5 = vv88cef & 1;
        key88cdd = vv88cef & 2;
        joy88b40 = b2;
        joy88b42 = b3;
        joy88b44 = b4;
        joy88b46 = b5;
        v88ce0 = v88cf2;
    }
    if (!v88cec)
        v88cec = v88cef & 0x40;
}

/* ---- 0x2f720, 114 bytes (no caller found): view_box, the star field when v7eb80, then the
 * sprite list as in sprites_build; v7ed6c = 1. */
void view_sprites(void)
{
    v7ed6c = 1;
    view_box();
    if (v7eb80)
        floor_draw();
    v88bf4 = 0;
    v88b78 = 0;
    p7d86c = arr79a28;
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
extern int v7d8b0, v7ed70, v7ed88, v7d5dc;
extern char v7b6e5, v7b6e7, v7b6e9, v7b6eb, v7b6ed, v7b6ef;
extern short v88c56;
extern short av7eb80[];
#pragma aux av7eb80 "_v7eb80"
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
    if (twoplayer || splitscreen) {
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
        p7d86c = arr79a28;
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
            v7d8a4 = v7d8b0;
            ctl_setup(1);
            v7ed70 = (unsigned char)key88cd3;
            v7ed88 = (unsigned char)key88cd6;
            key88cc3 = key88cd5;
            key88ccc = key88cdd;
            if (v7b6e5)
                key88cc3 = 1;
            if (v7b6e7)
                key88ccc = 1;
            v7ed90 = ukey88cd0;
            if (v7ed90 >= 2 && v7ed90 <= 7)
                v88cdf = v7ed90 - 1;
            else
                v88cdf = 0;
            if (cfg7712c) {
                key88cc4 = v7b6e9;
                key88cc5 = v7b6eb;
            }
            key88cc6 = v7b6ed;
            key88cc7 = v7b6ef;
        }
    }
    overlay_draw();
    anim_tick();
    if (netvoices)
        fn_16eac();
    if (twoplayer || splitscreen) {
        spr_y = 0x2260;
        for (v88b72 = 0; v88b72 <= 1; v88b72++) {
            if (v88b72 == 1)
                spr_y -= p2offset * 0x50;
            if (cars[v88b72].f04) {
                if (av7eb80[v88b72] && v88bde)
                    band_mirror();
                u = *(int *)((char *)&cars[v88b72] + 0x7a);
                if (ticks2 - u >= 0x12c)
                    cars[v88b72].f04 = 0;
            }
        }
    }
    draw_faces();
    if (anikick)
        ani_draw();
    if (v88c42 > 1) {
        if (!v88c56) {
            v88c56 = 1;
            voice_play(0xb);
        }
        crack_draw();
    }
    if (!netgame && !v7d998 && ukey88cd0 == 0xc5) {
        save_a = page_draw;
        save_b = page_from;
        save_c = page_to;
        page_to = 0xbb80;
        page_draw = page_shown;
        page_from = page_shown;
        page_copy();
        if (musicon)
            music_pause();
        voices_reset();
        msgbox("PAUSED", 0);
        if (ukey88cd0 == 0xc5)
            while (ukey88cd0 == 0xc5)
                ;
        ukey88cd0 = 0;
        if (ukey88cd0 == 0)
            while (ukey88cd0 == 0)
                ;
        page_from = 0xbb80;
        page_draw = page_shown;
        page_to = page_shown;
        page_copy();
        page_from = save_b;
        page_to = save_c;
        page_draw = save_a;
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
 * (placed[], 9/6/3 .. 15/12/9 points by class v88bb2) and go to race_results; a kart that fails
 * to qualify (place > 3) loses a life (f6c) and gets the TRY AGAIN menu. Demo record (v7d998 1)
 * and playback (2, 3; v88c8e picks the shown record) are inlined (demo_rec, demo_play). Esc
 * gives the in-race menu (BACK TO RACE / LEAVE RACE / SAVE AND QUIT / RESTART RACE).
 * MATCH since 2026-12-24. The lines `if (i) ;`, `if (j) ;`, `if (sel) ;` and `sel = sel` are stand-ins without code: they change the
 * order of equal values in the compiler's sort (findings/compiler.md "race_run"), which picks EAX or EDX in the camera sum
 * 0x30b0c, the lap compare 0x3161d and the path walk. What the author had there instead is not known. `placed[10]` is sized from the frame:
 * its base is [esp+0x28] at 0x30192, the two scalar slots are [esp+0x3c] and [esp+0x40]. */
#pragma pack(1)
struct rsave {
    int myplayer, other, laps, cls, metal, track;
    int f1e[8];
    int seat[8];
    int f5a0, face0, hits0, f5a1, face1, hits1;
    int pad;
};
#pragma pack()
extern struct rsave rsave774e8[2];
#pragma aux rsave774e8 "_arr774e8"
extern int iv7ecb0;
#pragma aux iv7ecb0 "_v7ecb0"
extern short v88ca8, v88b62, v88b64, w774e2;
#pragma aux w774e2 "_v774e2"
extern int v7ed18, v7ed58, v7ed54, v7ed50, v7ea64, v7ea6c, v7ec4c, v7ebac;
extern int ctl775cc, ctl77558, ctl774e4;
extern short ctl775d8, ctl775dc, ctl775d6, ctl775da;
extern char key88cd1, v88ce1;
extern short v88c92, v88c94;
extern int v7c654;
extern unsigned char v7b6e1, v7b6e3;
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
    v7ecc4 = 0;
    v7ed20 = 0x440;
    v7ed1c = 0x440;
    if (!netvoices && !twoplayer && !splitscreen && v88bb2 != 4)
        v88ca8 = 1;
    if (v88ca0 && (v88bde || v7d998 == 2 || twoplayer || netvoices))
        v88ca0 = 0;
    first = 1;
    kart7d5c0 = karts;
    kart7d5bc = &karts[1];
    curkart = kart7d5c0;
    curkart->f6c = 3;
    curkart++;
    curkart->f6c = 3;
    fn_16ca0();
    nplayers = 7;
    if (twoplayer)
        nplayers = 1;
    if (splitscreen) {
        if (splitscreen == 2)
            nplayers = 7;
        else
            nplayers = 1;
    }
    if (!twoplayer && !v7d998 && v88bb2 == 4)
        nplayers = 0;
    if (netvoices)
        nplayers = 7;
    if (twoplayer || netvoices)
        music_start(v7eb00, 1);
    if (!twoplayer && !netvoices && !netgame && v88bb2 != 4) {
        k = splitscreen != 0;
        rsave774e8[k].myplayer = myplayer;
        rsave774e8[k].other = v88c6a;
        rsave774e8[k].laps = nlaps;
        rsave774e8[k].cls = v88bb2;
        rsave774e8[k].metal = v88bb6;
        rsave774e8[k].track = v88b88;
        for (j = 0; j < 8; j++) {
            rsave774e8[k].f1e[j] = players[j].f1e;
            rsave774e8[k].seat[j] = v70720[j];
        }
        rsave774e8[k].f5a0 = cars[0].f5a;
        rsave774e8[k].face0 = cars[0].face;
        rsave774e8[k].hits0 = cars[0].fc0;
        rsave774e8[k].f5a1 = cars[1].f5a;
        rsave774e8[k].face1 = cars[1].face;
        rsave774e8[k].hits1 = cars[1].fc0;
    }
restart:
    if (v7d998) {
        for (i = 0; i <= 1; i++) {
            cars[i].f5a = 0;
            cars[i].face = 0;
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
    karts[0].f56 = 0;
    karts[1].f56 = 0;
    v88c9e = 0;
    v88c8c = 0;
    v88b7e = 0;
    curkart = kart7d5c0;
    if (!twoplayer && !netvoices) {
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
        karts[0].fac = 8;
        karts[1].fac = 8;
    } else {
        karts[0].fac = 1;
        karts[1].fac = 1;
    }
    for (v88b72 = 0; v88b72 <= 0x17; v88b72++) {
        if (twoplayer || splitscreen || netvoices) {
            cars[v88b72].f5a = 0;
            cars[v88b72].face = 0;
        }
        karts[v88b72].f86 = -1;
        karts[v88b72].f2e = 0;
        *(int *)&karts[v88b72].f2a = 0;
        karts[v88b72].fa2 = 0;
        karts[v88b72].fb4 = 0;
        karts[v88b72].fb2 = 0;
        karts[v88b72].fe4 = 0;
        karts[v88b72].fb0 = 0;
        karts[v88b72].fa6 = 0;
        karts[v88b72].fa8 = 0;
        karts[v88b72].fa4 = 0;
        karts[v88b72].faa = 0;
        karts[v88b72].fb8 = 0;
        karts[v88b72].fbc = 0;
        karts[v88b72].fc0 = 0;
        karts[v88b72].fdc = 0;
        karts[v88b72].f100 = 0;
        karts[v88b72].fe8 = 0;
        karts[v88b72].fec = 0;
        karts[v88b72].f8e = 0;
        karts[v88b72].f06 = 0;
        karts[v88b72].f7e = 0;
        karts[v88b72].f28 = 0;
        karts[v88b72].f80 = 0;
        karts[v88b72].f7c = 0;
        karts[v88b72].f44 = 0;
        karts[v88b72].f5a = 0;
        karts[v88b72].f5c = 0;
        karts[v88b72].f5e = 0;
        karts[v88b72].f46 = 0;
        karts[v88b72].f48 = 0;
        karts[v88b72].f4a = sparkdata;
        karts[v88b72].f0a = 0;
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
        v88b7e = v88b72;
        curkart->f1a = 2;
        curkart->f00 = 0;
        curkart->f18 = 0;
        curkart->f1c = 2;
        curkart->f4e = tb7b518[curkart->f1a] + v88b7e;
        curkart++;
    }
    v88b7e = 0;
    curkart = kart7d5c0;
    v88b3a = 0;
    v88b38 = 0;
    v88b50 = 0;
{ int *t_ = (int *)v7d6a0; t_ += curpos * 2; v7d690 = t_; }
    vec_x = *v7d690++;
    vec_y = *v7d690--;
    curkart = kart7d5c0;
    for (v88b72 = 0; v88b72 <= 1; v88b72++) {
        curkart->f68 = 0;
        curkart->f22 = 0;
        curkart->f24 = 0;
        curkart->f3a = 0;
        curkart->f36 = 0;
        curkart->f3c = 0;
        curkart->f20 = 0;
        curkart->f26 = 0;
        curkart->f54 = 0;
        curkart->f52 = 0;
        curkart->f42 = 0;
        curkart->f26 = tbl7e730[curkart->f26];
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
    if (splitscreen)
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
    if (splitscreen) {
        v88ca2 = view_x + 0x14;
        v88ca6 = view_y;
    }
    if (twoplayer || splitscreen) {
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
        if (key88ccd) {
            screenshot();
            if (key88ccd)
                while (key88ccd)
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
        if ((karts[v88b72].fe0 & 4) || (karts[v88b72].fe0 & 0x10) || (karts[v88b72].fe0 & 8))
            cars[v88b72].f5a = 0x63;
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
                p7d86c = arr79a28;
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
                draw_faces();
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
            curkart->f52++;
            if (curkart->f52 > 4)
                curkart->f52 = 4;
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
        curkart->f52 = 0;
        view_x = v88c92 - 0x84;
        view_y = v88c94;
        curpos = 0x1e0;
        optclock = oldclock;
    }
    joy88b40 = 0;
    key88cd1 = 0;
    v88ce1 = 0;
    v88ce0 = 0;
    v88cdf = 0;
    if (twoplayer || splitscreen) {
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
        curkart->fae = map_at(v88b68, v88b6a);
        curkart->f36 = surfs[surf_class].f120;
        curkart->f3a = surfs[surf_class].f124;
        curkart->f6e = -1;
        sp = &surfs[surf_class];
        curkart->f76 = sp;
        curkart->f72 = sp;
        curkart->f56 = surf_class;
        v7d89c = sp;
        curkart = kart7d5c0;
    }
    if (twoplayer || splitscreen || netvoices)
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
    curkart->fae = map_at(v88b68, v88b6a);
    curkart->f36 = surfs[surf_class].f120;
    curkart->f3a = surfs[surf_class].f124;
    curkart->f6e = -1;
    sp = &surfs[surf_class];
    curkart->f76 = sp;
    v7d89c = sp;
    v7ed18 = surf_class;
    curkart->f72 = sp;
    curkart->f56 = surf_class;
    if (!netvoices) {
for (v88b72 = 0; v88b72 <= nplayers; v88b72++) {
if (v88b72) {
players[v88b72].cell = map_at(players[v88b72].x, players[v88b72].y);
players[v88b72].f0a = tbl7e730[players[v88b72].f0a];
players[v88b72].f08 = tbl7e730[players[v88b72].f08];
if (curkart->f36) {
players[v88b72].f0a -= curkart->f36 * players[v88b72].f0a >> 16;
{ int t_ = players[v88b72].f08; t_ -= curkart->f36 * t_ >> 16; players[v88b72].f08 = t_; }
}
}
}
    }
    for (v88b72 = 0; v88b72 <= 1; v88b72++)
        karts[v88b72].fb2 = 0;
    curkart = kart7d5c0;
    for (v88b72 = 0; v88b72 <= 1; v88b72++) {
        v88b7e = v88b72;
        curkart->f00 = 0;
        curkart->f1a = 2;
        curkart->f18 = 0;
        curkart->f1c = 2;
        { int a_ = curkart->f1a * 8; curkart->f4e = (int *)((char *)tb7b518 + a_) + v88b7e; }
        curkart++;
    }
    v88b7e = 0;
    curkart = kart7d5c0;
    ticks = 0;
    ticks2 = 0;
    if (v88c38) {
        v88c44 = 1;
        v7eba8 = 0;
    }
    for (v88b72 = 0; v88b72 <= 1; v88b72++) {
        v88b7e = v88b72;
        curkart->f00 = 0;
        curkart->f1a = 2;
        curkart->f18 = 0;
        curkart->f1c = 2;
        { int t_ = v88b7e * 4; int a_ = curkart->f1a * 8 + (int)tb7b518; curkart->f4e = (int *)(t_ + a_); }
        curkart++;
    }
    v88b7e = 0;
    curkart = kart7d5c0;
    if (!v7d998) {
        if (!twoplayer && !v88ca8 && !netvoices)
            music_start(v7eb00, 1);
    } else {
        demo_start();
        if (v7d998 == 2 && cursong != v7c654)
            music_start(v7c654, 1);
    }
    if (netgame)
        v7ea5c = 0xc;
    for (k = 0; k < 2; k++)
        cars[k].sndhandle = -1;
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
        if (net88c14)
            goto out;
    } else if (key88cd0 == 1)
        v88cec = 1;
    else
        v88cec = 0;
    if (!v7ed6c) {
        v7ed6c = 1;
        view_box();
        if (v7eb80)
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
        v7d8a4 = v7d8ac;
        ctl_setup(0);
        buttons_poll();
        if (twoplayer || splitscreen) {
            v7ed90 = ukey88cd0;
            if (v7ed90 >= 0x3b && v7ed90 <= 0x40)
                v88ce0 = v7ed90 - 0x3a;
            else
                v88ce0 = 0;
            if (!netgame) {
                if (!cfg7712c) {
                    key88cc4 = joy88b44;
                    key88cc5 = joy88b46;
                } else if (cfg77128w)
                    goto keys;
                joy88b44 = (unsigned char)v7b6e1;
                joy88b46 = (unsigned char)v7b6e3;
            }
        }
    keys:
        if (v7b6d9)
            key88cd5 = 1;
        if (v7b6db)
            key88cdd = 1;
    }
    if ((twoplayer || splitscreen) && page_draw == 0x3e80) {
        crash = 0;
        if (karts[0].f7e || karts[1].f7e) {
            if (karts[0].f7e && karts[1].f7e) {
                if (splitscreen)
                    strcpy(buf, "WHAT A CRASH!");
                else
                    strcpy(buf, "THAT WAS A DOUBLE KILL!");
                if (players[0].f56 > 0xc && players[1].f56 > 0xc)
                    crash = 1;
            } else {
                if (karts[0].f7e && players[0].f56 > 0xc) {
                    strcpy(buf, pnames[myplayer]);
if (j) ;
                    
                    strcat(buf, " HAS BEEN WAXED!");
                    crash = 1;
                }
                if (karts[1].f7e && players[1].f56 > 0xc) {
                    strcpy(buf, pnames[v88c6a]);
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
                if (splitscreen)
                    goto restart;
                if (karts[0].f7e)
                    cars[1].fc0++;
                if (karts[1].f7e)
                    cars[0].fc0++;
                if (cars[0].fc0 >= hits_target || cars[1].fc0 >= hits_target)
                    crash = 2;
                if (crash == 2) {
                    voices_reset();
                    overall_winner();
                    for (k = 0; k < 2; k++)
                        cars[k].fc0 = 0;
                    goto out;
                }
                karts[0].f6c = 3;
                karts[1].f6c = 3;
                goto restart;
            }
        }
    }
    if (v88c42 == 4 && (j = v7e72c, ticks2 - j) >= 0xd && page_draw == 0x3e80) {
        page_from = 0;
        page_to = 0x3e80;
        page_copy();
        if (!v7d998)
            curkart->f6c--;
        f29e0c();
        if (!curkart->f6c)
            goto out;
        goto restart;
    }
    if (splitscreen && (karts[0].fb2 == nlaps + 1 || karts[1].fb2 == nlaps + 1)) {
        if (v88b88 == 5)
            w88c08 = 0;
        else
            w88c08 = 3;
        for (v88b72 = 0; v88b72 <= 0x2ff; v88b72++)
            v7d858[v88b72] = p7d718[v88b72];
        v7d854 = v7d858;
        voices_reset();
        for (v88b72 = 0; v88b72 <= nplayers; v88b72++)
            players[v88b72].f1e +=(karts[v88b72].fac + 9) - (karts[v88b72].fac + karts[v88b72].fac);
        v7ec80 = 0;
        race_results();
        return;
    }
    if (curkart->fb2 == nlaps + 1 && !v88c3c && !v88c42 && !splitscreen) {
        if (v88bb2 == 4) {
            v7eccc = 0;
            for (v88c3c = 0; v88c3c <= 5; v88c3c++)
                v7eccc += laptimes[v88c3c];
        } else
            v7eccc = racetime;
        players[v88b7e].f5c = 0;
        curkart->f44 = 0;
        curkart->f24 = 0;
        curkart->f22 = 0;
        curkart->f3c = 0;
        curkart->f20 = 0;
        v88c3c = 1;
        curkart->fb4 = 0;
        v7ea64 = ticks;
        if ((short)players[0].place >= 1 && (short)players[0].place <= 3) {
            v88c5c = 0;
            v88c36 = 0xa;
            curkart->f4e = (int *)lit7b378;
            v88c9c = 0;
            voice_play(0x11);
        } else {
            v88c5a = 0;
            v88c36 = 0xd;
            curkart->f4e = (int *)lit7b238;
        }
        curkart->f18 = v88c36;
        v88c3a = 0;
        curkart->f32 = ticks2;
    }
    if (v88c3c) {
        switch (v88bb2) {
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
        if (finished >= 3 || v88bb2 == 4) {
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
                    curkart->f6c--;
                    f29e0c();
                    if (curkart->f6c || (v88b88 != 5 && !v7ec80)) {
                        if (!curkart->f6c)
                            goto out;
                        page_from = 0;
                        page_to = 0x3e80;
                        page_copy();
                        ticks = 0;
                        ticks2 = 0;
                        w88c98 = 0;
                        if (!netgame && v88bb2 != 4 && !v7edb0 && !v7ec80) {
                            strcpy(mrows[2], " LEAVE RACE     ");
                            strcpy(mrows[3], " SAVE AND QUIT  ");
                            w88c98 = 1;
                        } else
                            strcpy(mrows[2], " LEAVE RACE     ");
                        if (v88b88 != 5)
                            strcpy(mnames, " TRY TO QUALIFY ");
                        else
                            strcpy(mnames, " TRY AGAIN      ");
                        if (w88c98) {
                            short r_ = menu(3, 0, 1, 0);
                            v7ecc4 = 2;
                            key88cc3 = 0;
                            key88ccc = 0;
                            key88cc4 = 0;
                            key88cc5 = 0;
                            key88cc6 = 0;
                            key88cc7 = 0;
                            v88cdf = 0;
                            v88ce0 = 0;
sel = r_; if (i) ;
                            key88cd5 = 0;
                            key88cdd = 0;
                            key88cd6 = 0;
                            key88cd3 = 0;
                            joy88b40 = 0;
                            joy88b42 = 0;
                            joy88b44 = 0;
                            joy88b46 = 0;
                            v88cec = 0;
                            if (r_ == 3) {
                                if (splitscreen) {
                                    ctl775cc = splitscreen;
                                    ctl775d8 = v7ee5a;
                                    ctl77558 = 1;
                                    ctl775dc = v7ecb4;
                                } else {
                                    ctl775d6 = v7ee5a;
                                    ctl774e4 = 1;
                                    ctl775da = v7ecb4;
                                }
                                save_config(0);
                                return;
                            }
                            w88c98 = 0;
                        } else {
                            sel = menu(2, 0, 1, 0);
                            v7ecc4 = 2;
                            key88cc3 = 0;
                            key88ccc = 0;
                            key88cc4 = 0;
                            key88cc5 = 0;
                            key88cc6 = 0;
                            key88cc7 = 0;
                            if (sel) ;
                            key88cd5 = 0;
                            key88cdd = 0;
                            key88cd6 = 0;
                            key88cd3 = 0;
                            joy88b40 = 0;
                            joy88b42 = 0;
                            joy88b44 = 0;
                            joy88b46 = 0;
                            v88ce0 = 0;
                            v88cdf = 0;
                            v88cec = 0;
                        }
                        sprptr = p6a980;
                        spr_h = v88c00;
                        spr_w = v88bee;
                        page_draw = 0;
                        spr_x = v88bf0;
                        sprptr += 0x6400;
                        spr_y = v88bf2;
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
                            v7eb54 = p6a980;
                            horizon_upload();
                        }
                         { short c_ = sel; sel = c_; } if (sel == 2)
                            goto out;
                        goto restart;
                    }
                }
                for (v88b72 = 0; v88b72 <= 7; v88b72++)
                    players[v88b72].f1e += placed[v88b72];
                page_from = 0;
                v7ed5c = players[0].f1e;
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
                if (v88bb2 != 4) {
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
                if (twoplayer || splitscreen || v7d998 || netvoices)
                    goto out;
                v88cec = 0;
                trial_book(v88bb6 + v7ecb4, v88b88, 1);
                v88cec = 0;
                return;
            }
        }
    }
    if (v7d998) {
        if (v7d998 == 1) {
            netkeys_pack();
            v88cca = v88cf0;
            fwrite(&v88cca, 1, 1, v7eb68);
            if (v88cec) {
                v7d998 = 0;
                fclose(v7eb68);
                return;
            }
        } else {
            if (ukey88cd0 == 1) {
                v7ec68 = 1;
                return;
            }
            go = 0;
            if (v7d998 == 2) {
                if (key_down || key88cd3 || key_select || joy88b40 || key88cdd) {
                    if (v88c8e < w88c9a) {
                        go = 1;
                        v88c8e++;
                    }
                }
                if (key_up || key88cd6 || key88cd5) {
                    if (v88c8e > 1) {
                        go = 1;
                        v88c8e--;
                    }
                }
                if (go) {
                    pcx_load((char *)&rec7c208[v88c8e], 1);
                    v88b4a = 0;
                    if (i) ;
                    p7d714 = p6a97c;
                    sel = page_draw;
                    page_draw = 0x7d00;
                    pcx_blit();
                    page_draw = sel;
                }
            }
            v88cca = v88cef = demo7d9a0[v7d994].k;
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
            if (key88cd3 && !joy88b44)
                joy88b44 = 1;
            if (key88cd6 && !joy88b46)
                joy88b46 = 1;
        }
        if ((twoplayer || (splitscreen && !netgame)) && w774e2 && !cfg7712c) {
            if (v7ed70 && !key88cc6)
                key88cc6 = 1;
            if (v7ed88 && !key88cc7)
                key88cc7 = 1;
        }
    }
    if (v88cec && !v88c3c && !curkart->f7e && !v88c42 && page_draw == 0x3e80) {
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
        if (!twoplayer && !netvoices) {
            strcpy(mnames, " BACK TO RACE  ");
            if (!netgame && v88bb2 != 4 && !v7edb0 && !v7ec80) {
                strcpy(mrows[2], " LEAVE RACE    ");
                strcpy(mrows[3], " SAVE AND QUIT ");
                w88c98 = 1;
            } else
                strcpy(mrows[2], " LEAVE RACE    ");
        } else {
            strcpy(mnames, " BACK TO ZONE   ");
            strcpy(mrows[2], " LEAVE ZONE     ");
        }
        if (w88c98)
            strcpy(mrows[4], " RESTART RACE  ");
        else
            strcpy(mrows[3], " RESTART RACE  ");
        if (!twoplayer && !netvoices) {
            v88b72 = (curkart->f6c != 1) + 2;
            if (w88c98) {
                if (curkart->f6c == 1)
                    v88b72 = 3;
                else
                    v88b72 = 4;
            }
        } else
            v88b72 = 2;
        sel = menu(v88b72, 0, 1, 0);
        v7ecc4 = 2;
        if (netgame && net88c14) {
            fn_1c068();
            msgbox("EXCESSIVE ERRORS!", 0);
            ticks = 0;
            ticks2 = 0;
            while (ticks <= 0x12c)
                ;
            fn_1c0ac();
            return;
        }
        key88cd5 = 0;
        key88cdd = 0;
        key88cd6 = 0;
        key88cd3 = 0;
        joy88b40 = 0;
        joy88b42 = 0;
        joy88b44 = 0;
        joy88b46 = 0;
        key88cc3 = 0;
        key88ccc = 0;
        key88cc4 = 0;
        key88cc5 = 0;
        key88cc6 = 0;
        key88cc7 = 0;
        sprptr = p6a980;
        v88ce0 = 0;
        spr_h = v88c00;
        v88cdf = 0;
        spr_w = v88bee;
        v88cec = 0;
        page_draw = 0;
        spr_x = v88bf0;
        sprptr += 0x6400;
        spr_y = v88bf2;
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
            v7eb54 = p6a980;
            horizon_upload();
        }
        if (w88c98) {
            if (sel == 3) {
                if (splitscreen) {
                    ctl775cc = splitscreen;
                    ctl775d8 = v7ee5a;
                    ctl77558 = 1;
                    ctl775dc = v7ecb4;
                } else {
                    ctl775d6 = v7ee5a;
                    ctl774e4 = 1;
                    ctl775da = v7ecb4;
                }
                save_config(0);
                return;
            }
            w88c98 = 0;
        }
        if (sel == 2)
            goto out;
        if (sel == 3 || sel == 4) {
            if (!twoplayer && !splitscreen && !netvoices)
                curkart->f6c--;
            f29e0c();
            if (!curkart->f6c)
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
    if (twoplayer || splitscreen) {
        view2_in();
        v88ce0 = v88cdf;
        if (i) ;
        key88cd5 = key88cc3;
        key88cdd = key88ccc;
        joy88b40 = (unsigned char)key88cc4;
        joy88b42 = (unsigned char)key88cc5;
        joy88b44 = (unsigned char)key88cc6;
        joy88b46 = (unsigned char)key88cc7;
        kart_buttons();
        kart_frame();
        players[1].x = v88b68;
        players[1].y = v88b6a;
        view2_save();
        kart_fire();
        view2_out();
        if (splitscreen && v88c44 == 2) {
            cpu_drive();
            car_laps();
        }
    } else if (v88c44 == 2) {
        cpu_drive();
        if (!netvoices)
            car_laps();
    }
    shots_move();
    goto loop;
out:
    ;
}

