/* files.c: pictures and tracks from the data file */

/* 0x26ec4: a palette of a PCX file (0..252) to that of the VGA card (0..63) */
void pal_6bit(unsigned char *p)
{
    short i;

    for (i = 1; i <= 0x300; i++) {
        *p = (short)((short)*p >> 1) >> 1;
        p++;
    }
}

/* 0x26eec: the palette of a picture in the data file. Nobody calls it */
void dat_pal(char *name, unsigned char *buf)
{
    long t, n;

    datfind(name);
    t = ftell(datfile);
    n = datdir[datidx].size;
    fseek(datfile, t + n - 0x300, SEEK_SET);
    fread(buf, 0x300, 1, datfile);
    pal_6bit(buf);
}

/* 0x27028: the size of an open file */
long flength(FILE *f)
{
    long cur, n;

    cur = ftell(f);
    fseek(f, 0, SEEK_END);
    n = ftell(f);
    fseek(f, cur, SEEK_SET);
    return n;
}

/* 0x26f64: the palette of a PCX file */
void file_pal(char *name, unsigned char *buf)
{
    FILE *f;

    f = fopen(name, "rb");
    fseek(f, flength(f) - 0x300, SEEK_SET);
    fread(buf, 0x300, 1, f);
    fclose(f);
    pal_6bit(buf);
}

/* 0x26ff0: a line of a text file */
void read_line(char *s, FILE *f)
{
    for (;;) {
        fread(s, 1, 1, f);
        if (*s == '\r')
            break;
        s++;
    }
    fread(s, 1, 1, f);
    *s = 0;
}

/* 0x27060: a picture from the data file, to screen n */
void pcx_load(char *name, int n)
{
    char hdr[200];
    long new_var;
    long t;
    long size;

    datfind(name);
    t = ftell(datfile);
    new_var = datdir[datidx].size;
    size = new_var - 0x380;
    fseek(datfile, t, SEEK_SET);
    fread(hdr, 0x80, 1, datfile);
    fread(screen0_s[n], size, 1, datfile);
}

/* 0x270dc: a picture from a file, to screen n */
int pcxfile_load(char *name, int n)
{
    char hdr[200];
    FILE *f;
    long size;

    f = fopen(name, "rb");
    if (f == NULL)
        return 0;
    size = flength(f);
    size -= 0x380;
    fread(hdr, 0x80, 1, f);
    if (size > 0xfa00) {
        fclose(f);
        return 0;
    }
    fread(screen0_s[n], size, 1, f);
    fclose(f);
    return 1;
}

/* 0x2717c: the .GAM file of the track: its pictures, where it starts, and the colours that move */
void gam_load(void)
{
    char buf[80];
    char tmp[16];
    short i, j;
    char *p;

    path_join(".GAM");
    file_found = datfind(file_name);
    if (file_found == 0 && edited != 0)
        logerr(file_name);
    read_line(gam7eabc[0], datfile);
    read_line(gam7eabc[1], datfile);
    read_line(gam7eaa0[0], datfile);
    read_line(gam7eaa0[1], datfile);
    read_line(back_file, datfile);
    read_line(buf, datfile);
    for (i = 0; i <= 1; i++) {
        strcpy(tmp, "A_");
        p = gam7eabc[i];
        strcat(tmp, p);
        strcpy(p, tmp);
        strcpy(tmp, "A_");
        p = gam7eaa0[i];
        strcat(tmp, p);
        strcpy(p, tmp);
    }
    view_x = atoi(buf) + 0x400;
    read_line(buf, datfile);
    view_y = atoi(buf) + 0x400;
    read_line(buf, datfile);
    for (j = 0; j <= 7; j++) {
        read_line(buf, datfile);
        order_a[j] = atoi(buf);
        order_a[j] += 0x3e0;
        read_line(buf, datfile);
        order_b[j] = atoi(buf);
        order_b[j] += 0x3e0;
    }
    read_line(buf, datfile);
    cycle_wait = atoi(buf);
    if (cycle_wait) {
        read_line(buf, datfile);
        cycle_every = atoi(buf);
        read_line(buf, datfile);
        cycle_rest = atoi(buf);
        read_line(buf, datfile);
        cycle4_every = atoi(buf);
        cycle_wait = 1;
    }
    strcpy(pic_file, gam7eabc[0]);
    if ((shoot_out || two_race) && split_screen)
        strcpy(back_file, "BLANK.PCX");
}

