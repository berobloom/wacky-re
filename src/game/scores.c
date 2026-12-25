/* ---- 0x1ce14: the record book. Loads the LEAD.PCX leader board behind the name entry, asks for a
 * name, and if the run's score (v7ed5c) beats an entry of this mode's group it shifts the records
 * down and writes the new one; then fn_1d704 draws the table. Called once, at 0x2d227 in the
 * end-of-race screen 0x2bff0.
 *
 * The record fields, from the insert at 0x1d03b-0x1d0b6: +0 = the row index race_cup + cup_offset,
 * +2 = myplayer, +4 = the score, +6 = the fn_1c994 stamp string and +0x1a = the enter_name name -
 * the opposite way round from the guess in findings/scores.md, which read the two 20-byte strings
 * by their order in the record. Higher scores are better: the table is scanned best-first and the
 * insert slot is the first j with v7ed5c >= sc[j] (0x1cf77); when the run beats none of the four
 * entries 0x1cf51-0x1cf57 lowers sc[3] to score-1, which puts the run in the last slot. */
extern int v7ed5c;                    /* 0x7ed5c: the score of the run just finished */
void scores_write(int n);                /* 0x3542c: builds a "WACKY" file name (strcat of 0x7c158,
                                     * itoa(n) and "WACKY"); called with engine at 0x1d0d0 */
void fn_1d704();                      /* 0x1d704: (short which = eax, int row = edx); no parameter list,
                                     * like the game's callers (see the differs: note at 0x1d704) */

struct score {                        /* 0x2e = 46 bytes, 24 per row of 0x450 */
    short row;                        /* +0 */
    short player;                     /* +2 */
    short score;                      /* +4 */
    char stamp[20];                   /* +6 */
    char name[20];                    /* +0x1a */
};

/* MATCH (2026-12-23), from 36 rows (chained searches). What the source says: k is an int and its loop ends at
 * `k >= j + 1` (the inc at 0x1d023), name before stamp, and each sc[] loop takes the record's row and column offsets
 * apart (row * 0x450 in EDX, i * 0x2e in ECX, 0x1ceb3-0x1cebf). Stand-ins for the allocator: the self-copies
 * `{ T c = v; v = c; }`, the short temps for row and player, and the two `if (dst) ;` block cuts. */

