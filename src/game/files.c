/* ---- 0x26ec4, 37 bytes: palette 8-bit to 6-bit, 0x300 bytes in place (callers 0x18537, 0x194e7,
 * 0x27c46; inlined in dat_pal and file_pal). */
void pal_6bit(unsigned char *p)
{
    short i;

    for (i = 1; i <= 0x300; i++) {
        *p = (short)((short)*p >> 1) >> 1;
        p++;
    }
}

/* ---- 0x26eec, 118 bytes, no callers (dead code): the last 0x300 bytes of the WACKY.DAT entry name
 * (a PCX palette) into buf, made 6-bit. The game inlines seekdat(telldat() + datsize() - 0x300);
 * the two temps reproduce the inlined calls' order (the since2 pattern of car_laps). */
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

/* ---- 0x27028, 56 bytes: the length of an open file, keeping its position (inlined in file_pal). */
long flength(FILE *f)
{
    long cur, n;

    cur = ftell(f);
    fseek(f, 0, SEEK_END);
    n = ftell(f);
    fseek(f, cur, SEEK_SET);
    return n;
}

/* ---- 0x26f64, 140 bytes: the palette at the end of the PCX file name into buf, made 6-bit
 * (caller 0x349cf in 0x348f4). */
void file_pal(char *name, unsigned char *buf)
{
    FILE *f;

    f = fopen(name, "rb");
    fseek(f, flength(f) - 0x300, SEEK_SET);
    fread(buf, 0x300, 1, f);
    fclose(f);
    pal_6bit(buf);
}

/* ---- 0x26ff0, 56 bytes: reads a CR-terminated line from f into s (the LF after it is read over),
 * NUL-terminated (callers 0x27205, 0x27215, 0x27225 in 0x271ce). */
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

/* ---- 0x27060, 124 bytes: the picture data of the WACKY.DAT entry name (after the 128-byte PCX
 * header, without the 0x300-byte palette) into the screen buffer screen0[n] (callers frame_draw
 * 0x133fe, 0x17dee, 0x18625, the menus).
 * differs (near-miss, 33 vs 33 insns, n and size swap ESI/EDI): tried declaration orders, five
 * parameter-name pairs, short n, the seek as one expression, a pointer temp. size - 0x380 up front
 * (the game's `sub edi,0x380` before the header read) is right. 24 more spellings (iter 18,
 * .work/probe_pcxload/{P,Q}.C): both locals' types (int/long/unsigned/long cast), separate, last
 * and split declarations, register, n copied into a local, a pointer temp at the definition and at
 * the use, a struct-pointer and a datidx temp, two-statement size, the sub at the use, whence 0,
 * unsigned and long n, and the global externs declared in the other order - all give the same five
 * rows, so the ESI/EDI pairing is a 9.5b tie-break (GOTCHAS "coin flip"), not a missing stmt.
 * iter 98 vbatch (.work/vbatch/pcx_load.py, 8 variants, rows in brackets): no-t `fseek(datfile,
 * ftell(datfile), SEEK_SET)` [11], no-size `- 0x380` in the fread arg [14], both deleted [14],
 * size before ftell [11], t reused as size [12], `char *dst = screen0_s[n]` at the top [9],
 * `int t` [5], `unsigned long size` [5]. Neither local is a compiler temp; the pairing stands.
 * iter 105: 25 more, each traced (findings/compiler.md "iter 105"): every spelling, K&R parameters,
 * inner blocks, do/while(0) give the same allocator input; flipsim.py: n must gain savings, size lose
 * some, or one temp appear at list positions 2..9 / id27 vanish. Callee knowledge (datfind defined
 * before/after, its declaration, modify pragmas on the four callees): never under 5 rows.
 * iter 114 MATCH (wcperm.py, the decomp-permuter driver ported to wcc95emu): the winning spelling is
 * split declarations plus a temp for the size load - `long new_var; long t; long size;` and
 * `new_var = datdir[datidx].size; size = new_var - 0x380;` (108 s alone, verified in place). The temp
 * is the extra conflict flipsim's winning positions needed; the hand searches never split the
 * declaration and took the temp in one. */
extern char *screen0_s[];
#pragma aux screen0_s "_screen0"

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

/* ---- 0x270dc, 160 bytes: the same from the PCX file name; 0 when it does not open or its data
 * is over 64000 bytes, else 1 (caller 0x349b7 in 0x348f4). */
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

