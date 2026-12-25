/* ---- the class / game-mode menu (called from 0x1bd3c, cars_menu) */

extern int v7ecc8;

/* Five rows into menu_text with menu_kind = 6 (menu()'s cursor style); KID MODE is not a row in a net
 * game and the count passed to menu() drops to 4 with it; a two-player or net-voice game goes
 * straight to TIME TRIAL; splitscreen 2 offers only the first three rows; the KID MODE help goes
 * into the str7c854 line array, 9 lines 0x3c apart (findings/classes.md, findings/menus.md).
 * MATCH (2026-12-23): two block cuts, `if (v) ;` (findings/compiler.md "The scheduler's rule"): the stores to race_class
 * and kid_mode stay above the eighth string's copy (0x1a054-0x1a05d) and showlines' 9, held in the dead `two`, above the
 * ninth's (0x1a06b). They reproduce the block ends, not a known source. */
void classes_menu(void)
{
    short nrows;
    int two;

    two = twoplayer;
    kid_mode = 0;
    if (!two)
        two = netvoices;
    strcpy(&menu_text[0], " AMATEUR  CLASS ");
    strcpy(&menu_text[0x3c], " PRO      CLASS ");
    strcpy(&menu_text[0x78], " CHAMPION CLASS ");
    menu_kind = 6;
    escaped = 0;
    nrows = 4;
    strcpy(&menu_text[0xb4], " TIME TRIAL     ");
    if (!netgame) {
        strcpy(&menu_text[0xf0], " KID MODE       ");
        nrows = 5;
    }
    v7ecf0 = -1;
    v7ecc8 = 1;
    if (!two) {                          /* two players or net voices: TIME TRIAL, no menu */
        if (!splitscreen) {
            race_class = 1;
            race_class = menu(nrows, 0, 0, 0);
            if (esc_pressed)
                escaped = 1;
            if (escaped)
                return;
            if (race_class == 5) {           /* KID MODE: what the mode does, then drive as AMATEUR */
                strcpy(&str7c854[0], " THIS MODE IS FOR YOUNG CHILDREN ");
                strcpy(&str7c854[0x3c], " WHO MAY EXPERIENCE DIFFICULTY   ");
                strcpy(&str7c854[0x78], " CONTROLLING THE CARS.           ");
                strcpy(&str7c854[0xb4], "                                 ");
                strcpy(&str7c854[0xf0], " THE CHILD ONLY HAS TO STEER THE ");
                strcpy(&str7c854[0x12c], " VEHICLE IN THIS MODE AND DOES   ");
                strcpy(&str7c854[0x168], " NOT NEED TO ACCELERATE AS THE   ");
                strcpy(&str7c854[0x1a4], " COMPUTER FIXES THE SPEED OF THE ");
                race_class = 1;
                kid_mode = 1;
                if (nrows)
                    ;                   /* no code; cuts the block, see the note */
                two = 9;
                if (nrows)
                    ;
                strcpy(&str7c854[0x1e0], " CAR.                            ");
                showlines(two, 1, 0);
                if (escaped)
                    return;
            }
        } else {
            race_class = 1;
            if (splitscreen == 2 && v88b7e == 1) {
                race_class = menu(3, 0, 0, 0);
                if (esc_pressed)
                    escaped = 1;
                if (netgame && net_error)
                    return;
                if (escaped)
                    return;
            }
        }
    } else
        race_class = 4;
    if (twoplayer || splitscreen || netvoices) {
        v684e0 = 0;
        v685e4 = 0;
    }
}

/* ---- the lap-count menu (0x1a148), called from cars_menu at 0x1bd4b */

/* Three rows into menu_text with menu_kind = 0xd and the cursor on row 1 (menu_choice = 1); menu() returns a
 * 1-based row and rows 1/2/3 are SIX / EIGHT / TEN laps. A two-player or net-voice game does
 * nothing here; with the KID MODE engines locked (kid_mode != 0) the race is 3 laps with no menu, and
 * so is a TIME TRIAL (race_class == 4) outside splitscreen (there nlaps = 6); in splitscreen only the
 * player-index-1 pass shows the menu, and it drops out in a net game with net_error set. */
void laps_menu(void)
{
    if (twoplayer || netvoices)
        return;
    escaped = 0;
    if (kid_mode) {
        nlaps = 3;
        return;
    }
    strcpy(&menu_text[0], " SIX LAP RACE   ");
    strcpy(&menu_text[0x3c], " EIGHT LAP RACE ");
    menu_kind = 0xd;
    menu_choice = 1;
    strcpy(&menu_text[0x78], " TEN LAP RACE   ");
    if (!splitscreen) {
        if (race_class != 4) {                  /* TIME TRIAL outside splitscreen: 6 laps, no menu */
            nlaps = menu(3, 0, 0, 0);
            if (esc_pressed)
                escaped = 1;
            if (escaped == 0) {
                switch (nlaps) {
                case 1: nlaps = 6; break;
                case 2: nlaps = 8; break;
                case 3: nlaps = 10; break;
                }
            }
        } else
            nlaps = 6;
        return;
    }
    if (v88b7e != 1)
        return;
    nlaps = menu(3, 0, 0, 0);
    if (esc_pressed)
        escaped = 1;
    if (netgame && net_error)
        return;
    if (escaped)
        return;
    switch (nlaps) {
    case 1: nlaps = 6; break;
    case 2: nlaps = 8; break;
    case 3: nlaps = 10; break;
    }
}

/* ---- the setup call made just before cars_menu (0x1a2f8; called from fn_1f858 at 0x1fd7a,
 * 0x201fa and 0x20478, each immediately followed by a call to cars_menu). It clears the eight ints
 * at v7d338 through the clib filler and, when the net/local condition holds, sets slots 0, 1, 5
 * and 6 of that array to 1 (0x1a334, 0x1a33e, 0x1a348, 0x1a352).
 * fn_430f7 is not a module start: the clib module `__stos` is at 0x430be (libmatch, 165 bytes) and
 * this is its dword path 0x39 bytes in, taking eax = destination, edx = value, ecx = dword count -
 * the game loads those three at 0x1a2fa-0x1a306 and leaves ebx alone. */

extern int link_edition, v7e574;      /* v7d338[] is declared at 2536 */

void fn_430f7();
#pragma aux fn_430f7 parm [eax] [edx] [ecx] modify []

void fn_1a2f8(void)
{
    int ok;

    fn_430f7(v7d338, 0, 8);
    ok = 0;
    if (netgame) {
        if (link_edition == 1)
            ok = 1;
    } else {
        if (v7e574)
            ok = 1;
    }
    if (ok) {
        v7d338[0] = 1;
        v7d338[1] = 1;
        v7d338[5] = 1;
        v7d338[6] = 1;
    }
}

/* ---- the "CHOOSE VEHICLE" screen (0x1a380-0x1be3b, 6861 bytes: the module's largest function).
 * Frame, phases, globals and the two jump tables that sit in the gap before the function
 * (0x1a360, 0x1a370) are in findings/car_select.md.
 *
 * The 9th struct ent slot (0x73998) is the selection box: the words the notes called carbox_x /
 * carbox_y are its x and y (0x73998 + 0x64 / + 0x66 = 0x7399c / 0x7399e, set to 0xec and 0x8e at
 * 0x1a58f, 0x1a598), and the neighbours 0x739a0 / 0x739a2 are its f8 and frame, cleared at 0x1a5a1
 * and 0x1a5aa (CONFIRMED: the 0x73938 base and 0xc stride with the field displacements every other
 * ent write uses). The walks that run past the eight cars - 0x1a792 `cmp eax,0x6c` and the f2 latch
 * at 0x1b96f - cover that ninth record. */

extern short *tab6e5b0[];         /* 0x6e5b0: p7d838's source, one entry per countdown step (0x1a8c5) */
extern int hits_target;           /* 0x7eda0: the deathmatch hit target (0x1bcfb, 0x1bd03) */
extern char v7b6df[];             /* 0x7b6df: byte 3 of the 12-byte cfg control records (0x1b392) */
extern short cfg7712c;            /* 0x7712c = cfg77128 + 4 */
extern char *v7d854;              /* 0x7d854 (main_pal is declared at 3095) */
void fn_1c0f4(char *buf);         /* 0x1c0f4: the F1 controls screen, arg1 = a caller buffer */