void scores_screen(void)
{
    long sc[10];                      /* esp+0x00-0x27: only sc[0..3] are read or written
                                     * (0x1cebc-0x1cf57), but the game's frame puts the next array at
                                     * esp+0x28, so its array is 40 bytes wide */
    char name[0x14];                  /* esp+0x28 (0x1ce68) */
    char stamp[0x14];                 /* esp+0x3c (0x1cf5b) */
    short which;                      /* esp+0x54 (0x1ce83) */
    short j, i;                       /* j: esp+0x50 (0x1cf5f); i: BX (0x1ceb9) */
    int k;                            /* ECX (0x1cf8c) */
    int better;                       /* 0x1cf2f/0x1cf44/0x1cf4d: the game's temp is ECX, not CX */
    struct score *dst;                /* the source and the new entry are v7d8a8 itself: the game
                                     * re-reads it for each strcpy (0x1cff3, 0x1d08c; nmrefs) */

    pcx_load("LEAD.PCX", 2);     /* 0x1ce1c-0x1ce26, the string 0x60dc4 */
    { char *v = pal7d850; palptr = v; }           /* 0x1ce2b-0x1ce30 */
    getpalette();                     /* 0x1ce35 */
    fade_out(pal7d850);                 /* 0x1ce3a-0x1ce44 */
    pcx_skip = 0;                       /* 0x1ce49 */
    {
        short fs;
        pcx_src = screen2;              /* 0x1ce52-0x1ce5e */
        fs = page_draw;                   /* 0x1ce57 mov dx */
        pcx_blit();
        page_draw = fs;                   /* 0x1ce6c */
    }
    enter_name(name, "", 0xb);        /* 0x1ce68-0x1ce78: the empty heading is 0x600ac */
    which = race_class;                   /* 0x1ce7d-0x1ce83 */
    switch (which) {                  /* 0x1ce87-0x1ce9e: the compare chain 2 / <2 / 3; the other
                                     * cases jump straight to 0x1cf2f with sc[] untouched */
    case 1:
        for (i = 0; i <= 3; i++) {      /* 0x1cea6-0x1ced1, the displacement 0x7775c */
            int n, row, col;

            row = (race_cup + cup_offset) * 0x450;
            n = i;
            col = n * 0x2e;
            sc[n] = *(short *)(row + (tbl77758 + col) + 4);
        }
        break;
    case 2:
        for (i = 0; i <= 3; i++) {      /* 0x1ced5-0x1cf00, the displacement 0x778cc */
            int n, row, col;

            row = (race_cup + cup_offset) * 0x450;
            n = i;
            col = n * 0x2e;
            sc[n] = *(short *)(row + (tbl77758 + col) + 0x170 + 4);
        }
        break;
    case 3:
        for (i = 0; i <= 3; i++) {      /* 0x1cf04-0x1cf2d, the displacement 0x77a3c */
            int n, row, col;

            row = (cup_offset + race_cup) * 0x450;
            n = i;
            col = n * 0x2e;
            sc[n] = *(short *)(row + (tbl77758 + col) + 0x2e0 + 4);
        }
        break;
    }
    better = 1;                       /* 0x1cf2f */
    for (i = 0; i <= 3; i++)          /* 0x1cf3c-0x1cf4b */
        if (v7ed5c >= sc[i])
            better = 0;
    if (better != 0)
        sc[3] = v7ed5c - 1;           /* 0x1cf51-0x1cf57: guarantees the loop below takes a slot */
    fn_1c994(stamp);                  /* 0x1cf5b-0x1cf67 */
    for (j = 0; j <= 3; j++) {        /* 0x1cf72, the inc test at 0x1d0b9-0x1d0c3 */
        if (v7ed5c >= sc[j]) {        /* 0x1cf77-0x1cf7a */
            if (j != 3)               /* 0x1cf80-0x1cf86 */
                for (k = 3; k >= j + 1; k--) {   /* 0x1cf8c-0x1cf91: k in ECX */
                    { short c = which; which = c; }
                    fn_1cad0(which, k);       /* 0x1cf9b-0x1cf9f */
                    dst = (struct score *)v7d8a8;             /* 0x1cfa9 */
                    fn_1cad0(which, k - 1);   /* 0x1cfa4-0x1cfaf */
                    { short c = which; which = c; }
                    { short c = which; which = c; }
                    if (dst)
                        ;
                    dst->score = ((struct score *)v7d8a8)->score;  /* 0x1cfb9-0x1cfbd */
                    { short v = ((struct score *)v7d8a8)->row; dst->row = v; } /* 0x1cfc1-0x1cfc4 */
                    { short v = ((struct score *)v7d8a8)->player; dst->player = v; } /* 0x1cfca-0x1cfd1 */
                    strcpy(dst->name, ((struct score *)v7d8a8)->name);             /* 0x1cfd5-0x1cff2, +0x1a first */
                    if (dst)
                        ;
                    strcpy(dst->stamp, ((struct score *)v7d8a8)->stamp);           /* 0x1cff3-0x1d01d, +6 second */
                }
            fn_1cad0(which, j);       /* 0x1d02c-0x1d036 */
            { short c = j; j = c; }
            ((struct score *)v7d8a8)->score = v7ed5c;        /* 0x1d040-0x1d047 */
            ((struct score *)v7d8a8)->row = race_cup + cup_offset; /* 0x1d04b-0x1d05d */
            ((struct score *)v7d8a8)->player = myplayer;     /* 0x1d060-0x1d06a */
            strcpy(((struct score *)v7d8a8)->stamp, stamp);  /* 0x1d06e-0x1d08b */
            strcpy(((struct score *)v7d8a8)->name, name);    /* 0x1d08c-0x1d0b6 */
            break;                    /* 0x1d0b7 */
        }
    }
    scores_write(engine);                 /* 0x1d0c9-0x1d0d0 */
    if (cursong != menusong)          /* 0x1d0d5-0x1d0e0 */
        music_start(menusong, 1);     /* 0x1d0e2-0x1d114, inlined by -oe like the game's */
    fn_1d704(race_class, race_cup + cup_offset);                        /* 0x1d119-0x1d12d */
}

/* 0x1d13c, 516 bytes. Called from fn_1f858 at 0x2108f with the "class drivers" menu choice
 * (menu_choice 1 AMATEUR / 2 PRO / 3 CHAMP, 0x21074-0x2108f; choice 4 goes to 0x1d340).
 * Each row shows that class's record table: fn_1d704(class, cup_offset + choice), so cup_offset (0 regular,
 * 3 bonus pack, zones_menu) selects the group of tbl77758. cup_offset != 0 prefixes the item names with
 * " BONUS" (the names are built by strcat on top of that prefix). */
