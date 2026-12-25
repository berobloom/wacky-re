/* files.c: pictures and tracks from the data file */

/* 0x26ec4: a palette of a PCX file (0..252) to that of the VGA card (0..63) */
void pal_6bit(unsigned char *p)
{
    short i;

    for (i = 1; i <= 768; i++) {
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
    fseek(datfile, t + n - 768, SEEK_SET);
    fread(buf, 768, 1, datfile);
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
    fseek(f, flength(f) - 768, SEEK_SET);
    fread(buf, 768, 1, f);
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
    size = new_var - 896;
    fseek(datfile, t, SEEK_SET);
    fread(hdr, 128, 1, datfile);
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
    size -= 896;
    fread(hdr, 128, 1, f);
    if (size > 64000) {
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
    read_line(road_files[0], datfile);
    read_line(road_files[1], datfile);
    read_line(road2_files[0], datfile);
    read_line(road2_files[1], datfile);
    read_line(back_file, datfile);
    read_line(buf, datfile);
    for (i = 0; i <= 1; i++) {
        strcpy(tmp, "A_");
        p = road_files[i];
        strcat(tmp, p);
        strcpy(p, tmp);
        strcpy(tmp, "A_");
        p = road2_files[i];
        strcat(tmp, p);
        strcpy(p, tmp);
    }
    view_x = atoi(buf) + 1024;
    read_line(buf, datfile);
    view_y = atoi(buf) + 1024;
    read_line(buf, datfile);
    for (j = 0; j <= 7; j++) {
        read_line(buf, datfile);
        order_a[j] = atoi(buf);
        order_a[j] += 992;
        read_line(buf, datfile);
        order_b[j] = atoi(buf);
        order_b[j] += 992;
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
    strcpy(pic_file, road_files[0]);
    if ((shoot_out || two_race) && split_screen)
        strcpy(back_file, "BLANK.PCX");
}

/* 0x274a4: on which row of the screen something at each distance stands */
void ytab_init(void)
{
    int h, r, i, y;

    h = 240;
    y = 120 - (short)h / 2;
    ground_y[0] = y + h;
    for (i = 1; i < 4096; i++) {
        h = 18000 / i;
        r = 18000 - h * i;
        if (r > i / 2)
            h++;
        if (h < 21)
            h = 21;
        if (h > 240)
            h = 240;
        y = 120 - (short)h / 2;
        ground_y[i] = y + h;
    }
}

/* This site inlines the real seekdat/readdat (defined early); undo the call-site aliases here. */
#undef seekdat
#undef readdat

/* 0x2754c: the pictures of the surfaces of this track: dust and splashes */
void effects_load(void)
{
    int dust_at[42], dust_ids[42], spray_ids[42], spray_at[42];
    long base;
    short ndust, nspray;
    short i, j, found;
    int size;

    for (i = 0; i <= 40; i++) {
        dust_ids[i] = -1;
        spray_ids[i] = -1;
    }
    effect_next = effect_mem;
    ndust = 0;
    nspray = 0;
    datfind("EFFECTS.SP");
    base = ftell(datfile);
    for (i = 0; i <= nsurfs; i++) {
        if (surfs[i].k1[track - 1] == 1) {
            found = 0;
            for (j = 0; j <= 40; j++)
                if (dust_ids[j] == surfs[i].dust_id) {
                    found = j + 1;
                    break;
                }
            if (found == 0) {
                size = surfs[i].dust_size * surfs[i].dust_frames;
                seekdat(base + surfs[i].dust_id);
                readdat(effect_next, size);
                surfs[i].dust_pics = (int)effect_next;
                dust_ids[ndust] = surfs[i].dust_id;
                dust_at[ndust++] = (int)effect_next;
                effect_next += size;
            } else
                surfs[i].dust_pics = dust_at[found - 1];
        }
        if (surfs[i].k2[track - 1] == 1) {
            found = 0;
            for (j = 0; j <= 40; j++)
                if (spray_ids[j] == surfs[i].spray_id) {
                    found = j + 1;
                    break;
                }
            if (found == 0) {
                size = surfs[i].spray_size * surfs[i].spray_frames;
                seekdat(base + surfs[i].spray_id);
                readdat(effect_next, size);
                surfs[i].spray_pics = (int)effect_next;
                spray_ids[nspray] = surfs[i].spray_id;
                spray_at[nspray++] = (int)effect_next;
                effect_next += size;
            } else
                surfs[i].spray_pics = spray_at[found - 1];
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
        strcpy(tmp, road_files[i]);
        pcx_load(tmp, 2);
        road_to = a;
        pcx_src = screen2;
        road_from = screen0;
        pcx_tiles();
        strcpy(tmp, road2_files[i]);
        pcx_load(tmp, 2);
        road_from = screen0;
        road_to = b;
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
        if (flag && last_scan == KEY_ESC)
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
        if (mode == 2 && ticks >= 1088)
            return 0;
        if (mode && last_scan == KEY_ESC)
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
        m *= 3900;
        seekdat_in(t + m);
        readdat_in(medal_pic, 3900);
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
    pal = next_pal;
    datfind(pic_file);
    seekdat(telldat() + datsize() - 768);
    readdat(pal, 768);
    pal_6bit_x((unsigned char *)pal);
    path_join(".POS");
    file_found = datfind(file_name);
    if (file_found == 0 && edited != 0)
        logerr(file_name);
    readdat_in(map, 8192);
    readdat_in(&ncells, 2);
    quarter_cells = ncells / 4;
    path_join(".SIN");
    file_found = datfind(file_name);
    if (file_found == 0 && edited != 0)
        logerr(file_name);
    sp = sin_table;
    end = sp + 0x6c;
    do {
        readdat_in(&skip, 4);
        readdat_in(sp, 8);
        sp++;
    } while (sp != end);
    sin_start = (char *)sin_table;
    if (demo_state == 0 || demo_state == DEMO_IDLE)
        pcx_load(back_file, 1);
    tiles_base = tiles_mem;
    tilemap_fill();
    path_join(".M");
    file_found = datfind(file_name);
    if (file_found == 0 && edited != 0)
        logerr(file_name);
    for (row = 32; row != 96; row++) {
        int o = scale_w;

        o = o * row * 4;
        tilep = (int *)((char *)tilemap + o);
        tilep += 32;
        for (j = 1; j <= 64; j++) {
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
    linep = line_mem;
    nlines--;
    for (i = 0; i <= nlines; i++) {
        readdat_in(&line_rec, 14);
        lx0 = line_rec.x0 + 1024;
        lx1 = line_rec.x1 + 1024;
        ly0 = line_rec.y0 + 1024;
        ly1 = line_rec.y1 + 1024;
        if (i == 0) {
            finish_y = ly0;
            finish_x = lx0;
        }
        trklines[i].direction = line_rec.direction;
        trklines[i].pts = linep;
        trklines[i].n = line_points();
    }
}

/* 0x28038: the tables that make a picture smaller; one: only those for the intro */
void kartsets_load(int one)
{
    int n, k;
    short i;

    scalep = scale_mem;
    if (one) {
        n = 1;
        datfind("ACTION.SP");
        {
            char *buf = screen2;
            FILE *f = datfile;
            fread(buf, 1506, 1, f);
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

            p = kartfr[k][i] = scalep;
            fread(&w, 2, 1, datfile);
            *p++ = w;
            fread(&h, 2, 1, datfile);
            *p = h;
            scalep += 2;
            sz = *p;                      /* h, read back through p */
            sz = (sz + 1) * w * 4;
            fread(scalep, sz, 1, datfile);
            scalep_add += sz;
        }
    }
}

/* The block carving is done on the pointers as ints: char * arithmetic gets scheduled differently. */

/* 0x28180: what is the same for all tracks */
void data_load(void)
{
    datfind("MAP.XY");
    fread(map_dot_x, 2048, 1, datfile);
    fread(map_dot_y, 2048, 1, datfile);
    file_found = datfind("WACKY.SDX");
    if (file_found == 0 && edited != 0)
        logerr("WACKY.SDX");
    fread(&nsurfs, 2, 1, datfile);
    fread(surfs, nsurfs * 302, 1, datfile);
    tiles_mem_at = (scale_mem_at = (tilemap_at = (ndist_at = (vectors_at = big_mem_at) + vectors_size) + ndist_size) + tilemap_size) + kartsets_size;
    vectors_y_at = (vectors_at += 4);
    vectors_at -= 4;
    nsurfs--;
    a698 = vectors_at;
    a698 += 15352;
    file_found = datfind("TRIG.DAT");
    if (file_found == 0 && edited != 0)
        logerr("TRIG.DAT");
    readdat_in(vectors, vectors_size);
    file_found = datfind("NDIST");
    if (file_found == 0 && edited != 0)
        logerr("NDIST");
    readdat_in(ndist, ndist_size);
    face_mem = (int)(faces_mem + 0x18f00);
    datfind("CARS.SP");
    readdat_in(faces_mem, 0x18f00);
    datfind("GIG.MOV");
    fread(&banner_steps, 2, 1, datfile);
    fread((char *)banner_path, banner_steps * 4 + 4, 1, datfile);
    kartsets_load(1);
}

