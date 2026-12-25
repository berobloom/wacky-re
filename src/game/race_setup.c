void fn_16ca0(void)
{
    short i;

    switch (detail_lvl) {
    case 1:
        v88c7c = 0x28;
        break;
    case 2:
        v88c7c = 0x24;
        break;
    case 3:
        v88c7c = 0x20;
        break;
    default:
        break;
    }
    if (twoplayer != 0 || netvoices != 0)
        v88c7c = 0x24;
    v88c54 = 0x78;
    i = race_engine_s;
    v88c7a = v88c7c >> 1;
    if (i == 2) {
        for (i = 0; i <= 199; i++)
            w7e730[i] = w7e584[i];
    } else {
        for (i = 0; i <= 199; i++)
            w7e730[i] = w7e8c4[i];
    }
    v7ea5c = v7ed08;
}

extern short arr16[];               /* 0x6AA90: per-vehicle state shorts (0x68 stride) */
extern short order_a[], order_b[];  /* 0x7D7CC / 0x7D7E0: start order tables */
extern short v70720[];              /* 0x70720 (indexed table) */

void fn_1bf00(void);

struct trkline { short *pts; short n, f06; };
extern struct trkline trklines[];
#pragma aux trklines "_arr72350"
extern struct trkline *v7d7f8;

/* differs (4 rows, 324 bytes = the game's length; 22 rows are the masked-fixup artefact
 * [reg - @]/[reg + @]): the a <= 1 arm loads pts first, the game f06 and n first and pts last
 * (0x16d8b-0x16d9a). Iter 102 vbatch 8 variants (.work/vbatch/fn_16d68.py): the other five orders of
 * the three stores cost 5, 5, 7, 12 and 12 rows, so the written f1a / f10 / f5e is the closest of
 * all six, and dropping the `(int)` cast, moving the f1c store last or an explicit `short nn` for
 * v7d7f8->n emit the same bytes as this - the pair swap is 9.5b's schedule, not the source's.
 * All 6 orders of the three stores, f1c stored first, f1c re-read as the index,
 * *(int *)v7d7f8 and permute.py (20 rounds) leave it. Iter 37 rewrite (58 -> 26): named fields
 * instead of WS/WI absolute addresses (the game addresses players[] through fixups), v7d7f8 itself
 * as the trkline pointer (the game caches it in ESI and stores it once at the exit), and the inner
 * refresh works on players[a] (0x16e0b `mov edx,eax`) - the old C used players[a - 1] there. */
void fn_16d68(int a, int b, int face)   /* arg regs: EAX, EDX, EBX */
{
    int i;

    if (a <= 1) {
        v7d7f8 = &trklines[(short)face];
        players[1].f1c = face;
        players[1].f1a = v7d7f8->f06;
        i = (int)v7d7f8->pts;   /* through i, loaded before the count (iter 107 astperm: 4 -> 0) */
        players[1].f10 = v7d7f8->n;
        players[1].f5e = i;
    } else {
        v7d7f8 = &trklines[players[a - 1].f1c];
        players[a].f1a = v7d7f8->f06;
        players[a].f5e = players[a - 1].f5e;
        players[a].f10 = players[a - 1].f10;
        players[a].f1c = players[a - 1].f1c;
        for (i = 1; i <= b; i++) {
            players[a].x = *(short *)players[a].f5e;
            players[a].f5e += 2;
            players[a].y = *(short *)players[a].f5e;
            players[a].f5e += 2;
            if (--players[a].f10 == 0) {
                if (++players[a].f1c > v88b7a)
                    players[a].f1c = 0;
                v7d7f8 = &trklines[players[a].f1c];
                players[a].f1a = v7d7f8->f06;
                players[a].f5e = (int)v7d7f8->pts;
                players[a].f10 = v7d7f8->n;
            }
        }
    }
}

void fn_16f90(void);

