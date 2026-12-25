/* ---- 0x1e6dc, 132 bytes: keeps one looping sample going (callers 0x1eab7, 0x1ecb5 in 0x1e760).
 * With no voice (v7eaf8 == -1) it plays p7abc0 at fxvol, priority 1. When that voice ends it sets
 * the pause flag v7eb08 and restarts ticks2, and the next start waits until ticks2 >= 0x13. */
extern int v7eb08, v7eaf8;
extern char *p7abc0;

void fn_1e6dc(void)
{
    int play = 0;                     /* ECX */

    if (v7eb08 != 0) {                /* 0x1e6e1 */
        if (ticks2 >= 0x13)
            v7eb08 = play;
        return;
    }
    if (v7eaf8 != -1) {               /* 0x1e6fd; `play = 1` is the cold arm (0x1e730) */
        if (!FX_SoundActive(v7eaf8)) {
            v7eb08 = 1;
            v7eaf8 = -1;
            ticks2 = play;
        }
    } else
        play = 1;
    if (play)                         /* 0x1e735 */
        v7eaf8 = FX_PlayVOC(p7abc0, 0, fxvol, fxvol, fxvol, 1, 0);   /* fxvol 0x77428, not sfxvol */
}

/* MATCH (2026-12-23): written plainly (`rows[i]`, `i <= n`) every instruction was the game's and only the frame order was
 * not. The order came from the slot sort: the int `x` of the first centred line adds the list entries that let the loop
 * limit and `step` change places, and the declaration order and the copies below were found with tools/wcc95/slotsearch.py.
 * The self-copies are weight stand-ins without code; the 1994 declaration order is not known from this. */
/* ---- 0x1e760, 1922 bytes: the SOUND VOLUMES screen (caller 0x21198 in fn_1f858). Rows are indexed
 * from 1 like mrows: MUSIC when musicready, SOUND FX and ENGINE FX when sfxsoft, kind[] 1/2/3.
 * Each row's volume is a bar of (vol / 5) clamped to 1..0x33, times 4 pixels (box_draw); a blinking
 * cursor (gn7eae4) marks the selected row while fn_1e6dc keeps the test sample looping. Left and
 * right change the volume by 5 within 5..255 and apply it at once; up and down move the row; ESC
 * (key88cd0) saves the config. */
extern int v7e724;                    /* 0x7e724: ticks at the start of a frame (0x1eadf) */