/* ---- 0x2717c, 806 bytes: reads the track's .GAM text from WACKY.DAT (caller 0x27c01 in 0x279e8):
 * the four 14-byte names gam7eabc[0..1] and gam7eaa0[0..1] (each given an "A_" prefix), the name
 * gam6a4e0 (BLANK.PCX in a split/two-player game with v88bde), the start point view_x/view_y
 * (+0x400), a skipped line, the eight start-order pairs order_a/order_b (+0x3e0) and, when v88b60,
 * the three values v88b5a, v88b4e, v88b4c. str7d784 = the first name. */
extern char gam7eabc[2][14], gam7eaa0[2][14], gam6a4e0[], str7d784[];
#pragma aux gam7eabc "_arr7eabc"
#pragma aux gam7eaa0 "_arr7eaa0"
#pragma aux gam6a4e0 "_arr6a4e0"
extern short v88b60, v88b5a, v88b4e, v88b4c;

void gam_load(void)
{
    char buf[80];
    char tmp[16];
    short i, j;
    char *p;

    path_join(".GAM");
    v88bd6 = datfind(str7d7b8);
    if (v88bd6 == 0 && v88bea != 0)
        logerr(str7d7b8);
    read_line(gam7eabc[0], datfile);
    read_line(gam7eabc[1], datfile);
    read_line(gam7eaa0[0], datfile);
    read_line(gam7eaa0[1], datfile);
    read_line(gam6a4e0, datfile);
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
    v88b60 = atoi(buf);
    if (v88b60) {
        read_line(buf, datfile);
        v88b5a = atoi(buf);
        read_line(buf, datfile);
        v88b4e = atoi(buf);
        read_line(buf, datfile);
        v88b4c = atoi(buf);
        v88b60 = 1;
    }
    strcpy(str7d784, gam7eabc[0]);
    if ((twoplayer || splitscreen) && v88bde)
        strcpy(gam6a4e0, "BLANK.PCX");
}

/* ---- 0x274a4, 168 bytes: fills tb6bd00[0..0xfff], the screen row of the ground at distance i:
 * height h = 0x4650 / i rounded, clamped to 0x15..0xf0, row 0x78 - h/2 + h (caller 0x3677a). */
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

/* ---- 0x2754c, 620 bytes: loads the surface animations of this track from EFFECTS.SP (caller
 * 0x17d6f in 0x17928): for surfaces 0..v88b7c whose k1/k2 byte for the track is 1, the frames
 * (f108 * f112 resp. f114 * f11e bytes at offset f100/f104) go to v7d80c (from v7d820) unless a
 * surface before it uses the same offset, which then shares the frames (f126/f12a). */
extern char *v7d80c, *v7d820;
extern short v88b7c;

/* This site inlines the real seekdat/readdat (defined early); undo the call-site aliases here. */
#undef seekdat
#undef readdat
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
    v7d80c = v7d820;
    n1 = 0;
    n2 = 0;
    datfind("EFFECTS.SP");
    base = ftell(datfile);
    for (i = 0; i <= v88b7c; i++) {
        if (surfs[i].k1[track - 1] == 1) {
            found = 0;
            for (j = 0; j <= 0x28; j++)
                if (offs1[j] == surfs[i].f100) {
                    found = j + 1;
                    break;
                }
            if (found == 0) {
                size = surfs[i].f108 * surfs[i].f112;
                seekdat(base + surfs[i].f100);
                readdat(v7d80c, size);
                surfs[i].f126 = (int)v7d80c;
                offs1[n1] = surfs[i].f100;
                ptr1[n1++] = (int)v7d80c;
                v7d80c += size;
            } else
                surfs[i].f126 = ptr1[found - 1];
        }
        if (surfs[i].k2[track - 1] == 1) {
            found = 0;
            for (j = 0; j <= 0x28; j++)
                if (offs2[j] == surfs[i].f104) {
                    found = j + 1;
                    break;
                }
            if (found == 0) {
                size = surfs[i].f114 * surfs[i].f11e;
                seekdat(base + surfs[i].f104);
                readdat(v7d80c, size);
                surfs[i].f12a = (int)v7d80c;
                offs2[n2] = surfs[i].f104;
                ptr2[n2++] = (int)v7d80c;
                v7d80c += size;
            } else
                surfs[i].f12a = ptr2[found - 1];
        }
    }
}
#define seekdat seekdat_x
#define readdat readdat_x