/* MATCH (iter 36): nplayers is the working variable (no local copy); the game caches it in SI
 * across the function, which is what the old `n` local imitated. */
void fn_16eac(void)
{
    int cnt, i;              /* cnt is 32-bit: `cmp ebx,ecx` 0x16eec against the cached nplayers */

    cnt = 0;
    for (i = 1; i <= nplayers; i++)
        if (players[i].f02 == 2 && players[i].f56 == 4)   /* +2, not place (0x16ec5 cmp [eax+0x6aa92],2) */
            cnt++;
    if (cnt >= nplayers) {
        nplayers += 2;
        v7eca4++;
        if (nplayers > 0x12)
            nplayers = 0x12;
        fn_16f90();
    }
}

void srand(unsigned);
int rand(void);

/* MATCH (2026-12-23): 24 of the 26 rows were fn_17928's switch table behind our function, because fn_16f90, fn_173c4 and
 * fn_17888 stood elsewhere in this file; they are now in the game's order. The other 2 were instruction order (0x16f2f);
 * the block cut before the compare is a stand-in for whatever ended the block there. */
void fn_16f24(void)
{
    int r, m, i, c;

    nplayers = v7ecb0;
    c = 0x104;                  /* EDI across the rand loop: `mov edx,edi` 0x16f72 */
    m = racetime;
    if (m)
        ;                       /* no code; ends the block, see the note */
    if (m < v88b7a)
        m = v88b7a;
    srand(m);
    do {
        r = rand();
    } while (r < 0 || r > v88b7a);
    for (i = 1; i <= nplayers; i++)
        fn_16d68(i, c, r);
}

/* ---- 0x16f90, 1076 bytes: pre-race player reset (net branch first).
 * MATCH 2026-12-23. `dy * 2` on a short pointer (STRONGLY SUPPORTED): only `(x << 1) * 2` gives the game's `imul edx,edx,4`
 * (findings/compiler.md).
 * `j = 0` is added to the eight f0e values and to the first f0a: the loop variable of f28/f30, reused.
 * f14 = |v88c04 - x| is read back in the race: f00 (3 or 4) picks the direction, and f14 counts down by 4. */
