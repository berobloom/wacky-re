/* sound.c: music, the settings file, the voices, and starting the sound system */

/* ---- music (Apogee Sound System MUSIC_ calls) */

int MUSIC_SongPlaying(void);
int MUSIC_StopSong(void);
int MUSIC_PlaySong(int song, int loop);
char *MUSIC_ErrorString(int code);

/* 0x11834: plays cursong; stops the program when that fails */
void music_play(int loop)
{
    union REGS r;

    if (MUSIC_PlaySong(cursong, loop)) {
        r.h.ah = 0;
        r.h.al = 3;
        int386(0x10, &r, &r);
        printf("Error - %s\n", MUSIC_ErrorString(-1));
        exit(1);
    }
}

/* 0x1180c: changes the song, and plays it when music is on */
void music_start(int song, int loop)
{
    music88bcc = 0;
    cursong = song;
    if (musicon) {
        if (MUSIC_SongPlaying())
            MUSIC_StopSong();
        music_play(loop);
    }
}

#define MUSIC_ONCE(s) { \
        int song_ = s; \
        int loop_ = 0; \
        if (song_) \
            ; \
        music88bcc = 0; \
        cursong = song_; \
        if (musicon) { \
            if (MUSIC_SongPlaying()) \
                MUSIC_StopSong(); \
            music_play(loop_); \
        } \
    }

/* 0x11884: plays a song once and waits, then the song of the menus again */
void music_jingle(int song)
{
    int loop = 0;

    MATCH_CUT(song);
    music_start(song, loop);
    while (MUSIC_SongPlaying())
        ;
    music_start(menusong, 1);
}

/* 0x118f8: no key or button of player one is held */
void input_clear1(void)
{
    ctl_left = 0;
    ctl_right = 0;
    ctl_up = 0;
    ctl_down = 0;
    btn_go = 0;
    btn_fire = 0;
    btn_brake = 0;
    btn_hop = 0;
}

/* 0x1193c: the same for player two */
void input_clear2(void)
{
    ctl_left2 = 0;
    ctl_right2 = 0;
    btn_go2 = 0;
    btn_fire2 = 0;
    btn_brake2 = 0;
    btn_hop2 = 0;
}

/* ---- configuration file */

void waitkey(void);
void waitkey_x(void);
#pragma aux waitkey_x "waitkey_"
int save_config(short keep);

/* 0x11a38: writes the settings file. keep: clears the flag cfg7ee2a first */
int save_config(short keep)
{
    FILE *f;
    union REGS r;

    f = fopen(cfgname, "wb");
    if (f == NULL) {
        r.h.ah = 0;
        r.h.al = 3;
        int386(0x10, &r, &r);
        printf("Cannot open %s for WRITE/UPDATE\n", cfgname);
        printf("If you are running this game from a CD\n");
        printf("You will need to set the APOGEECD enviroment label\n");
        printf("To a writeable area of your system.\n");
        printf("Example:  SET APOGEECD=C:\\WACKY\\ \n");
        waitkey_x();
        return 0;
    }
    if (keep && cfg7ee2a)
        cfg7ee2a = 0;
    fwrite(cfg_game, 0x492, 1, f);
    fwrite(ctl_keys, 0x18, 1, f);
    fwrite(cfg_setup, 0x630, 1, f);
    fclose(f);
    return 1;
}

/* 0x119d8: notes that there is a saved game, with its engine and cups, and writes the settings file */
int save_ctl(void)
{
    if (two_race) {
        ctl775cc = two_race;
        ctl775d8 = engine;
        saved_games[1].on = 1;
        ctl775dc = cup_offset;
    } else {
        ctl775d6 = engine;
        saved_games[0].on = 1;
        ctl775da = cup_offset;
    }
    return save_config(0);
}

/* 0x11ac8: forgets the keys that DOS still has */
void flushkeys(void)
{
    while (kbhit())
        getch();
}

/* ---- sound voices */

void FX_StopAllSounds(void);