/* ---- 0x277b8, 266 bytes: loads the track's pictures (caller 0x27f18 in 0x279e8): for each of the
 * two gam7eabc / gam7eaa0 names, pcx_load into screen 2 and the asm 0x376d7 copies it (screen0 ->
 * v7d99c, screen2 -> pcx_src) to v7eb58, which steps through v7d75c by a quarter of v7d604, the second
 * set starting half of v7d604 further on. */
extern char *v7eb58, *v7d99c, *v7d75c;
extern int v7d604;
void pcx_tiles(void);

void track_pics_load(void)
{
    short i;
    char *c, *a, *b;
    char tmp[16];
    int q, d;

    q = v7d604 / 4;
    d = q + q;
    c = v7d75c;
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

/* ---- 0x278c4, 91 bytes: waits until no input is held - keyboard (key_select sets btn_go) and the four
 * joy88b4x flags, polled through buttons_poll; with flag, the abort key (last_scan == 1) ends it early
 * (callers 0x18767, 0x18e99, 0x195c0, 0x1c7d9, 0x1cc2a). */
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

/* ---- 0x27920, 200 bytes: waits for an input; 1 for the abort key (with mode), else 0 on any key
 * or joy88b4x flag or, in mode 2, after 0x440 ticks; the screenshot key is served while waiting
 * (callers 0x17f24, 0x17fa0, 0x1c7ea, 0x1c801, 0x1da77). */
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
        if (key88ccd) {
            screenshot();
            while (key88ccd)
                ;
        }
        if (btn_go || btn_fire || btn_brake || btn_hop)
            return 0;
    }
}

/* ---- 0x279e8, 1614 bytes: loads track `track` (caller 0x17d6a in 0x17928): its picture set from
 * 0x80ace (0xf3c bytes per v88b88; 2 while v7ec80, then 5) unless v88ca0/v88bde; the names
 * SHRINK<n>.PCX, <n>.SPW (entname), <n>.PAR, <n>.RD; gam_load; the palette of str7d784 into p7d718;
 * <n>.POS: the 0x2000-byte map (64x64 shorts, zone classes, map_at src/ww.c:1513) and ncells
 * (its max; v88ba0 = ncells / 4); <n>.SIN: 0x6c 12-byte records at 0x7ad88 - the first dword
 * is read and dropped, the kept pair is the surface class of that tile with mask byte 0 /
 * nonzero, read back by surface_at 0x37b80-0x37ba9 (findings/formats.md); screen 1 from gam6a4e0 unless v7d998 is 1 or 2; tilemap_fill;
 * <n>.M: rows 0x20..0x5f of tilemap (v7d648 dwords each), 0x40 tile pointers v7d75c + b * 0x400 from
 * offset 0x80, b = 1..107 (tile 32x32, mask half at v7d75c + 0x1b000); track_pics_load; ents_load; <n>.RD: v88b7a + 1 lines of 14 bytes, each a segment
 * (+0x400) whose points line_points appends at linep (trklines[i]: points, count, f0a).
 * Most DAT reads here are the inlined seekdat/readdat/telldat (the _in copies), the palette ones
 * real calls, pal_6bit a call (alias).
 * Two shapes this function needed for its bytes (iter 29): the .SIN loop as a do/while whose end
 * pointer comes from the loop variable (`end = sp + 0x6c` -> `lea edi,[esi+0x360]` 0x27d80; the `for`
 * with the folded constant compares against an immediate, a `while` adds a second pre-test), which
 * also hoists the fread count (`mov ebp,1` 0x27d86, `mov ebx,ebp` 0x27d9a/0x27dae); and the 0x80ace
 * seek written on its own local (`m = v88b88 - 1; m *= 0xf3c; seekdat_in(t + m);`) so that the
 * sign-extend lands in ECX and the decrement is `dec ecx` (0x27a49/0x27a50) instead of 9.5b's
 * `movsx eax` + `lea ecx,[eax - 1]` for the one-expression form. */
struct rdrec { short x0, y0, x1, y1, f08, f0a, f0c; };
extern struct rdrec rd7ee0c;
#pragma aux rd7ee0c "_arr7ee0c"
extern char str7eb6c[], str6a4b8[], sin7ad88[0x6c][8];
#pragma aux str7eb6c "_arr7eb6c"
#pragma aux str6a4b8 "_arr6a4b8"
#pragma aux sin7ad88 "_arr7ad88"
extern char *v7d870, *tiles_base, *tilemap;
extern int v7d648, *v7d688;
extern short *v7ed14, v88ba0;
void tilemap_fill(void);

