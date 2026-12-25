void tick_task(struct task *t)
{
    ++*(int *)t->data;
}

/* ---- sound effects (Apogee Sound System FX_ calls) */

struct sfxchan {
    int active;
    int handle;
    int plays;
    int pitch;
};

/* 0x104-byte records; the base 0x68420 is a guess (lowest field seen so far: 0x68426) */
struct car {
    short f00, f02, f04;        /* 0x02/0x04 cleared per race (shots_clear 0x2d4fc) */
    short face;
    char f08[0x1a - 8];
    int score;
    int score2;
    char f22[0x5a - 0x22];
    short f5a;                  /* 0x5a: cleared with .face per race (fn_1dac0, fn_1832c 0x1839c) */
    char f5c[0x82 - 0x5c];
    int f82;
    char f86[0x94 - 0x86];
    short f94, f96, f98, f9a;
    short place;
    short lastcell;
    short backward;
    short lap;
    char fa4[0xb0 - 0xa4];
    int fb0, fb4, fb8, fbc;     /* 0xb0-0xbc: the second banner, as fd4/fe0/fe4/fe8 (overlay_draw) */
    int fc0;                    /* 0xc0: v684e0 / v685e4 for cars 0 and 1 */
    int sndhandle;
    int fc8, fcc;               /* 0xc8/0xcc: that banner's sound handle and playing flag */
    int fd0;
    int fd4;
    int fd8;
    int fdc;
    int fe0;
    int fe4;
    int fe8;
    int fec;
    int ff0;
    char ff4[0x104 - 0xf4];
};

extern int soundon;
extern struct sfxchan sfxchans[];
extern char *sfxdata;
extern char *enginedata;
extern int sfxvol;
extern int enginevol;
extern short twoplayer, splitscreen;
extern struct car cars[8];

int FX_SoundActive(int handle);
int FX_StopSound(int handle);
int FX_PlayVOC(char *ptr, int pitchoffset, int vol, int left, int right, int priority, unsigned long callbackval);

void engine_stop(int i)
{
    if (soundon) {
        FX_StopSound(cars[i].sndhandle);
        cars[i].sndhandle = -1;
    }
}

extern char *sfx2data;

void sfx_play2(void)
{
    if (soundon)
        FX_PlayVOC(sfx2data, 0, sfxvol, sfxvol, sfxvol, 0x20, 0);
}

int sfx_busy(int ch)
{
    if (!soundon)
        return 0;
    if (!sfxchans[ch].active)
        return 0;
    if (FX_SoundActive(sfxchans[ch].handle))
        return 1;
    sfxchans[ch].active = 0;
    return 0;
}

void sfx_play(int ch)
{
    if (soundon && sfx_busy(ch) == 0) {
        sfxchans[ch].handle = FX_PlayVOC(sfxdata, sfxchans[ch].pitch, sfxvol, sfxvol, sfxvol, 0x16, 0);
        if (sfxchans[ch].handle >= 0) {
            sfxchans[ch].active = 1;
            sfxchans[ch].plays++;
        }
    }
}

void engine_clear(void)
{
    cars[0].sndhandle = -1;
    cars[1].sndhandle = -1;
}

void engine_start(void)
{
    int n;
    int i;
    int h;

    if (soundon) {
        n = (twoplayer || splitscreen) ? 1 : 0;
        for (i = 0; i <= n; i++) {
            h = FX_PlayVOC(enginedata, -1800, enginevol, enginevol, enginevol, 0x28, 0);
            if (h > 0)
                cars[i].sndhandle = h;
        }
    }
}

extern char pathext[];

void makepath(char *dst, char *src)
{
    strcpy(dst, src);
    strcat(dst, pathext);
}

/* ---- HUD and modem dialogue */

extern short spr_w, spr_h, spr_x, spr_y;
extern short playing[2];
extern char *faceimgs[];
extern char *sprptr;
extern int p2offset;        /* dword stores at 0x1799c/0x179ba */
void spr_draw(void);

void draw_faces(void)
{
    int i;

    spr_w = 26;
    spr_h = 21;
    spr_x = 293;
    spr_y = 178;
    for (i = 0; i <= 1; i++) {
        if (playing[i] && cars[i].face) {
            sprptr = faceimgs[cars[i].face];
            if (i == 1)
                spr_y -= p2offset;
            spr_draw();
        }
    }
}

