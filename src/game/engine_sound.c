/* engine_sound.c: a tick counter, the engines, other sounds of the drivers, and the weapons in the corner of the screen */

/* 0x10be8: a task of the sound system: counts in the int that it was given */
void tick_task(struct task *t)
{
    ++*(int *)t->data;
}

/* ---- sounds (FX_ is the Apogee Sound System) */

int FX_SoundActive(int handle);
int FX_StopSound(int handle);
int FX_PlayVOC(char *ptr, int pitchoffset, int vol, int left, int right, int priority, unsigned long callbackval);

/* 0x10bf0 */
void engine_stop(int i)
{
    if (soundon) {
        FX_StopSound(karts[i].engine_sound);
        karts[i].engine_sound = -1;
    }
}

/* 0x10c20 */
void sfx_play2(void)
{
    if (soundon)
        FX_PlayVOC(sfx2data, 0, sfxvol, sfxvol, sfxvol, 0x20, 0);
}

/* 0x10c50: sfx: a second set of sounds, one for each driver (sfxchans) */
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

/* 0x10c90 */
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

/* 0x10cec */
void engine_clear(void)
{
    karts[0].engine_sound = -1;
    karts[1].engine_sound = -1;
}

/* 0x10d04: starts the engine of each player on this computer; its pitch follows the speed (hud.c) */
void engine_start(void)
{
    int n;
    int i;
    int h;

    if (soundon) {
        n = (shoot_out || two_race) ? 1 : 0;
        for (i = 0; i <= n; i++) {
            h = FX_PlayVOC(enginedata, -1800, enginevol, enginevol, enginevol, 0x28, 0);
            if (h > 0)
                karts[i].engine_sound = h;
        }
    }
}

/* 0x10d80: a file name with the extension of the shared pathext */
void makepath(char *dst, char *src)
{
    strcpy(dst, src);
    strcat(dst, pathext);
}

void spr_draw(void);

/* 0x10dd8: the weapon that each player holds, in the lower right corner of the view */
void weapons_draw(void)
{
    int i;

    spr_w = 26;
    spr_h = 21;
    spr_x = 293;
    spr_y = 178;
    for (i = 0; i <= 1; i++) {
        if (view_on[i] && karts[i].weapon) {
            sprptr = weapon_icons[karts[i].weapon];
            if (i == 1)
                spr_y -= p2offset;
            spr_draw();
        }
    }
}