/* MATCH (2026-12-23), from 10 rows: the "" arm keeps the empty string's byte in one char (DL), so its last store does
 * not merge with the BONUS arm's (AL), which can then stand last; the allocator oracle named the value. The self-copy
 * is a stand-in. */
void race_records_menu(int mode)              /* arg1 = eax (0x1d145: mov ebp,eax) */
{
    int saved = menu_choice;                       /* 0x1d147-0x1d153, the esp slot restored at 0x1d32b */
    int sel = 1;                              /* EDI: menu()'s initial cursor and the choice */

    for (;;) {
        menu_kind = 0xd;                         /* 0x1d156 */
        escaped = 0;                           /* 0x1d15f */
        menu_choice = sel;                         /* 0x1d168 (1 on the first pass) */
        if (cup_offset == 0) {                    /* 0x1d16f: cmp/jne, the "" block falls through */
            char c;                           /* DL (0x1d178), the other arm's copy AL (0x1d1be) */

            c = *(char *)"";
            { char k = c; c = k; }            /* a self-copy: weight for c in the allocator */
            menu_text[0] = c;
            menu_text[0x3c] = c;
            menu_text[0x78] = c;
            menu_text[0xb4] = c;
        } else {
            strcpy(&menu_text[0], " BONUS");
            strcpy(&menu_text[0x3c], " BONUS");
            strcpy(&menu_text[0x78], " BONUS");
            strcpy(&menu_text[0xb4], "");            /* 0x1d1c7 */
        }
        strcat(&menu_text[0], " BRONZE RACE     ");       /* 0x1d1cc-0x1d1fb */
        strcat(&menu_text[0x3c], " SILVER RACE     ");    /* 0x1d1fc-0x1d22b */
        strcat(&menu_text[0x78], " GOLD RACE       ");    /* 0x1d22c-0x1d25b */
        strcat(&menu_text[0xb4], " LEAVE THIS MENU ");    /* 0x1d25c-0x1d28b */
        while (strlen(&menu_text[0xb4]) < strlen(&menu_text[0]))
            strcat(&menu_text[0xb4], " ");                /* 0x1d28e-0x1d2dc */
        sel = menu(4, 0, 0, 0);                         /* 0x1d2de-0x1d2ee, movsx EDI,AX */
        if (esc_pressed != 0)                               /* 0x1d2f1 */
            escaped = 1;
        if (escaped != 0)                               /* 0x1d303 */
            sel = 4;
        if (sel == 4)                                  /* 0x1d312 */
            break;
        fn_1d704(mode, cup_offset + sel);                  /* 0x1d317-0x1d321 */
    }
    menu_choice = saved;                                    /* 0x1d32b-0x1d331 */
}

extern char menu_rows[][0x3c];       /* 0x7bc00: the menu rows indexed from 1, menu_rows[1] == menu_text (0x1d579:
                                   * mov ebp,0x3c + add ebp,0x7bc00 is i*0x3c + &menu_rows[0]; spelling it
                                   * &menu_text[(i-1)*0x3c] gives mov ebp,menu_text and 38 diffs) */

/* 0x1d340, 0x3c4 bytes: the TIME TRIAL record books. Called from fn_1f858 at 0x2107e (the
 * drivers-by-class menu's choice 4). The metal menu is race_records_menu's with TRIALS rows; a metal
 * choice opens a second menu of five "<metal> TRACK n" rows plus LEAVE, and a track choice runs
 * trial_book(metal + cup_offset, track, 0) between two v88cec = 0, then reloads CHECK.PCX. */
