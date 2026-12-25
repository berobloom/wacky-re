/* ---- 0x1dac0, 39 bytes: clears the two words of fn_1832c's 0x1839c loop for both 0x104-byte
 * cars (.f5a at 0x6847a, .face at 0x68426). No caller in the image (no call, no stored address): dead code kept by
 * the linker, like fn_1c88c. Defined after fn_1832c, so -oe cannot inline it there. */
void fn_1dac0(void)
{
    short i;                                  /* EDX: movsx eax,dx / cmp dx,1 */

    for (i = 0; i <= 1; i++) {
        cars[i].f5a = 0;                     /* +0x5a first, then the inc, then .face (0x183a7-0x183b1) */
        cars[i].face = 0;
    }
}

/* The game calls com_getc at 0x1dc7f (not inlined): com_getc_x. */
/* ---- 0x1dae8, 437 bytes: opens the serial link (caller 0x20943 in fn_1f858). Pauses the music with
 * a "MUSIC PAUSED" box, shows "INTERBYTE DELAY IS SET TO n" when comdelay is set (then
 * TS_SetTaskRate(comtask, 1000)), opens COM v7ec50 with the port/IRQ of its comports[] record and the
 * baud link_baud, waits 0x88 ticks (wait_or_key, inlined), drains the receiver and sets comopen. */
struct comport { int port; int irq; int f08; };   /* 12 bytes, 0x77240 (0x1db4b-0x1db61) */
extern struct comport comports[];
extern int v7ec50;                    /* the COM port number: index of comports, com_open's ECX arg (0x1dc2e: WCC's 4th parameter) */

void link_open(void)
{
    char num[0x2c];                   /* esp+0x00: itoa's buffer */
    char msg[0x28];                   /* esp+0x2c */
    int irq, port;                    /* port esp+0x54, irq esp+0x58 (this order gives that): dword loads and stores (0x1db52-0x1db69),
                                     * the movsx word at 0x1dc24 is com_open's short parameters */

    if (musicon) {                    /* 0x1daf0 */
        musicpaused = 1;
        music_pause();
        screen_keep();
        msgbox("MUSIC PAUSED", 0);    /* 0x60048 */
        ticks = 0;
        ticks2 = 0;
        while (ticks <= 300)
            ;
        screen_back();
    }
    port = comports[v7ec50].port;     /* 0x1db4b-0x1db69 */
    irq = comports[v7ec50].irq;
    itoa(v7ec50, num, 10);            /* 0x1db72, overwritten below when comdelay is set */
    if (comdelay) {                   /* 0x1db77 */
        itoa(comdelay, num, 10);
        strcpy(msg, "INTERBYTE DELAY IS SET TO ");
        strcat(msg, num);
        screen_keep();
        msgbox(msg, 0);               /* 0x1dbdf */
        ticks = 0;
        ticks2 = 0;
        while (ticks <= 300)
            ;
        screen_back();
        TS_SetTaskRate(comtask, 1000);     /* 0x1dc1f */
    }
    com_open(port, irq, link_baud, v7ec50);   /* 0x1dc3c: WCC passes arg3 in EBX (baud = link_baud) and arg4 in ECX (0x1dc2e/0x1dc35) */
    wait_or_key(0x88);                /* 0x1dc41-0x1dc7d, inlined */
    while (com_getc_x() != -1)        /* 0x1dc7f */
        ;
    comopen = 1;                      /* 0x1dc8a */
}

/* ---- 0x1dca0, 527 bytes: waits for the modem's CONNECT (callers 0x1e0e5 in 0x1deb0, 0x1e22d in
 * 0x1e0f4). Returns 1 after a "CONNECTED" box, 0 with "ESCAPE CANCELLED WAIT" when the wait was
 * aborted. Like modem() above, the game has the screen_keep/screen_back pair inline five times here
 * (0x1dca1, 0x1dd03, 0x1dd47, 0x1ddc9, 0x1de25) and calls it at 0x1de6b and 0x1dea6. */