/* differs (431 rows, was 499: `cd15c` and `slide_up`/`slide_dn` are shorts - the game compares them
 * `cmp word ptr [esp+0x15c],9` / `cmp word ptr [esp+0x130],8`; `short slide_up, slide_dn` on their own is
 * 521, with cd15c 476). Near miss at +8 (6684 vs 6861). The statements are in the game's order - with the
 * `disp(%esp)` and the relocation bytes masked, 72 % of the disassembly rows agree - but Watcom
 * gave our 26 spilled scalars a permutation of the game's 27 slots and kept one local the game
 * spills in a register, so the frame was 4 bytes short. Probe recipe: QUESTIONS.md 5.
 * Frame: 3 char[0x50] at esp+0/0x50/0xa0, short[8] iconx/carstat at 0xf0/0x100, scalars 0x110-.
 * Not reachable (the byte-mask block 0x1aca4-0x1ad1d, listed here before, matches since 2026-12-24): the game's `test ax,ax` after its own word store (store->load forwarding), and `short stage` for
 * the `switch (stage - 1)` subject (game `cmp ax,3` 0x1bba6): 476 -> 483.
 * iter 60 nmrefs pass - two BUGs, both invisible to every row count: (1) the block at 0x1adf0-0x1ae5d
 * draws the selection box - `spr_h = 0x1c` (0x1ae4f) and `call spr_draw` (0x1ae5d) after the sprptr
 * store, which our C never had (nmrefs' `game more spr_draw / spr_h`); (2) the caption goes to
 * print_at(capx, capy, buf1, 0): 0x1a5c6 `movsx eax,cx`, cx = the centred (0x140 - 8*strlen(buf1))/2
 * computed at 0x1a456-0x1a46b and kept live by `mov ecx,eax` 0x1a4a9 - our C passed x2e, so WCC
 * dropped the whole division. Rows 476 -> 433 (6732 vs the game's 6861), and our frame is now the
 * game's 0x17c because capx is spilled. Same-shape items: the six `game only menu_rows` against our three
 * menu_text are the game's row-pointer base (`mov esi,0x3c; add esi,0x7bc00` 0x1a8de, `add ebp,0xb4`
 * 0x1a8e4 = menu_text + 2 rows, findings/scores.md; `#0xb4` is that end); `#0x24` (game) and `#0x54`
 * (ours) are the ents byte-offset bounds of the same 4- and 7-iteration loops (0x1aa70 `cmp eax,0x24`
 * jg -> 4 records, 0x1af8a `cmp eax,0x60` jne -> 7); the one extra `in ents` is the game's `cmp`
 * after its `inc` (0x1aa59) where 9.5b reuses the flags of its own add; the two extra btn_hop are the
 * dead zero store 0x1ab34 (buttons_poll 0x377e0 writes it, then 0x1ab55 overwrites it) and the store->load
 * re-read 0x1ad23; our extra v88b7e/twoplayer touches and the missing keys_in touches are the
 * documented byte-mask block (0x1ac8c-0x1ad1d).
 * iter 67 hand-checked the 8 switch-table arms of jt_1a360 (0x1a360, arms at 0x1b7d7..0x1bc55) with
 * `tools/wc/fixsites.py ww .work/src/WW.OBJ --arms cars_menu`, which now prints the two blocks side by
 * side: ONE BUG - `case 0` of the carstat slide switch must store `ents[i].frame = 2` at the arm head
 * (0x1b7de, unconditional: the arm's only entry is that table slot, and cx = 2 is loaded once at
 * 0x1b7b5 and reused for the arm's `carstat[i] = 2` at 0x1b80f; `case 1`'s `frame = 6` was already
 * there). The other 7 arms are same-shape: every one differs only in the `[disp(%esp)]` number, and the
 * slots pair on the same variable (col0x game 0x16c / ours 0x168 written 0x2e at 0x1a46d / 0x1a46b and
 * 0xec at 0x1a605 / 0x1a90c; curgx 0x174 / 0x160 written 0x1a574 / 0x1a572; curgy 0x170 / 0x15c written
 * 0x72 at 0x1a513 / 0x1a511; row0y 0x12c / 0x148 written 0x3a at 0x1a478 / 0x1a476), the documented
 * slot-permutation dead end. Rows 433 -> 431; RACETEST OK.
 * MATCH (2026-12-24), rewritten from the listing (256 -> 5 -> 0; the row counts above are from before). The last five rows were
 * two things: `blink` is an int whose reset stands in front of the print_at calls (they use EBX and ECX, so it gets EDI), and
 * i is also the player number of the two input blocks (one variable fewer, and the 3 of 0x1a783 stays an immediate). The
 * order of the declarations gives the stack slots; it is one that fits, not known to be the original's (findings/compiler.md
 * "cars_menu: the MATCH"). A fifth behaviour error went with it: a net game does
 * not come to the locked-car nag and the taken-car check (0x1b27a jumps to 0x1b52e). The three name-row loops have their own short row variable. Four behaviour errors were in it:
 * the slide animates all eight icons (0x1af8a, not seven as said above); F1 in a net game shows the help to the player
 * whose turn it is (0x1b05b `jne 0x1b2dd`), it was the wrong way round; the wait after that is delay(0x46)
 * (0x1b1a5 keeps the first `ticks`), ours compared ticks with itself and never ended; the net input block clears all
 * eight controls (input_clear1, 0x1ab34). The helpers since, delay, center_x, frame_wait, input_clear1/2 are inlined. */