void volume_menu(void)
{
    int n;
    int textx;                        /* esp+0x114: x after the label text */
    char rows[4][0x28];               /* esp+0x00, rows[1..3] */
    int i;
    int barx;                         /* esp+0x118 */
    int ys[4];                        /* esp+0xf0: each row's y */
    int sel;
    int kind[4];                      /* esp+0x100: 1 music, 2 sound fx, 3 engine */
    int k;
    int vol;                          /* esp+0x128 */
    int blink;                        /* esp+0x110 */
    int changed;
    char buf[0x50];                   /* esp+0xa0: the centred help lines */

    if (!musicready && !sfxsoft) {    /* 0x1e76c */
        fn_1c068();
        msgbox("BOTH SOUND DEVICES SET TO NONE!", 0);
        ticks = 0;
        ticks2 = 0;
        while (ticks <= 300)
            ;
        fn_1c0ac();
        return;
    }
    netvoices = 0;                    /* 0x1e7c5 */
    v7ec90 = 0;
    twoplayer = 0;
    splitscreen = 0;
    blink = 0;
    v88bda = 0;
    v88b9e = 0;
    v88b4a = 0;
    {
        short fs;
        p7d714 = p6a978;
        fs = page_draw;
        pcx_blit();    /* 0x1e824 */
        page_draw = fs;
    }
    n = 0;
    if (musicready) {
        n = 1;
        strcpy(rows[n], "MUSIC     -");
        kind[n] = 1;
    }
    if (sfxsoft) {                    /* 0x1e851 */
        n++;
        strcpy(rows[n], "SOUND FX  -");
        kind[n] = 2;
        n++;
        strcpy(rows[n], "ENGINE FX -");
        kind[n] = 3;
    }
    strcpy(buf, "UP AND DOWN TO SELECT");
    spr_y = 0xb0;
    {
        int x = (0x140 - (int)strlen(buf) * 8) / 2;
        spr_x = x;
    }
    print_at(spr_x, spr_y, buf, 0);   /* 0x1e903 */
    strcpy(buf, "LEFT AND RIGHT TO ADJUST. ESC TO QUIT");
    spr_y += 10;
    spr_x = (0x140 - (int)strlen(buf) * 8) / 2;
    print_at(spr_x, spr_y, buf, 0);
    strcpy(buf, "SOUND VOLUMES");
    spr_y = 0x46;
    spr_x = (0x140 - (int)strlen(buf) * 8) / 2;
    print_at(spr_x, spr_y, buf, 0);   /* 0x1e9b6 */
    spr_y += 0x14;
    for (i = 1; i <= n; i++) {
        ys[i] = spr_y;
        spr_x = 10;
        textx = spr_x + strlen(rows[i]) * 8;
        print_at(spr_x, spr_y, rows[i], 0);
        spr_y += 0x14;
    }
    page_to = 0xbb80;                   /* 0x1ea65 */
    page_from = page_draw;
    page_copy();
    sel = 1;
    ticks2 = 0;
    v7eaf8 = -1;
    v7eb08 = 0;
    page_from = page_to;
    if (sfxsoft) {                    /* 0x1eaae */
        fn_1e6dc();
        cars[0].sndhandle = -1;
        cars[1].sndhandle = -1;
        engine_start();
    }
    for (;;) {
        v7e724 = ticks;               /* 0x1eada */
        page_to = page_draw;
        page_copy();
        for (i = 1; i <= n; i++) {    /* 0x1eafa-0x1ebeb */
            k = kind[i];
            spr_x = textx;
            spr_y = ys[i] + 2;
            if (k == 1)
                vol = musicvol;
            else if (k == 2)
                vol = fxvol;
            else
                vol = enginevol;
            { int v5 = vol / 5; vol = v5; }
            if (vol < 0)              /* test eax,eax / jge (0x1eb77): < 0, not < 1 */
                vol = 1;
            if (vol > 0x33)
                vol = 0x33;
            spr_h = vol * 4;
            spr_w = 5;
            ink = 0x2c;
            border = 0x26;
            box_draw();                 /* 0x1ebc2: the bar */
            if (i == sel)
                { int q = spr_x; barx = q + (spr_h - 2); }
        }
        spr_x = barx;
        /* 0x1ebf1 */
        spr_y = ys[sel] - 8;
        if (blink) {
            blink = 0;
            spr_x = barx - 2;
            spr_y += 2;
        } else
            blink = 1;
        spr_h = 0xc;
        spr_w = 0xd;
        sprptr = gn7eae4;
        spr_draw();                 /* 0x1ec64 */
        page_show();
        if (key88ccd) {
            screenshot();
            while (key88ccd)
                ;
        }
        if (page_draw == 0)
            page_draw = 0x3e80;
        else
            page_draw = 0;
        for (;;) {
            int t0;
            if (sfxsoft)
                fn_1e6dc();
            t0 = v7e724; if (ticks - t0 >= 0xe) break;
        }
        /* 0x1ecac-0x1ecca */
        ticks2++;
        if (key88cd0 == 1)            /* 0x1ecd2 */
            break;
        { unsigned v_ = v7d8ac; v7d8a4 = v_; }
        ctl_setup(0);
        buttons_poll();                     /* 0x1ecf0 */
        changed = 0;
        {
            int kd = kind[sel];
            { int c_ = kd; kd = c_; }
            { int c_ = kd; kd = c_; }
            switch (kd) {          /* 0x1ecfe */
            case 1: vol = musicvol; break;
            case 2: vol = fxvol; break;
            case 3: vol = enginevol; break;
            }
        }
        if (key88cd5 || v7b6d9) {     /* left */
            vol -= 5;
            blink = 0;
            if (vol < 5)
                vol = 5;
            changed = 1;
        }
        if (key88cdd || v7b6db) {     /* right */
            blink = 0;
            vol += 5;
            changed = 1;
            if (vol > 0xff)
                vol = 0xff;
        }
        { int c_ = changed; changed = c_; }
        if (changed) {                /* 0x1edac */
            switch (kind[sel]) {
            case 1:
                musicvol = vol;
                MUSIC_SetVolume(vol);
                break;
            case 2:
                fxvol = vol;
                FX_SetVolume(vol);
                sfxvol = fxvol;
                if (soundon) {
                    FX_StopSound(cars[0].sndhandle);
                    cars[0].sndhandle = -1;
                }
                engine_start();
                break;
            case 3:
                enginevol = vol;
                if (soundon) {
                    FX_StopSound(cars[0].sndhandle);
                    cars[0].sndhandle = -1;
                }
                engine_start();
                break;
            }
        }
        if (key88cd6 || key_up) {   /* up, 0x1ee50 */
            blink = 0;
            if (sel > 1)
                sel--;
        }
        if (key88cd3 || key_down) {   /* down, 0x1ee73 */
            blink = 0;
            if (sel < n)
                sel++;
        }
    }
    while (key88cd0 == 1)             /* 0x1eea2 */
        ;
    if (sfxsoft)
        FX_StopAllSounds();
    save_config(1);                   /* 0x1eebe */
    v88bda = 0;
    v88b9e = 0;
}

/* ---- 0x1eee4, 201 bytes: prints n centred credit lines from line `first` (1-based) at y 0x4c, 10
 * apart, and records each line's box (x, y, right edge; 0 for an empty line) in cboxes[1..n]
 * (callers 0x1f02b, 0x1f41c in 0x1efb0). `first` itself is the line counter: the game keeps the
 * incremented parameter in esp+0 though nothing reads it, which a separate `i` does not give. */
struct cbox { short x, y, x2; };     /* 6 bytes */
extern char credits[][0x2c];          /* 0x632f0: "PROGRAMMING AND DESIGN", ... */
extern struct cbox cboxes[];          /* 0x7b198, used from [1] */

void credits_page(int n, int first)
{
    int k, w;
    int x;                            /* EAX, kept for print_at's cwde (0x1ef60) */

    spr_y = 0x4c;
    for (k = 1; k <= n; k++) {
        w = strlen(credits[first - 1]) * 8;
        x = (0x140 - w) / 2;
        spr_x = x;
        cboxes[k].x = x;
        cboxes[k].x2 = w - 1 + x;
        cboxes[k].y = spr_y;
        print_at(spr_x, spr_y, credits[first - 1], 0);
        if (strlen(credits[first - 1]) == 0)
            cboxes[k].x2 = 0;
        first++;
        spr_y += 10;
    }
}

/* differs: near miss, 1164 bytes like the game since iter 36, 32 rows, two causes:
 * 1. slots: the game has dir at esp+0x08 and y at esp+0x10, ours the other way round (QUESTIONS 9/10
 *    class); 48 declaration orders tried, `dir, page, first, y` is the closest (52 -> 47 scored).
 *    (The `mov edx,1` at 0x1f01f and the reload at 0x1f414 went with `void pcx_blit(void)`, iter 36.)
 * 2. scheduling around page_copy: the game computes `imul edi,esi,0x98` (face) into the dead save
 *    register before the call and stores page_from last (0x1f0d0-0x1f10e). Tried iter 36: all 6 orders of
 *    the page_draw/page_to/page_from stores (no change), `char **img = faces[face].img` before the call (44),
 *    `struct face *fp` (44), save reused as `face * 0x98` (75).
 * Levers that did matter: `int save` (movzx), `if (dir != 0)` arms in both places, and `++face`
 * repeated in each direction arm. */
