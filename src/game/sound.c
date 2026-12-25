/* ---- music (Apogee Sound System MUSIC_ calls) */

extern short music88bcc;
extern int cursong;
extern int menusong;
int MUSIC_SongPlaying(void);
int MUSIC_StopSong(void);
int MUSIC_PlaySong(int song, int loop);
char *MUSIC_ErrorString(int code);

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

/* music_start(s, 0) as the game has it at its four sites (0x11885, 0x2b697, 0x2cad8, 0x2e728): both arguments are
 * ready before the first store, so a block ends there, and it does not at the sites that pass 1. The `if` leaves
 * no code. A macro or a second function in 1994 is SPECULATIVE. */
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

/* MATCH (2026-12-23): `if (v) ;` leaves no code but ends the basic block, and 9.5b's scheduler works block
 * by block (findings/compiler.md "The scheduler's rule"). That the original had such a test is SPECULATIVE. 
 * Here it keeps the inlined loop argument, a zero, ahead of the stores (`xor edx,edx` 0x11885). Inside
 * music_start itself the cut breaks the callers that pass 1. */
void music_jingle(int song)
{
    int loop = 0;

    if (song)
        ;                           /* no code; cuts the block, see the note */
    music_start(song, loop);
    while (MUSIC_SongPlaying())
        ;
    music_start(menusong, 1);
}

extern char ctl_left, ctl_right, ctl_up, ctl_down;
extern short btn_go, btn_fire, btn_brake, btn_hop;
extern char key88cc3, key88ccc, key88cc4, key88cc5, key88cc6, key88cc7;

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

void input_clear2(void)
{
    key88cc3 = 0;
    key88ccc = 0;
    key88cc4 = 0;
    key88cc5 = 0;
    key88cc6 = 0;
    key88cc7 = 0;
}

/* ---- configuration file */

extern int ctl775cc, ctl77558, ctl774e4;
extern short ctl775d8, ctl775dc, ctl775d6, ctl775da;
extern int cup_offset;
extern char cfgname[];
extern char cfg7ee1c[0x492];
extern short cfg7ee2a;
extern char cfg7b6d8[0x18];
extern char cfg77128[0x630];
void waitkey(void);
void waitkey_x(void);   /* called, not inlined: the game calls 0x341d8 */
#pragma aux waitkey_x "waitkey_"
int save_config(short keep);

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
    fwrite(cfg7ee1c, 0x492, 1, f);
    fwrite(cfg7b6d8, 0x18, 1, f);
    fwrite(cfg77128, 0x630, 1, f);
    fclose(f);
    return 1;
}

int save_ctl(void)
{
    if (splitscreen) {
        ctl775cc = splitscreen;
        ctl775d8 = engine;
        ctl77558 = 1;
        ctl775dc = cup_offset;
    } else {
        ctl775d6 = engine;
        ctl774e4 = 1;
        ctl775da = cup_offset;
    }
    return save_config(0);
}

void flushkeys(void)
{
    while (kbhit())
        getch();
}

/* ---- sound voices */

struct voice {                  /* 0x7A9C8, 27 of them */
    char *data;
    int f04;
    int pitch;
    int priority;
    int handle;
    int plays;
};

extern short sfxon;
extern struct voice voices[27];
extern short voicebusy;
void FX_StopAllSounds(void);

/* MATCH (iter 116, wcperm.py): the -1 constant goes through a local assigned before the `if`
 * (`new_var = -1;`, not an initializer - iter 94's `int m = -1` propagated and kept EBX/EDX swapped;
 * the separate earlier assignment gives the game's EDX/EBX at 0x11b1e). Was differs: 4 rows
 * (iter 94 vbatch 7 spellings, all 4; store order does not move a constant's home). */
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

extern int netvoices;
extern short myplayer;
extern int countplays;

void voice_play(int n);

void voice_play(int n)
{
    char *data;                                 /* v unused: game callers pass 1 or 2 args (EDX) */
    int h;

    if (sfxon) {
        if (netvoices && n <= 7 && n != myplayer) {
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

extern short joy_skip, sfxready, joyfound, v7ee4a, v7ee44;
extern int musicready, sfxsoft;
extern int musiccard, musicaddr, musicvol;
extern int fxcard, fxvoices, fxbits, fxvol;
extern char fxdevice[];
extern short joy_xbit, joy_ybit, joy_bits;
int MUSIC_Init(int card, int address);
char *MUSIC_ErrorString(int err);
void MUSIC_SetVolume(int vol);
int FX_SetupCard(int card, void *device);
int FX_Init(int card, int voices, int channels, int bits, unsigned rate);
char *FX_ErrorString(int err);
void FX_SetVolume(int vol);
void joy_poll(void);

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
        v7ee4a = 0;
        ((short *)cfg77128)[0] = 0;
        ((short *)cfg77128)[1] = 0;
        ((short *)cfg77128)[2] = 1;
    }
    if (!v7ee4a)
        v7ee44 = 0;
    else if (v7ee44)
        return 1;
    joy_skip = 1;
    return 1;
}

/* ---- voice samples */

struct datent {                 /* 0x65080: the data file's directory */
    char name[14];
    long size;
    long offset;
};

extern struct datent datdir[];
extern short datidx;
extern FILE *datfile;
extern char *voicedata;
short datfind(char *name);
long datsize(void);
void readdat(void *buf, int n);

/* MATCH (2026-12-23), no stand-ins: the sample pointer is built in a local in two steps (`p = voicedata; p += offs[..]`),
 * which gives it more savings than the priority counter, so it gets EBX (0x1202c) and the counter ECX. */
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

extern char *gigdata;
extern char *gigs[7];

/* The second loop's name pointer is the explicit `nm`, declared before i/pri and set after the
   MOTOR.VOC read: with `names[i]` the compiler's own pointer took pri's slot (0x168/0x16C swapped). */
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

