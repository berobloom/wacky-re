/* ---- 0x327b4, 41 bytes (no caller found): resets four scale constants of the asm renderer
 * (0x80, 0x80, 0x1000, 0x1000). */
extern int v7d648, v7d644, v7d664, v7d634;

void render_scales(void)
{
    v7d648 = 0x80;
    v7d644 = 0x80;
    v7d664 = 0x1000;
    v7d634 = 0x1000;
}

/* ---- 0x327e0, 241 bytes (caller main_menu 0x2028c, before the race loop): picks the first two
 * players other than myplayer into v7ec70 and v7ec6c, then loads DIGGER.SP (0x2140 bytes each,
 * 8 frames of 0x428) over their CARS.SP slots in v7d708 (stride 0x31e0) and points faces[].img[0..7]
 * at them. f328d4 (after the loop) reloads CARS.SP. What the mode is: LIKELY a digger race;
 * evidence is only the file name. */
extern int iv7ec70, iv7ec6c;
#pragma aux iv7ec70 "_v7ec70"
#pragma aux iv7ec6c "_v7ec6c"

void digger_load(void)
{
    int i;
    char *p;

    for (i = 0; i <= 7; i++)
        if (i != myplayer) {
            iv7ec70 = i;
            break;
        }
    for (i = 0; i <= 7; i++)
        if (i != myplayer && i != iv7ec70) {
            iv7ec6c = i;
            break;
        }
    p = v7d708 + iv7ec70 * 0x31e0;
    datfind("DIGGER.SP");
    fread(p, 0x2140, 1, datfile);
    for (i = 0; i < 8; i++) {
        faces[iv7ec70].img[i] = p;
        p += 0x428;
    }
    p = v7d708 + iv7ec6c * 0x31e0;
    fread(p, 0x2140, 1, datfile);
    for (i = 0; i < 8; i++) {
        faces[iv7ec6c].img[i] = p;
        p += 0x428;
    }
}

/* ---- 0x328d4, 573 bytes (caller main_menu 0x202bc, after the digger loop reloaded CARS.SP): puts
 * the eight player sprite file names back into arr7bba0 (PANDA, CAMEL, MOOSE, PELICAN, SHARK,
 * RINGO, ELE, TIGER), points faces[i].img[0..11] at consecutive 0x428-byte frames of v7d708, sets
 * each face's two frame counts f90/f92 (4/2, 4/4, 4/8, 4/8, 2/2, 1/7, 2/2, 1/4), its record size
 * f94 = (f90 + f92 + 12) * 0x428, and img[12..23] plus f90 frames at img[24] and f92 at img[28]
 * from v7d6c8 (the same base for every face). Undoes digger_load. */
void faces_reset(void)
{
    int i, j;
    char *p;

    strcpy(arr7bba0, "PANDA.SP");
    strcpy(arr7bba0 + 0xc, "CAMEL.SP");
    strcpy(arr7bba0 + 0x18, "MOOSE.SP");
    strcpy(arr7bba0 + 0x24, "PELICAN.SP");
    strcpy(arr7bba0 + 0x30, "SHARK.SP");
    strcpy(arr7bba0 + 0x3c, "RINGO.SP");
    strcpy(arr7bba0 + 0x48, "ELE.SP");
    strcpy(arr7bba0 + 0x54, "TIGER.SP");
    p = v7d708;
    for (i = 0; i <= 7; i++) {
        for (j = 0; j < 8; j++) {
            faces[i].img[j] = p;
            p += 0x428;
        }
        for (j = 0; j < 4; j++) {
            faces[i].img[8 + j] = p;
            p += 0x428;
        }
    }
    faces[0].f90 = 4;
    faces[0].f92 = 2;
    faces[1].f90 = 4;
    faces[1].f92 = 4;
    faces[2].f90 = 4;
    faces[2].f92 = 8;
    faces[3].f90 = 4;
    faces[3].f92 = 8;
    faces[4].f90 = 2;
    faces[4].f92 = 2;
    faces[5].f90 = 1;
    faces[5].f92 = 7;
    faces[6].f90 = 2;
    faces[6].f92 = 2;
    faces[7].f90 = 1;
    faces[7].f92 = 4;
    for (i = 0; i <= 7; i++) {
        p = (char *)v7d6c8;
        faces[i].f94 = (faces[i].f90 + 0xc + faces[i].f92) * 0x428;
        for (j = 0; j < 2; j++) {
            faces[i].img[12 + j] = p;
            p += 0x428;
        }
        for (j = 0; j < 2; j++) {
            faces[i].img[14 + j] = p;
            p += 0x428;
        }
        for (j = 0; j < 8; j++) {
            faces[i].img[16 + j] = p;
            p += 0x428;
        }
        for (j = 0; j < faces[i].f90; j++) {
            faces[i].img[24 + j] = p;
            p += 0x428;
        }
        for (j = 0; j < faces[i].f92; j++) {
            faces[i].img[28 + j] = p;
            p += 0x428;
        }
    }
}