/* 0x274a4: on which row of the screen something at each distance stands */
void ytab_init(void)
{
    int h, r, i, y;

    h = 0xf0;
    y = 0x78 - (short)h / 2;
    tb6bd00[0] = y + h;
    for (i = 1; i < 0x1000; i++) {
        h = 0x4650 / i;
        r = 0x4650 - h * i;
        if (r > i / 2)
            h++;
        if (h < 0x15)
            h = 0x15;
        if (h > 0xf0)
            h = 0xf0;
        y = 0x78 - (short)h / 2;
        tb6bd00[i] = y + h;
    }
}

/* This site inlines the real seekdat/readdat (defined early); undo the call-site aliases here. */
#undef seekdat
#undef readdat

/* 0x2754c: the pictures of the surfaces of this track: dust and splashes */
void effects_load(void)
{
    int ptr1[42], offs1[42], offs2[42], ptr2[42];
    long base;
    short n1, n2;
    short i, j, found;
    int size;

    for (i = 0; i <= 0x28; i++) {
        offs1[i] = -1;
        offs2[i] = -1;
    }
    effect_next = effect_mem;
    n1 = 0;
    n2 = 0;
    datfind("EFFECTS.SP");
    base = ftell(datfile);
    for (i = 0; i <= nsurfs; i++) {
        if (surfs[i].k1[track - 1] == 1) {
            found = 0;
            for (j = 0; j <= 0x28; j++)
                if (offs1[j] == surfs[i].dust_id) {
                    found = j + 1;
                    break;
                }
            if (found == 0) {
                size = surfs[i].dust_size * surfs[i].dust_frames;
                seekdat(base + surfs[i].dust_id);
                readdat(effect_next, size);
                surfs[i].dust_pics = (int)effect_next;
                offs1[n1] = surfs[i].dust_id;
                ptr1[n1++] = (int)effect_next;
                effect_next += size;
            } else
                surfs[i].dust_pics = ptr1[found - 1];
        }
        if (surfs[i].k2[track - 1] == 1) {
            found = 0;
            for (j = 0; j <= 0x28; j++)
                if (offs2[j] == surfs[i].spray_id) {
                    found = j + 1;
                    break;
                }
            if (found == 0) {
                size = surfs[i].spray_size * surfs[i].spray_frames;
                seekdat(base + surfs[i].spray_id);
                readdat(effect_next, size);
                surfs[i].spray_pics = (int)effect_next;
                offs2[n2] = surfs[i].spray_id;
                ptr2[n2++] = (int)effect_next;
                effect_next += size;
            } else
                surfs[i].spray_pics = ptr2[found - 1];
        }
    }
}
#define seekdat seekdat_x
#define readdat readdat_x

void pcx_tiles(void);

/* 0x277b8: the pictures of the road */
void track_pics_load(void)
{
    short i;
    char *c, *a, *b;
    char tmp[16];
    int q, d;

    q = tiles_size / 4;
    d = q + q;
    c = tiles_mem;
    a = c;
    b = c + d;
    for (i = 0; i <= 1; i++) {
        strcpy(tmp, gam7eabc[i]);
        pcx_load(tmp, 2);
        v7eb58 = a;
        pcx_src = screen2;
        v7d99c = screen0;
        pcx_tiles();
        strcpy(tmp, gam7eaa0[i]);
        pcx_load(tmp, 2);
        v7d99c = screen0;
        v7eb58 = b;
        pcx_src = screen2;
        pcx_tiles();
        if (i != 1) {
            a += q;
            b += q;
        }
    }
}

