/* link.c: starting a link, and the demos */

/* 0x1dac0: no weapons. Nobody calls it */
void karts_clear(void)
{
    short i;                                  /* EDX: movsx eax,dx / cmp dx,1 */

    for (i = 0; i <= 1; i++) {
        karts[i].ammo = 0;                     /* +0x5a first, then the inc, then .face (0x183a7-0x183b1) */
        karts[i].weapon = 0;
    }
}

/* 0x1dae8: opens the serial port with the settings */
void link_open(void)
{
    char num[0x2c];                   /* esp+0x00: itoa's buffer */
    char msg[0x28];                   /* esp+0x2c */
    int irq, port;

    if (musicon) {
        musicpaused = 1;
        music_pause();
        screen_keep();
        msgbox("MUSIC PAUSED", 0);
        ticks = 0;
        ticks2 = 0;
        while (ticks <= 300)
            ;
        screen_back();
    }
    port = comports[com_port].port;
    irq = comports[com_port].irq;
    itoa(com_port, num, 10);            /* 0x1db72, overwritten below when comdelay is set */
    if (comdelay) {
        itoa(comdelay, num, 10);
        strcpy(msg, "INTERBYTE DELAY IS SET TO ");
        strcat(msg, num);
        screen_keep();
        msgbox(msg, 0);
        ticks = 0;
        ticks2 = 0;
        while (ticks <= 300)
            ;
        screen_back();
        TS_SetTaskRate(comtask, 1000);
    }
    com_open(port, irq, link_baud, com_port);
    wait_or_key(0x88);                /* 0x1dc41-0x1dc7d, inlined */
    while (com_getc_x() != -1)
        ;
    comopen = 1;
}

/* 0x1dca0: waits until the modem says CONNECT. 0: Esc */
int wait_connect(void)
{
    int ok;

    page_draw_kept = page_draw;                   /* screen_keep, inline */
    page_from_kept = page_from;
    page_to_kept = page_to;
    page_to = 48000;
    page_draw = page_shown;
    page_from = page_shown;
    page_copy();
    msgbox("WAITING FOR CONNECT", 0);
    ok = com_waitfor("CONNECT");
    if (ok) {
        page_from = 48000;                /* screen_back, inline */
        page_draw = page_shown;
        page_to = page_shown;
        page_copy();
        page_from = page_from_kept;
        page_to = page_to_kept;
        page_draw = page_draw_kept;
        page_draw_kept = page_draw;               /* screen_keep, inline */
        page_from_kept = page_from;
        page_to_kept = page_to;
        page_to = 48000;
        page_draw = page_shown;
        page_from = page_shown;
        page_copy();
        msgbox("CONNECTED", 0);
        ticks = 0;
        ticks2 = 0;
        do {
            if (last_scan == KEY_ESC && connected) {
                sendfail = 1;
                break;
            }
        } while (ticks < 0x88);
        page_from = 48000;                /* screen_back, inline */
        page_draw = page_shown;
        page_to = page_shown;
        page_copy();
        page_from = page_from_kept;
        page_to = page_to_kept;
        page_draw = page_draw_kept;
        return 1;
    }
    if (sendfail || !ok) {
        page_from = 48000;                /* screen_back, inline */
        page_draw = page_shown;
        page_to = page_shown;
        page_copy();
        page_from = page_from_kept;
        page_to = page_to_kept;
        page_draw = page_draw_kept;
        screen_keep();
        msgbox("ESCAPE CANCELLED WAIT", 0);
        ticks = 0;
        ticks2 = 0;
        while (ticks <= 300)
            ;
        screen_back();
    }
    return 0;
}

/* 0x1deb0: calls the number. 0: Esc */
int dial(void)
{
    char cmd[0x2c];                   /* esp+0x00 */
    char msg[0x28];                   /* esp+0x2c */
    char c[2];                        /* esp+0x54 */
    unsigned i;                       /* EDX; jb against strlen (0x1df71) */

    i = 0;                            /* first: the game's xor edx,edx sits in the strcat (0x1decc) */
    strcpy(msg, "DIALING ");
    strcat(msg, phone);
    c[1] = 0;                         /* before the copy: the game's store is in its unit (0x1defb) */
    strcpy(cmd, modemdial);
    for (; i < strlen(phone); i++) {
        if (phone[i] != ' ') {
            c[0] = phone[i];
            strcat(cmd, c);
        }
    }
    page_draw_kept = page_draw;                   /* screen_keep, inline */
    page_from_kept = page_from;
    page_to_kept = page_to;
    page_to = 48000;
    page_draw = page_shown;
    page_from = page_shown;
    page_copy();
    msgbox(msg, 0);
    while (com_getc_x() != -1)
        ;
    wait_or_key(0x110);               /* 0x1dfcf-0x1e00b, inlined */
    sendstr(cmd);
    wait_or_key(0x110);
    page_from = 48000;                    /* screen_back, inline */
    page_draw = page_shown;
    page_to = page_shown;
    page_copy();
    page_from = page_from_kept;
    page_to = page_to_kept;
    page_draw = page_draw_kept;
    if (sendfail) {
        screen_keep();
        msgbox("CANCELLED", 0);
        ticks = 0;
        ticks2 = 0;
        while (ticks <= 300)
            ;
        screen_back();
        return 0;
    }
    return wait_connect();
}