void trial_records_menu(void)
{
    char num[0x14];                           /* esp+0x00: itoa's buffer (0x1d590, 0x1d5e7) */
    char metal[0x10];                         /* esp+0x14: " BRONZE " etc., 9 bytes used */
    int saved = menu_choice;                       /* esp+0x2c (0x1d349-0x1d358) */
    int sel = 1;                              /* esp+0x24 */
    int track, i;                             /* esp+0x28, esp+0x30 */

    for (;;) {
        menu_kind = 0xd;                         /* 0x1d35c */
        escaped = 0;                           /* 0x1d369 */
        menu_choice = sel;                         /* 0x1d372 */
        if (cup_offset == 0) {                    /* 0x1d378: three stores here, the fourth at the join */
            strcpy(&menu_text[0], "");
            strcpy(&menu_text[0x3c], "");
            strcpy(&menu_text[0x78], "");
            strcpy(&menu_text[0xb4], "");
        } else {
            strcpy(&menu_text[0], " BONUS");
            strcpy(&menu_text[0x3c], " BONUS");
            strcpy(&menu_text[0x78], " BONUS");
            strcpy(&menu_text[0xb4], "");
        }
        strcat(&menu_text[0], " BRONZE TRIALS   ");    /* 0x1d3cb */
        strcat(&menu_text[0x3c], " SILVER TRIALS   "); /* 0x1d3fb */
        strcat(&menu_text[0x78], " GOLD TRIALS     "); /* 0x1d42b */
        strcat(&menu_text[0xb4], " LEAVE THIS MENU "); /* 0x1d45b */
        while (strlen(&menu_text[0xb4]) < strlen(&menu_text[0]))
            strcat(&menu_text[0xb4], " ");             /* 0x1d48b-0x1d4db */
        sel = menu(4, 0, 0, 0);                      /* 0x1d4dd-0x1d4ee */
        if (esc_pressed != 0)                            /* 0x1d4f2 */
            escaped = 1;
        if (escaped != 0)                            /* 0x1d504 */
            sel = 4;
        if (sel == 4)                               /* 0x1d516 -> 0x1d6f0 */
            break;
        switch (sel) {                              /* 0x1d521: the tree 2 / <2 / 3 */
        case 1: strcpy(metal, " BRONZE "); break;
        case 2: strcpy(metal, " SILVER "); break;
        case 3: strcpy(metal, " GOLD   "); break;
        }
        track = 1;                                  /* 0x1d55c */
        v88bda = 0;                                 /* 0x1d564 */
        for (;;) {
            menu_choice = track;                         /* 0x1d57e */
            for (i = 1; i <= 5; i++) {              /* 0x1d571, the test at 0x1d643 */
                strcpy(&menu_rows[i][0], metal);
                strcat(&menu_rows[i][0], "TRACK ");
                itoa(i, num, 10);                   /* 0x1d5e9 */
                strcat(&menu_rows[i][0], num);
                strcat(&menu_rows[i][0], "  ");
            }
            strcpy(&menu_text[0x12c], " LEAVE THIS MENU ");  /* 0x1d64e-0x1d66b */
            track = menu(6, v88bda, 0, 0);          /* 0x1d671 */
            if (esc_pressed != 0)                        /* 0x1d67b */
                escaped = 1;
            v88bda = 0;                             /* 0x1d68d */
            if (escaped != 0)                        /* 0x1d696 */
                track = 6;
            if (track == 6)                         /* 0x1d6a8 -> 0x1d35c */
                break;
            v88cec = 0;                             /* 0x1d6c3 */
            trial_book(sel + cup_offset, track, 0);         /* 0x1d6b3-0x1d6ca */
            v88cec = 0;                             /* 0x1d6cf */
            v88bda = 1;                             /* 0x1d6dd */
            pcx_load("CHECK.PCX", 0); /* 0x1d6d6-0x1d6e6 */
        }
    }
    menu_choice = saved;                                 /* 0x1d6f0-0x1d6f4 */
}

/* ---- 0x1d704, 955 bytes: the record table. Draws LEAD.PCX, titles the box "<CLASS> 12 HP" or
 * "<CLASS> 6 HP" (records_engine == 1) with msgbox, then the four records of group `row`, class `which`
 * (its 0x170-byte third of the tbl77758 row): name at y, face sprite, stamp, metal sprite
 * sp7c800[(row - cup_offset - 1) * 2] and the two-digit score; "POINTS" over the first score. Waits for
 * last_scan to drop after the fade. Callers: race_records_menu 0x1d321, scores_screen 0x1d12d. */
/* MATCH (2026-12-23): the class goes into a second short after wait_release (0x1d7b5, esp+0x94), which msgbox and the
 * switch read; the parameter keeps EBX and serves the two strcats. Without the self-copy (a weight stand-in, no code)
 * the two change places: iter 32 found that mirror image and called it a dead end. The prototype above is unprototyped
 * (`void fn_1d704();`): with a `short which` prototype both callers sign-extend, and the game's do not. */