#pragma intrinsic(abs)
void fn_16f90(void)
{
    short k, d, bx, dy;
    int j;
    short dx;

    if (netvoices) {
        {
            short me = myplayer;

            v70720[0] = me;
        }
        for (v88b72 = 0; v88b72 <= 0x17; v88b72++) {
            players[v88b72].f04 = 2;
            players[v88b72].f62 = 0;
            players[v88b72].f54 = 0;
            players[v88b72].f56 = 0;
            players[v88b72].f12 = 0;
            players[v88b72].f5c = 0;
            players[v88b72].f58 = 0;
            players[v88b72].f00 = 0;
            if (v88b72 <= 7) {
                players[v88b72].f1c = 0;
                players[v88b72].x = order_a[v88b72];
                players[v88b72].y = order_b[v88b72];
                players[v88b72].f1a = *(short *)lit72356;
            }
            for (j = 0; j <= 1; j++) {
                players[v88b72].f28[j] = 0;
                players[v88b72].f30[j] = 0;
            }
            players[v88b72].f02 = 0;
            players[v88b72].cell = 0;
            players[v88b72].place = 0;
            players[v88b72].lap = 0;
            players[v88b72].f08 = v7e794;
        }
        fn_16f24();
        fn_1bf00();
    } else {
        if (!twoplayer) {
            k = 4;
            bx = order_a[0] + 0x50;
            for (d = 1; d <= 8; d++) {
                order_a[k] = bx;
                order_b[k] = order_b[0];
                bx -= 0x14;
                k--;
                if (k < 0)
                    k = 7;
            }
        }
        for (v88b72 = 0; v88b72 <= 7; v88b72++) {
            players[v88b72].f04 = 0;
            players[v88b72].f62 = 0;
            players[v88b72].f54 = 0;
            players[v88b72].f56 = 0;
            players[v88b72].f12 = 0;
            players[v88b72].f5c = 0;
            players[v88b72].f58 = 0;
            players[v88b72].f00 = 0;
            for (j = 0; j <= 1; j++) {
                players[v88b72].f28[j] = 0;
                players[v88b72].f30[j] = 0;
            }
            players[v88b72].x = order_a[v88b72];
            players[v88b72].y = order_b[v88b72];
            players[v88b72].f1a = *(short *)lit72356;
            players[v88b72].f1c = 0;
            dy = abs(v88c06 - players[v88b72].y);
            dx = abs(v88c04 - players[v88b72].x);
            players[v88b72].f10 = *(short *)lit72354 - dy;
            players[v88b72].f5e = (int)(*(short **)lit72350 + dy * 2);
            if (players[v88b72].x < v88c04)
                players[v88b72].f00 = 3;
            if (players[v88b72].x > v88c04)
                players[v88b72].f00 = 4;
            players[v88b72].f02 = 0;
            players[v88b72].cell = 0;
            players[v88b72].place = 0;
            players[v88b72].lap = 0;
            { short c_ = dx; dx = c_; }     /* stand-in, no code: dx weighs two uses more in 1994 */
            { short c_ = dx; dx = c_; }
            players[v88b72].f14 = dx;
            players[v88b72].face = v70720[v88b72];
        }
        j = 0;
        bx = v88b84;
        d = bx + 60;
        d += j;
        players[7].f0e = 60 + j;
        players[6].f0e = 58 + j;
        players[5].f0e = 50 + j;
        players[4].f0e = 40 + j;
        players[3].f0e = 34 + j;
        players[2].f0e = 30 + j;
        players[1].f0e = 28 + j;
        players[0].f0e = 22 + j;
        for (v88b72 = 7; v88b72 >= 0; v88b72--) {
            players[v88b72].f08 = bx;
            players[v88b72].f0a = d;
            d -= 10;
        }
        players[7].f06 = 24;
        players[6].f06 = 24;
        players[5].f06 = 24;
        players[4].f06 = 24;
        players[3].f06 = 24;
        players[2].f06 = 24;
        players[1].f06 = 24;
        players[0].f06 = 24;
        dx = v88b84 - 4;
        for (v88b72 = 7; v88b72 >= 0; v88b72--) {
            players[v88b72].f0c = dx;
            dx -= 10;
        }
    }
}

/* ---- my DAT player record load (0x173C4) */

/* MATCH (2026-12-23), from 97 rows, no stand-ins. The earlier versions had the compiler's output written into the C
   (byte cursors, `q += 10`, a local q). What the source says: the global v7d868 is the cursor itself over 8-byte
   entries (EBP, with its dead load 0x173d1 and the store at the end); the save area at 0x74190 is faces[9], the spare
   tenth record (only the same array keeps the store 0x1749f before the load 0x174a5); the tables are plain indexing,
   and the 0x7b448 loop has a frame counter of its own (m). The old notes on three wrong data addresses (iter 59) and
   on the win frames that a restarted n left 0 (2026-11-22) still hold: the two 0x7b378 loops share n. */

struct animset { int img; short n, f6; };       /* one entry of the set v7d868 points at */
#define SET ((struct animset *)v7d868)
#define PTRS(t) ((char **)(t))
#define BY_VIEW(t) ((char *(*)[2])(t))          /* image tables with a column per view (v88b7e) */

extern short v88b7e;
extern short v88c4e, v88c50, v88c52;
extern int v7d6c8, v7d868, v7d87c, v7d884, v7d888;
extern char arr7bba0[];               /* per-player 12-byte DAT file names */
extern char sp7b2d0b[], sp7b324b[], sp7b374b[];
extern char sp7b418b[], sp7b448b[], sp7b4d8b[], sp7b518b[];
void fn_173c4(void);