/* ---- 0x32b14, 144 bytes (callers chat 0x1x after ESC, f-net paths): drains the BIOS key buffer,
 * calls kbd_off, saves the current int 9 vector (DOS 0x3509: ES:EBX into oldkbd_seg/oldkbd_off) and
 * installs the game's keyboard handler (asm at 0x40907, outside the C modules) with DOS 0x2509.
 * The undo is in chat (0x2509 with oldkbd_off/oldkbd_seg, then kbd_off). */
extern int ioldkbd_seg;
#pragma aux ioldkbd_seg "_oldkbd_seg"
void kbd_isr(void);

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

/* ---- 0x32ba4, 169 bytes (callers kbd_on, chat, 0x32c50): clears every key-state byte the int 9
 * handler sets (0x88cc..0x88ce2 group, 0x7b6d9..0x7b6ef odd bytes) so no key stays held across a
 * handler change. */
extern char v88cd9, v88ce2, v88cd7, v88cda, v88cd4, v88cdc;
extern char kv7b6df, kv7b6e1, kv7b6e3;
#pragma aux kv7b6df "_v7b6df"
#pragma aux kv7b6e1 "_v7b6e1"
#pragma aux kv7b6e3 "_v7b6e3"

void kbd_off(void)
{
    key_select = 0;
    key88ccd = 0;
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
    v7b6d9 = 0;
    v7b6db = 0;
    v7b6dd = 0;
    kv7b6df = 0;
    kv7b6e1 = 0;
    kv7b6e3 = 0;
    v7b6e5 = 0;
    v7b6e7 = 0;
    v7b6e9 = 0;
    v7b6eb = 0;
    v7b6ed = 0;
    v7b6ef = 0;
}

/* ---- 0x32c50, 71 bytes (no direct caller found): gives int 9 back (DOS 0x2509 with
 * oldkbd_off/oldkbd_seg) and clears the key state; the same steps chat does inline. */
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

/* ---- 0x32c98, 41 bytes (no direct caller found): pcx_blit with pcx_src = p, pcx_skip = n and page_draw = a
 * for the call, page_draw restored after; the same steps race_run does inline for the demo records.
 * Followed by fade_out's loop tail (0x32cc1-0x32cf7), which the compiler emits here because fade_out
 * is defined next (see there); check.sh differs only in the tail's two rel32 jumps back to 0x1c03a /
 * 0x1c017 (LAYOUT, iter 56c). */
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