/* ---- 0x1efb0, 1164 bytes: the credits (caller 0x21099 in fn_1f858). Up to five pages of 12 lines
 * (credits_page); on each, a driver's face (faces[face].img[frame], frames 0-7) walks along the
 * printed lines - right along one line, left along the next, skipping empty lines and switching to
 * the next driver at each line - then runs in place for 0x88 ticks2 or until a key or button.
 * ESC (key88cd0) leaves at any point.
 * MATCH (2026-12-23): 11 rows were three scheduler ties (the later statement wins): `page = 1` after credits_page, spr_y
 * before spr_h in both draws; plus the weight of `first` and `y` (self-copies) and spr_y through a local in the first draw.
 * The self-copies are stand-ins for uses the source had, not known source. */
void credits_screen(void)
{
    int save;                         /* EDI: movzx loads (0x1efd2) */
    int first, page, dir, y;          /* esp+0x08, esp+0x00, esp+0x0c, esp+0x10: this order is the closest */
    int k, x, face, frame;            /* EDX, EBX, ESI, ECX */

    first = 1;
    save = page_draw;
    pcx_load("CHECK.PCX", 2);   /* 0x1efd9 */
    v88b4a = 0;
    page_draw = 0x7d00;
    p7d714 = p6a980;
    pcx_blit();
    page_draw = 0xbb80;
    page_from = 0x7d00;
    page_to = 0xbb80;
    page_copy();
    face = 0;
    {
        int k_first = first;          /* a self-copy: weight for `first` in the allocator */

        first = k_first;
    }
    credits_page(12, first);          /* 0x1f02b */
    page = 1;                         /* 0x1efcb; the scheduler moves it up, its place breaks a tie */
    page_draw = save;
    for (;;) {
        k = 1;                        /* 0x1f037 */
        x = cboxes[1].x;              /* 0x1f03c: .x (0x7b19e), not .x2 */
        frame = 0;
        dir = 1;
        for (;;) {
            y = cboxes[k].y - 10;     /* 0x1f049 */
            ticks = 0;
            save = page_draw;
            page_draw = 0xbb80;
            if (dir != 0)
                spr_x = x;
            else
                spr_x = x + 0x26;
            spr_h = 8;
            spr_y = cboxes[k].y;
            spr_w = 8;
            sprptr = p6a97c;
            spr_grab();              /* 0x1f0bd */
            page_draw = 0x7d00;
            spr_draw_opaque();
            page_draw = save;
            page_to = save;
            page_from = 0x7d00;
            page_copy();
            {
                int top = y;

                spr_y = top;
            }
            spr_h = 0x26;
            spr_w = 0x1c;
            sprptr = faces[face].img[frame];
            spr_x = x;
            spr_draw();             /* 0x1f121 */
            page_show();
            if (key88ccd) {
                screenshot();
                while (key88ccd)
                    ;
            }
            if (page_draw == 0)
                page_draw = 0x3e80;
            else
                page_draw = 0;
            while (ticks <= 4)
                ;
            if (key88cd0 == 1)        /* 0x1f172 */
                return;
            if (++frame > 7)
                frame = 0;
            if (dir != 0) {           /* 0x1f197 */
                x += 8;
                if (x <= cboxes[k].x2)
                    continue;
                k += 1;
                if (k > 12)
                    break;
                if (cboxes[k].x2 == 0)
                    k++;
                if (k >= 12 && cboxes[k].x2 == 0)
                    break;
                dir = 0;
                x = cboxes[k].x2 - 0x26;
                if (++face > 7)
                    face = 0;
            } else {                  /* 0x1f205 */
                x -= 8;
                if (x > cboxes[k].x - 0x2e)
                    continue;
                k++;
                if (k > 12)
                    break;
                if (cboxes[k].x2 == 0)
                    k++;
                if (k >= 12 && cboxes[k].x2 == 0)
                    break;
                dir = 1;
                x = cboxes[k].x;
                if (++face > 7)
                    face = 0;
            }
        }
        ticks2 = 0;                   /* 0x1f264 */
        if (dir != 0)
            x += 0x10;
        else
            x -= 0x10;
        for (;;) {
            ticks = 0;                /* 0x1f288 */
            page_from = 0xbb80;
            page_to = page_draw;
            page_copy();
            spr_y = y;
            {
                int k_y = y;          /* a self-copy, as above */

                y = k_y;
            }
            sprptr = faces[face].img[frame];
            spr_h = 0x26;
            spr_x = x;
            spr_w = 0x1c;
            spr_draw();
            page_show();
            if (key88ccd) {
                screenshot();
                while (key88ccd)
                    ;
            }
            while (ticks <= 12)
                ;
            ticks2++;
            if (page_draw == 0)
                page_draw = 0x3e80;
            else
                page_draw = 0;
            if (ticks2 > 0x88)        /* 0x1f331 */
                break;
            joy88b40 = 0;
            joy88b42 = 0;
            joy88b44 = 0;
            v7d8a4 = v7d8ac;
            joy88b46 = 0;
            buttons_poll();
            if (key_select || joy88b40 || joy88b42 || joy88b44 || joy88b46)
                break;
            if (key88cd0 == 1)
                return;
            if (++frame > 7)
                frame = 0;
        }
        v88b4a = 0;                   /* 0x1f3c3 */
        first += 12;
        save = page_draw;
        page_draw = 0x7d00;
        p7d714 = p6a980;
        pcx_blit();
        page_draw = 0xbb80;
        page_from = 0x7d00;
        page_to = 0xbb80;
        page_copy();
        page++;
        credits_page(12, first);      /* 0x1f41c */
        page_draw = save;
        if (page > 5)                 /* 0x1f428 */
            return;
    }
}

