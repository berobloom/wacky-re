/* resources.c: the keyboard, fades, songs and faces */

/* 0x327b4: Nobody calls it */
void render_scales(void)
{
    scale_w = 128;
    scale_h = 128;
    v7d664 = 4096;
    v7d634 = 4096;
}

/* 0x327e0: the faces of the targets of the duck shoot */
void digger_load(void)
{
    int i;
    char *p;

    for (i = 0; i <= 7; i++)
        if (i != myplayer) {
            digger_face = i;
            break;
        }
    for (i = 0; i <= 7; i++)
        if (i != myplayer && i != digger_face) {
            duck_face = i;
            break;
        }
    p = faces_mem + digger_face * 12768;
    datfind("DIGGER.SP");
    fread(p, 8512, 1, datfile);
    for (i = 0; i < 8; i++) {
        faces[digger_face].img[i] = p;
        p += 1064;
    }
    p = faces_mem + duck_face * 12768;
    fread(p, 8512, 1, datfile);
    for (i = 0; i < 8; i++) {
        faces[duck_face].img[i] = p;
        p += 1064;
    }
}

/* 0x328d4: the faces as they are without a duck shoot */
void faces_reset(void)
{
    int i, j;
    char *p;

    strcpy(face_files, "PANDA.SP");
    strcpy(face_files + 12, "CAMEL.SP");
    strcpy(face_files + 24, "MOOSE.SP");
    strcpy(face_files + 36, "PELICAN.SP");
    strcpy(face_files + 48, "SHARK.SP");
    strcpy(face_files + 60, "RINGO.SP");
    strcpy(face_files + 72, "ELE.SP");
    strcpy(face_files + 84, "TIGER.SP");
    p = faces_mem;
    for (i = 0; i <= 7; i++) {
        for (j = 0; j < 8; j++) {
            faces[i].img[j] = p;
            p += 1064;
        }
        for (j = 0; j < 4; j++) {
            faces[i].img[8 + j] = p;
            p += 1064;
        }
    }
    faces[0].fall_n = 4;
    faces[0].lose_n = 2;
    faces[1].fall_n = 4;
    faces[1].lose_n = 4;
    faces[2].fall_n = 4;
    faces[2].lose_n = 8;
    faces[3].fall_n = 4;
    faces[3].lose_n = 8;
    faces[4].fall_n = 2;
    faces[4].lose_n = 2;
    faces[5].fall_n = 1;
    faces[5].lose_n = 7;
    faces[6].fall_n = 2;
    faces[6].lose_n = 2;
    faces[7].fall_n = 1;
    faces[7].lose_n = 4;
    for (i = 0; i <= 7; i++) {
        p = (char *)face_mem;
        faces[i].size = (faces[i].fall_n + 12 + faces[i].lose_n) * 1064;
        for (j = 0; j < 2; j++) {
            faces[i].img[12 + j] = p;
            p += 1064;
        }
        for (j = 0; j < 2; j++) {
            faces[i].img[14 + j] = p;
            p += 1064;
        }
        for (j = 0; j < 8; j++) {
            faces[i].img[16 + j] = p;
            p += 1064;
        }
        for (j = 0; j < faces[i].fall_n; j++) {
            faces[i].img[24 + j] = p;
            p += 1064;
        }
        for (j = 0; j < faces[i].lose_n; j++) {
            faces[i].img[28 + j] = p;
            p += 1064;
        }
    }
}

void kbd_isr(void);

/* 0x32b14: our own interrupt for the keyboard */
void kbd_on(void)
{
    union REGS r;
    struct SREGS s;

    while (kbhit())
        getch();
    kbd_off();
    r.x.eax = 0x3509;
    s.es = 0;
    s.ds = 0;
    int386x(0x21, &r, &r, &s);
    ioldkbd_seg = s.es;
    oldkbd_off = r.x.ebx;
    r.x.eax = 0x2509;
    r.x.edx = FP_OFF(kbd_isr);
    s.ds = FP_SEG(kbd_isr);
    s.es = 0;
    int386x(0x21, &r, &r, &s);
}