/* ---- 0x1bf94 and 0x32cc1-0x32cf7: fade the palette `p` out to black (callers: frame_draw, main_menu,
 * fn_1c968 and eight more). The mirror of fade_in 0x32cf8: a 0x300-byte working copy (signed bytes), dac_count =
 * 0x100 entries from dac_first = 0, palptr = the copy; with v88caa and musicon set the music fades
 * too (ticks = ticks2 = 0, MUSIC_FadeVolume(0, 4000)); every step lowers each entry above 0 by
 * v88c46 (read as a word for the test, 0x1c033), clamped at 0, then dac_load uploads it; stops after a
 * step with no entry above 0. The k counter (0..2) is computed but unused, as in fade_in.
 * Layout (CONFIRMED by this rebuild): defined HERE, after pic_show and before its mirror fade_in, the
 * compiler emits the loop tail (the clamp store, k, i++, dac_load, the epilogue) here, at 0x32cc1
 * straight after pic_show's `ret`, and the entry block where the tail call in fade_out_screen jumps to it,
 * at 0x1bf94; that is the game's layout. Instruction-identical in both parts; the only differing
 * bytes are the six rel32 displacements between them, each 0x2c4 short = the size our build lacks
 * between 0x1c068 and 0x32cc1, so a LAYOUT match. Spellings that mattered: the copy loop is a
 * `while` on k (a `for` gets an alignment nop; `for` on i swaps the i/k registers), the clamp in the
 * else arm, k short. */
extern short w88c46;
#pragma aux w88c46 "_v88c46"
extern short v88caa;
int MUSIC_FadeVolume(int tovolume, int milliseconds);

void fade_out(char *p)
{
    signed char cur[0x300];
    short hi, lo;
    short k, i, same;

    lo = 0;
    hi = 0x2ff;
    dac_count = 0x100;
    dac_first = 0;
    k = 0;
    while (k <= 0x2ff) {
        cur[k] = p[k];
        k++;
    }
    palptr = (char *)cur;
    if (v88caa && musicon) {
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
                if (cur[i] - w88c46 >= 0)
                    cur[i] -= w88c46;
                else
                    cur[i] = 0;
            }
            if (++k > 2)
                k = 0;
        }
        dac_load();
    } while (!same);
}

/* ---- 0x32cf8, 218 bytes (callers race_run 0x307a9, main_menu 0x1e9d4, 0x1ec2e, ...): fades the
 * VGA palette in from black to `target`: a 0x300-byte working palette (signed bytes) starts at 0
 * and every step moves each entry by v88c46 towards target, clamped, then dac_load uploads it
 * (palptr = working copy, dac_count = 0x100 entries from dac_first = 0); stops after a step with no
 * change. The k counter (0..2, the RGB component) is computed but unused.
 * iter 97: the init loop is a `do` with `k = 0;` written before `i = 0;`, and `palptr = cur` is
 * written before `dac_count`/`dac_first` - that gives the game's i EDX / k EBX (0x32d20, 0x32d23)
 * and its `mov eax,esp` above the dac_count store (0x32d38). Byte-identical. (The same function as a
 * `for` init loop keeps i EBX / k EDX, 13 rows: iter 97 tried 14 whole-file spellings - the comma
 * order `for (k = 0, i = 0; ...)`, `while` and `for` forms with both init orders, declaration order
 * `short i, k`, chained `k = i = 0` - all 12 to 15 rows.) */
extern char v88c46;

void fade_in(unsigned char *target)
{
    signed char cur[0x300];
    short lo, hi;
    short k, i, same;

    lo = 0;
    hi = 0x2ff;
    k = 0;
    i = 0;
    do {
        cur[i] = 0;
        if (++k > 2)
            k = 0;
        i++;
    } while (i <= 0x2ff);
    palptr = (char *)cur;
    dac_count = 0x100;
    dac_first = 0;
    do {
        same = -1;
        for (i = lo; i <= hi; i++) {
            if (cur[i] < target[i]) {
                cur[i] += v88c46;
                if (cur[i] > target[i])
                    cur[i] = target[i];
                same = 0;
            } else if (cur[i] > target[i]) {
                cur[i] -= v88c46;
                if (cur[i] < target[i])
                    cur[i] = target[i];
                same = 0;
            }
        }
        dac_load();
    } while (!same);
}

/* ---- 0x32dd4, 115 bytes (no direct caller found): size of the DAT entry `name` + pathext (the
 * music extension, .KLM / .MID); datfind seeks to it as a side effect. */