/* ---- 0x1f43c, 803 bytes: the link game menu (caller 0x1f9d9 in fn_1f858). Mode: RACE HEAD TO HEAD
 * (v7ed9c 1), RACE WITH ALL CARS (2), SHOOT OUT GAME (net88c22 3) or TERMINATE LINK (net88c22 4);
 * then SPLIT SCREEN or FULL SCREEN (v88bd0). Each side sends its detail level (v774de split, v7ee58
 * full) with net_key, keeps the lower detail of the two (the higher number) in w88cb8 and says which. */
extern int v7ed9c;
extern short w88cb8;

void link_menu(void)
{
    short sel;                        /* EDX after the second menu */

    do {
        strcpy(&mnames[0], " RACE HEAD TO HEAD  ");    /* 0x1f441 */
        v88b9e = 0;
        strcpy(&mnames[0x3c], " RACE WITH ALL CARS ");
        v88bb0 = 0x10;
        v7ed20 = 0x198;
        v7ed1c = 0x198;
        strcpy(&mnames[0x78], " SHOOT OUT GAME     ");
        strcpy(&mnames[0xb4], " TERMINATE LINK     ");
        v88c80 = 1;
        v88c80 = menu(4, v88bda, 0, 0);           /* 0x1f4c8 */
        if (v88bda)
            v88bda = 0;
        if (net88c14)
            return;
        if (v88c80 == 4) {
            net88c22 = 4;
            return;
        }
        if (v88c80 == 1) {
            v7ed9c = 1;
            net88c22 = 2;
        }
        if (v88c80 == 2) {
            v7ed9c = 2;
            net88c22 = 2;
        }
        if (v88c80 == 3)
            net88c22 = 3;
        v88bd0 = 1;
        strcpy(&mnames[0], " SPLIT SCREEN MODE ");     /* 0x1f559 */
        v88bb0 = 0xd;
        strcpy(&mnames[0x3c], " FULL SCREEN MODE  ");
        v88c80 = 1;
        sel = menu(2, 0, 0, 0);                   /* 0x1f5a1 */
        v88bd0 = sel;
        if (net88c14)
            return;
    } while (v7ecc0 != 0);                        /* 0x1f5bc */
    if (sel == 2)
        v88bd0 = 0;
    if (v88bd0 != 0)
        w88cb8 = v774de;
    else
        w88cb8 = v7ee58;
    net88c14 = net_key((unsigned char)w88cb8, 0, 0);   /* 0x1f601 */
    {
        int start = ticks;
        while (ticks - start < 0x46)
            ;
    }
    if (net88c14)
        return;
    if (v88cef > w88cb8)                          /* 0x1f62c: the other side's level */
        w88cb8 = v88cef;
    switch (w88cb8) {                             /* 0x1f643: the tree 2 / <2 / 3 */
    case 1:
        fn_1c068();
        msgbox("HIGH DETAIL SELECTED", 0);
        ticks = 0;
        ticks2 = 0;
        while (ticks <= 300)
            ;
        fn_1c0ac();
        break;
    case 2:
        fn_1c068();
        msgbox("MEDIUM DETAIL SELECTED", 0);
        ticks = 0;
        ticks2 = 0;
        while (ticks <= 300)
            ;
        fn_1c0ac();
        break;
    case 3:
        fn_1c068();
        msgbox("LOW DETAIL SELECTED", 0);
        ticks = 0;
        ticks2 = 0;
        while (ticks <= 300)
            ;
        fn_1c0ac();
        break;
    }
    cars[0].fd0 = 0;                              /* 0x1f731 */
    cars[1].fd0 = 0;
    v7ed20 = 0x440;
    v7ed1c = 0x2a8;
}

/* ---- 0x1f760, 196 bytes: fills the main menu's nine rows (callers 0x1f963, 0x1f9a1, 0x1fa7d in
 * fn_1f858). " COMM#BAT~ PLAY" is the game's own spelling of the row text (0x61118). */
void main_menu_names(void)
{
    strcpy(&mnames[0], " SINGLE PLAYER RACING ");
    strcpy(&mnames[0x3c], " TWO PLAYER RACE      ");
    strcpy(&mnames[0x78], " TWO PLAYER SHOOT OUT ");
    strcpy(&mnames[0xb4], " WACKY DUCK SHOOT     ");
    strcpy(&mnames[0xf0], " COMM#BAT~ PLAY       ");
    strcpy(&mnames[0x12c], " GAME OPTIONS         ");
    strcpy(&mnames[0x168], " WACKY WHEELS INFO    ");
    strcpy(&mnames[0x1a4], " ORDERING INFO        ");
    v88bb0 = 1;                       /* 0x1f812, inside the last copy's unit */
    strcpy(&mnames[0x1e0], " LEAVE GAME           ");
}

/* ---- 0x1f858-0x2130c, 0x1ab5 bytes: the main menu dispatcher (no callers in the code: entered from
 * the game's main loop setup). Loops forever around menu(9): 1 one player (cfgs[] restore, cars, the
 * race loop), 3 two player, 4 the shoot-out (voices on), 5 the link (modem/serial, phonebook, SYNC and
 * version check), 6 options (detail, volumes, race-screen toggles), 7 info (ordering, instructions,
 * famous drivers, credits), 8 the demo, 9 return (the jump table sends 9 to engines_menu's identical
 * epilogue at 0x16978: GOTCHAS cross-function epilogue merge). v88bd4 != 0 shows the menu once with
 * the palette reloaded and item 1 forced.
 * MATCH (2026-12-24; 62 -> 0 rows). What was wrong before: each failure of the modem branches closes the port
 * itself (`if (comopen)` stands four times: 0x20993, 0x209ff, 0x20a24, 0x20b33), and `out:` stands inside the
 * failed-sync branch, before the success path 0x20b84 (a `fail:` label at the end gave 0x20b27 a long jump);
 * baud_menu returns an int; FADE stores p7d714 before it reads page_draw and has its own variable each time.
 * Stand-ins, all needed: five empty `if (k) ;` that end a block (without the first two the 9 of `m` is folded;
 * the one after the second CHECK.PCX keeps the two copies 0x1ff96 and 0x20096 apart), two self-copies of m,
 * and the address of a phone book entry worked out in an int. */