int wait_connect(void)
{
    int ok;

    save_a = page_draw;                   /* screen_keep, inline */
    save_b = page_from;
    save_c = page_to;
    page_to = 48000;
    page_draw = page_shown;
    page_from = page_shown;
    page_copy();
    msgbox("WAITING FOR CONNECT", 0);
    ok = com_waitfor("CONNECT");      /* 0x1dcf6 */
    if (ok) {
        page_from = 48000;                /* screen_back, inline */
        page_draw = page_shown;
        page_to = page_shown;
        page_copy();
        page_from = save_b;
        page_to = save_c;
        page_draw = save_a;
        save_a = page_draw;               /* screen_keep, inline */
        save_b = page_from;
        save_c = page_to;
        page_to = 48000;
        page_draw = page_shown;
        page_from = page_shown;
        page_copy();
        msgbox("CONNECTED", 0);       /* 0x1dd86 */
        ticks = 0;
        ticks2 = 0;
        do {
            if (aborted == 1 && connected) {
                sendfail = 1;
                break;
            }
        } while (ticks < 0x88);
        page_from = 48000;                /* screen_back, inline */
        page_draw = page_shown;
        page_to = page_shown;
        page_copy();
        page_from = save_b;
        page_to = save_c;
        page_draw = save_a;
        return 1;
    }
    if (sendfail || !ok) {            /* 0x1de14-0x1de1f */
        page_from = 48000;                /* screen_back, inline */
        page_draw = page_shown;
        page_to = page_shown;
        page_copy();
        page_from = save_b;
        page_to = save_c;
        page_draw = save_a;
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

/* ---- 0x1deb0, 578 bytes: dials (caller 0x209f1 in fn_1f858). Shows "DIALING <phone>", sends
 * modemdial + the digits of phone (spaces dropped, one strcat per character), waits 0x110 ticks
 * before and after sending, then returns wait_connect(), or 0 with "CANCELLED" when a wait was
 * aborted. The screen_keep/screen_back pair is written out on the main path and called on the cancel path
 * (as in modem and wait_connect). */
/* The game calls com_getc at 0x1dfc2 (not inlined): com_getc_x. */
extern char modemdial[];              /* 0x771bc, between modeminit and modemhangup (0x40 apart) */
extern char phone[];                  /* 0x7ebdc: the number to dial */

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
    save_a = page_draw;                   /* screen_keep, inline */
    save_b = page_from;
    save_c = page_to;
    page_to = 48000;
    page_draw = page_shown;
    page_from = page_shown;
    page_copy();
    msgbox(msg, 0);                   /* 0x1dfbd */
    while (com_getc_x() != -1)
        ;
    wait_or_key(0x110);               /* 0x1dfcf-0x1e00b, inlined */
    sendstr(cmd);                     /* 0x1e00f */
    wait_or_key(0x110);
    page_from = 48000;                    /* screen_back, inline */
    page_draw = page_shown;
    page_to = page_shown;
    page_copy();
    page_from = save_b;
    page_to = save_c;
    page_draw = save_a;
    if (sendfail) {                   /* 0x1e096 */
        screen_keep();
        msgbox("CANCELLED", 0);
        ticks = 0;
        ticks2 = 0;
        while (ticks <= 300)
            ;
        screen_back();
        return 0;
    }
    return wait_connect();            /* 0x1e0e5 */
}

/* ---- 0x1e0f4, 471 bytes: answers a call (caller 0x20a11 in fn_1f858). "WAITING FOR CALL....",
 * then com_waitfor("RING") until it succeeds or a wait is aborted (sendfail: "CANCELLED", 0);
 * on RING "ANSWERING CALL...", sends "ATA" and returns wait_connect(). */
int answer_call(void)
{
    save_a = page_draw;                   /* screen_keep, inline */
    save_b = page_from;
    save_c = page_to;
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
        page_from = save_b;
        page_to = save_c;
        page_draw = save_a;
        save_a = page_draw;                   /* screen_keep, inline */
        save_b = page_from;
        save_c = page_to;
        page_to = 48000;
        page_draw = page_shown;
        page_from = page_shown;
        page_copy();
        msgbox("ANSWERING CALL...", 0);   /* 0x1e1da */
        sendstr("ATA");
        page_from = 48000;                    /* screen_back, inline */
        page_draw = page_shown;
        page_to = page_shown;
        page_copy();
        page_from = save_b;
        page_to = save_c;
        page_draw = save_a;
        return wait_connect();
        }
        if (sendfail != 0)            /* 0x1e234 */
            break;
    }
    page_from = 48000;                    /* screen_back, inline (0x1e241) */
    page_draw = page_shown;
    page_to = page_shown;
    page_copy();
    page_from = save_b;
    page_to = save_c;
    page_draw = save_a;
    screen_keep();
    msgbox("CANCELLED", 0);
    ticks = 0;
    ticks2 = 0;
    while (ticks <= 300)
        ;
    screen_back();
    return 0;
}

/* ---- 0x1e2cc, 21 bytes: clears v684e0 and v685e4 (the pair classes_menu and fn_1832c clear inline).
 * No caller in the image: dead code kept by the linker. */
void fn_1e2cc(void)
{
    v684e0 = 0;
    v685e4 = 0;
}

/* MATCH (2026-12-23): 8 rows were instruction order in the store run at 0x1e4d2; a block cut on each
 * side of `w88bce = 0` gives the game's order. The cuts are stand-ins: the original had block ends there,
 * what made them is unknown (if/else with equal arms, a ternary, a one-pass loop, do-while: 1-8 rows).
 * pcx_blit takes no arguments (pushal..popal); page_draw is saved in a short (0x1e472). */