long song_size(char *name)
{
    char buf[20];

    strcpy(buf, name);
    strcat(buf, pathext);
    datfind(buf);
    return datdir[datidx].size;
}

/* ---- 0x32e60, 1963 bytes (callers main_menu before each race / zone): fills the song table
 * songs7c530[] (14-byte names + pathext; load_level reads entry v88b88 - 1, two-player and net
 * entry v88c90). One-player: three songs a/b/c chosen by class + metal (race_cup + cup_offset, 1..6)
 * rotate through slots 0..3 (w88bce 1 -> a, 2 -> b, 3 -> c; it starts at 1), slot 4 is OVERDRIV.
 * Two-player / net: fixed BANSHI, KARD, TURBO, BRICWALL, STARBRAI, FLIGHT.
 * `&"NAME"[0]` gives the game's byte-loop strcpy (a plain literal gets movsd) and keeps the names
 * in CONST at 0x61b34 (extern arrays matched the code but shifted every later CONST string). */
extern char songs7c530[][14];
#pragma aux songs7c530 "_arr7c530"

void songs_pick(void)
{
    char a[16], b[16], c[16];
    int i;

    w88bce = 1;
    if (!twoplayer && !netvoices) {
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
            switch (w88bce) {
            case 1:
                strcpy(songs7c530[i], a);
                w88bce = 2;
                break;
            case 2:
                strcpy(songs7c530[i], b);
                w88bce = 3;
                break;
            case 3:
                strcpy(songs7c530[i], c);
                w88bce = 1;
                break;
            }
        }
        strcpy(songs7c530[4], &"OVERDRIV"[0]);
        strcat(songs7c530[4], pathext);
    } else {
        strcpy(songs7c530[0], &"BANSHI"[0]);
        strcat(songs7c530[0], pathext);
        strcpy(songs7c530[1], &"KARD"[0]);
        strcat(songs7c530[1], pathext);
        strcpy(songs7c530[2], &"TURBO"[0]);
        strcat(songs7c530[2], pathext);
        strcpy(songs7c530[3], &"BRICWALL"[0]);
        strcat(songs7c530[3], pathext);
        strcpy(songs7c530[4], &"STARBRAI"[0]);
        strcat(songs7c530[4], pathext);
        strcpy(songs7c530[5], &"FLIGHT"[0]);
        strcat(songs7c530[5], pathext);
    }
}

/* ---- 0x3360c, 185 bytes (caller 0x35ca4 at 0x36530, start-up): with music on, allocates the race
 * song buffer v7eb00 (0xcb20 bytes) and loads the five menu songs MAINMENU, LEADRBRD, GAMEOVER,
 * SPACEY, ASHES (+ pathext) into malloc'd buffers menusongs[0..4] (0x7c648; menusong = [0]);
 * v7ebb8 sums the bytes. Returns 0 when a malloc fails, else 1.
 * The name offset goes through `n` (the datsize local, homed in EAX) to get the game's EAX/EDX
 * roles; names[i] and six other spellings swap them. */
extern int v7ebb8;
extern char *menusongs[];
#pragma aux menusongs "_menusong"

void makepath_x(char *dst, char *src);
#pragma aux makepath_x "makepath_"

int songs_load(void)
{
    char names[5][12] = { "MAINMENU", "LEADRBRD", "GAMEOVER", "SPACEY", "ASHES" };
    char path[20];
    short i;
    long n;

    v7ebb8 = 0;
    if (musicon) {
        v7ebb8 = 0xcb20;
        v7eb00 = (int)malloc(0xcb20);
        if (!v7eb00)
            return 0;
        for (i = 0; i <= 4; i++) {
            n = i * 12;
            makepath_x(path, (char *)names + n);
            datfind(path);
            n = datsize();
            v7ebb8 += n;
            menusongs[i] = malloc(n);
            if (!menusongs[i])
                return 0;
            fread(menusongs[i], n, 1, datfile);
        }
    }
    return 1;
}