struct cfgp {                       /* 0x774e4, 0x74 bytes, [0] one-player and [1] split-screen saved game */
    int on;
    int myplayer, f08, laps, f10, f14, f18;
    int f1c[8];                     /* -> players[i].f1e */
    int f3c[8];                     /* -> v70720[i] */
    int f5c, f60, f64, f68, f6c, f70;
};
struct pbook { int f00; char name[0x16]; char number[0x16]; };   /* 0x77284, 0x30 bytes, [1..6] */
extern struct cfgp cfgs[];
#pragma aux cfgs "_ctl774e4"
extern struct pbook pbook[];
extern int cfg77174, cfg77178, v7ebb4, v7ebd0, v7ebd8;
extern short v88bd4, v88c1e, optmap, optclock, optspeed;
extern char *v7d708;
extern char str7c908[], str7c944[];
/* fade_out_screen 0x1bf80 is defined above; called by its own name -oe inlines it here, where the
 * game calls 0x1bf80 (0x1ffa9, 0x200a9), so main_menu calls it through an alias. */
void fade_out_screen_call(void);
#pragma aux fade_out_screen_call "fade_out_screen_"
void digger_load(void);
void faces_reset(void);
void duckfame_write(void);
short net_sync(void);

#define FADE(v) { p7d714 = p6a978; v = page_draw; page_draw = 0x7d00; pcx_blit(); page_draw = v; }
#define WAIT300() { ticks = 0; ticks2 = 0; while (ticks <= 0x12c) ; }
#define PALSAVE() { save_a = page_draw; save_b = page_from; save_c = page_to; page_to = 48000; page_draw = page_shown; page_from = page_shown; page_copy(); }
#define PALREST() { page_from = 48000; page_draw = page_shown; page_to = page_shown; page_copy(); page_from = save_b; page_to = save_c; page_draw = save_a; }