/* 0x32ba4: no key is held */
void kbd_off(void)
{
    key_select = 0;
    key_f10 = 0;
    v88cd9 = 0;
    v88ce2 = 0;
    v88cd7 = 0;
    v88cda = 0;
    v88cd4 = 0;
    v88cdc = 0;
    key_up = 0;
    key_down = 0;
    key88cd1 = 0;
    v88ce1 = 0;
    ctl_keys[0][K_LEFT].down = 0;
    ctl_keys[0][K_RIGHT].down = 0;
    ctl_keys[0][K_GO].down = 0;
    ctl_keys[0][K_FIRE].down = 0;
    ctl_keys[0][K_BRAKE].down = 0;
    ctl_keys[0][K_HOP].down = 0;
    ctl_keys[1][K_LEFT].down = 0;
    ctl_keys[1][K_RIGHT].down = 0;
    ctl_keys[1][K_GO].down = 0;
    ctl_keys[1][K_FIRE].down = 0;
    ctl_keys[1][K_BRAKE].down = 0;
    ctl_keys[1][K_HOP].down = 0;
}

/* 0x32c50: the keyboard's interrupt of DOS. Nobody calls it */
void kbd_restore(void)
{
    union REGS r;
    struct SREGS s;

    r.x.eax = 0x2509;
    r.x.edx = oldkbd_off;
    s.ds = ioldkbd_seg;
    s.es = 0;
    int386x(0x21, &r, &r, &s);
    kbd_off();
}

/* 0x32c98: shows a picture. Nobody calls it */
void pic_show(char *p, short n, short a)
{
    short save;

    save = page_draw;
    pcx_src = p;
    pcx_skip = n;
    page_draw = a;
    pcx_blit();
    page_draw = save;
}

int MUSIC_FadeVolume(int tovolume, int milliseconds);

/* 0x1bf94: makes the screen black, and stops the music with it */
void fade_out(char *p)
{
    signed char cur[768];
    short hi, lo;
    short k, i, same;

    lo = 0;
    hi = 767;
    dac_count = 256;
    dac_first = 0;
    k = 0;
    while (k <= 767) {
        cur[k] = p[k];
        k++;
    }
    palptr = (char *)cur;
    if (fade_song && musicon) {
        ticks = 0;
        ticks2 = 0;
        MUSIC_FadeVolume(0, 4000);
    }
    do {
        same = -1;
        k = 0;
        for (i = lo; i <= hi; i++) {
            if (cur[i] > 0) {
                same = 0;
                if (cur[i] - fade_step_alias >= 0)
                    cur[i] -= fade_step_alias;
                else
                    cur[i] = 0;
            }
            if (++k > 2)
                k = 0;
        }
        dac_load();
    } while (!same);
}

/* 0x32cf8: from black to a palette */
void fade_in(unsigned char *target)
{
    signed char cur[768];
    short lo, hi;
    short k, i, same;

    lo = 0;
    hi = 767;
    k = 0;
    i = 0;
    do {
        cur[i] = 0;
        if (++k > 2)
            k = 0;
        i++;
    } while (i <= 767);
    palptr = (char *)cur;
    dac_count = 256;
    dac_first = 0;
    do {
        same = -1;
        for (i = lo; i <= hi; i++) {
            if (cur[i] < target[i]) {
                cur[i] += fade_step;
                if (cur[i] > target[i])
                    cur[i] = target[i];
                same = 0;
            } else if (cur[i] > target[i]) {
                cur[i] -= fade_step;
                if (cur[i] < target[i])
                    cur[i] = target[i];
                same = 0;
            }
        }
        dac_load();
    } while (!same);
}

/* 0x32dd4: the size of a song. Nobody calls it */
long song_size(char *name)
{
    char buf[20];

    strcpy(buf, name);
    strcat(buf, pathext);
    datfind(buf);
    return datdir[datidx].size;
}