void fn_173c4(void)
{
    int i, n, m;
    char *p;

    v7d884 = (int)(size_t)lit70660;
    v7d888 = (int)(size_t)lit6e728;
    if (v88b7e == 0) {
        datfind(arr7bba0 + myplayer * 0xc);
        {
            void *buf = (void *)(size_t)v7d6c8;     /* 0x1741a, before the length 0x17425 */

            fread(buf, faces[myplayer].f94, 1, datfile);
        }
        v7d87c = v7d884;
    } else {
        v7d87c = (int)(size_t)lit6e728;
        p = (char *)(size_t)v7d6c8 + 0x10a0;
        datfind(arr7bba0 + myplayer * 0xc);
        fread(p, 0x10a0, 1, datfile);
        for (i = 0; i <= 1; i++) {
            faces[9].img[12 + i] = faces[myplayer].img[12 + i];
            faces[9].img[14 + i] = faces[myplayer].img[14 + i];
        }
        for (i = 0; i <= 1; i++) {
            faces[myplayer].img[12 + i] = p;
            p += 0x428;
        }
        for (i = 0; i <= 1; i++) {
            faces[myplayer].img[14 + i] = p;
            p += 0x428;
        }
    }
    v7d868 = v7d87c;
    SET->img = (int)faces[myplayer].img[1];
    v7d868 += 8;
    SET->img = (int)faces[myplayer].img[2];
    v7d868 += 8;
    SET->img = (int)faces[myplayer].img[3];
    v7d868 += 8;
    SET->img = (int)faces[myplayer].img[5];
    v7d868 += 8;
    SET->img = (int)faces[myplayer].img[6];
    v7d868 += 8;
    SET->img = (int)faces[myplayer].img[7];
    v7d868 = v7d87c;
    SET->n = 0x11;
    v7d868 += 8;
    SET->n = 0xa;
    v7d868 += 8;
    SET->n = 0;
    v7d868 += 8;
    SET->n = 0x12;
    v7d868 += 8;
    SET->n = 8;
    v7d868 += 8;
    SET->n = 1;
    for (i = 0; i <= 7; i++)
        PTRS(sp7b324b + 4)[i] = faces[myplayer].img[16 + i];
    v88c4e = faces[myplayer].f90;
    for (i = 1; i <= v88c4e; i++)
        PTRS(sp7b2d0b + 4)[i] = faces[myplayer].img[23 + i];
    v88c52 = faces[myplayer].f92;
    n = 0;
    for (i = 4; i >= 0; i--)
        PTRS(sp7b374b + 4)[n++] = faces[myplayer].img[i];
    for (i = 1; i <= v88c52; i++)
        PTRS(sp7b374b + 4)[n++] = faces[myplayer].img[27 + i];
    BY_VIEW(sp7b518b)[0][v88b7e] = faces[myplayer].img[12];
    BY_VIEW(sp7b518b)[1][v88b7e] = faces[myplayer].img[13];
    BY_VIEW(sp7b518b)[2][v88b7e] = faces[myplayer].img[4];
    BY_VIEW(sp7b518b)[3][v88b7e] = faces[myplayer].img[14];
    BY_VIEW(sp7b518b)[4][v88b7e] = faces[myplayer].img[15];
    BY_VIEW(sp7b4d8b)[0][v88b7e] = faces[myplayer].img[3];
    BY_VIEW(sp7b4d8b)[1][v88b7e] = faces[myplayer].img[12];
    BY_VIEW(sp7b4d8b)[2][v88b7e] = faces[myplayer].img[13];
    BY_VIEW(sp7b4d8b)[3][v88b7e] = faces[myplayer].img[4];
    BY_VIEW(sp7b4d8b)[4][v88b7e] = faces[myplayer].img[14];
    BY_VIEW(sp7b4d8b)[5][v88b7e] = faces[myplayer].img[15];
    BY_VIEW(sp7b4d8b)[6][v88b7e] = faces[myplayer].img[5];
    v88c52 += 5;
    m = 4;
    for (i = 0; i <= 16; i++) {
        BY_VIEW(sp7b448b)[i][v88b7e] = faces[myplayer].img[m];
        if (++m > 7)
            m = 0;
    }
    BY_VIEW(sp7b418b)[0][v88b7e] = faces[myplayer].img[9];
    BY_VIEW(sp7b418b)[1][v88b7e] = faces[myplayer].img[8];
    BY_VIEW(sp7b418b)[2][v88b7e] = faces[myplayer].img[4];
    BY_VIEW(sp7b418b)[3][v88b7e] = faces[myplayer].img[10];
    BY_VIEW(sp7b418b)[4][v88b7e] = faces[myplayer].img[11];
    BY_VIEW(lit7b238)[0][v88b7e] = faces[myplayer].img[8];
    BY_VIEW(lit7b238)[1][v88b7e] = faces[myplayer].img[9];
    BY_VIEW(lit7b238)[2][v88b7e] = faces[myplayer].img[8];
    BY_VIEW(lit7b238)[3][v88b7e] = faces[myplayer].img[4];
    BY_VIEW(lit7b238)[4][v88b7e] = faces[myplayer].img[10];
    BY_VIEW(lit7b238)[5][v88b7e] = faces[myplayer].img[11];
    BY_VIEW(lit7b238)[6][v88b7e] = faces[myplayer].img[10];
    BY_VIEW(lit7b238)[7][v88b7e] = faces[myplayer].img[4];
    v88c50 = 8;
    if (v88b7e != 0)
        for (i = 0; i <= 1; i++) {
            faces[myplayer].img[12 + i] = faces[9].img[12 + i];
            faces[myplayer].img[14 + i] = faces[9].img[14 + i];
        }
}