void main_menu(void)
{
    short i;
    short s6;
    short d1;
    short k;
    short m;
    short d2;
    short s7;
    short d3;
    short d4;
    short d5;
    int sel;
    short d6;
    int t;
    int a;
    short j;

    v88bda = 0;
    net88c22 = 0;
    for (;;) {
        v7edb0 = 0;
        v7ec60 = 0;
        v7ed0c = 0;
        v7d998 = 0;
        v7ecb4 = 0;
        anidope = 0;
        v88ca0 = optmap;
        w88c98 = 0;
        if (cursong != menusong)
            music_start(menusong, 1);
        ticks = 0;
        ticks2 = 0;
        v88b9e = 0;
        netvoices = 0;
        v7ec90 = 0;
        twoplayer = 0;
        splitscreen = 0;
        m = 9;
        ents_init();
        v88b88 = 1;
        main_menu_names();
        v88bb0 = 1;
        if (v88bd4 == 0) {
            if (netgame) {
                for (;;) {
                    if (net88c14 != 0 || net88c22 == 4) {
                        main_menu_names();
                        sel = menu(m, v88bda, 2, 0);
                        v7ed0c = 0;
                        net88c14 = 0;
                        break;
                    }
                    link_menu();
                    v7ed0c = 0;
                    if (v88bda)
                        v88bda = 0;
                    if (net88c14 == 0 && net88c22 != 4) {
                        sel = net88c22;
                        break;
                    }
                }
            } else {
                main_menu_names();
                if (k) ;
                sel = menu(m, v88bda, 0, 0);
                if (v7ed0c >= 500) {
                    demo_mode(3);
                    continue;
                }
            }
            if (v88bda)
                v88bda = 0;
        } else {
            v88bd4 = 0;
            if (k) ;
            palptr = pal7d850;
            getpalette();
            fade_out(pal7d850);
            { short c = m; m = c; } { short c = m; m = c; }
            sel = menu(m, 1, 0, 0);
            if (v7ed0c >= 500) {
                demo_mode(3);
                continue;
            }
        }
        splitscreen = 0;
        v88bb8 = sel;
        if (netgame == 0)
            v7ed9c = 1;
        if (sel == 2) {
            sel = 1;
            splitscreen = v7ed9c;
        }
        switch (sel) {
        case 1:
            net88c22 = 0;
            w88bce = 0;
            twoplayer = 0;
            netvoices = 0;
            v7ec90 = 0;
            v88c58 = 0;
            v88bb6 = 1;
            v88b88 = 1;
            v88b9e = 0;
            v88b4a = 0;
            FADE(d1);
            w88c98 = 0;
            if (netgame == 0) {
                if (splitscreen) {
                    if (cfgs[1].on)
                        w88c98 = 2;
                } else if (cfgs[0].on)
                    w88c98 = 1;
            }
            if (w88c98) {
                v7ecb4 = 0;
                v88c80 = 1;
                strcpy(&mnames[0], " RESTORE SAVED GAME ");
                v88b9e = 0;
                strcpy(&mnames[0x3c], " START NEW GAME     ");
                v88bb0 = 0xd;
                v88c80 = menu(2, 0, 0, 0);
                v88b4a = 0;
                FADE(d2);
                if (v88c80 == 2) {
                    cfgs[w88c98 - 1].on = 0;
                    w88c98 = 0;
                }
            }
            v88b7e = 0;
            if (w88c98 == 0) {
                if (splitscreen == 1 && netgame == 0) {
                    v88c80 = 1;
                    strcpy(&mnames[0], " RACE HEAD TO HEAD  ");
                    v88b9e = 0;
                    strcpy(&mnames[0x3c], " RACE WITH ALL CARS ");
                    v88bb0 = 0xd;
                    v88c80 = menu(2, 0, 0, 0);
                    v88b4a = 0;
                    FADE(d3);
                    if (v7ecc0)
                        v88b9e = 1;
                    if (v88b9e)
                        continue;
                    splitscreen = v88c80;
                }
                fn_1a2f8();
                cars_menu();
            } else {
                v88c58 = 0;
                v88b9e = 0;
                if (splitscreen) {
                    v88b9e = 1;
                    splitscreen = ctl775cc;
                }
                if (v88b9e == 0) {
                    v7ee5a = ctl775d6;
                    v7ecb4 = ctl775da;
                } else {
                    v7ee5a = ctl775d8;
                    v7ecb4 = ctl775dc;
                }
                myplayer = cfgs[v88b9e].myplayer;
                v88c6a = cfgs[v88b9e].f08;
                nlaps = cfgs[v88b9e].laps;
                v88bb2 = cfgs[v88b9e].f10;
                v88bb6 = cfgs[v88b9e].f14;
                v88b88 = cfgs[v88b9e].f18;
                for (i = 0; i <= 7; i++) {
                    players[i].f1e = cfgs[v88b9e].f1c[i];
                    v70720[i] = cfgs[v88b9e].f3c[i];
                }
                karts[0].f6a = cfgs[v88b9e].f5c;
                karts[0].f16 = cfgs[v88b9e].f60;
                v684e0 = cfgs[v88b9e].f64;
                karts[1].f6a = cfgs[v88b9e].f68;
                karts[1].f16 = cfgs[v88b9e].f6c;
                v685e4 = cfgs[v88b9e].f70;
                v88b9e = 0;
                engines_menu(3);
            }
            if (splitscreen) {
                v88c1e = detail_lvl;
                if (v88b9e == 0 && w88c98 == 0) {
                    v88b4a = 0;
                    v88c68 = myplayer;
                    FADE(d4);
                    v88b7e = 1;
                    cars_menu();
                    v88c6a = myplayer;
                    myplayer = v88c68;
                }
            }
            if (v88b9e) {
                pcx_load("CHECK.PCX", 0);
                if (v88c58) {
                    palptr = p7d718;
                    page_draw = 0;
                    fade_out_screen_call();
                    v88bda = 1;
                }
            } else {
                if (splitscreen) {
                    if (netgame)
                        detail_lvl = w88cb8;
                    else
                        detail_lvl = v774de;
                }
                if (w88c98 == 0)
                    fn_1be3c();
                for (;;) {
                    v7d854 = v7d85c;
                again:
                    w88c08 = 0;
                    fn_17928();
                    if (v88b9e == 0) {
                        w88c98 = 0;
                        countplays = 1;
                        race_run();
                        countplays = 0;
                        voices_reset();
                    }
                    if (w88c08 != 3 || v88bb2 == 4) {
                        v88b9e = 0;
                        if (w88c98 == 0)
                            fn_1832c();
                        else {
                            v88b9e = 1;
                            w88c98 = 0;
                        }
                        if (v88b9e == 0)
                            continue;
                        pcx_load("CHECK.PCX", 0);
                        palptr = p7d718;
                        page_draw = 0;
                        fade_out_screen_call();
                        v88bda = 1;
            if (k) ;
                        break;
                    }
                    v88b88++;
                    goto again;
                }
            }
            if (splitscreen)
                detail_lvl = v88c1e;
            if (anidope)
                ani_giggles();
            break;
        case 3:
            v7ea58 = 2;
            net88c22 = 0;
            v7eca8 = v7ee5a;
            v7ee5a = 2;
            if (k) ;
            w88bce = 1;
            v88c96 = 6;
            v88c58 = 0;
            v88b9e = 0;
            v88b4a = 0;
            FADE(d5);
            v684e0 = 0;
            v685e4 = 0;
            twoplayer = 1;
            v88c1e = detail_lvl;
            if (netgame)
                detail_lvl = w88cb8;
            else
                detail_lvl = v774de;
            if (v88b9e == 0) {
                v88b4a = 0;
                FADE(d2);
                v88b7e = 0;
                fn_1a2f8();
                cars_menu();
                if (v88b9e == 0) {
                    v88b4a = 0;
                    v88c68 = myplayer;
                    FADE(d6);
                    v88b7e = 1;
                    cars_menu();
                    v88c6a = myplayer;
                    myplayer = v88c68;
                }
            }
            if (v88b9e == 0) {
                for (;;) {
                    v88b9e = 0;
                    fn_193a8();
                    if (v88b9e)
                        break;
                    v88c90 = v88c96 - 6;
                    v88b88 = v88c96;
                    v7d854 = v7d85c;
                    fn_17928();
                    if (v88b9e == 0) {
                        fn_1be3c();
                        w88bce = 1;
                        music88bcc = 0;
                        countplays = 1;
                        race_run();
                        countplays = 0;
                        voices_reset();
                    }
                }
                pcx_load("CHECK.PCX", 0);
                palptr = pal7d850;
                getpalette();
                fade_out(pal7d850);
                page_draw = 0;
                v88bda = 1;
            }
            v88bb6 = 1;
            detail_lvl = v88c1e;
            v88b88 = 1;
            v7ee5a = v7eca8;
            twoplayer = 0;
            v7ea58 = v7eca8;
            break;
        case 4:
            twoplayer = 0;
            splitscreen = 0;
            v7ea58 = 2;
            net88c22 = 0;
            detail_lvl = v7ee58;
            v7eca8 = v7ee5a;
            v7ee5a = 2;
            if (k) ;
            w88bce = 1;
            v88c96 = 6;
            v88c58 = 0;
            v88b9e = 0;
            v88b4a = 0;
            FADE(d6);
            v684e0 = 0;
            v685e4 = 0;
            netvoices = 1;
            v7ec90 = 1;
            if (v88b9e == 0) {
                v88b4a = 0;
                FADE(d4);
                v88b7e = 0;
                fn_1a2f8();
                cars_menu();
            }
            if (v88b9e == 0) {
                digger_load();
                for (;;) {
                    v88b9e = 0;
                    fn_193a8();
                    if (v88b9e)
                        break;
                    v88c90 = v88c96 - 6;
                    v88b88 = v88c96;
                    v7d854 = v7d85c;
                    fn_17928();
                    if (v88b9e == 0) {
                        w88bce = 1;
                        music88bcc = 0;
                        countplays = 1;
                        race_run();
                        countplays = 0;
                        voices_reset();
                    }
                }
                pcx_load("CHECK.PCX", 0);
                palptr = pal7d850;
                getpalette();
                fade_out(pal7d850);
                datfind("CARS.SP");
                { char *p = v7d708; fread(p, 0x18f00, 1, datfile); }
                faces_reset();
                page_draw = 0;
                v88bda = 1;
            }
            v88bb6 = 1;
            v88b88 = 1;
            duckfame_write();
            netvoices = 0;
            v7ee5a = v7eca8;
            v7ec90 = 0;
            v7ea58 = v7eca8;
            break;
        case 5:
            musicpaused = 0;
            net88c22 = 0;
            v7ebd0 = 0;
            strcpy(&mnames[0], " MODEM           ");
            v7ebd8 = 0;
            strcpy(&mnames[0x3c], " SERIAL CABLE    ");
            v88bb0 = 0xd;
            v88c80 = 1;
            v88bda = 0;
            strcpy(&mnames[0x78], " LEAVE THIS MENU ");
            v88b9e = 0;
            v88c80 = menu(3, 0, 0, 0);
            if (v7ecc0)
                v88b9e = 1;
            if (v88b9e == 0 && v88c80 != 3) {
                v88b9e = 0;
                linktype = v88c80;
                v88c80 = 1;
                if (linktype == 1) {
                    strcpy(&mnames[0], " MAKE CALL     ");
                    strcpy(&mnames[0x3c], " WAIT FOR CALL ");
                } else {
                    strcpy(&mnames[0], " MAKE CONNECTION      ");
                    strcpy(&mnames[0x3c], " WAIT FOR CONNECTION  ");
                }
                v88bb0 = 0xe;
                v88c80 = menu(2, v88bda, 0, 0);
                if (v7ecc0)
                    v88b9e = 1;
                v88bb0 = 0xd;
                if (v88b9e)
                    goto out;
                netgame = v88c80;
                k = 0;
                net88c14 = 0;
                if (linktype == 1) {
                    v7ec50 = cfg77178;
                    if (netgame == 1) {
                        for (;;) {
                            for (j = 1; j <= 6; j++) {
                                strcpy(mrows[j], " ");
                                { int p = j; p *= 0x30; p += (int)pbook; strcat(mrows[j], (char *)p + 4); }
                                while (strlen(mrows[j]) < 20)
                                    strcat(mrows[j], " ");
                            }
                            strcpy(mrows[7], " LEAVE THIS MENU");
                            while (strlen(mrows[7]) < 20)
                                strcat(mrows[7], " ");
                            v88b9e = 0;
                            v88c80 = 1;
                            k = menu(7, v88bda, 0, 0);
                            if (v7ecc0)
                                v88b9e = 1;
                            if (v88b9e || k == 7)
                                goto out;
                            { int p = k * 0x30; p += (int)pbook; p += 0x1a; strcpy(phone, (char *)p); }
                            if (phone[0])
                                break;
                            fn_1c068();
                            msgbox("THIS ENTRY IS BLANK!", 0);
                            WAIT300();
                            fn_1c0ac();
                        }
                    }
                } else
                    v7ec50 = cfg77174;
                if ((sendfail = baud_menu()) == 0)
                    goto out;
                sendfail = 0;
                link_open();
                if (net88c14)
                    goto out;
                sendfail = 0;
                connected = 1;
                v7ebb4 = pbook[k].f00;
                if (linktype == 1) {
                    if (modem(0) == 0) {
                        if (comopen) {
                            com_close();
                            comopen = 0;
                        }
                        goto out;
                    }
                    fn_1c068();
                    msgbox("MODEM INITIALIZED", 0);
                    WAIT300();
                    fn_1c0ac();
                    if (netgame == 1) {
                        if (dial() == 0) {
                            modem(0);
                            if (comopen) {
                                com_close();
                                comopen = 0;
                            }
                            goto out;
                        }
                    } else if (answer_call() == 0) {
                        modem(1);
                        if (comopen) {
                            com_close();
                            comopen = 0;
                        }
                        goto out;
                    }
                }
                PALSAVE();
                msgbox("SYNC IN PROGRESS", 0);
                net88c14 = net_sync();
                if (net88c14) {
                    PALREST();
                    fn_1c068();
                    msgbox("COULD NOT SYNC!!!", 0);
                    WAIT300();
                    fn_1c0ac();
                    if (linktype == 1)
                        modem(1);
                    if (comopen) {
                        com_close();
                        comopen = 0;
                    }
                out:
                    if (musicpaused) {
                        music_resume();
                        musicpaused = 0;
                    }
                    net88c22 = 0;
                    netgame = 0;
                    net7ed78 = 0;
                    break;
                }
                PALREST();
                connected = 0;
                if (musicpaused) {
                    music_resume();
                    musicpaused = 0;
                }
                PALSAVE();
                msgbox("CHECKING VERSION INFO", 0);
                net88c14 = net_key(v7eca0, 0, 0);
                t = ticks;
                do
                    ;
                while (ticks - t < 0x46);
                PALREST();
                if (net88c14) {
                    if (linktype == 1)
                        modem(1);
                    if (comopen) {
                        com_close();
                        comopen = 0;
                    }
                    net88c22 = 0;
                    netgame = 0;
                    net7ed78 = 0;
                    break;
                }
                a = 0;
                v7ec9c = v7eca0;
                if (v88cef != v7ec9c)
                    a = 1;
                if (v88cef < v7eca0)
                    v7ec9c = v88cef;
                if (a) {
                    strcpy(str7c854, " TWO DIFFERENT VERSIONS ARE    ");
                    strcpy(str7c890, " PLAYING. THE GAME WILL SWITCH ");
                    strcpy(str7c8cc, " TO THE LOWER VERSION WHICH IS ");
                    strcpy(str7c908, "                               ");
                    if (v7ec9c == 1)
                        strcpy(str7c944, " A SHAREWARE VERSION           ");
                    if (v7ec9c == 2)
                        strcpy(str7c944, " A REGISTERED VERSION          ");
                    if (v7ec9c == 3)
                        strcpy(str7c944, " A REGISTERED AND UPGRADED     ");
                    showlines(5, 0, 0x198);
                }
                net88c22 = 0;
                net88c14 = 0;
                break;
            }
            goto out;
        case 7:
            v88bda = 0;
            s7 = 1;
            for (;;) {
                v88c80 = s7;
                ents_init();
                if (cursong != menusong)
                    music_start(menusong, 1);
                strcpy(&mnames[0], " ORDERING        ");
                strcpy(&mnames[0x3c], " INSTRUCTIONS    ");
                strcpy(&mnames[0x78], " FAMOUS DRIVERS  ");
                strcpy(&mnames[0xb4], " CREDITS         ");
                v88bb0 = 0xd;
                strcpy(&mnames[0xf0], " LEAVE THIS MENU ");
                v88b9e = 0;
                v88c80 = menu(5, v88bda, 0, 0);
                if (v7ecc0)
                    v88b9e = 1;
                if (v88bda)
                    v88bda = 0;
                if (v88b9e || v88c80 == 5)
                    break;
                s7 = v88c80;
                switch (v88c80) {
                case 1:
                    demo_mode(1);
                    v88bda = 1;
                    break;
                case 2:
                    demo_mode(2);
                    v88bda = 1;
                    break;
                case 3:
                    v88c80 = 1;
                    engines_menu(1);
                    if (v88b9e) {
                        v88b9e = 0;
                        break;
                    }
                    zones_menu(0, 0);
                    if (v88b9e) {
                        v88b9e = 0;
                        break;
                    }
                    for (;;) {
                        strcpy(&mnames[0], " AMATEUR CLASS DRIVERS ");
                        strcpy(&mnames[0x3c], " PRO CLASS DRIVERS     ");
                        strcpy(&mnames[0x78], " CHAMP CLASS DRIVERS   ");
                        strcpy(&mnames[0xb4], " TIME TRIAL DRIVERS    ");
                        v88bb0 = 0xd;
                        strcpy(&mnames[0xf0], " LEAVE THIS MENU       ");
                        v88b9e = 0;
                        v88c80 = menu(5, v88bda, 0, 0);
                        if (v7ecc0)
                            v88b9e = 1;
                        if (v88c80 == 5)
                            v88b9e = 1;
                        if (v88b9e) {
                            v88b9e = 0;
                            break;
                        }
                        if (v88c80 == 4)
                            trial_records_menu();
                        else
                            race_records_menu(v88c80);
                    }
                    break;
                case 4:
                    credits_screen();
                    break;
                }
            }
            v88bda = 0;
            v88b9e = 0;
            break;
        case 6:
            v88bda = 0;
            s6 = 1;
            for (;;) {
                strcpy(&mnames[0], " GRAPHIC DETAIL LEVELS ");
                strcpy(&mnames[0x3c], " VOLUME LEVELS         ");
                strcpy(&mnames[0x78], " RACE SCREEN OPTIONS   ");
                v88c80 = s6;
                v88bb0 = 0xd;
                strcpy(&mnames[0xb4], " LEAVE THIS MENU       ");
                v88b9e = 0;
                s6 = menu(4, 0, 0, 0);
                if (v7ecc0)
                    v88b9e = 1;
                if (v88b9e || s6 == 4)
                    break;
                switch (s6) {
                case 1:
                    screen_menu();
                    break;
                case 2:
                    volume_menu();
                    break;
                case 3:
                    k = 1;
                    for (;;) {
                        v88b9e = 0;
                        v88c80 = k;
                        if (optmap)
                            strcpy(&mnames[0], " OVERHEAD MAP  ON  ");
                        else
                            strcpy(&mnames[0], " OVERHEAD MAP  OFF ");
                        if (optclock)
                            strcpy(&mnames[0x3c], " CLOCK DISPLAY ON  ");
                        else
                            strcpy(&mnames[0x3c], " CLOCK DISPLAY OFF ");
                        if (optspeed)
                            strcpy(&mnames[0x78], " SPEEDOMETER   ON  ");
                        else
                            strcpy(&mnames[0x78], " SPEEDOMETER   OFF ");
                        strcpy(&mnames[0xb4], " LEAVE THIS MENU   ");
                        k = menu(4, 0, 0, 0);
                        if (v7ecc0)
                            v88b9e = 1;
                        if (v88b9e || k == 4)
                            break;
                        if (k == 1) {
                            if (optmap)
                                optmap = 0;
                            else
                                optmap = 1;
                        }
                        if (k == 2) {
                            if (optclock)
                                optclock = 0;
                            else
                                optclock = 1;
                        }
                        if (k == 3) {
                            if (optspeed)
                                optspeed = 0;
                            else
                                optspeed = 1;
                        }
                    }
                    break;
                }
            }
            break;
        case 8:
            demo_mode(1);
            break;
        case 9:
            return;
        }
    }
}