extern char menu_rows_v[][0x3c];
#pragma aux menu_rows_v "_menu_rows"
extern short snetvoices;
#pragma aux snetvoices "_netvoices"
void cars_menu(void)
{
    char buf1[0x50];
    short ok;
    short stage;
    int savepal;
    int capx;
    short longwait;
    int blink;
    int done;
    short add158;
    short move;
    short cd15c;
    short col0x;
    short f144;
    short boxx;
    short curgx;
    int idle;
    short iconx[8];
    short curgy;
    short pbase;
    short yrow138;
    short boxy;
    int i;
    short car;
    short yrow134;
    short slide_up;
    int x2e;
    short cd;
    int c110;
    short capy;
    short row0y;
    short slide_dn;
    short yrow13c;
    short f120;
    int sv;
    short carstat[8];
    char buf0[0x50];
    char buf2[0x50];
    short flip;
    int j;
    short n8;

    x2e = 0x2e;
    net_calls = 0;
    byte_timeout = 0x550;
    noise_timeout = 0x2a8;
    strcpy(buf0, "");
    strcpy(buf2, "");
    savepal = page_draw;
    strcpy(buf1, "CHOOSE VEHICLE");
    pbase = 0;
    if (twoplayer != 0 || splitscreen != 0) {
        if (v88b7e == 1) {
            strcpy(buf1, "PLAYER TWO");
            pbase = 2;
        } else
            strcpy(buf1, "PLAYER ONE");
    }
    ctl_label(buf0, buf2);
    capy = center_y(8);                         /* 0x1a43c: 0x60 goes through EAX, the inlined helper */
    capx = center_x(strlen(buf1) * 8);
    col0x = 0x2e;
    row0y = 0x3a;
    myplayer = -1;
    escaped = 0;
    spr_x = 0x2e;
    spr_y = 0x3a;
    for (i = 0; i <= 3; i++) {                  /* the top row's four icons (0x1a4b1) */
        carstat[i] = 0;
        ents[i].id = i;
        ents[i].frame = 0;
        ents[i].y = 0x3a;
        ents[i].f8 = 0;
        iconx[i] = ents[i].x = spr_x;
        spr_x += 0x40;
    }
    spr_x = 0x2e;
    spr_y = 0x72;
    curgy = 0x72;
    if (curgy) ;
    for (i = 4; i <= 7; i++) {                  /* the bottom row's four icons (0x1a52d) */
        carstat[i] = 1;
        ents[i].frame = 0;
        ents[i].x = spr_x;
        ents[i].f8 = 0;
        iconx[i] = spr_x;
        ents[i].id = i;
        ents[i].y = 0x72;
        if (i == 7)
            curgx = spr_x;
        spr_x += 0x40;
    }
    ents[8].x = 0xec;
    ents[8].y = 0x8e;
    ents[8].frame = 0;
    ents[8].f8 = 0;
    page_draw = 0x7d00;
    print_at(capx, capy, buf1, 0);          /* 0x1a5c6 movsx eax,cx = the centred capx, not x2e (iter 60) */
    boxy = 0x8e;
    boxx = 0xec;
    blink = 0;                                  /* in front of these calls: they use EBX and ECX, so blink gets EDI */
    print_at(x2e, 0xaf, buf0, 0);
    print_at(x2e, 0xbc, buf2, 0);
    page_draw = savepal;
    page_from = 0x7d00;
    voice_play(0x12);

    /* --- phase 1 (0x1a637): the ten frames of each icon alternate until every ent slot of the nine
     * has a frame past 3 (0x1a783, 0x1a7a0); the two box sprites are the pbase / pbase+1 pair. */
blink:
    frame_start = ticks;
    done = 1;
    page_to = page_draw;
    page_copy();
    if (ents[0].frame >= 2) {                   /* 0x1a657: nothing is drawn before frame 2 */
        for (i = 0; i < 8; i++) {
            spr_x = ents[i].x;
            spr_y = ents[i].y;
            spr_w = 0x26;
            spr_h = 0x1c;
            sprptr = faces[ents[i].id].img[0];
            if (carstat[i] != 1)
                sprptr += 0x10a0;               /* the frame-10 variant (0x1a6b8) */
            spr_draw();
        }
        spr_x = ents[8].x;
        spr_y = ents[8].y;
        spr_w = 0x26;
        spr_h = 0x1c;
        sprptr = sp6a878[pbase];
        spr_draw();
    }
    ents_draw(9);
    frame_wait();
    if (page_draw == 0)                             /* 0x1a74e */
        page_draw = 0x3e80;
    else
        page_draw = 0;
    while (since(frame_start) < 8)                  /* 0x1a76f */
        ;
    blink++;
    for (i = 0; i < 9; i++) {                  /* the nine-record walk (0x1a777) */
        if (blink > 1)
            ents[i].frame++;
        if (ents[i].frame <= 3)
            done = 0;
    }
    if (blink > 1)
        blink = 0;
    if (done == 0)
        goto blink;
    ents[0].frame = 4;                          /* 0x1a7a6: the top row slides in, the bottom row waits */
    ents[0].f8 = 0;
    ents[1].frame = 4;
    ents[1].f8 = 0;
    ents[2].frame = 4;
    ents[2].f8 = 0;
    ents[3].frame = 4;
    ents[3].f8 = 0;
    ents[4].frame = 0;
    ents[4].f8 = 0;
    ents[5].frame = 0;
    ents[5].f8 = 0;
    ents[6].frame = 0;
    ents[6].f8 = 0;
    ents[7].frame = 0;
    ents[7].f8 = 0;
    longwait = 1;
    cd = 9;
    yrow134 = boxy + 4;

    /* --- phase 2 (0x1a85f): the name and description of the car under the cursor, while the bottom
     * row's frames run up to 6; car_at turns the cursor's grid point into a car id. */
nameframe:
    frame_start = ticks;
    car = car_at(curgx, curgy);
    page_to = page_draw;
    page_copy();
    if (longwait == 0) {
        p7d838 = tab6e5b0[cd];
        v7d878 = 0;
        p7d764 = p7d838;
        v88c2e = *p7d764++;
        v88c10 = *p7d764;
        p7d838 += 2;                        /* 0x1a8f6 add dword [0x7d838],4: once per pass, not per row */
        driver_text(car);                    /* 0x1a90d: before the row loop, called once per pass */
        {
            short ry = yrow134;

            for (j = 1; j <= 2; j++) {
                wtext(col0x - 1, ry, menu_rows_v[j], 1);
                ry += 0xc;
            }
        }
        cd--;
        if (cd < 0)
            cd = 0;
    }
    spr_x = ents[8].x;
    spr_w = 0x26;
    spr_h = 0x1c;
    spr_y = ents[8].y;
    sprptr = sp6a878[pbase];
    spr_draw();
    ents_show(-1, 8, 0, 0, 0);
    frame_wait();
    if (page_draw == 0)                             /* 0x1a9d8 */
        page_draw = 0x3e80;
    else
        page_draw = 0;
    if (longwait != 0) {
        while (since(frame_start) < 0x3c)           /* 0x1aa04: the first frame waits 60 ticks */
            ;
        longwait = 0;
    } else
        while (since(frame_start) < 0x10)           /* 0x1aa23: 16 ticks after that */
            ;
    if (ents[4].frame != 6) {
    ents[4].frame++;                            /* 0x1aa32: the bottom row steps once per frame */
    ents[5].frame++;
    ents[6].frame++;
    ents[7].frame++;
    for (i = 0; i <= 3; i++) {
        ents[i].frame++;
        if (ents[i].frame > 7)
            ents[i].frame = 0;
    }
    goto nameframe;
    }
        kbd_off();
        idle = 0;
        flip = 0;
        slide_up = 0;
        slide_dn = 0;
        move = 0;
        f144 = 1;
        yrow138 = boxy + 4;
        f120 = 0;
        goto input;

    /* --- phase 3 (0x1aae0): the input frame loop. The cursor moves only while nothing is sliding;
     * a locked car clears the confirm control (0x1ac0e, 0x1b461). */
input:
    if (netgame != 0) {
        input_clear1();
        player_keys = keys_one;
        i = 0;
        ctl_setup(i);
        buttons_poll();
        btn_hop = (last_scan == 0x3b);          /* F1 on the local keyboard (0x1ab47) */
        if (btn_hop != 0) {
            if (v88b7e == 0 && netgame != 1)
                btn_hop = 0;
            if (v88b7e == 1 && netgame != 2)
                btn_hop = 0;
        }
        if (btn_fire != 0)
            btn_go = 1;
        if (key_select != 0)
            btn_go = 1;
        if ((&v7b6d9)[12 * i] != 0)
            ctl_left = 1;
        if ((&v7b6db)[12 * i] != 0)
            ctl_right = 1;
        v88cec = (last_scan == 1);
        if (v88b7e == 1 && car == v88c68) {     /* 0x1abf4: not this player's turn to pick */
            btn_go = 0;
            flip = 0;
            idle = 0;
        } else if (v7d338[car] != 0) {          /* 0x1ac0e: the locked cars cannot be confirmed */
            btn_go = 0;
            flip = 0;
            idle = 0;
        }
        netkeys_pack();
        net_error = net_key(keys_out, chat_out, 0);
        net_calls++;
        if (net_calls > 1) {                       /* 0x1ac6c: the second and later passes go fast */
            net_calls = 2;
            byte_timeout = 0x2c;
            noise_timeout = 0x220;
        }
        /* 0x1ac8c: both arms unpack the other machine's keys. The compiler lifts what the two have in common over
         * the test (0x40 .. 4, last first) and joins the arms; & 1 and & 2 stay below it because one arm takes
         * them through a byte. */
        if (v88b7e == 1) {
            if (netgame == 1) {
                ctl_left = keys_in & 1;
                ctl_right = keys_in & 2;
                btn_go = keys_in & 4;
                btn_fire = keys_in & 8;
                btn_brake = keys_in & 0x10;
                btn_hop = keys_in & 0x20;
                v88cec = keys_in & 0x40;
            }
        } else if (netgame == 2) {
            {
                unsigned char bit = keys_in;

                bit &= 1;
                ctl_left = bit;
            }
            {
                unsigned char bit = keys_in;

                bit &= 2;
                ctl_right = bit;
            }
            btn_go = keys_in & 4;
            btn_fire = keys_in & 8;
            btn_brake = keys_in & 0x10;
            btn_hop = keys_in & 0x20;
            v88cec = keys_in & 0x40;
        }
        if (btn_hop == 0)
            btn_hop = keys_in & 0x20;
        if (net_error != 0) {
            screen_keep();
            msgbox("EXCESSIVE ERRORS", 0);
            ticks = 0;
            ticks2 = 0;
            while (ticks <= 0x12c)
                ;
            screen_back();
            return;
        }
    }
    frame_start = ticks;
    if (move == 0 && slide_up == 0 && slide_dn == 0)    /* 0x1ad99 */
        car = car_at(curgx, curgy);
    page_to = page_draw;
    page_copy();
    ents_show(-1, 8, 0, 0, 0);
    spr_x = boxx;
    spr_w = 0x26;                 /* 0x1ae3f */
    spr_h = 0x1c;                 /* 0x1ae4f */
    spr_y = boxy;
    sprptr = sp6a878[flip + pbase];
    spr_draw();                 /* 0x1ae5d: the selection box (iter 60, found by nmrefs' spr_draw/spr_h count) */
    driver_text(car);
    {
        short ry = yrow138;

        for (j = 1; j <= 2; j++) {
            wtext(col0x - 1, ry, menu_rows_v[j], 0);
            ry += 0xc;
        }
    }
    frame_wait();
    if (page_draw == 0)                             /* 0x1aeb9 */
        page_draw = 0x3e80;
    else
        page_draw = 0;
    if (move == 4) {                            /* 0x1aeb9: a slide back takes 26 ticks */
        while (since(frame_start) < 0x1a)
            ;
        move = 0;
    }
    if (move != 0) {
        while (since(frame_start) < 10)             /* 0x1af1b: 10 ticks per step of the slide */
            ;
        done = 0;
        for (i = 0; i < 8; i++) {               /* all eight icons (0x1af29, 0x1af8a cmp eax,0x60) */
            if (ents[i].y == row0y) {
                if (move == 1) {
                    ents[i].frame++;
                    if (ents[i].frame == 6)
                        done = 1;
                } else {
                    ents[i].frame--;
                    if (ents[i].frame == 2)
                        done = 1;
                }
            } else {
                if (move == 1) {
                    ents[i].frame--;
                    if (ents[i].frame == 2)
                        done = 1;
                } else {
                    ents[i].frame++;
                    if (ents[i].frame == 6)
                        done = 1;
                }
            }
        }
        if (done != 0)
            move = 4;
        goto input;
    }
    while (since(frame_start) < 4)                  /* 0x1afb4 */
        ;
    idle++;
    if (idle > 4) {                             /* 0x1afc8: the box alternates only while at rest */
        if (slide_up == 0 && slide_dn == 0) {
            flip++;
            if (flip > 1)
                flip = 0;
        }
        idle = 0;
    }
    if (netgame != 0 && btn_hop != 0) {        /* 0x1b008: F1 */
        ok = 0;
        if (v88b7e == 0 && netgame == 1)
            ok = 1;
        if (v88b7e == 1 && netgame == 2)
            ok = 1;
        if (ok == 0) {                          /* 0x1b05b: the other side reads the help: go quiet */
            save_a = page_draw;
            save_b = page_from;
            save_c = page_to;
            page_to = 0xbb80;
            page_draw = page_shown;
            page_from = page_shown;
            page_copy();
            msgbox("REMOTE IS VIEWING HELP", 0);
            v88cec = 0;
input_clear2();
input_clear1();
            keys_out = 0;
            chat_out = 0;
            if (blink) ;
            sv = byte_timeout;
            byte_timeout = 0xaa0;
            net_error = net_key(0, 0, 0);
            if (net_error != 0) {
                screen_keep();
                msgbox("EXCESSIVE ERRORS", 0);
                ticks = 0;
                ticks2 = 0;
                while (ticks <= 0x12c)
                    ;
                screen_back();
                return;
            }
            delay(0x46);                        /* 0x1b1a5-0x1b1b5 */
            v88cec = 0;
input_clear2();
input_clear1();
            page_from = 0xbb80;
            page_draw = page_shown;
            page_to = page_shown;
            page_copy();
            page_from = save_b;
            page_to = save_c;
            page_draw = save_a;
            byte_timeout = sv;
        } else {
            fn_1c0f4(buf0);                     /* 0x1b2dd: this side reads the help */
            input_clear1();
            v88cec = 0;
            if (net_error != 0) {
                screen_keep();
                msgbox("EXCESSIVE ERRORS", 0);
                ticks = 0;
                ticks2 = 0;
                while (ticks <= 0x12c)
                    ;
                screen_back();
                return;
            }
        }
    }
    if (netgame == 0) {                         /* 0x1b272: the local controls */
        player_keys = keys_one;
        i = v88b7e;
        ctl_setup(i);
        buttons_poll();
        if ((twoplayer != 0 || splitscreen != 0) && v88b7e == 1) {
            if (cfg7712c == 0)
                btn_go = btn_brake;
            else
                btn_go = v7b6df[12 * v88b7e];
        }
        if (btn_fire != 0)
            btn_go = 1;
        if (key_select != 0)
            btn_go = 1;
        if ((&v7b6d9)[12 * i] != 0)
            ctl_left = 1;
        if ((&v7b6db)[12 * i] != 0)
            ctl_right = 1;
        v88cec = (last_scan == 1);
        btn_hop = (last_scan == 0x3b);
        if (btn_hop != 0) {                    /* 0x1b3fa: F1 shows this player's controls */
            fn_1c0f4(buf0);
            input_clear1();
            v88cec = 0;
        }
        if (v7d338[car] != 0) {                 /* 0x1b461: the locked-car nag, not in a net game (0x1b27a) */
            flip = 0;
            idle = 0;
            if (btn_go != 0) {
                voice_play(0x1a);
                strcpy(str7c854, " PLEASE READ ORDERING INFO ");
                strcpy(str7c890, " TO FIND OUT HOW TO RACE   ");
                strcpy(str7c8cc, " WITH THIS ANIMAL.         ");
                showlines(3, 1, 0);
            }
        }
        if ((twoplayer != 0 || splitscreen != 0) && v88b7e == 1 && car == v88c68) {
            btn_go = 0;                           /* 0x1b4e1 */
            flip = 0;
            idle = 0;
        }
    }
    if (v88cec != 0) {
        escaped = 1;                             /* 0x1b52e: escape leaves the menu chain */
        return;
    }
    if (btn_go != 0 && move == 0 && slide_dn == 0 && slide_up == 0)
        goto confirm;                           /* 0x1b576 */
    /* left turns the karts first (move 1) only after a right (f144), right only after a left (f120):
       0x1b5a0 `cmp [esp+0x144],0; je` and 0x1b629 `cmp [esp+0x120],0; je` skip the move when the
       flag is 0. Written `== 0` until 2026-11-22: the first right counted frame 2 down past 0, and
       img[-1] (0 at 0x73c04) crashed the port's PLAYER TWO screen. */
    if (ctl_left != 0 && slide_up == 0 && slide_dn == 0) {
        if (f144 != 0)
            move = 1;
        f120 = 1;
        f144 = 0;
        flip = 0;
        idle = 0;
        slide_dn = 0;
        slide_up = 8;                           /* 0x1b5ec: the 8-step slide of the top row */
        if (move != 0)
            goto input;
    }
    if (ctl_right != 0 && slide_up == 0 && slide_dn == 0) {
        if (f120 != 0)
            move = 2;
        f144 = 1;
        f120 = 0;
        flip = 0;
        idle = 0;
        slide_up = 0;
        slide_dn = 8;                           /* 0x1b676 */
        if (move != 0)
            goto input;
    }
    if (slide_up == 8 || slide_dn == 8) {       /* 0x1b6aa: tag the icons for the slide */
        for (i = 0; i < 8; i++) {
            if (ents[i].y == row0y) {
                if (slide_dn != 0) {
                    if (ents[i].x == col0x)
                        carstat[i] = 2;
                    else
                        carstat[i] = 0;
                } else {
                    if (ents[i].x == curgx)
                        carstat[i] = 2;
                    else
                        carstat[i] = 1;
                }
            }
            if (ents[i].y == curgy) {
                if (slide_dn != 0) {
                    if (ents[i].x == curgx)
                        carstat[i] = 3;
                    else
                        carstat[i] = 1;
                } else {
                    if (ents[i].x == col0x)
                        carstat[i] = 4 - 1;
                    else
                        carstat[i] = 0;
                }
            }
        }
    }
    if (slide_up != 0 || slide_dn != 0) {       /* 0x1b7ac: the slide itself, one step per frame */
        n8 = 8;
        for (i = 0; i < 8; i++) {
            switch (carstat[i]) {
            case 0:                             /* 0x1b7d7: sliding left out of the cursor column */
                ents[i].frame = 2;              /* 0x1b7de, unconditional at the arm head (cx = 2,
                                                   loaded once at 0x1b7b5; the arm's only entry is
                                                   table slot 0 of jt_1a360, nothing jumps to it) */
                if (ents[i].x == col0x) {
                    if (ents[i].y == curgy)
                        carstat[i] = 4 - 1;
                    else
                        carstat[i] = 2;
                } else
                    ents[i].x -= n8;
                break;
            case 1:                             /* 0x1b828: sliding right out of the cursor column */
                ents[i].frame = 6;
                if (ents[i].x == curgx)
                {
                    if (ents[i].y == curgy)
                        carstat[i] = 3;
                    else
                        carstat[i] = 2;
                } else
                    ents[i].x += n8;
                break;
            case 2:                             /* 0x1b86e: the row under the cursor moves down */
                if (ents[i].y == curgy) {
                    if (ents[i].x == curgx) {
                        carstat[i] = 0;
                        ents[i].frame = 2;
                    } else {
                        carstat[i] = 1;
                        ents[i].frame = 6;
                    }
                } else
                    ents[i].y += n8;
                break;
            case 3:                             /* 0x1b8c1: the top row moves up */
                if (ents[i].y == row0y) {
                    if (ents[i].x == curgx) {
                        carstat[i] = 0;
                        ents[i].frame = 2;
                    } else {
                        carstat[i] = 1;
                        ents[i].frame = 6;
                    }
                } else
                    ents[i].y -= n8;
                break;
            }
        }
        if (slide_up != 0)
            slide_up--;
        if (slide_dn != 0)
            slide_dn--;
    }
    goto input;

confirm:                                    /* 0x1b939: the choice is locked in */
    add158 = 1;
    for (i = 0; i < 8; i++) {               /* the f2 latch of 0x1b946 records the slide direction */
        if (ents[i].frame == 2)
            ents[i].f2 = 2;
        if (ents[i].frame == 6)
            ents[i].f2 = 6;
    }
    voice_play(car);                        /* the chosen car's voice (0x1b987) */
    stage = 1;
    c110 = 1;
    cd15c = -1;
    yrow13c = boxy + 4;

    /* --- phase 4 (0x1b9b5): the confirm animation, a four-stage machine in `stage` (0x1be13). */
animframe:
    frame_start = ticks;
    page_to = page_draw;
    page_copy();
    spr_x = boxx;
    spr_w = 0x26;
    spr_h = 0x1c;
    spr_y = boxy;
    sprptr = sp6a878[add158 + pbase];
    spr_draw();
    driver_text(car);
    {
        short ry = yrow13c;

        for (j = 1; j <= 2; j++) {
            wtext(col0x - 1, ry, menu_rows_v[j], 0);
            ry += 0xc;
        }
    }
    if (stage < 3)
        ents_show(cd15c, 8, 0, 0, 0);       /* 0x1ba73: the box follows the countdown */
    spr_x = curgx;
    spr_y = curgy;
    spr_w = 0x26;
    spr_h = 0x1c;
    sprptr = faces[ents[car].id].img[ents[car].frame];
    spr_draw();
    frame_wait();
    if (page_draw == 0)                             /* 0x1bb16 */
        page_draw = 0x3e80;
    else
        page_draw = 0;
    while (since(frame_start) < 10)             /* 0x1bb37 */
        ;
    for (i = 0; i <= 7; i++) {               /* 0x1bb48: the chosen icon cycles, the rest keep sliding */
        if (i == car) {
            ents[i].frame++;
            if (ents[i].frame > 7)
                ents[i].frame = 0;
        } else if (stage == 1) {
            if (ents[i].f2 == 2)
                ents[i].frame++;
            if (ents[i].f2 == 6)
                ents[i].frame--;
        }
    }
    switch (stage) {                    /* 0x1bbbb, the jump table at 0x1a370 */
    case 1:
        c110++;
        if (c110 > 2) {
            cd15c = 0;
            stage = 2;
            c110 = 0;
        }
        break;
    case 2:
        cd15c++;
        if (cd15c > 9) {
            c110 = 0;
            cd15c = -1;
            stage = 3;
        }
        break;
    case 3:
        c110++;
        if (c110 > 5)
            stage = 4;
        break;
    case 4:                                 /* 0x1bc55: the car is chosen - the menus behind it */
        escaped = 0;
        ents_init();
        if (twoplayer != 0 && v88b7e == 1) {
            strcpy(&menu_text[0], " PLAY FOR 5  HITS ");
            strcpy(&menu_text[0x3c], " PLAY FOR 10 HITS ");
            strcpy(&menu_text[0x78], " PLAY FOR 15 HITS ");
            escaped = 0;
            menu_kind = 0xd;
            strcpy(&menu_text[0xb4], " PLAY FOR 20 HITS ");
            menu_choice = 1;
            hits_target = menu(4, 0, 0, 0);
            hits_target = hits_target * 5;  /* 0x1bd00: lea eax,[eax+eax*4] */
            if (netgame != 0 && net_error != 0)
                return;
            if (esc_pressed != 0)
                escaped = 1;
        }
        if (escaped == 0)
            classes_menu();
        if (escaped == 0) {                      /* 0x1bd49: the two menus after it are inside this test */
            laps_menu();
            if (escaped == 0)
                engines_menu(2);
            if (escaped == 0) {
                ok = twoplayer;
                if (ok == 0)
                    ok = snetvoices;
                zones_menu(2, ok);
            }
        }
        if (escaped == 0) {
            ok = 1;
            if (twoplayer != 0 || netvoices != 0)
                ok = 0;
            if (splitscreen != 0 && v88b7e != 1)
                ok = 0;
            if (ok != 0) {
                v7d854 = main_pal;
                fn_1832c();
            } else if (twoplayer != 0 || netvoices != 0) {
                race_cup = 3;
                v88b88 = v88c96;
            }
        }
        stage = 5;
        break;
    }
    if (stage != 5)
        goto animframe;
    myplayer = car;                         /* 0x1be29 */
}