/* 0x11adc: silence: no sound plays any more */
void voices_reset(void)
{
    int new_var;
    int i;

    new_var = -1;
    if (sfxon) {
        FX_StopAllSounds();
        for (i = 0; i < 27; i++) {
            voices[i].handle = new_var;
            voices[i].plays = 0;
        }
        for (i = 0; i < 8; i++) {
            sfxchans[i].active = 0;
            voices[i].plays = 0;
        }
    }
}

/* 0x11bbc: voicebusy: does this voice still sound */
void voice_check(int n)
{
    voicebusy = 0;
    if (sfxon && voices[n].handle != -1) {
        if (FX_SoundActive(voices[n].handle)) {
            voicebusy = 1;
            return;
        }
        voices[n].handle = -1;
    }
}

void voice_play(int n);

/* 0x11c04: plays voice n: 0..7 the animals, from 8 the sounds of the race */
void voice_play(int n)
{
    char *data;                                 /* v unused: game callers pass 1 or 2 args (EDX) */
    int h;

    if (sfxon) {
        if (duck_shoot && n <= 7 && n != myplayer) {
            if (!soundon)
                return;
            data = sfx2data;
        } else {
            if (n == 0xFF)
                n = 3;
            data = voices[n].data;
        }
        h = FX_PlayVOC(data, voices[n].pitch, sfxvol, sfxvol, sfxvol, voices[n].priority, 0);
        if (h > 0) {
            voices[n].handle = h;
            if (countplays)
                voices[n].plays++;
        }
    }
}

/* ---- sound and music setup */

int MUSIC_Init(int card, int address);
char *MUSIC_ErrorString(int err);
void MUSIC_SetVolume(int vol);
int FX_SetupCard(int card, void *device);
int FX_Init(int card, int voices, int channels, int bits, unsigned rate);
char *FX_ErrorString(int err);
void FX_SetVolume(int vol);
void joy_poll(void);

/* 0x11c9c: starts music and sounds with the cards from the settings, and looks for a joystick. 0: failed */
int sound_init(void)
{
    int status;

    joy_skip = 0;
    soundon = 0;
    musicready = 0;
    sfxsoft = 0;
    sfxon = 0;
    sfxready = 0;
    musicon = 0;
    strcpy(pathext, "");
    if (musiccard != -1) {
        printf("Checking Music Hardware....\n");
        status = MUSIC_Init(musiccard, musicaddr);
        if (status != 0) {
            printf("%s\n", MUSIC_ErrorString(status));
            waitkey_x();
            return 0;
        }
        printf("OK\n");
        musicon = 1;
        if (musiccard <= 2)
            strcpy(pathext, ".KLM");
        else
            strcpy(pathext, ".MID");
        MUSIC_SetVolume(musicvol);
        musicready = 1;
    } else {
        printf("No MUSIC selected....\n");
    }
    if (fxcard != -1) {
        printf("Checking FX Hardware....\n");
        status = FX_SetupCard(fxcard, fxdevice);
        if (status != 0) {
            printf("%s\n", FX_ErrorString(status));
            waitkey_x();
            return 0;
        }
        status = FX_Init(fxcard, fxvoices, 1, fxbits, 11000);
        if (status != 0) {
            printf("%s\n", FX_ErrorString(status));
            waitkey_x();
            return 0;
        }
        sfxon = 1;
        if (fxcard != 7 && fxcard != 2)
            soundon = 1;
        printf("OK\n");
        FX_SetVolume(fxvol);
        sfxvol = fxvol;
        sfxsoft = soundon;
    } else {
        printf("No SOUND FX selected....\n");
    }
    joy_xbit = 1;
    joy_ybit = 2;
    joy_bits = 3;
    input_clear1();
    joyfound = 0;
    joy_skip = 0;
    joy_poll();
    input_clear1();
    if (joyfound) {
        ctl_device = 0;
        ((short *)cfg_setup)[0] = 0;
        ((short *)cfg_setup)[1] = 0;
        ((short *)cfg_setup)[2] = 1;
    }
    if (!ctl_device)
        joy_in_use = 0;
    else if (joy_in_use)
        return 1;
    joy_skip = 1;
    return 1;
}