/* ---- 0x1e2e4, 1013 bytes: the demo races. mode 3 when the menus sit idle (idle_frames >= 500, callers
 * 0x1faaf/0x1fb04), mode 1 from a menu entry (0x20f48). The mode picks the picture set ("OR"/"INT",
 * rec7c208[1..n] = "<set><i>.PCX" for n = 11/8/1) and the starting group/class (v7ec5c, v7ec58).
 * Then, with detail_full/engine saved and forced to 2/1, it runs one single-player race (0x2fd8c with
 * countplays = 1) per pass, rotating the driver v7ec60 through 0-7, until a race sets v7ec68 or
 * v7ec58 passes 5. */
extern short w88c98, w88c9a, w88bce, w88c08;
extern int v7ec5c, v7ec58, v7ec60, v7ec90, v7ec68;
void race_run(void);

void demo_mode(int mode)              /* arg1 = eax, kept in esp+0x28 */
{
    char set[0x14];                   /* esp+0x00 */
    char num[0x14];                   /* esp+0x14 */
    int i;                            /* esp+0x2c */
    int s58, s5a;                     /* ESI, EDI: movsx loads (0x1e461) */
    short k;

    w88c98 = 0;
    kid_mode = 0;
    switch (mode) {                   /* 0x1e304: the tree 2 / <2 / 3 */
    case 1:
        v7ec5c = 2;
        strcpy(set, "OR");
        v7ec58 = 2;
        w88c9a = 0xb;
        break;
    case 2:
        v7ec5c = 1;
        v7ec58 = 1;
        strcpy(set, "INT");
        w88c9a = 8;
        break;
    case 3:
        v7ec5c = 1;
        strcpy(set, "OR");
        v7ec58 = 2;
        w88c9a = 1;
        break;
    }
    v88c8e = 1;
    for (i = 1; i <= w88c9a; i++) {   /* 0x1e397-0x1e44a, rec7c208[i] in EBP */
        itoa(i, num, 10);
        strcpy(rec7c208[i].f00, set);
        strcat(rec7c208[i].f00, num);
        strcat(rec7c208[i].f00, ".PCX");
    }
    v7d998 = (mode == 3) + 2;         /* 0x1e450-0x1e485 */
    pcx_skip = 0;
    s58 = detail_full;
    s5a = engine;
    detail_full = 2;
    engine = 1;
    {
        short fs;
        pcx_src = screen0;
        fs = page_draw;
        pcx_blit();    /* 0x1e49d */
        page_draw = fs;
    }
    cup_offset = 0;
    detail_lvl = detail_full;
    race_engine = engine;
    for (;;) {
        netvoices = 0;                /* 0x1e4d2 */
        v7ec90 = 0;
        net88c22 = 0;
        myplayer = v7ec60;
        if (mode)
            ;                         /* no code; ends the block, see the note */
        w88bce = 0;
        if (mode)
            ;
        nlaps = 10;
        v88b84 = 0x59;
        twoplayer = 0;
        splitscreen = 0;
        v88c58 = 0;
        escaped = 0;
        v7ec68 = 0;
        race_class = 1;
        v684e0 = 0;
        v685e4 = 0;
        players[0].f1e = 0;           /* 0x1e545-0x1e582: eight stores, no loop */
        players[1].f1e = 0;
        players[2].f1e = 0;
        players[3].f1e = 0;
        players[4].f1e = 0;
        players[5].f1e = 0;
        players[6].f1e = 0;
        players[7].f1e = 0;
        race_cup = v7ec5c;
        v88b88 = v7ec58;
        strcpy(cls_name, "");
        for (k = 0; k <= 1; k++) {
            cars[k].f5a = 0;
            cars[k].face = 0;
        }
        fn_1be3c();                   /* 0x1e5b9 */
        w88c08 = 0;
        fn_17928();
        countplays = 1;
        race_run();                     /* 0x1e5d0: the race */
        countplays = 0;
        voices_reset();
        if (++v7ec60 > 7)             /* 0x1e5e0 */
            v7ec60 = 0;
        palptr = pal7d850;
        getpalette();
        fade_out(pal7d850);
        pcx_load("CHECK.PCX", 0);   /* 0x1e615 */
        if (v7ec68 != 0)              /* 0x1e61a */
            break;
        if (++v7ec58 > 5)             /* 0x1e626 */
            break;
        pcx_skip = 0;
        page_draw = 0;
        pcx_src = screen0;
        pcx_blit();                     /* 0x1e64d */
        page_to = 0x3e80;
        page_draw = 0;
        page_from = 0;
        page_copy();
        page_show();
        if (key88ccd) {
            screenshot();
            while (key88ccd)
                ;
        }
        fade_in((unsigned char *)main_pal);               /* 0x1e695 */
    }
    v7d998 = 0;                       /* 0x1e69f */
    v88bda = 1;
    detail_full = s58;
    engine = s5a;
    detail_lvl = detail_full;                  /* re-read as the setup does: movsx eax,di (0x1e6c0) */
    race_engine = engine;
}