/* ---- centered double-print (0x17888) */

void fn_17888(char *s, short y)
{
    int save;
    int x;

    save = page_draw;
    page_draw = 0;
    x = (0x140 - (short)((int)strlen(s) * 8)) / 2;
    if (y == 0)
        y = 0x60;
    print_at((short)x, y, s, 0);
    page_draw = 0x3e80;
    print_at((short)x, y, s, 0);
    page_draw = save;
}

/* Race-start setup (0x17928).
 * MATCH (2026-12-23): numbuf (declared first, esp+0) goes to itoa directly, v7eb00 is read into a local before fread's
 * other arguments (0x182b2), and a block cut stands before `myplayer = mp`; the cut is a stand-in. */

extern short v88bd0, v88b88, v7eb82, v88bd6, pcx_skip, v88c90;
extern int v7ed98, v7ec80, v7eb00;
extern char *v7eb54;
extern char *lapdata;
/* Data addresses through linker symbols, never bare numbers: the hybrid links DGROUP at 0x60000 but
 * DOS/4GW loads it elsewhere and moves only what carries a fixup, so `WI(0x6e6e0 + edx)` wrote the
 * place-icon table at the raw link address while overlay_draw read the relocated one (QUESTIONS 25). */
extern char placeic_c[], datdir_c[], songs_c[];
#pragma aux placeic_c "_arr6e6ec"
#pragma aux datdir_c "_datdir"
#pragma aux songs_c "_arr7c530"
void fn_279e8(void);
void fn_2754c(void);
short fn_27920(int n);
void duck_screen(int after);
void fn_32e60(void);
void horizon_upload(void);              /* asm 0x36f55: 0x6400 bytes from v7eb54 to A000:7D00, four
                                   * writes per video byte with the map mask rotated 1,2,4,8
                                   * (0x36f6c-0x36f88, findings/video.md) */