/* The DAT helpers as the game inlines them at some sites (the seekdat/readdat/telldat macros
 * above name non-inlinable aliases); pal_6bit called, not inlined. */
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

    itoa(track, str7d770, 10);
    if (v88ca0 && v88bde == 0) {
        datfind((char *)lit80ace);
        t = telldat_in();
        if (v7ec80)
            v88b88 = 2;
        m = v88b88 - 1;
        m *= 0xf3c;
        seekdat_in(t + m);
        readdat_in(img7eb5c, 0xf3c);
        if (v7ec80)
            v88b88 = 5;
    }
    strcpy(str7eb6c, "SHRINK");
    strcat(str7eb6c, str7d770);
    strcat(str7eb6c, ".PCX");
    strcpy(entname, str7d770);
    strcat(entname, ".SPW");
    strcpy(str6a4b8, str7d770);
    strcat(str6a4b8, ".PAR");
    strcpy(name, str7d770);
    strcat(name, ".RD");
    gam_load();
    pal = p7d718;
    datfind(str7d784);
    seekdat(telldat() + datsize() - 0x300);
    readdat(pal, 0x300);
    pal_6bit_x((unsigned char *)pal);
    path_join(".POS");
    v88bd6 = datfind(str7d7b8);
    if (v88bd6 == 0 && v88bea != 0)
        logerr(str7d7b8);
    readdat_in(map, 0x2000);
    readdat_in(&ncells, 2);
    v88ba0 = ncells / 4;
    path_join(".SIN");
    v88bd6 = datfind(str7d7b8);
    if (v88bd6 == 0 && v88bea != 0)
        logerr(str7d7b8);
    sp = sin7ad88;
    end = sp + 0x6c;              /* the game's `lea edi,[esi+0x360]`, 0x27d80 */
    do {
        readdat_in(&skip, 4);
        readdat_in(sp, 8);
        sp++;
    } while (sp != end);
    v7d870 = (char *)sin7ad88;
    if (v7d998 == 0 || v7d998 == 3)
        pcx_load(gam6a4e0, 1);
    tiles_base = v7d75c;
    tilemap_fill();
    path_join(".M");
    v88bd6 = datfind(str7d7b8);
    if (v88bd6 == 0 && v88bea != 0)
        logerr(str7d7b8);
    for (row = 0x20; row != 0x60; row++) {
        int o = v7d648;

        o = o * row * 4;
        v7d688 = (int *)((char *)tilemap + o);
        v7d688 += 0x20;
        for (j = 1; j <= 0x40; j++) {
            readdat_in(&c, 1);
            *v7d688++ = (int)(v7d75c + (c << 10));
        }
    }
    track_pics_load();
    ents_load();
    v88bd6 = datfind(name);
    if (v88bd6 == 0 && v88bea != 0)
        logerr(name);
    readdat_in(&v88b7a, 2);
    linep = v7ed14;
    v88b7a--;
    for (i = 0; i <= v88b7a; i++) {
        readdat_in(&rd7ee0c, 0xe);
        lx0 = rd7ee0c.x0 + 0x400;
        lx1 = rd7ee0c.x1 + 0x400;
        ly0 = rd7ee0c.y0 + 0x400;
        ly1 = rd7ee0c.y1 + 0x400;
        if (i == 0) {
            v88c06 = ly0;
            v88c04 = lx0;
        }
        trklines[i].f06 = rd7ee0c.f0a;
        trklines[i].pts = linep;
        trklines[i].n = line_points();
    }
}

/* ---- 0x28038, 328 bytes: loads the kart sprite sets into the stream at v7d844 (callers 0x28399,
 * 0x3491a, 0x34e95): with `one`, ACTION.SP (0x5e2 bytes into screen2) and the single set 251X6.INF;
 * else the six sets named in kartset[]. Each set is 10 frames: w, h (shorts) then (h + 1) * w * 4
 * bytes; tab6e470[set * 20 + frame] points at each.
 * MATCH (2026-12-23), no stand-ins. The levers: datfind in an if/else, not a ternary argument (9.5b then strength-reduces k
 * away); p7d838 += sz through an int alias; the block-local declarations with h before w. The frame's last rotation was
 * one compiler temporary too many (the slot sort simulated: any one of ten entries less gives the game's order), and
 * `p = kartfr[k][i] = p7d838` with sz read back through p (0x28121) makes one less. */