/* 0x32e60: which songs the races of this cup have */
void songs_pick(void)
{
    char a[16], b[16], c[16];
    int i;

    song_turn = 1;
    if (!shoot_out && !duck_shoot) {
        switch (race_cup + cup_offset) {
        case 1:
            strcpy(a, &"TURBO"[0]);
            strcat(a, pathext);
            strcpy(b, &"DANCE"[0]);
            strcat(b, pathext);
            strcpy(c, &"FLIGHT"[0]);
            strcat(c, pathext);
            break;
        case 2:
            strcpy(a, &"STARBRAI"[0]);
            strcat(a, pathext);
            strcpy(b, &"BASSATTK"[0]);
            strcat(b, pathext);
            strcpy(c, &"KARD"[0]);
            strcat(c, pathext);
            break;
        case 3:
            strcpy(a, &"BANSHI"[0]);
            strcat(a, pathext);
            strcpy(b, &"STARBRAI"[0]);
            strcat(b, pathext);
            strcpy(c, &"BRICWALL"[0]);
            strcat(c, pathext);
            break;
        case 4:
            strcpy(a, &"FLIGHT"[0]);
            strcat(a, pathext);
            strcpy(b, &"KARD"[0]);
            strcat(b, pathext);
            strcpy(c, &"PUMPER"[0]);
            strcat(c, pathext);
            break;
        case 5:
            strcpy(a, &"DANCE"[0]);
            strcat(a, pathext);
            strcpy(b, &"BASSATTK"[0]);
            strcat(b, pathext);
            strcpy(c, &"TURBO"[0]);
            strcat(c, pathext);
            break;
        case 6:
            strcpy(a, &"BANSHI"[0]);
            strcat(a, pathext);
            strcpy(b, &"BRICWALL"[0]);
            strcat(b, pathext);
            strcpy(c, &"STARBRAI"[0]);
            strcat(c, pathext);
            break;
        }
        for (i = 0; i < 4; i++) {
            switch (song_turn) {
            case 1:
                strcpy(song_files[i], a);
                song_turn = 2;
                break;
            case 2:
                strcpy(song_files[i], b);
                song_turn = 3;
                break;
            case 3:
                strcpy(song_files[i], c);
                song_turn = 1;
                break;
            }
        }
        strcpy(song_files[4], &"OVERDRIV"[0]);
        strcat(song_files[4], pathext);
    } else {
        strcpy(song_files[0], &"BANSHI"[0]);
        strcat(song_files[0], pathext);
        strcpy(song_files[1], &"KARD"[0]);
        strcat(song_files[1], pathext);
        strcpy(song_files[2], &"TURBO"[0]);
        strcat(song_files[2], pathext);
        strcpy(song_files[3], &"BRICWALL"[0]);
        strcat(song_files[3], pathext);
        strcpy(song_files[4], &"STARBRAI"[0]);
        strcat(song_files[4], pathext);
        strcpy(song_files[5], &"FLIGHT"[0]);
        strcat(song_files[5], pathext);
    }
}

void makepath_x(char *dst, char *src);
#pragma aux makepath_x "makepath_"

/* 0x3360c: loads the songs of the menus */
int songs_load(void)
{
    char names[5][12] = { "MAINMENU", "LEADRBRD", "GAMEOVER", "SPACEY", "ASHES" };
    char path[20];
    short i;
    long n;

    mem_total = 0;
    if (musicon) {
        mem_total = 52000;
        race_song = (int)malloc(52000);
        if (!race_song)
            return 0;
        for (i = 0; i <= 4; i++) {
            n = i * 12;
            makepath_x(path, (char *)names + n);
            datfind(path);
            n = datsize();
            mem_total += n;
            menusongs[i] = malloc(n);
            if (!menusongs[i])
                return 0;
            fread(menusongs[i], n, 1, datfile);
        }
    }
    return 1;
}