/* 0x1e0f4: waits for a call. 0: Esc */
int answer_call(void)
{
    page_draw_kept = page_draw;                   /* screen_keep, inline */
    page_from_kept = page_from;
    page_to_kept = page_to;
    page_to = 48000;
    page_draw = page_shown;
    page_from = page_shown;
    page_copy();
    msgbox("WAITING FOR CALL....", 0);
    while (1) {                       /* `for (;;)` + `if (x)` costs one instruction */
        if (com_waitfor("RING") != 0) {   /* 0x1e14a; the failed wait goes to 0x1e234, after the return */
        page_from = 48000;                    /* screen_back, inline */
        page_draw = page_shown;
        page_to = page_shown;
        page_copy();
        page_from = page_from_kept;
        page_to = page_to_kept;
        page_draw = page_draw_kept;
        page_draw_kept = page_draw;                   /* screen_keep, inline */
        page_from_kept = page_from;
        page_to_kept = page_to;
        page_to = 48000;
        page_draw = page_shown;
        page_from = page_shown;
        page_copy();
        msgbox("ANSWERING CALL...", 0);
        sendstr("ATA");
        page_from = 48000;                    /* screen_back, inline */
        page_draw = page_shown;
        page_to = page_shown;
        page_copy();
        page_from = page_from_kept;
        page_to = page_to_kept;
        page_draw = page_draw_kept;
        return wait_connect();
        }
        if (sendfail != 0)
            break;
    }
    page_from = 48000;                    /* screen_back, inline (0x1e241) */
    page_draw = page_shown;
    page_to = page_shown;
    page_copy();
    page_from = page_from_kept;
    page_to = page_to_kept;
    page_draw = page_draw_kept;
    screen_keep();
    msgbox("CANCELLED", 0);
    ticks = 0;
    ticks2 = 0;
    while (ticks <= 300)
        ;
    screen_back();
    return 0;
}

/* 0x1e2cc: Nobody calls it */
void wins_clear(void)
{
    karts[0].wins = 0;
    karts[1].wins = 0;
}

void race_run(void);

/* 0x1e2e4: shows pictures and races that play themselves, until a key. mode 3: after a while without keys */
void demo_mode(int mode)
{
    char set[0x14];                   /* esp+0x00 */
    char num[0x14];                   /* esp+0x14 */
    int i;                            /* esp+0x2c */
    int s58, s5a;                     /* ESI, EDI: movsx loads (0x1e461) */
    short k;

    resume_game = 0;
    kid_mode = 0;
    switch (mode) {                   /* the tree 2 / <2 / 3 */
    case 1:
        demo_cup = 2;
        strcpy(set, "OR");
        demo_race = 2;
        demo_count = 0xb;
        break;
    case 2:
        demo_cup = 1;
        demo_race = 1;
        strcpy(set, "INT");
        demo_count = 8;
        break;
    case 3:
        demo_cup = 1;
        strcpy(set, "OR");
        demo_race = 2;
        demo_count = 1;
        break;
    }
    demo_no = 1;
    for (i = 1; i <= demo_count; i++) {   /* 0x1e397-0x1e44a, rec7c208[i] in EBP */
        itoa(i, num, 10);
        strcpy(rec7c208[i].f00, set);
        strcat(rec7c208[i].f00, num);
        strcat(rec7c208[i].f00, ".PCX");
    }
    demo_state = (mode == 3) + 2;
    pcx_skip = 0;
    s58 = detail_full;
    s5a = engine;
    detail_full = 2;
    engine = 1;
    {
        short fs;
        pcx_src = screen0;
        fs = page_draw;
        pcx_blit();
        page_draw = fs;
    }
    cup_offset = 0;
    detail_lvl = detail_full;
    race_engine = engine;
    for (;;) {
        duck_shoot = 0;
        v7ec90 = 0;
        link_game = 0;
        myplayer = demo_player;
        MATCH_CUT(mode);
        w88bce = 0;
        MATCH_CUT(mode);
        nlaps = 10;
        cpu_top = 0x59;
        shoot_out = 0;
        two_race = 0;
        v88c58 = 0;
        escaped = 0;
        v7ec68 = 0;
        race_class = 1;
        karts[0].wins = 0;
        karts[1].wins = 0;
        players[0].points = 0;           /* eight stores, no loop */
        players[1].points = 0;
        players[2].points = 0;
        players[3].points = 0;
        players[4].points = 0;
        players[5].points = 0;
        players[6].points = 0;
        players[7].points = 0;
        race_cup = demo_cup;
        cup_race = demo_race;
        strcpy(cls_name, "");
        for (k = 0; k <= 1; k++) {
            karts[k].ammo = 0;
            karts[k].weapon = 0;
        }
        grid_shuffle();
        w88c08 = 0;
        race_load();
        countplays = 1;
        race_run();                     /* the race */
        countplays = 0;
        voices_reset();
        if (++demo_player > 7)
            demo_player = 0;
        palptr = pal7d850;
        getpalette();
        fade_out(pal7d850);
        pcx_load("CHECK.PCX", 0);
        if (v7ec68 != 0)
            break;
        if (++demo_race > 5)
            break;
        pcx_skip = 0;
        page_draw = 0;
        pcx_src = screen0;
        pcx_blit();
        page_to = 0x3e80;
        page_draw = 0;
        page_from = 0;
        page_copy();
        page_show();
        if (key_f10_alias) {
            screenshot();
            while (key_f10_alias)
                ;
        }
        fade_in((unsigned char *)main_pal);
    }
    demo_state = 0;
    menu_fade = 1;
    detail_full = s58;
    engine = s5a;
    detail_lvl = detail_full;                  /* re-read as the setup does: movsx eax,di (0x1e6c0) */
    race_engine = engine;
}