void fn_17928(void)
{
    char numbuf[0x50];                /* esp+0x00 */
    char msg[0x50];                   /* esp+0x50 */
    short bmcn;                   /* [esp+0xa0] */
    int t;
    short r;
    int n, edx;
    int eax;
    short mp;

    net_calls = 0;
    byte_timeout = 0x440;
    noise_timeout = 0x2a8;
    v7ed98 = 0;
    if (twoplayer || splitscreen) {
        v88bde = 1;
        if (netgame)
            v88bde = v88bd0;
        if (v88bde) {
            p2offset = 0x64;
            v7eb80 = 1;
            v7eb82 = 1;
            goto setdone;
        }
        p2offset = 0;
        if (netgame != 1) {
            v7eb80 = 0;
            v7eb82 = 1;
            goto setdone;
        }
    } else {
        p2offset = 0;
        v88bde = 0;
    }
    v7eb80 = 1;      /* shared tail: 0x179f5 */
    v7eb82 = 0;
setdone:;
    if (twoplayer == 0 && netvoices == 0) {
        eax = v88bde ? (int)(size_t)lapdata + 0x166e : (int)(size_t)lapdata;
        edx = 0;
        do {
            edx += 0x10;
            WI(placeic_c - 0xc + edx) = eax;  eax += 0x27e;
            WI(placeic_c - 0x8 + edx) = eax;  eax += 0x27e;
            WI(placeic_c - 0x4 + edx) = eax;  eax += 0x27e;
            WI(placeic_c + edx) = eax;  eax += 0x27e;
        } while (edx != 0x20);
    }
    switch ((short)race_cup + cup_offset - 1) {
    case 0:
        strcpy((char *)lit80ace, "BRONZEM.SP");
        v7ed98 = 1;
        track = v88b88;
        if (v7ec80) {
            strcpy((char *)lit80ace, "SILVERM.SP");
            track = 7;
        }
        break;
    case 1:
        strcpy((char *)lit80ace, "SILVERM.SP");
        track = v88b88 + 5;
        break;
    case 2:
        strcpy((char *)lit80ace, "GOLDM.SP");
        track = v88b88 + 0xa;
        break;
    case 3:
        strcpy((char *)lit80ace, "BONUSB.SP");
        track = v88b88 + 0x15;
        break;
    case 4:
        strcpy((char *)lit80ace, "BONUSS.SP");
        track = v88b88 + 0x1a;
        break;
    case 5:
        strcpy((char *)lit80ace, "BONUSG.SP");
        track = v88b88 + 0x1f;
        break;
    }
    fn_32e60();
    if (twoplayer == 0 && netvoices == 0) {
        if (v7d998) {
            if (v7d998 == 3)
                strcpy(msg, " LOADING DEMO ");
            else
                strcpy(msg, " LOADING ");
        } else {
            strcpy(msg, " LOADING");
            if (v88b88 == 5) {
                if (v7ec80) {
                    strcat(msg, " BONUS! ");
                    strcpy((char *)lit6aa68, "BONUS");
                } else {
                    strcat(msg, " FINAL ");
                    strcpy((char *)lit6aa68, "FINAL");
                }
            } else {
                itoa(v88b88, numbuf, 10);
                strcpy((char *)lit6aa68, "RACE ");
                strcat((char *)lit6aa68, numbuf);
                strcat(msg, " RACE ");
                strcat(msg, numbuf);
                strcat(msg, (char *)lit600a0);
            }
        }
    } else
        strcpy(msg, "LOADING ZONE");
    page_show();
    if (key88ccd) {
        screenshot();
        if (key88ccd)
            while (key88ccd)
                ;
    }
    msgbox(msg, 0);
    fn_279e8();
    fn_2754c();
    v88b7e = 0;
    if (twoplayer == 0 && splitscreen == 0) {
        fn_173c4();
    } else {
        fn_173c4();
        v88b7e = 1;
        mp = myplayer;            /* kept in dx across the call */
        myplayer = v88c6a;
        fn_173c4();
        if (mp)
            ;                         /* no code; ends the block, see the note */
        myplayer = mp;
    }
    if (v7d998 == 0 || v7d998 == 3) {
        if (netvoices == 0) {
            pcx_load((char *)lit7eb6c, 2);
            palptr = pal7d850;
            getpalette();
            fade_out(pal7d850);
            pcx_skip = 0;
            pcx_src = screen2;
            page_draw = 0;
            pcx_blit();
            page_draw = 0;
        }
        if (netvoices)
            duck_screen(0);
        v88bd6 = datfind((char *)lit6a4b8);
        fread(screen2, 0x6400, 1, datfile);
        if (v7d998 == 0 || v7d998 == 3) {
            v7eb54 = screen2;
            horizon_upload();
        }
        page_from = 0;
        page_to = 0x3e80;
        page_copy();
        page_draw = 0;
        page_show();
        if (key88ccd) {
            screenshot();
            if (key88ccd)
                while (key88ccd)
                    ;
        }
        if (v7d998 != 3 && v7ec80 == 0)
            fade_in((unsigned char *)p7d718);
    }
    escaped = 0;
    if (v7d998)
        goto demo;
    if (v7ec80)
        goto music;
    if (netgame == 0) {
        r = fn_27920(1);
        escaped = r;
        if (r)
            return;
        goto music;
    }
    save_a = page_draw;
    save_b = page_from;
    save_c = page_to;
    page_to = 0xbb80;
    page_draw = page_shown;
    page_from = page_shown;
    page_copy();
    if (netgame == 1) {
        msgbox("PRESS FIRE", 0);
        r = fn_27920(1);
        chat_out = 0;
        escaped = r;
        if (r)
            keys_out = 0x7e;
        else
            keys_out = 1;
        net_error = net_key(keys_out, chat_out, 0);
        if (net_error == 0) {
            t = ticks;
            while (ticks - t < 0x3c)
                ;
            if (escaped)
                return;
        }
    } else {
        msgbox("WAITING FOR PLAYER ONE TO PRESS FIRE", 0);
        net_error = net_key(0, 0, 0);
        t = ticks;
        while (ticks - t < 0x3c)
            ;
        if (keys_in == 0x7e && net_error == 0) {
            page_from = 0xbb80;
            page_draw = page_shown;
            page_to = page_shown;
            page_copy();
            page_from = save_b;
            page_to = save_c;
            page_draw = save_a;
            screen_keep();
            msgbox("REMOTE PRESSED ESCAPE", 0);
            ticks = 0;
            ticks2 = 0;
            while (ticks <= 0x12c)
                ;
            screen_back();
            escaped = 1;
            return;
        }
    }
    page_from = 0xbb80;
    page_draw = page_shown;
    page_to = page_shown;
    page_copy();
    page_from = save_b;
    page_to = save_c;
    page_draw = save_a;
    if (net_error == 0)
        goto music;
    screen_keep();
    msgbox("EXCESSIVE ERRORS!!", 0);
    ticks = 0;
    ticks2 = 0;
    while (ticks <= 0x12c)
        ;
    screen_back();
    escaped = 1;
    return;
demo:
    if (v7d998 == 2 || v7d998 == 3) {
        strcpy((char *)lit7d7b8, (char *)lit7d770);
        strcat((char *)lit7d7b8, ".BMC");
        datfind((char *)lit7d7b8);
        readdat(&bmcn, 2);
        readdat((char *)lit7d9a0, bmcn * 3);
    }
music:
    if (musicon && v7d998 != 2) {
        if (twoplayer || netvoices)
            r = v88c90;
        else {
            r = v88b88 - 1;
        }
        datfind(songs_c + r * 0xe);
        edx = WI(datdir_c + 0xe + datidx * 0x16);
        if (cursong == v7eb00) {
            if (MUSIC_SongPlaying())
                MUSIC_StopSong();
        }
        {
            void *buf = (void *)v7eb00;   /* 0x182b2: loaded before datfile */

            fread(buf, edx, 1, datfile);
        }
    }
}