void fn_1d704(short which, int row)
{
    char cls[3][40] = { "AMATEUR CLASS", "PRO CLASS", "CHAMP CLASS" };  /* 0x10184, 0x1d713 */
    char num[0x14];                           /* esp+0x78, itoa 0x1d9d8 */
    short i, y, ystamp, ypts;                 /* edi, esi, esp+0x98, esp+0x90: i first keeps the
                                               * game's register order (21 -> 17 diffs) */
    short sx, cls_no;                                 /* esp+0x8c */

    pcx_load("LEAD.PCX", 2);    /* 0x1d71f-0x1d72b */
    pcx_skip = 0;
    {
        short fs;
        pcx_src = screen2;
        fs = page_draw;
        pcx_blit();            /* 0x1d739-0x1d758 */
        page_draw = fs;
    }
    page_to = 0x7d00;
    page_from = page_draw;
    page_copy();                             /* 0x1d766 */
    page_show();
    if (key88ccd) {
        screenshot();
        while (key88ccd)
            ;
    }
    if (page_draw == 0)                           /* 0x1d790 */
        page_draw = 0x3e80;
    else
        page_draw = 0;
    wait_release(0);                                /* 0x1d7b0 */
    { short c_ = which; which = c_; }
    cls_no = which;                           /* 0x1d7b5: the copy stays in memory */
    page_from = 0x7d00;
    page_to = page_draw;
    page_copy();                             /* 0x1d7d1 */
    if (records_engine == 1)                          /* 0x1d7d6 */
        strcat(cls[which - 1], " 12 HP");
    else
        strcat(cls[which - 1], " 6 HP");
    msgbox(cls[cls_no - 1], 0x32);             /* 0x1d865 */
    switch (cls_no) {                          /* 0x1d875: the tree 2 / <2 / 3 */
    case 1: v7d8a8 = tbl77758 + row * 0x450; break;
    case 2: v7d8a8 = tbl77758 + row * 0x450 + 0x170; break;
    case 3: v7d8a8 = tbl77758 + row * 0x450 + 0x2e0; break;
    }
    y = 0x53;
    i = 1;                                    /* 0x1d8b2, before the two slot stores */
    ystamp = 0x50;
    ypts = 0x3f;
    for (; i <= 4; i++) {                /* 0x1d8cd, the test at 0x1da43 */
        print_at(10, y, v7d8a8 + 0x1a, 0);    /* the name */
        sprptr = faces[*(short *)(v7d8a8 + 2)].img[0];
        spr_w = 0x26;
        spr_h = 0x1c;
        spr_x = 0x7a;
        spr_y = y - 0xc;
        spr_draw();                         /* 0x1d92f */
        spr_x += 0x30;
        print_at(spr_x, ystamp, v7d8a8 + 6, 0);   /* the stamp, 0x1d94c */
        sprptr = sp7c800[(row - (cup_offset + 1)) * 2];
        spr_w = 0x1c;
        spr_h = 0x17;
        spr_x += 8;
        spr_y = y - 7;
        spr_draw();                         /* 0x1d98e */
        if (i == 1) {
            sx = spr_x;
            print_at(sx, ypts, "POINTS", 0);  /* 0x1d9b6 */
            spr_x = sx;
        }
        spr_y = y - 7;
        itoa(*(short *)(v7d8a8 + 4), num, 10);    /* 0x1d9e5 */
        if (num[1] == 0) {                    /* one digit: "07"; num[0] is read first (0x1d9f1) */
            char c = num[0];
            num[2] = 0;
            num[0] = '0';
            num[1] = c;
        }
        print_at(spr_x + 0x22, (short)(spr_y + 7), num, 0);  /* 16-bit add + movsx, 0x1da07-0x1da22 */   /* 0x1da37 */
        ystamp += 0x1a;
        ypts += 0x1a;
        y += 0x1a;
        v7d8a8 += 0x2e;                       /* 0x1da3c */
    }
    page_show();                                 /* 0x1da4d */
    if (key88ccd) {
        screenshot();
        while (key88ccd)
            ;
    }
    wait_input(1);                             /* 0x1da77 */
    if (page_draw == 0)
        page_draw = 0x3e80;
    else
        page_draw = 0;
    wait_release(0);                                /* 0x1da9c */
    while (last_scan == 1)                     /* 0x1daa1 */
        ;
}

