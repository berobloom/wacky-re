extern unsigned short page_draw, page_from, page_to, page_shown;
extern unsigned short save_a, save_b, save_c;
extern int connected;
extern int ticks2;
extern char modeminit[];
extern char modemhangup[];
void page_copy(void);
void msgbox(char *s, int wait);
void screen_keep(void);
void screen_back(void);

/* The game calls com_getc in here (0x10ee6, 0x1100a) while com_waitfor inlines it: com_getc_x. */
int modem(int hangup)
{
    char msg[40];
    int ok;

    save_a = page_draw;
    save_b = page_from;
    save_c = page_to;
    page_to = 48000;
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
            if (aborted == 1 && connected) {
                sendfail = 1;
                break;
            }
        } while (ticks < 0x110);
        com_dtr_on();
        sendstr("+++");
        ticks = 0;
        ticks2 = 0;
        do {
            if (aborted == 1 && connected) {
                sendfail = 1;
                break;
            }
        } while (ticks < 0x110);
        sendstr(modemhangup);
        ticks = 0;
        ticks2 = 0;
        do {
            if (aborted == 1 && connected) {
                sendfail = 1;
                break;
            }
        } while (ticks < 0x110);
        ok = 1;
        for (;;) {
            if (com_getc_x() == -1)
                break;
        }
    } else {
        sendstr(modeminit);
        ok = com_waitfor("OK");
    }
    page_from = 48000;
    page_draw = page_shown;
    page_to = page_shown;
    page_copy();
    page_from = save_b;
    page_to = save_c;
    page_draw = save_a;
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

extern short netgame, net88c22, net_error;
extern short musicon;
extern int musicpaused;
extern int linktype;
extern int linked, net7ed64, net7ed68;
extern char netstats[5][60];
extern int badcrc, timeouts, noise;
void music_pause(void);
void music_resume(void);
void showlines();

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
    if (linktype == 1)
        modem(1);
    com_shutdown();
    net88c22 = 0;
    netgame = 0;
    linked = 0;
    cars[0].fd0 = net7ed64;
    net_error = 0;
    cars[1].fd0 = net7ed68;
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