/* ---- the start-seat shuffle (0x1be3c-0x1beff), called from fn_1e2e4 at 0x1e5b9 and from
 * fn_1f858 at 0x1ffee and 0x202c9. v70720[0..7] (short) is filled with eight distinct seat
 * numbers: [0] = myplayer, [1] = v88c6a when a second player takes part, the rest from rand()
 * (single-player) or counting up with wrap (splitscreen). LIKELY: the calls and the stores. */
/* differs: near miss, 196 bytes (the game's size exactly), 10 instructions off (13 before fndiff
 * folded the masked-fixup rows, GOTCHAS iter 16/39), all but two of them one
 * same Watcom choice: it keeps a constant 0 in edi across the loop (`push edi`, `xor edi,edi`,
 * `cmp splitscreen,di`, `mov edi,ebx`, `mov edi,edx`) where the game materialises each zero
 * (`cmpw $0,splitscreen`, `xor ebx,ebx`, `xor edx,edx`). Every statement, jump and loop bound
 * otherwise agrees byte for byte; 13 C shapes (declaration orders, `register`, goto vs break vs
 * continue, do/while vs while; k1-k4 in analysis/shapes/SHAPES.C) all give the same 13. Same
 * family as QUESTIONS.md 2 and 3, and as iter 23's netkeys_out (ours homes a long-lived value in a
 * pushed register where the game rematerialises the constant: here 0 in EDI with `push/pop edi`, the
 * game `cmp word [splitscreen],0`, `xor ebx,ebx`, `xor edx,edx` and no EDI in its prologue).
 * The 10 rows today (fndiff, iter 63) are that class - `push edi` 0x1be3f, `xor edi,edi` 0x1bead,
 * `cmp di,[splitscreen]` 0x1beaf, `mov ebx,edi` 0x1bed1, `mov edx,edi` 0x1bed3, `pop edi` 0x1befb -
 * the one EAX/EDX choice at 0x1be6a (`mov ax,[myplayer]` + our store 0x1be70 vs the game's `mov dx`
 * and its store at 0x1be75) and the game's `nop` 0x1beff. The masked-fixup rows (`[eax*2 - @]` vs
 * `[eax*2 + @]`, GOTCHAS iter 16) were 3 of the 13 before fndiff folded them (iter 39).
 * Behaviour pass (iter 63), 1 item: the one-sided jump-target block is SAME-shape - the game runs the
 * two retry loops on ONE head, 0x1beae, so all three of its retry jumps re-read `splitscreen` first
 * (the rand range retries 0x1bec2 `jl 0x1beae` / 0x1bec8 `jg 0x1beae`, and the duplicate found in the
 * v70720 scan 0x1bee0 `je 0x1beae`, which skips the store 0x1beed and the post-increment 0x1beec, so
 * the same seat cd is drawn again); our build jumps back to the rand call 0x1beb8 or to the bottom
 * test 0x1bef5 `cmp cx,7; jle 0x1beaf` and also leaves cx alone, so every retry is the same. The only
 * extra effect in the game is re-reading splitscreen 0x1beae, dead: nothing between the test and the
 * call writes it and 0x43088 is the clib rand. refs 13/13 same, no one-sided const.
 * MATCH 2026-11-27 (10 -> 0, .work/vbatch/fn_1be3c2-3.py): that "same-shape" verdict was the source.
 * The three retries are `goto retry` to a label at the top of the while body (the splitscreen test
 * 0x1beae) - no do-while around rand, no `goto again` past the store (4 rows: the EDI zero register
 * and the second loop head go with it). `continue` would land on the bottom test (9 rows, 200 bytes).
 * Last 2 rows: `seat = 1;` written before `v70720[0] = myplayer;` (the game's `mov eax,1` 0x1be70
 * between the load into DX and the store). */