/* ---- voice samples */

short datfind(char *name);
long datsize(void);
void readdat(void *buf, int n);

/* 0x11f98: the voices for the PC speaker and AdLib, from AUDIOT.FX */
void voices_load(void)
{
    long *offs;
    long size;
    int i, first;

    datfind("AUDIOHED.FX");
    size = datsize();
    offs = malloc(size);
    readdat(offs, size);
    datfind("AUDIOT.FX");
    size = datsize();
    voicedata = malloc(size);
    readdat(voicedata, size);
    first = 0;
    if (fxcard == 2)
        first = 26;
    for (i = 1; i < 27; i++) {
        char *p;

        p = voicedata;
        p += offs[first + i - 1];
        voices[i - 1].data = p;
        voices[i - 1].f04 = *(int *)voices[i - 1].data;
        voices[i - 1].handle = -1;
        voices[i - 1].pitch = 0;
        voices[i - 1].plays = 0;
        voices[i - 1].priority = 28 - i;
    }
    first = 20;
    for (i = 0; i < 8; i++) {
        voices[i].data = voices[first].data;
        voices[i].f04 = voices[first].f04;
    }
    voices[26].data = voices[18].data;
    voices[26].f04 = voices[18].f04;
    voices[26].handle = voices[18].handle;
    voices[26].priority = voices[18].priority;
    voices[26].pitch = 0;
    free(offs);
}

/* 0x12124: the voices for the other cards: the .VOC files, by priority */
void sounds_load(void)
{
    char names[27][12] = {
        "UNO", "SULTAN", "MORRIS", "PEGGLES", "RAZER", "RINGO", "BLOMBO", "TIGI", "PASS",
        "BELL", "START", "GLASS", "WARP", "BOOM", "HORN", "SPLASH", "PLIP", "SKID", "PUF",
        "FLAME", "HOG", "CLANG", "SWIPE", "DROP", "BACKFIRE", "STALL1", "NO"
    };
    char fname[16];
    char num[16];
    char *p, *q;
    short len;
    char *nm;
    int i, pri;

    if (!sfxon)
        return;
    if (fxcard == 7 || fxcard == 2) {
        voices_load();
        return;
    }
    pri = 27;
    p = gigdata;
    for (i = 0; i <= 4; i++) {
        itoa(i + 1, num, 10);
        strcpy(fname, "GIG");
        strcat(fname, num);
        strcat(fname, ".VOC");
        datfind(fname);
        len = datsize();
        readdat(p, len);
        gigs[i] = p;
        p += len;
    }
    gigs[6] = gigs[5] = gigs[4];
    q = voicedata;
    datfind("MOTOR.VOC");
    readdat(enginedata, 0x942);
    nm = names[0];
    for (i = 0; i < 27; i++) {
        strcpy(fname, nm);
        strcat(fname, ".VOC");
        datfind(fname);
        len = datsize();
        readdat(q, len);
        voices[i].data = q;
        voices[i].handle = -1;
        voices[i].pitch = 0;
        voices[i].plays = 0;
        voices[i].priority = pri--;
        q += len;
        nm += 12;
    }
    voices[25].priority = 0x20;
    voices[26].priority = voices[18].priority;
    datfind("HORN1.VOC");
    readdat(sfxdata, 0xFE5);
    for (i = 0; i < 9; i++) {
        sfxchans[i].active = 0;
        sfxchans[i].plays = 0;
    }
    sfxchans[0].pitch = -650;
    sfxchans[1].pitch = -300;
    sfxchans[2].pitch = 200;
    sfxchans[3].pitch = 750;
    sfxchans[4].pitch = 0;
    sfxchans[5].pitch = -300;
    sfxchans[6].pitch = 750;
    sfxchans[7].pitch = 200;
}

