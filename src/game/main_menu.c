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
 * from 1 like menu_rows: MUSIC when musicready, SOUND FX and ENGINE FX when sfxsoft, kind[] 1/2/3.
 * Each row's volume is a bar of (vol / 5) clamped to 1..0x33, times 4 pixels (box_draw); a blinking
 * cursor (gn7eae4) marks the selected row while fn_1e6dc keeps the test sample looping. Left and
 * right change the volume by 5 within 5..255 and apply it at once; up and down move the row; ESC
 * (last_scan) saves the config. */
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
        screen_keep();
        msgbox("BOTH SOUND DEVICES SET TO NONE!", 0);
        ticks = 0;
        ticks2 = 0;
        while (ticks <= 300)
            ;
        screen_back();
        return;
    }
    netvoices = 0;                    /* 0x1e7c5 */
    v7ec90 = 0;
    twoplayer = 0;
    splitscreen = 0;
    blink = 0;
    v88bda = 0;
    escaped = 0;
    pcx_skip = 0;
    {
        short fs;
        pcx_src = screen0;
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
            spr_w = vol * 4;
            spr_h = 5;
            ink = 0x2c;
            border = 0x26;
            box_draw();                 /* 0x1ebc2: the bar */
            if (i == sel)
                { int q = spr_x; barx = q + (spr_w - 2); }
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
        spr_w = 0xc;
        spr_h = 0xd;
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
        if (last_scan == 1)            /* 0x1ecd2 */
            break;
        { unsigned v_ = keys_one; player_keys = v_; }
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
        if (ctl_left || v7b6d9) {     /* left */
            vol -= 5;
            blink = 0;
            if (vol < 5)
                vol = 5;
            changed = 1;
        }
        if (ctl_right || v7b6db) {     /* right */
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
        if (ctl_up || key_up) {   /* up, 0x1ee50 */
            blink = 0;
            if (sel > 1)
                sel--;
        }
        if (ctl_down || key_down) {   /* down, 0x1ee73 */
            blink = 0;
            if (sel < n)
                sel++;
        }
    }
    while (last_scan == 1)             /* 0x1eea2 */
        ;
    if (sfxsoft)
        FX_StopAllSounds();
    save_config(1);                   /* 0x1eebe */
    v88bda = 0;
    escaped = 0;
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
 * ESC (last_scan) leaves at any point.
 * MATCH (2026-12-23): 11 rows were three scheduler ties (the later statement wins): `page = 1` after credits_page, spr_y
 * before spr_w in both draws; plus the weight of `first` and `y` (self-copies) and spr_y through a local in the first draw.
 * The self-copies are stand-ins for uses the source had, not known source. */
void credits_screen(void)
{
    int save;                         /* EDI: movzx loads (0x1efd2) */
    int first, page, dir, y;          /* esp+0x08, esp+0x00, esp+0x0c, esp+0x10: this order is the closest */
    int k, x, face, frame;            /* EDX, EBX, ESI, ECX */

    first = 1;
    save = page_draw;
    pcx_load("CHECK.PCX", 2);   /* 0x1efd9 */
    pcx_skip = 0;
    page_draw = 0x7d00;
    pcx_src = screen2;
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
            spr_w = 8;
            spr_y = cboxes[k].y;
            spr_h = 8;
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
            spr_w = 0x26;
            spr_h = 0x1c;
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
            if (last_scan == 1)        /* 0x1f172 */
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
            spr_w = 0x26;
            spr_x = x;
            spr_h = 0x1c;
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
            btn_go = 0;
            btn_fire = 0;
            btn_brake = 0;
            player_keys = keys_one;
            btn_hop = 0;
            buttons_poll();
            if (key_select || btn_go || btn_fire || btn_brake || btn_hop)
                break;
            if (last_scan == 1)
                return;
            if (++frame > 7)
                frame = 0;
        }
        pcx_skip = 0;                   /* 0x1f3c3 */
        first += 12;
        save = page_draw;
        page_draw = 0x7d00;
        pcx_src = screen2;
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
 * then SPLIT SCREEN or FULL SCREEN (v88bd0). Each side sends its detail level (detail_split split, detail_full
 * full) with net_key, keeps the lower detail of the two (the higher number) in w88cb8 and says which. */
extern int v7ed9c;
extern short w88cb8;

void link_menu(void)
{
    short sel;                        /* EDX after the second menu */

    do {
        strcpy(&menu_text[0], " RACE HEAD TO HEAD  ");    /* 0x1f441 */
        escaped = 0;
        strcpy(&menu_text[0x3c], " RACE WITH ALL CARS ");
        menu_kind = 0x10;
        byte_timeout = 0x198;
        noise_timeout = 0x198;
        strcpy(&menu_text[0x78], " SHOOT OUT GAME     ");
        strcpy(&menu_text[0xb4], " TERMINATE LINK     ");
        menu_choice = 1;
        menu_choice = menu(4, v88bda, 0, 0);           /* 0x1f4c8 */
        if (v88bda)
            v88bda = 0;
        if (net_error)
            return;
        if (menu_choice == 4) {
            net88c22 = 4;
            return;
        }
        if (menu_choice == 1) {
            v7ed9c = 1;
            net88c22 = 2;
        }
        if (menu_choice == 2) {
            v7ed9c = 2;
            net88c22 = 2;
        }
        if (menu_choice == 3)
            net88c22 = 3;
        v88bd0 = 1;
        strcpy(&menu_text[0], " SPLIT SCREEN MODE ");     /* 0x1f559 */
        menu_kind = 0xd;
        strcpy(&menu_text[0x3c], " FULL SCREEN MODE  ");
        menu_choice = 1;
        sel = menu(2, 0, 0, 0);                   /* 0x1f5a1 */
        v88bd0 = sel;
        if (net_error)
            return;
    } while (esc_pressed != 0);                        /* 0x1f5bc */
    if (sel == 2)
        v88bd0 = 0;
    if (v88bd0 != 0)
        w88cb8 = detail_split;
    else
        w88cb8 = detail_full;
    net_error = net_key((unsigned char)w88cb8, 0, 0);   /* 0x1f601 */
    {
        int start = ticks;
        while (ticks - start < 0x46)
            ;
    }
    if (net_error)
        return;
    if (keys_in > w88cb8)                          /* 0x1f62c: the other side's level */
        w88cb8 = keys_in;
    switch (w88cb8) {                             /* 0x1f643: the tree 2 / <2 / 3 */
    case 1:
        screen_keep();
        msgbox("HIGH DETAIL SELECTED", 0);
        ticks = 0;
        ticks2 = 0;
        while (ticks <= 300)
            ;
        screen_back();
        break;
    case 2:
        screen_keep();
        msgbox("MEDIUM DETAIL SELECTED", 0);
        ticks = 0;
        ticks2 = 0;
        while (ticks <= 300)
            ;
        screen_back();
        break;
    case 3:
        screen_keep();
        msgbox("LOW DETAIL SELECTED", 0);
        ticks = 0;
        ticks2 = 0;
        while (ticks <= 300)
            ;
        screen_back();
        break;
    }
    cars[0].fd0 = 0;                              /* 0x1f731 */
    cars[1].fd0 = 0;
    byte_timeout = 0x440;
    noise_timeout = 0x2a8;
}

/* ---- 0x1f760, 196 bytes: fills the main menu's nine rows (callers 0x1f963, 0x1f9a1, 0x1fa7d in
 * fn_1f858). " COMM#BAT~ PLAY" is the game's own spelling of the row text (0x61118). */
void main_menu_names(void)
{
    strcpy(&menu_text[0], " SINGLE PLAYER RACING ");
    strcpy(&menu_text[0x3c], " TWO PLAYER RACE      ");
    strcpy(&menu_text[0x78], " TWO PLAYER SHOOT OUT ");
    strcpy(&menu_text[0xb4], " WACKY DUCK SHOOT     ");
    strcpy(&menu_text[0xf0], " COMM#BAT~ PLAY       ");
    strcpy(&menu_text[0x12c], " GAME OPTIONS         ");
    strcpy(&menu_text[0x168], " WACKY WHEELS INFO    ");
    strcpy(&menu_text[0x1a4], " ORDERING INFO        ");
    menu_kind = 1;                       /* 0x1f812, inside the last copy's unit */
    strcpy(&menu_text[0x1e0], " LEAVE GAME           ");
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
 * baud_menu returns an int; FADE stores pcx_src before it reads page_draw and has its own variable each time.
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

#define FADE(v) { pcx_src = screen0; v = page_draw; page_draw = 0x7d00; pcx_blit(); page_draw = v; }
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
        kid_mode = 0;
        v7ec60 = 0;
        idle_frames = 0;
        v7d998 = 0;
        cup_offset = 0;
        anidope = 0;
        v88ca0 = optmap;
        w88c98 = 0;
        if (cursong != menusong)
            music_start(menusong, 1);
        ticks = 0;
        ticks2 = 0;
        escaped = 0;
        netvoices = 0;
        v7ec90 = 0;
        twoplayer = 0;
        splitscreen = 0;
        m = 9;
        ents_init();
        v88b88 = 1;
        main_menu_names();
        menu_kind = 1;
        if (v88bd4 == 0) {
            if (netgame) {
                for (;;) {
                    if (net_error != 0 || net88c22 == 4) {
                        main_menu_names();
                        sel = menu(m, v88bda, 2, 0);
                        idle_frames = 0;
                        net_error = 0;
                        break;
                    }
                    link_menu();
                    idle_frames = 0;
                    if (v88bda)
                        v88bda = 0;
                    if (net_error == 0 && net88c22 != 4) {
                        sel = net88c22;
                        break;
                    }
                }
            } else {
                main_menu_names();
                if (k) ;
                sel = menu(m, v88bda, 0, 0);
                if (idle_frames >= 500) {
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
            if (idle_frames >= 500) {
                demo_mode(3);
                continue;
            }
        }
        splitscreen = 0;
        main_choice = sel;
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
            race_cup = 1;
            v88b88 = 1;
            escaped = 0;
            pcx_skip = 0;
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
                cup_offset = 0;
                menu_choice = 1;
                strcpy(&menu_text[0], " RESTORE SAVED GAME ");
                escaped = 0;
                strcpy(&menu_text[0x3c], " START NEW GAME     ");
                menu_kind = 0xd;
                menu_choice = menu(2, 0, 0, 0);
                pcx_skip = 0;
                FADE(d2);
                if (menu_choice == 2) {
                    cfgs[w88c98 - 1].on = 0;
                    w88c98 = 0;
                }
            }
            v88b7e = 0;
            if (w88c98 == 0) {
                if (splitscreen == 1 && netgame == 0) {
                    menu_choice = 1;
                    strcpy(&menu_text[0], " RACE HEAD TO HEAD  ");
                    escaped = 0;
                    strcpy(&menu_text[0x3c], " RACE WITH ALL CARS ");
                    menu_kind = 0xd;
                    menu_choice = menu(2, 0, 0, 0);
                    pcx_skip = 0;
                    FADE(d3);
                    if (esc_pressed)
                        escaped = 1;
                    if (escaped)
                        continue;
                    splitscreen = menu_choice;
                }
                fn_1a2f8();
                cars_menu();
            } else {
                v88c58 = 0;
                escaped = 0;
                if (splitscreen) {
                    escaped = 1;
                    splitscreen = ctl775cc;
                }
                if (escaped == 0) {
                    engine = ctl775d6;
                    cup_offset = ctl775da;
                } else {
                    engine = ctl775d8;
                    cup_offset = ctl775dc;
                }
                myplayer = cfgs[escaped].myplayer;
                v88c6a = cfgs[escaped].f08;
                nlaps = cfgs[escaped].laps;
                race_class = cfgs[escaped].f10;
                race_cup = cfgs[escaped].f14;
                v88b88 = cfgs[escaped].f18;
                for (i = 0; i <= 7; i++) {
                    players[i].f1e = cfgs[escaped].f1c[i];
                    v70720[i] = cfgs[escaped].f3c[i];
                }
                karts[0].f6a = cfgs[escaped].f5c;
                karts[0].f16 = cfgs[escaped].f60;
                v684e0 = cfgs[escaped].f64;
                karts[1].f6a = cfgs[escaped].f68;
                karts[1].f16 = cfgs[escaped].f6c;
                v685e4 = cfgs[escaped].f70;
                escaped = 0;
                engines_menu(3);
            }
            if (splitscreen) {
                v88c1e = detail_lvl;
                if (escaped == 0 && w88c98 == 0) {
                    pcx_skip = 0;
                    v88c68 = myplayer;
                    FADE(d4);
                    v88b7e = 1;
                    cars_menu();
                    v88c6a = myplayer;
                    myplayer = v88c68;
                }
            }
            if (escaped) {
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
                        detail_lvl = detail_split;
                }
                if (w88c98 == 0)
                    fn_1be3c();
                for (;;) {
                    v7d854 = main_pal;
                again:
                    w88c08 = 0;
                    fn_17928();
                    if (escaped == 0) {
                        w88c98 = 0;
                        countplays = 1;
                        race_run();
                        countplays = 0;
                        voices_reset();
                    }
                    if (w88c08 != 3 || race_class == 4) {
                        escaped = 0;
                        if (w88c98 == 0)
                            fn_1832c();
                        else {
                            escaped = 1;
                            w88c98 = 0;
                        }
                        if (escaped == 0)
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
            race_engine = 2;
            net88c22 = 0;
            engine_kept = engine;
            engine = 2;
            if (k) ;
            w88bce = 1;
            v88c96 = 6;
            v88c58 = 0;
            escaped = 0;
            pcx_skip = 0;
            FADE(d5);
            v684e0 = 0;
            v685e4 = 0;
            twoplayer = 1;
            v88c1e = detail_lvl;
            if (netgame)
                detail_lvl = w88cb8;
            else
                detail_lvl = detail_split;
            if (escaped == 0) {
                pcx_skip = 0;
                FADE(d2);
                v88b7e = 0;
                fn_1a2f8();
                cars_menu();
                if (escaped == 0) {
                    pcx_skip = 0;
                    v88c68 = myplayer;
                    FADE(d6);
                    v88b7e = 1;
                    cars_menu();
                    v88c6a = myplayer;
                    myplayer = v88c68;
                }
            }
            if (escaped == 0) {
                for (;;) {
                    escaped = 0;
                    fn_193a8();
                    if (escaped)
                        break;
                    v88c90 = v88c96 - 6;
                    v88b88 = v88c96;
                    v7d854 = main_pal;
                    fn_17928();
                    if (escaped == 0) {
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
            race_cup = 1;
            detail_lvl = v88c1e;
            v88b88 = 1;
            engine = engine_kept;
            twoplayer = 0;
            race_engine = engine_kept;
            break;
        case 4:
            twoplayer = 0;
            splitscreen = 0;
            race_engine = 2;
            net88c22 = 0;
            detail_lvl = detail_full;
            engine_kept = engine;
            engine = 2;
            if (k) ;
            w88bce = 1;
            v88c96 = 6;
            v88c58 = 0;
            escaped = 0;
            pcx_skip = 0;
            FADE(d6);
            v684e0 = 0;
            v685e4 = 0;
            netvoices = 1;
            v7ec90 = 1;
            if (escaped == 0) {
                pcx_skip = 0;
                FADE(d4);
                v88b7e = 0;
                fn_1a2f8();
                cars_menu();
            }
            if (escaped == 0) {
                digger_load();
                for (;;) {
                    escaped = 0;
                    fn_193a8();
                    if (escaped)
                        break;
                    v88c90 = v88c96 - 6;
                    v88b88 = v88c96;
                    v7d854 = main_pal;
                    fn_17928();
                    if (escaped == 0) {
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
            race_cup = 1;
            v88b88 = 1;
            duckfame_write();
            netvoices = 0;
            engine = engine_kept;
            v7ec90 = 0;
            race_engine = engine_kept;
            break;
        case 5:
            musicpaused = 0;
            net88c22 = 0;
            v7ebd0 = 0;
            strcpy(&menu_text[0], " MODEM           ");
            v7ebd8 = 0;
            strcpy(&menu_text[0x3c], " SERIAL CABLE    ");
            menu_kind = 0xd;
            menu_choice = 1;
            v88bda = 0;
            strcpy(&menu_text[0x78], " LEAVE THIS MENU ");
            escaped = 0;
            menu_choice = menu(3, 0, 0, 0);
            if (esc_pressed)
                escaped = 1;
            if (escaped == 0 && menu_choice != 3) {
                escaped = 0;
                linktype = menu_choice;
                menu_choice = 1;
                if (linktype == 1) {
                    strcpy(&menu_text[0], " MAKE CALL     ");
                    strcpy(&menu_text[0x3c], " WAIT FOR CALL ");
                } else {
                    strcpy(&menu_text[0], " MAKE CONNECTION      ");
                    strcpy(&menu_text[0x3c], " WAIT FOR CONNECTION  ");
                }
                menu_kind = 0xe;
                menu_choice = menu(2, v88bda, 0, 0);
                if (esc_pressed)
                    escaped = 1;
                menu_kind = 0xd;
                if (escaped)
                    goto out;
                netgame = menu_choice;
                k = 0;
                net_error = 0;
                if (linktype == 1) {
                    v7ec50 = cfg77178;
                    if (netgame == 1) {
                        for (;;) {
                            for (j = 1; j <= 6; j++) {
                                strcpy(menu_rows[j], " ");
                                { int p = j; p *= 0x30; p += (int)pbook; strcat(menu_rows[j], (char *)p + 4); }
                                while (strlen(menu_rows[j]) < 20)
                                    strcat(menu_rows[j], " ");
                            }
                            strcpy(menu_rows[7], " LEAVE THIS MENU");
                            while (strlen(menu_rows[7]) < 20)
                                strcat(menu_rows[7], " ");
                            escaped = 0;
                            menu_choice = 1;
                            k = menu(7, v88bda, 0, 0);
                            if (esc_pressed)
                                escaped = 1;
                            if (escaped || k == 7)
                                goto out;
                            { int p = k * 0x30; p += (int)pbook; p += 0x1a; strcpy(phone, (char *)p); }
                            if (phone[0])
                                break;
                            screen_keep();
                            msgbox("THIS ENTRY IS BLANK!", 0);
                            WAIT300();
                            screen_back();
                        }
                    }
                } else
                    v7ec50 = cfg77174;
                if ((sendfail = baud_menu()) == 0)
                    goto out;
                sendfail = 0;
                link_open();
                if (net_error)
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
                    screen_keep();
                    msgbox("MODEM INITIALIZED", 0);
                    WAIT300();
                    screen_back();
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
                net_error = net_sync();
                if (net_error) {
                    PALREST();
                    screen_keep();
                    msgbox("COULD NOT SYNC!!!", 0);
                    WAIT300();
                    screen_back();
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
                    linked = 0;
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
                net_error = net_key(edition, 0, 0);
                t = ticks;
                do
                    ;
                while (ticks - t < 0x46);
                PALREST();
                if (net_error) {
                    if (linktype == 1)
                        modem(1);
                    if (comopen) {
                        com_close();
                        comopen = 0;
                    }
                    net88c22 = 0;
                    netgame = 0;
                    linked = 0;
                    break;
                }
                a = 0;
                link_edition = edition;
                if (keys_in != link_edition)
                    a = 1;
                if (keys_in < edition)
                    link_edition = keys_in;
                if (a) {
                    strcpy(str7c854, " TWO DIFFERENT VERSIONS ARE    ");
                    strcpy(str7c890, " PLAYING. THE GAME WILL SWITCH ");
                    strcpy(str7c8cc, " TO THE LOWER VERSION WHICH IS ");
                    strcpy(str7c908, "                               ");
                    if (link_edition == 1)
                        strcpy(str7c944, " A SHAREWARE VERSION           ");
                    if (link_edition == 2)
                        strcpy(str7c944, " A REGISTERED VERSION          ");
                    if (link_edition == 3)
                        strcpy(str7c944, " A REGISTERED AND UPGRADED     ");
                    showlines(5, 0, 0x198);
                }
                net88c22 = 0;
                net_error = 0;
                break;
            }
            goto out;
        case 7:
            v88bda = 0;
            s7 = 1;
            for (;;) {
                menu_choice = s7;
                ents_init();
                if (cursong != menusong)
                    music_start(menusong, 1);
                strcpy(&menu_text[0], " ORDERING        ");
                strcpy(&menu_text[0x3c], " INSTRUCTIONS    ");
                strcpy(&menu_text[0x78], " FAMOUS DRIVERS  ");
                strcpy(&menu_text[0xb4], " CREDITS         ");
                menu_kind = 0xd;
                strcpy(&menu_text[0xf0], " LEAVE THIS MENU ");
                escaped = 0;
                menu_choice = menu(5, v88bda, 0, 0);
                if (esc_pressed)
                    escaped = 1;
                if (v88bda)
                    v88bda = 0;
                if (escaped || menu_choice == 5)
                    break;
                s7 = menu_choice;
                switch (menu_choice) {
                case 1:
                    demo_mode(1);
                    v88bda = 1;
                    break;
                case 2:
                    demo_mode(2);
                    v88bda = 1;
                    break;
                case 3:
                    menu_choice = 1;
                    engines_menu(1);
                    if (escaped) {
                        escaped = 0;
                        break;
                    }
                    zones_menu(0, 0);
                    if (escaped) {
                        escaped = 0;
                        break;
                    }
                    for (;;) {
                        strcpy(&menu_text[0], " AMATEUR CLASS DRIVERS ");
                        strcpy(&menu_text[0x3c], " PRO CLASS DRIVERS     ");
                        strcpy(&menu_text[0x78], " CHAMP CLASS DRIVERS   ");
                        strcpy(&menu_text[0xb4], " TIME TRIAL DRIVERS    ");
                        menu_kind = 0xd;
                        strcpy(&menu_text[0xf0], " LEAVE THIS MENU       ");
                        escaped = 0;
                        menu_choice = menu(5, v88bda, 0, 0);
                        if (esc_pressed)
                            escaped = 1;
                        if (menu_choice == 5)
                            escaped = 1;
                        if (escaped) {
                            escaped = 0;
                            break;
                        }
                        if (menu_choice == 4)
                            trial_records_menu();
                        else
                            race_records_menu(menu_choice);
                    }
                    break;
                case 4:
                    credits_screen();
                    break;
                }
            }
            v88bda = 0;
            escaped = 0;
            break;
        case 6:
            v88bda = 0;
            s6 = 1;
            for (;;) {
                strcpy(&menu_text[0], " GRAPHIC DETAIL LEVELS ");
                strcpy(&menu_text[0x3c], " VOLUME LEVELS         ");
                strcpy(&menu_text[0x78], " RACE SCREEN OPTIONS   ");
                menu_choice = s6;
                menu_kind = 0xd;
                strcpy(&menu_text[0xb4], " LEAVE THIS MENU       ");
                escaped = 0;
                s6 = menu(4, 0, 0, 0);
                if (esc_pressed)
                    escaped = 1;
                if (escaped || s6 == 4)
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
                        escaped = 0;
                        menu_choice = k;
                        if (optmap)
                            strcpy(&menu_text[0], " OVERHEAD MAP  ON  ");
                        else
                            strcpy(&menu_text[0], " OVERHEAD MAP  OFF ");
                        if (optclock)
                            strcpy(&menu_text[0x3c], " CLOCK DISPLAY ON  ");
                        else
                            strcpy(&menu_text[0x3c], " CLOCK DISPLAY OFF ");
                        if (optspeed)
                            strcpy(&menu_text[0x78], " SPEEDOMETER   ON  ");
                        else
                            strcpy(&menu_text[0x78], " SPEEDOMETER   OFF ");
                        strcpy(&menu_text[0xb4], " LEAVE THIS MENU   ");
                        k = menu(4, 0, 0, 0);
                        if (esc_pressed)
                            escaped = 1;
                        if (escaped || k == 4)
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