void fn_1be3c(void)
{
    short i, seat, cd, cand;
    int m;

    m = racetime;
    if (m < 8)
        m = 8;
    srand(m);                           /* 0x1be4e (clib srand at 0x430ac) */
    for (i = 0; i <= 7; i++)
        v70720[i] = -1;                 /* 0x1be59 */
    seat = 1;                           /* 0x1be70 */
    v70720[0] = myplayer;               /* 0x1be75 */
    if (twoplayer != 0 || splitscreen != 0) {
        v70720[1] = v88c6a;             /* 0x1be96 */
        seat = 2;
    }
    cd = seat;                          /* 0x1bea6 (the pre-test 0x1bea8 is on seat, eax) */
    cand = -1;                          /* 0x1bea1 */
    while (cd <= 7) {
    retry:
        if (splitscreen == 0) {
            cand = rand();
            if (cand < 0 || cand > 7)
                goto retry;
        }
        cand++;
        if (cand > 7)
            cand = 0;
        for (i = 0; i <= 7; i++)
            if (cand == v70720[i])
                goto retry;
        v70720[cd++] = cand;
    }
}

extern short v7ec6c, v7ec70;            /* 0x7ec6c / 0x7ec70: read as words here; elsewhere they
 * are dwords multiplied by 0x98 (0x2b912, 0x2b950, 0x328a3) */