/* 0x278c4: waits until no key or button is held. flag: Esc stops it */
void wait_release(short flag)
{
    for (;;) {
        if (flag && last_scan == 1)
            return;
        player_keys = keys_one;
        buttons_poll();
        if (key_select)
            btn_go = 1;
        if (btn_go == 0 && btn_fire == 0 && btn_brake == 0 && btn_hop == 0)
            return;
    }
}

/* 0x27920: waits for a key or button. mode 1 and 2: returns 1 for Esc; mode 2: not longer than 1088 ticks */
int wait_input(short mode)
{
    btn_go = 0;
    btn_fire = 0;
    btn_brake = 0;
    btn_hop = 0;
    if (mode == 2)
        ticks = 0;
    for (;;) {
        player_keys = keys_one;
        buttons_poll();
        if (mode == 2 && ticks >= 0x440)
            return 0;
        if (mode && last_scan == 1)
            return 1;
        if (key_select)
            return 0;
        if (key_f10) {
            screenshot();
            while (key_f10)
                ;
        }
        if (btn_go || btn_fire || btn_brake || btn_hop)
            return 0;
    }
}

void tilemap_fill(void);

/* the same as in sprites.c, for track_load and data_load: here the compiler may put them inside */
static void seekdat_in(long ofs)
{
    fseek(datfile, ofs, SEEK_SET);
}

static long telldat_in(void)
{
    return ftell(datfile);
}

static void readdat_in(void *buf, int n)
{
    fread(buf, n, 1, datfile);
}
void pal_6bit_x(unsigned char *p);
#pragma aux pal_6bit_x "pal_6bit_"

/* 0x279e8: loads the track */
void track_load(void)
{
    int m;
    char name[20];
    int skip;
    unsigned char c;
    char *pal;
    char (*sp)[8], (*end)[8];
    int row, j;
    long t;
    short i;

    itoa(track, track_name, 10);
    if (map_mode && split_screen == 0) {
        datfind((char *)medal_file);
        t = telldat_in();
        if (bonus_race)
            cup_race = 2;
        m = cup_race - 1;
        m *= 0xf3c;
        seekdat_in(t + m);
        readdat_in(medal_pic, 0xf3c);
        if (bonus_race)
            cup_race = 5;
    }
    strcpy(shrink_file, "SHRINK");
    strcat(shrink_file, track_name);
    strcat(shrink_file, ".PCX");
    strcpy(entname, track_name);
    strcat(entname, ".SPW");
    strcpy(par_file, track_name);
    strcat(par_file, ".PAR");
    strcpy(name, track_name);
    strcat(name, ".RD");
    gam_load();
    pal = p7d718;
    datfind(pic_file);
    seekdat(telldat() + datsize() - 0x300);
    readdat(pal, 0x300);
    pal_6bit_x((unsigned char *)pal);
    path_join(".POS");
    file_found = datfind(file_name);
    if (file_found == 0 && edited != 0)
        logerr(file_name);
    readdat_in(map, 0x2000);
    readdat_in(&ncells, 2);
    v88ba0 = ncells / 4;
    path_join(".SIN");
    file_found = datfind(file_name);
    if (file_found == 0 && edited != 0)
        logerr(file_name);
    sp = sin7ad88;
    end = sp + 0x6c;              /* the game's `lea edi,[esi+0x360]`, 0x27d80 */
    do {
        readdat_in(&skip, 4);
        readdat_in(sp, 8);
        sp++;
    } while (sp != end);
    v7d870 = (char *)sin7ad88;
    if (demo_state == 0 || demo_state == 3)
        pcx_load(back_file, 1);
    tiles_base = tiles_mem;
    tilemap_fill();
    path_join(".M");
    file_found = datfind(file_name);
    if (file_found == 0 && edited != 0)
        logerr(file_name);
    for (row = 0x20; row != 0x60; row++) {
        int o = scale_w;

        o = o * row * 4;
        tilep = (int *)((char *)tilemap + o);
        tilep += 0x20;
        for (j = 1; j <= 0x40; j++) {
            readdat_in(&c, 1);
            *tilep++ = (int)(tiles_mem + (c << 10));
        }
    }
    track_pics_load();
    ents_load();
    file_found = datfind(name);
    if (file_found == 0 && edited != 0)
        logerr(name);
    readdat_in(&nlines, 2);
    linep = v7ed14;
    nlines--;
    for (i = 0; i <= nlines; i++) {
        readdat_in(&rd7ee0c, 0xe);
        lx0 = rd7ee0c.x0 + 0x400;
        lx1 = rd7ee0c.x1 + 0x400;
        ly0 = rd7ee0c.y0 + 0x400;
        ly1 = rd7ee0c.y1 + 0x400;
        if (i == 0) {
            finish_y = ly0;
            finish_x = lx0;
        }
        trklines[i].f06 = rd7ee0c.f0a;
        trklines[i].pts = linep;
        trklines[i].n = line_points();
    }
}

