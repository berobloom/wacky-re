/* link.c: starting a link, and the demos */

/* 0x1dac0: no weapons. Nobody calls it */
void karts_clear(void)
{
    short i;

    for (i = 0; i <= 1; i++) {
        karts[i].ammo = 0;                     /* +0x5a first, then the inc, then .face */
        karts[i].weapon = 0;
    }
}

/* 0x1dae8: opens the serial port with the settings */
void link_open(void)
{
    char num[0x2c];                   /* itoa's buffer */
    char msg[0x28];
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
    itoa(com_port, num, 10);            /* overwritten below when comdelay is set */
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
    wait_or_key(0x88);
    while (com_getc_x() != -1)
        ;
    comopen = 1;
}

/* 0x1dca0: waits until the modem says CONNECT. 0: Esc */
int wait_connect(void)
{
    int ok;

    page_draw_kept = page_draw;
    page_from_kept = page_from;
    page_to_kept = page_to;
    page_to = PAGE_KEEP;
    page_draw = page_shown;
    page_from = page_shown;
    page_copy();
    msgbox("WAITING FOR CONNECT", 0);
    ok = com_waitfor("CONNECT");
    if (ok) {
        page_from = PAGE_KEEP;
        page_draw = page_shown;
        page_to = page_shown;
        page_copy();
        page_from = page_from_kept;
        page_to = page_to_kept;
        page_draw = page_draw_kept;
        page_draw_kept = page_draw;
        page_from_kept = page_from;
        page_to_kept = page_to;
        page_to = PAGE_KEEP;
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
        } while (ticks < 136);
        page_from = PAGE_KEEP;
        page_draw = page_shown;
        page_to = page_shown;
        page_copy();
        page_from = page_from_kept;
        page_to = page_to_kept;
        page_draw = page_draw_kept;
        return 1;
    }
    if (sendfail || !ok) {
        page_from = PAGE_KEEP;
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
    char cmd[0x2c];
    char msg[0x28];
    char c[2];
    unsigned i;

    i = 0;
    strcpy(msg, "DIALING ");
    strcat(msg, phone);
    c[1] = 0;
    strcpy(cmd, modemdial);
    for (; i < strlen(phone); i++) {
        if (phone[i] != ' ') {
            c[0] = phone[i];
            strcat(cmd, c);
        }
    }
    page_draw_kept = page_draw;
    page_from_kept = page_from;
    page_to_kept = page_to;
    page_to = PAGE_KEEP;
    page_draw = page_shown;
    page_from = page_shown;
    page_copy();
    msgbox(msg, 0);
    while (com_getc_x() != -1)
        ;
    wait_or_key(0x110);
    sendstr(cmd);
    wait_or_key(272);
    page_from = PAGE_KEEP;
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
    page_draw_kept = page_draw;
    page_from_kept = page_from;
    page_to_kept = page_to;
    page_to = PAGE_KEEP;
    page_draw = page_shown;
    page_from = page_shown;
    page_copy();
    msgbox("WAITING FOR CALL....", 0);
    while (1) {                       /* `for (;;)` + `if (x)` costs one instruction */
        if (com_waitfor("RING") != 0) {
        page_from = PAGE_KEEP;
        page_draw = page_shown;
        page_to = page_shown;
        page_copy();
        page_from = page_from_kept;
        page_to = page_to_kept;
        page_draw = page_draw_kept;
        page_draw_kept = page_draw;
        page_from_kept = page_from;
        page_to_kept = page_to;
        page_to = PAGE_KEEP;
        page_draw = page_shown;
        page_from = page_shown;
        page_copy();
        msgbox("ANSWERING CALL...", 0);
        sendstr("ATA");
        page_from = PAGE_KEEP;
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
    page_from = PAGE_KEEP;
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
    char set[0x14];
    char num[0x14];
    int i;
    int detail_was, engine_was;
    short k;

    resume_game = 0;
    kid_mode = 0;
    switch (mode) {
    case 1:
        demo_cup = 2;
        strcpy(set, "OR");
        demo_race = 2;
        demo_count = 11;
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
    for (i = 1; i <= demo_count; i++) {
        itoa(i, num, 10);
        strcpy(demo_pics[i].name, set);
        strcat(demo_pics[i].name, num);
        strcat(demo_pics[i].name, ".PCX");
    }
    demo_state = (mode == 3) + 2;
    pcx_skip = 0;
    detail_was = detail_full;
    engine_was = engine;
    detail_full = 2;
    engine = ENGINE_FAST;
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
        song_turn = 0;
        MATCH_CUT(mode);
        nlaps = 10;
        cpu_top = 89;
        shoot_out = 0;
        two_race = 0;
        from_cup_menu = 0;
        escaped = 0;
        demo_quit = 0;
        race_class = AMATEUR;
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
        race_next = 0;
        race_load();
        countplays = 1;
        race_run();                     /* the race */
        countplays = 0;
        voices_reset();
        if (++demo_player > 7)
            demo_player = 0;
        palptr = screen_pal;
        getpalette();
        fade_out(screen_pal);
        pcx_load("CHECK.PCX", 0);
        if (demo_quit != 0)
            break;
        if (++demo_race > 5)
            break;
        pcx_skip = 0;
        page_draw = PAGE_ONE;
        pcx_src = screen0;
        pcx_blit();
        page_to = PAGE_TWO;
        page_draw = PAGE_ONE;
        page_from = PAGE_ONE;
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
    detail_full = detail_was;
    engine = engine_was;
    detail_lvl = detail_full;
    race_engine = engine;
}