/* ---- per-player setup (0x1bf00-0x1bf7d), called from fn_16f90 at 0x17098. The stores are
 * CONFIRMED (players[i].f64 = 1 and players[i].face = v7ec6c for the first v7eca4 + 1 rows, max
 * 0x15, and v7ec70 for the rest, i = 1..nplayers); what the two values mean is SPECULATIVE. */
/* MATCH (2026-12-23): a block cut after `n = nplayers` puts that load first (0x1bf04), and one more use of cnt and of
 * val (a self-copy, no code) gives n SI and both of them CX. Found by a search over 8 places, 78 tries. */
void fn_1bf00(void)
{
    short n, cnt, i, val;

    n = nplayers;                       /* 0x1bf04 (the game's first load) */
    if (n)
        ;                               /* no code; cuts the block, see the note */
    cnt = v7eca4 + 1;                   /* 0x1bf0b */
    if (cnt > 0x15)
        cnt = 0x15;
    i = 1;                              /* 0x1bf1e */
    for (;;) {
        if (cnt > 0) {                  /* 0x1bf23 */
            {                           /* no code: one more use of cnt */
                short q = cnt;

                cnt = q;
            }
            cnt--;                      /* 0x1bf35 */
            val = v7ec6c;               /* 0x1bf2e */
            {                           /* and of val */
                short q = val;

                val = q;
            }
            players[i].f64 = 1;         /* 0x1bf36 */
            players[i].face = val;      /* 0x1bf40 */
            i++;
            if (i > n)                  /* 0x1bf47 */
                break;
            continue;                   /* 0x1bf4c */
        }
        val = v7ec70;                   /* 0x1bf54 */
        players[i].f64 = 1;             /* 0x1bf5b */
        players[i].face = val;          /* 0x1bf65 */
        i++;
        if (i <= n)                     /* 0x1bf6c */
            continue;
        break;
    }
    nplayers = n;                       /* 0x1bf71 */
}

/* ---- 0x1bf80, 20 bytes: the palette now on screen into pal7d850, then fade it out (callers 0x1ffa9,
 * 0x200a9 in main_menu). No `jmp` at the end: the tail call is a jump to fade_out, whose entry block
 * the compiler emits right here (fade_out is defined after pic_show, see there), so the jump goes to
 * the next instruction and is dropped. */
void fade_out(char *p);

void fade_out_screen(void)
{
    palptr = pal7d850;
    getpalette();
    fade_out(pal7d850);
}


/* ---- Watcom's _dos_getdate 0x43164: INT 21h/2Ah (DOS Get Date; 0x43169 `mov ah,0x2a`) into a
 * 5-byte struct dosdate_t (stores at 0x4316d-0x43179: word [p+2] = cx, [p+1] = dh, [p] = dl,
 * [p+4] = al). Its sibling 0x4317f is _dos_gettime (AH=2Ch). */

struct dosdate {
    unsigned char day;                  /* +0 dl: 1..31 */
    unsigned char month;                /* +1 dh: 1..12 */
    unsigned short year;                /* +2 cx: 1980..; the game reads it as a word (movzx,
                                       * WORD PTR [esp+0x42], 0x1ca75) */
    unsigned char dayofweek;            /* +4 al: 0 = Sunday */
};

extern void dos_getdate(struct dosdate *t);     /* 0x43164 */

/* ---- 0x1c994: today's date as the record stamp "DD MON YYYY" (the defaults read "01 SEP 1994").
 * The month table (mth) is the game's 48-byte const at 0x10154 ("JAN\0FEB\0..."), indexed by the
 * month minus one; every address step below is CONFIRMED from the listing.
 * The loop tail (0x1ca83-0x1cac1) is entered twice, first with the itoa buffer in esi. */
/* The loop's destination pointer is a second local (EDX/EDI) that the game re-arms from `s` (EBP)
 * after the strcat and on the back edge; with one local both loads fold into the loop head. */
void fn_1c994(char *s)                  /* arg1 = eax */
{
    char mth[12][4] = { "JAN", "FEB", "MAR", "APR", "MAY", "JUN",
                        "JUL", "AUG", "SEP", "OCT", "NOV", "DEC" };
    char num[16];
    struct dosdate t;
    char *src;
    char c;
    char *p;

    dos_getdate(&t);                    /* 0x1c9b8 (arg eax = esp+0x40) */
    itoa(t.day, s, 10);                 /* 0x1c9bd movzx eax,BYTE [esp+0x40]; call 0x425f9 */
    if (s[1] == 0) {                    /* 0x1c9c7: a one-digit value gets a leading '0' */
        s[2] = 0;
        c = s[0];
        s[0] = '0';
        s[1] = c;
    }
    strcat(s, " ");                     /* 0x1c9db (inlined strcat, repnz scas + copy) */
    strcat(s, mth[t.month - 1]);        /* 0x1ca08: eax = month*4 - 4, esi = esp + eax */
    strcat(s, " ");                     /* 0x1ca45 */
    itoa(t.year, num, 10);              /* 0x1ca75 movzx eax,WORD [esp+0x42]; edx = esp+0x30 */
    src = num;
    p = s;
    while (1) {
        strcat(p, src);                 /* 0x1ca83 (edi re-armed from ebp = s at 0x1caa9, 0x1cabf) */
        if (strlen(s) >= 10)            /* 0x1caa9-0x1cab8: cmp ecx,0xa; jae exit */
            return;
        src = " ";                      /* 0x1caba */
        p = s;
    }
}

extern char tbl77758[];                 /* 0x77758: two rows of 0x450 bytes = 24 records of 0x2e
                                       * (the second row 0x77ba8 is +0x450) */
extern char *v7d8a8;                    /* 0x7d8a8: record pointer, set here and at 0x1d8a8 */

/* ---- 0x1cad0: points v7d8a8 at record `rec` of table group `which` (1, 2, 3) for the current
 * row race_cup + cup_offset; group 2 starts +0x170 = 8 records in, group 3 at +0x2e0 = 16. */
void fn_1cad0(int which, int rec)       /* arg1 = eax, arg2 = edx */
{
    char *p;

    rec *= 0x2e;                        /* 0x1cad0 */
    switch (which) {                    /* 0x1cad3-0x1cadd: the compare chain 2 / <2 / 3 */
    case 1:
        p = tbl77758 + (race_cup + cup_offset) * 0x450;              /* 0x1cae5-0x1caf8 */
        break;
    case 2:
        p = tbl77758 + (race_cup + cup_offset) * 0x450 + 0x170;      /* 0x1caff-0x1cb17 */
        break;
    case 3:
        p = tbl77758 + (race_cup + cup_offset) * 0x450 + 0x2e0;      /* 0x1cb1e-0x1cb36 */
        break;
    default:
        return;                         /* 0x1cadf */
    }
    v7d8a8 = p + rec;                   /* 0x1cb3b-0x1cb40 */
}

/* ---- the F1 / controls help screen (0x1c0f4-0x1c88b, 0x798 bytes), called from cars_menu at
 * 0x1b2df and 0x1b415. Frame: sub esp,0x3d4 = twelve 80-byte slots (esp+0x000..0x3bf) plus five
 * dwords (esp+0x3c0..0x3d3); rows[0] and rows[9] are never touched, rows[10] is the two-line
 * centred buffer and rows[11] the itoa target. `0x1c66c`, reached only by the jbe at 0x1c660, is a
 * jump target inside it (findings/scores.md).
 *
 * The six control names come from 84-byte records at 0x77432, six 14-byte strings per player
 * (+0, +0xe, +0x1c, +0x2a, +0x38, +0x46), which is empty in the image and filled at runtime
 * (ctl_setup 0x14b00). `vals[3]` (esp+0x3cc) is the player index, 0 in a net game (0x1c102);
 * `vals[0]`/`vals[1]` hold 0, 1 or 2 picked from v7ee4a, cfg77128w and cfg7712a/cfg7712c
 * (0x1c183-0x1c1ea), and `vals[vals[3]]` picks which of the two applies to this side (0x1c57a,
 * 0x1c64f). findings/menus.md has the levels and the screen's layout.
 *
 * differs: 8 instructions, size now the game's 1944. iter 38: both control-name chains are
 * `switch`es with `case 0: case 1:` (the game's unsigned `cmp eax,1; jbe` + `cmp eax,2; je` +
 * `jmp`), and the two-player one sits in the else of `if (netgame == 0)` with the name pair
 * written twice: the compiler cross-jumps the copy, which is the game's shared block before the
 * netgame test with the `jbe` back into it (0x1c542, 0x1c58b): 67 -> 18 -> 14. iter 46 (14 -> 8):
 * the third centred line is `t = (int)strlen(rows[10]) * 8; x = (0x140 - t) / 2;` - the temp puts
 * `lea edx,[ecx*8]` before `mov eax,0x140` AND sinks `xor ecx,ecx` before the spr_y load like the
 * game (0x1c35c, 0x1c37a; the same expression inline at the other three sites already matches);
 * MATCH (2026-12-23), from 8 rows: the print loop's row is `q + 80 + (i - 1) * 80` with q set in the body, which gives
 * `mov edi,esp; add edi,0x50` after the loop's entry test (0x1c715); and the wait loop has a self-copy of t (a
 * stand-in: t gets EAX and the difference EDX, 0x1c826, the same as intro's 0x35162). */
