/* modem.c: talks to the modem, and ends a link */

void page_copy(void);
void msgbox(char *s, int wait);
void screen_keep(void);
void screen_back(void);

/* 0x10e58: sets the modem up, or (hangup) ends the call: 1 done, 0 no answer. Esc stops the waiting once there was a connection.
 * The part of the screen behind the message is kept in PAGE_KEEP. */
int modem(int hangup)
{
    char msg[40];
    int ok;

    page_draw_kept = page_draw;
    page_from_kept = page_from;
    page_to_kept = page_to;
    page_to = PAGE_KEEP;
    page_draw = page_shown;
    page_from = page_shown;
    page_copy();
    if (hangup == 0)
        strcpy(msg, "INITIALIZING MODEM");
    else
        strcpy(msg, "DISCONNECTING");
    msgbox(msg, 0);
    connected = 0;
    sendfail = 0;
    while (com_getc_x() != -1)
        ;
    sendfail = 0;
    if (hangup) {
        com_dtr_off();
        ticks = 0;
        ticks2 = 0;
        do {
            if (last_scan == KEY_ESC && connected) {
                sendfail = 1;
                break;
            }
        } while (ticks < 272);
        com_dtr_on();
        sendstr("+++");
        ticks = 0;
        ticks2 = 0;
        do {
            if (last_scan == KEY_ESC && connected) {
                sendfail = 1;
                break;
            }
        } while (ticks < 272);
        sendstr(modemhangup);
        ticks = 0;
        ticks2 = 0;
        do {
            if (last_scan == KEY_ESC && connected) {
                sendfail = 1;
                break;
            }
        } while (ticks < 272);
        ok = 1;
        for (;;) {
            if (com_getc_x() == -1)
                break;
        }
    } else {
        sendstr(modeminit);
        ok = com_waitfor("OK");
    }
    page_from = PAGE_KEEP;
    page_draw = page_shown;
    page_to = page_shown;
    page_copy();
    page_from = page_from_kept;
    page_to = page_to_kept;
    page_draw = page_draw_kept;
    if (!ok) {
        screen_keep();
        msgbox("MODEM NOT RESPONDING", 0);
        ticks = 0;
        ticks2 = 0;
        while (ticks <= 300)
            ;
        screen_back();
        return 0;
    }
    connected = 1;
    return 1;
}

void music_pause(void);
void music_resume(void);
void showlines();

/* 0x110d4: ends the link, if there is one, and shows what went wrong on the line. ok: not by accident, so no message */
void net_end(int ok)
{
    char buf[20];
    unsigned len;
    int i;

    if (!netgame)
        return;
    if (musicon && !musicpaused) {
        music_pause();
        screen_keep();
        msgbox("MUSIC PAUSED", 0);
        ticks = 0;
        ticks2 = 0;
        while (ticks <= 300)
            ;
        screen_back();
        musicpaused = 1;
    }
    if (ok == 0) {
        screen_keep();
        msgbox("CONNECTION TERMINATED", 0);
        ticks = 0;
        ticks2 = 0;
        while (ticks <= 300)
            ;
        screen_back();
    }
    if (linktype == LINK_MODEM)
        modem(1);
    com_shutdown();
    link_game = 0;
    netgame = 0;
    linked = 0;
    karts[0].powers = powers_kept0;
    net_error = 0;
    karts[1].powers = powers_kept1;
    if (musicpaused) {
        musicpaused = 0;
        music_resume();
    }
    strcpy(netstats[1], "BAD CRC  =");
    strcpy(netstats[2], "TIMEOUTS =");
    strcpy(netstats[3], "OVERRUNS =");
    strcpy(netstats[4], "NOISE    =");
    itoa(badcrc, buf, 10);
    strcat(netstats[1], buf);
    itoa(timeouts, buf, 10);
    strcat(netstats[2], buf);
    itoa(overruns, buf, 10);
    strcat(netstats[3], buf);
    itoa(noise, buf, 10);
    strcat(netstats[4], buf);
    len = strlen(netstats[1]);
    for (i = 1; i < 5; i++)
        if (strlen(netstats[i]) > len)
            len = strlen(netstats[i]);
    for (i = 1; i < 5; i++)
        while (strlen(netstats[i]) < len)
            strcat(netstats[i], " ");
    showlines(4, 1, 0);
}