struct kartset { int f00; char name[0x12]; };
extern struct kartset kartsets[];
#pragma aux kartsets "_arr7d8b4"
extern short *v7d844;
extern short *kartfr[][20];
#pragma aux kartfr "_tab6e470"

extern int a7d838x;                   /* p7d838 as an int: `add [p7d838],eax` (0x2814f) */
#pragma aux a7d838x "_p7d838"
void kartsets_load(int one)
{
    int n, k;
    short i;

    p7d838 = v7d844;
    if (one) {
        n = 1;
        datfind("ACTION.SP");
        {
            char *buf = screen2;       /* 0x2806a: loaded before datfile */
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
            sz = *p;                      /* 0x28121: h, read back through p */
            sz = (sz + 1) * w * 4;
            fread(p7d838, sz, 1, datfile);
            a7d838x += sz;
        }
    }
}

/* ---- 0x28180, 546 bytes: loads the game-wide data once (caller 0x36770 in 0x35ca4): MAP.XY (two
 * 0x800 tables at 0x802cc, 0x7faca); WACKY.SDX (v88b7c surface records of 0x12e bytes into
 * surfs[], v88b7c left one less); carves the v7d750 block into v7d6a0 (TRIG.DAT, v7d640 bytes),
 * v7d660 (NDIST, v7d658), tilemap, v7d844, v7d75c (sizes v7d658, v7d600, v7d628), with v7d69c =
 * v7d6a0 + 4 (written as a += 4, read, -= 4) and v7d698 = v7d6a0 + 0x3bf8; CARS.SP (0x18f00 bytes at v7d708, v7d6c8 its end);
 * GIG.MOV (v88b80, then v88b80 * 4 + 4 bytes at 0x7b548); then kartsets_load(1). */
extern char arr802cc[], arr7faca[], arr7b548[];
#pragma aux arr802cc "_arr802cc"
#pragma aux arr7faca "_arr7faca"
#pragma aux arr7b548 "_arr7b548"
extern char *v7d660;
extern int v7d640, v7d658, v7d600, v7d628;
/* The block carving is done on the pointers as ints: char * arithmetic gets scheduled differently. */
extern int a6a0, a660, a6a4, a844, a75c, a69c, a698, a750;
#pragma aux a6a0 "_v7d6a0"
#pragma aux a660 "_v7d660"
#pragma aux a6a4 "_v7d6a4"
#pragma aux a844 "_v7d844"
#pragma aux a75c "_v7d75c"
#pragma aux a69c "_v7d69c"
#pragma aux a698 "_v7d698"
#pragma aux a750 "_v7d750"
extern short v88b80;

void data_load(void)
{
    datfind("MAP.XY");
    fread(arr802cc, 0x800, 1, datfile);
    fread(arr7faca, 0x800, 1, datfile);
    v88bd6 = datfind("WACKY.SDX");
    if (v88bd6 == 0 && v88bea != 0)
        logerr("WACKY.SDX");
    fread(&v88b7c, 2, 1, datfile);
    fread(surfs, v88b7c * 0x12e, 1, datfile);
    a75c = (a844 = (a6a4 = (a660 = (a6a0 = a750) + v7d640) + v7d658) + v7d600) + v7d628;
    a69c = (a6a0 += 4);
    a6a0 -= 4;
    v88b7c--;
    a698 = a6a0;
    a698 += 0x3bf8;
    v88bd6 = datfind("TRIG.DAT");
    if (v88bd6 == 0 && v88bea != 0)
        logerr("TRIG.DAT");
    readdat_in(v7d6a0, v7d640);
    v88bd6 = datfind("NDIST");
    if (v88bd6 == 0 && v88bea != 0)
        logerr("NDIST");
    readdat_in(v7d660, v7d658);
    v7d6c8 = (int)(v7d708 + 0x18f00);
    datfind("CARS.SP");
    readdat_in(v7d708, 0x18f00);
    datfind("GIG.MOV");
    fread(&v88b80, 2, 1, datfile);
    fread(arr7b548, v88b80 * 4 + 4, 1, datfile);
    kartsets_load(1);
}