extern char ctl_names77432[];           /* 0x77432, inside cfg77128 (0x77128 + 0x30a) */
extern short cfg77128w, cfg7712a;       /* 0x77128, 0x7712a: shorts inside cfg77128 */
int wait_input(short mode);                     /* 0x27920: called with 0 wherever f278c4 is */

void fn_1c0f4(char *buf)                /* arg1 = eax (0x1c100: mov ebp,eax) */
{
    int vals[5];
    char rows[12][80];
    char *p, *q;
    short x;
    int i, n, t;

    if (netgame != 0)                                   /* 0x1c102 */
        vals[3] = 0;                                      /* 0x1c10c */
    else
        vals[3] = v88b7e;                                 /* 0x1c119-0x1c126 */
    spr_x = 0;                                          /* 0x1c127 */
    spr_y = 0;
    spr_w = 0x140;
    spr_h = 0xc8;
    ink = 0x2c;                                      /* 0x1c14b */
    vals[4] = page_draw;                                    /* 0x1c152-0x1c166 */
    border = 0x26;
    vals[2] = page_shown;                                    /* 0x1c167 */
    page_draw = 0xbb80;
    box_draw();                                           /* 0x1c17e */
    if (v7ee4a != 0) {                                  /* 0x1c183 */
        if (cfg77128w != 0)
            vals[0] = 2;                                /* 0x1c197 */
        else
            vals[0] = 1;                                /* 0x1c1a4 */
    } else
        vals[0] = 0;                                    /* 0x1c1b1 */
    if (cfg7712c != 0)
        vals[1] = 0;                                    /* 0x1c1c6 */
    else if (cfg7712a != 0)
        vals[1] = 2;                                    /* 0x1c1dd */
    else
        vals[1] = 1;                                    /* 0x1c1ea */
    strcpy(rows[10], "PLAYER ");                        /* 0x1c1f5-0x1c215 */
    itoa(v88b7e + 1, rows[11], 10);                     /* 0x1c225 */
    strcat(rows[10], rows[11]);                         /* 0x1c22a-0x1c24f */
    strcat(rows[10], " CONTROLS");                      /* 0x1c250-0x1c281 */
    x = (0x140 - (int)strlen(rows[10]) * 8) / 2;        /* 0x1c282-0x1c2a8 */
    spr_y = 8;                                          /* 0x1c2b6 */
    spr_x = x;                                          /* 0x1c2c6 */
    print_at(x, 8, rows[10], 0);                        /* 0x1c2d4 */
    strcpy(rows[10], "USE LEFT AND RIGHT CONTROLS TO CHOOSE");  /* 0x1c2d9 */
    x = (0x140 - (int)strlen(rows[10]) * 8) / 2;        /* 0x1c2e2-0x1c308 */
    spr_y = 0x14;                                       /* 0x1c316 */
    spr_x = x;
    print_at(x, 0x14, rows[10], 0);                     /* 0x1c334 */
    strcpy(rows[10], "THEN PRESS FIRE TO SELECT THE CAR");      /* 0x1c339 */
    spr_y = 0x1e;                                       /* 0x1c349 */
    t = (int)strlen(rows[10]) * 8;                      /* 0x1c35c: the game computes len*8 first */
    x = (0x140 - t) / 2;                                /* 0x1c352-0x1c371 */
    spr_x = x;
    print_at(x, spr_y, rows[10], 0);                    /* 0x1c38a */
    spr_x = 0x10;                                       /* 0x1c38f */
    spr_y = 0x3c;                                       /* 0x1c3a6 */
    print_at(0x10, 0x3c, buf, 0);                       /* 0x1c3af */
    p = ctl_names77432 + vals[3] * 0x54;                /* 0x1c3b4, base added at 0x1c43d */
    strcpy(rows[1], "STEER LEFT      - ");              /* 0x1c3bc */
    strcpy(rows[2], "STEER RIGHT     - ");              /* 0x1c3d4 */
    strcpy(rows[3], "ACCELERATE      - ");              /* 0x1c3ea */
    strcpy(rows[4], "FIRE WEAPONS    - ");              /* 0x1c400 */
    strcpy(rows[5], "BRAKES          - ");              /* 0x1c416 */
    strcpy(rows[6], "HAND BRAKE TURN - ");              /* 0x1c42c */
    spr_y += 0x10;                                      /* 0x1c449 */
    strcat(rows[1], p);                                 /* 0x1c451 */
    strcat(rows[2], p + 0x0e);                          /* 0x1c481 */
    strcat(rows[3], p + 0x1c);                          /* 0x1c4b1 */
    strcat(rows[4], p + 0x2a);                          /* 0x1c4e6 */
    n = 6;                                              /* 0x1c4e1 */
    if (twoplayer || splitscreen) {                     /* 0x1c50c-0x1c523 */
        p = ctl_names77432 + vals[3] * 0x54 + 0x46;     /* 0x1c532: the game recomputes the
                                                           record (0x1c524-0x1c52c) into ESI and
                                                           puts this +0x46 name in EDX, then makes
                                                           ESI the +0x38 name (q) */
        q = ctl_names77432 + vals[3] * 0x54 + 0x38;
        if (netgame == 0) {
            strcat(rows[5], q);                         /* 0x1c549 */
            strcat(rows[6], p);                         /* 0x1c5d0 */
        } else switch (vals[vals[3]]) {
        case 0:
        case 1:
            strcat(rows[5], q);
            strcat(rows[6], p);
            break;
        case 2:
            strcat(rows[5], "BUTTON3");                 /* 0x1c59e */
            strcat(rows[6], "BUTTON4");                 /* 0x1c5d0 */
            break;
        }
        strcpy(rows[7], "");                            /* 0x1c5f6-0x1c606 */
        n = 8;                                          /* 0x1c5fb */
        if (vals[3] == 0 || netgame != 0)               /* 0x1c607-0x1c619 */
            strcpy(rows[8], "F1 - F6 ARE YOUR GIGGLE KEYS!");   /* 0x1c61b */
        else                                            /* player 2 of a local game */
            strcpy(rows[8], "1  - 6  ARE YOUR GIGGLE KEYS!");   /* 0x1c635 */
    } else {
        switch (vals[vals[3]]) {                        /* 0x1c64f-0x1c667 */
        case 0:
        case 1:
            strcat(rows[5], p + 0x38);                  /* 0x1c676 */
            strcat(rows[6], p + 0x46);                  /* 0x1c6e6 */
            break;
        case 2:
            strcat(rows[5], "BUTTON3");                 /* 0x1c6b4 */
            strcat(rows[6], "BUTTON4");                 /* 0x1c6e6 */
            break;
        }
    }
    for (i = 1; i <= n; i++) {                          /* 0x1c70c-0x1c746 */
        q = rows[0];
        spr_x = 0x10;
        print_at(0x10, spr_y, q + 80 + (i - 1) * 80, 0);
        spr_y += 0xa;
    }
    strcpy(rows[10], "PRESS FIRE TO LEAVE HELP");       /* 0x1c748 */
    spr_y = 0xba;                                       /* 0x1c763 */
    x = (0x140 - (int)strlen(rows[10]) * 8) / 2;        /* 0x1c76c-0x1c78b */
    spr_x = x;
    print_at(x, spr_y, rows[10], 0);                    /* 0x1c7a4 */
    page_show();                                      /* 0x1c7a9 */
    if (key88ccd) {                                     /* 0x1c7ae */
        screenshot();                                   /* 0x1c7b7 */
        if (key88ccd)
            do
                ;
            while (key88ccd);
    }
    while (last_scan == 0x3b)                            /* 0x1c7ce: wait for F1 to come up */
        ;
    wait_release(0);                                          /* 0x1c7d9 */
    if (netgame == 0) {
        wait_input(0);                                      /* 0x1c7ea */
    } else {
        keys_out = 0;                                     /* 0x1c7f1 */
        chat_out = 0;
        wait_input(0);                                      /* 0x1c801 */
        net_error = net_key(keys_out, chat_out, 0);          /* 0x1c816-0x1c81f */
        t = ticks;                                      /* 0x1c821 */
        while (ticks - t < 60) {
            int c = t;                                  /* a self-copy: t gets EAX, the difference EDX (0x1c826) */

            t = c;
        }
    }
    page_draw = vals[2];                                    /* 0x1c833-0x1c83c */
    page_show();                                      /* 0x1c840 */
    if (key88ccd) {                                     /* 0x1c845 */
        screenshot();                                   /* 0x1c84e */
        if (key88ccd)
            do
                ;
            while (key88ccd);
    }
    page_shown = vals[2];                                    /* 0x1c865-0x1c87c */
    page_draw = vals[4];
}