/* 0x28038: the tables that make a picture smaller; one: only those for the intro */
void kartsets_load(int one)
{
    int n, k;
    short i;

    p7d838 = v7d844;
    if (one) {
        n = 1;
        datfind("ACTION.SP");
        {
            char *buf = screen2;       /* loaded before datfile */
            FILE *f = datfile;
            fread(buf, 0x5e2, 1, f);
        }
    } else
        n = 6;
    for (k = 0; k < n; k++) {
        if (0 != one)
            datfind("251X6.INF");
        else
            datfind(kartsets[k].name);
        for (i = 0; i <= 9; i++) {
            short *p;
            short h, w;
            short sz;

            p = kartfr[k][i] = p7d838;
            fread(&w, 2, 1, datfile);
            *p++ = w;
            fread(&h, 2, 1, datfile);
            *p = h;
            p7d838 += 2;
            sz = *p;                      /* h, read back through p */
            sz = (sz + 1) * w * 4;
            fread(p7d838, sz, 1, datfile);
            a7d838x += sz;
        }
    }
}

/* The block carving is done on the pointers as ints: char * arithmetic gets scheduled differently. */

/* 0x28180: what is the same for all tracks */
void data_load(void)
{
    datfind("MAP.XY");
    fread(map_dot_x, 0x800, 1, datfile);
    fread(map_dot_y, 0x800, 1, datfile);
    file_found = datfind("WACKY.SDX");
    if (file_found == 0 && edited != 0)
        logerr("WACKY.SDX");
    fread(&nsurfs, 2, 1, datfile);
    fread(surfs, nsurfs * 0x12e, 1, datfile);
    a75c = (a844 = (a6a4 = (a660 = (a6a0 = a750) + vectors_size) + v7d658) + tilemap_size) + kartsets_size;
    a69c = (a6a0 += 4);
    a6a0 -= 4;
    nsurfs--;
    a698 = a6a0;
    a698 += 0x3bf8;
    file_found = datfind("TRIG.DAT");
    if (file_found == 0 && edited != 0)
        logerr("TRIG.DAT");
    readdat_in(vectors, vectors_size);
    file_found = datfind("NDIST");
    if (file_found == 0 && edited != 0)
        logerr("NDIST");
    readdat_in(v7d660, v7d658);
    face_mem = (int)(faces_mem + 0x18f00);
    datfind("CARS.SP");
    readdat_in(faces_mem, 0x18f00);
    datfind("GIG.MOV");
    fread(&banner_steps, 2, 1, datfile);
    fread(((char *)banner_path), banner_steps * 4 + 4, 1, datfile);
    kartsets_load(1);
}