/* ---- 0x1c88c: the same palette-page flip and tick wait as modem(), around msgbox. Nothing in
 * the image refers to it: no E8/E9 rel32 target in the code object and no absolute dword for it
 * in either object (scan, see findings/menus.md), so it is dead code the linker kept. Rebuild
 * byte-identical, fixups included. */
void fn_1c88c(char *s, int flag)        /* arg1 = eax, arg2 = edx */
{
    if (flag) {                                         /* 0x1c892 */
        save_a = page_draw;                                 /* 0x1c896 */
        save_b = page_from;
        save_c = page_to;
        page_to = 0xbb80;
        page_draw = page_shown;                                  /* 0x1c8c9 */
        page_from = page_shown;
        page_copy();                                   /* 0x1c8d5 */
    }
    msgbox(s, 0);                                       /* 0x1c8de */
    if (flag) {                                         /* 0x1c8e3 */
        ticks = 0;
        ticks2 = 0;
        while (ticks <= 300)
            ;
        page_from = 0xbb80;                                 /* 0x1c917-0x1c92e */
        page_draw = page_shown;
        page_to = page_shown;
        page_copy();                                   /* 0x1c935 */
        page_from = save_b;
        page_to = save_c;
        page_draw = save_a;
    }
}

/* ---- 0x1c968: saves the palette over pal7d850 and calls fade_out, setting 0x88bda. Also
 * unreferenced in the image (same scan as fn_1c88c). Rebuild byte-identical. */
extern short v88bda;

void fn_1c968(void)
{
    page_draw = 0;                                          /* 0x1c96d */
    palptr = (unsigned char *)pal7d850;                 /* 0x1c968, 0x1c976 */
    getpalette();                                       /* 0x1c97b */
    fade_out(pal7d850);                                   /* 0x1c985 */
    v88bda = 1;                                         /* 0x1c98a */
}

/* ---- 0x1cb44 (enter_name): the name-entry screen. arg1 = the name buffer (EBP), arg2 = the
 * heading printed centred at y 0xa (its slot 0x54), arg3 = the last index a character may go at
 * (its slot 0x50; 0xb at the score-table caller 0x1ce78, which passes the pooled empty string 0x600ac
 * as the heading and a 0x28-byte local buffer as the name). The caret sprite gn7eb2c (0xd x 0xf)
 * starts at x 0xaa + 8i, y 0x5b, and moves one step per accepted key: A-Z, space, 0-9, plus
 * backspace. Enter (0xd) and Esc (0x1b) leave through kbd_on. DOS 2509h puts the keyboard vector
 * back (0x1cc2f-0x1cc5b) before kbd_off. Called from 0x1ce78, 0x2b6d7 and 0x2e769.
 *
 * MATCH (2026-12-23). All the rows but five were stack slots, called out of reach since iter 106: true for declaration orders
 * and weights of the C as it stood. `(n + 1) * 8` in place of `(n + 1) << 3` changes the compiler's list of temporaries
 * enough, and tools/wcc95/slotsearch.py then found the order below. y reaches print_at through an int; the three
 * self-copies are weight stand-ins without code. The order is one of several that match. */
void enter_name(char *name, char *heading, int n)   /* arg1 = eax, arg2 = edx, arg3 = ebx */
{
    char prompt[0x28];
    union REGS r;
    struct SREGS s;
    short nx, y, cx, lim, xc, cy, x, i;
    char ch;

    page_to = 0x7d00;                                 /* 0x1cb55 */
    page_from = page_draw;
    page_copy();                                   /* 0x1cb6c */
    xc = center_x(strlen(heading) * 11);            /* 0x1cb74-0x1cb8c (both inlined) */
    wtext(xc, 0xa, heading, 0);                     /* 0x1cba5 */
    x = 0xa;
    strcpy(prompt, "PLEASE ENTER NAME..");          /* 0x1cbbf, the literal 0x60d8c */
    {
        int v = 0x60;                               /* 0x1cbaf */
        y = v;
    }
    {
        int py = y;                                 /* print_at takes an int y: the movsx at 0x1cbc1 */
        { int c_ = py; py = c_; }
        print_at(x, py, prompt, 0);                 /* 0x1cbce */
    }
    page_show();                                       /* 0x1cbd3 */
    if (key88ccd) {                                 /* 0x1cbd8 */
        screenshot();                               /* 0x1cbe1 */
        if (key88ccd)
            while (key88ccd)
                ;
    }
    if (page_draw == 0)                                 /* 0x1cbf8 */
        page_draw = 0x3e80;
    else
        page_draw = 0;
    fade_in((unsigned char *)main_pal);                                 /* 0x1cc1f */
    wait_release(0);                                      /* 0x1cc2a */
    r.x.edx = oldkbd_off;                           /* 0x1cc38 */
    r.x.eax = 0x2509;                               /* 0x1cc42 */
    s.ds = oldkbd_seg;                              /* 0x1cc4a */
    s.es = 0;                                       /* 0x1cc54 */
    int386x(0x21, &r, &r, &s);                      /* 0x1cc5b */
    kbd_off();                                      /* 0x1cc60 */
    page_from = 0x7d00;                                 /* 0x1cc65 */
    if (n > 0xb)
        strcpy(name, "                ");           /* 0x1cc81, the literal 0x60da0 */
    else
        strcpy(name, "            ");               /* 0x1cc8d, the literal 0x60db4 */
    cx = x + 0xa0;                                  /* 0x1cc91-0x1cc9a */
    lim = cx + (n + 1) * 8;                         /* 0x1cca2-0x1ccaa, 0x1ccc2 */
    cy = y - 5;                                     /* 0x1ccac-0x1ccba */
    nx = cx;                                        /* 0x1ccbe-0x1ccc6 */
    i = 0;                                          /* EDI (0x1ccb8) */
    for (;;) {
        page_to = page_draw;                              /* 0x1ccd5 */
        page_copy();                               /* 0x1ccdf */
        sprptr = gn7eb2c;                           /* 0x1cce4 */
        spr_w = 0xf;
        spr_x = cx;
        spr_h = 0xd;
        spr_y = cy;
        spr_draw();                               /* 0x1cd16 */
        wtext(xc, 0xa, heading, 0);                 /* 0x1cd20 */
        { short c_ = x; x = c_; }
        { short c_ = x; x = c_; }
        print_at(x, y, prompt, 0);                  /* 0x1cd30 */
        print_at(nx, y, name, 0);                   /* 0x1cd40 */
        page_show();                                   /* 0x1cd45 */
        if (key88ccd) {                             /* 0x1cd4a */
            screenshot();                           /* 0x1cd53 */
            if (key88ccd)
                while (key88ccd)
                    ;
        }
        if (page_draw == 0)                             /* 0x1cd6a */
            page_draw = 0x3e80;
        else
            page_draw = 0;
        ch = getch();                               /* 0x1cd88 */
        if (ch == 0xd || ch == 0x1b)                /* 0x1cd8f-0x1cd99 */
            break;
        if (ch >= 'a')
            ch -= 0x20;                             /* 0x1cda3 */
        if (ch == 8 && i > 0) {                     /* 0x1cda6-0x1cdae */
            i--;
            cx -= 8;                                /* 0x1cdb4 */
            name[i] = ' ';                          /* 0x1cdb9 */
        }
        if ((ch >= 'A' && ch <= 'Z') || ch == ' ' || (ch >= '0' && ch <= '9')) {
            if (i <= n)                             /* 0x1cde1 */
                name[i++] = ch;                     /* 0x1cde7-0x1cde8 */
            if (cx < lim)                           /* 0x1cdef */
                cx += 8;                            /* 0x1cdfa */
        }
    }
    kbd_on();                                       /* 0x1ce04 */
}

