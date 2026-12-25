/* scores.c: the records */

void scores_write(int n);
void scores_show();

/* 0x1ce14: after a cup: asks for a name when the points are a record, then shows the records */
void scores_screen(void)
{
    long sc[10];
    char name[0x14];                  /* esp+0x28 (0x1ce68) */
    char stamp[0x14];                 /* esp+0x3c (0x1cf5b) */
    short which;                      /* esp+0x54 (0x1ce83) */
    short j, i;                       /* j: esp+0x50 (0x1cf5f); i: BX (0x1ceb9) */
    int k;                            /* ECX (0x1cf8c) */
    int better;                       /* 0x1cf2f/0x1cf44/0x1cf4d: the game's temp is ECX, not CX */
    struct score *dst;

    pcx_load("LEAD.PCX", 2);     /* 0x1ce1c-0x1ce26, the string 0x60dc4 */
    { char *v = pal7d850; palptr = v; }
    getpalette();
    fade_out(pal7d850);
    pcx_skip = 0;
    {
        short fs;
        pcx_src = screen2;
        fs = page_draw;                   /* 0x1ce57 mov dx */
        pcx_blit();
        page_draw = fs;
    }
    enter_name(name, "", 0xb);        /* the empty heading is 0x600ac */
    which = race_class;
    switch (which) {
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
    better = 1;
    for (i = 0; i <= 3; i++)
        if (my_points >= sc[i])
            better = 0;
    if (better != 0)
        sc[3] = my_points - 1;           /* guarantees the loop below takes a slot */
    date_text(stamp);
    for (j = 0; j <= 3; j++) {        /* 0x1cf72, the inc test at 0x1d0b9-0x1d0c3 */
        if (my_points >= sc[j]) {
            if (j != 3)
                for (k = 3; k >= j + 1; k--) {   /* k in ECX */
                    MATCH_KEEP(short, which);
                    score_row(which, k);
                    dst = (struct score *)cur_score;
                    score_row(which, k - 1);
                    MATCH_KEEP(short, which);
                    MATCH_KEEP(short, which);
                    MATCH_CUT(dst);
                    dst->score = ((struct score *)cur_score)->score;
                    { short v = ((struct score *)cur_score)->row; dst->row = v; }
                    { short v = ((struct score *)cur_score)->player; dst->player = v; }
                    strcpy(dst->name, ((struct score *)cur_score)->name);             /* 0x1cfd5-0x1cff2, +0x1a first */
                    MATCH_CUT(dst);
                    strcpy(dst->stamp, ((struct score *)cur_score)->stamp);           /* 0x1cff3-0x1d01d, +6 second */
                }
            score_row(which, j);
            MATCH_KEEP(short, j);
            ((struct score *)cur_score)->score = my_points;
            ((struct score *)cur_score)->row = race_cup + cup_offset;
            ((struct score *)cur_score)->player = myplayer;
            strcpy(((struct score *)cur_score)->stamp, stamp);
            strcpy(((struct score *)cur_score)->name, name);
            break;
        }
    }
    scores_write(engine);
    if (cursong != menusong)
        music_start(menusong, 1);     /* 0x1d0e2-0x1d114, inlined by -oe like the game's */
    scores_show(race_class, race_cup + cup_offset);
}

/* 0x1d13c: which records to show */
void race_records_menu(int mode)
{
    int saved = menu_choice;                       /* 0x1d147-0x1d153, the esp slot restored at 0x1d32b */
    int sel = 1;                              /* EDI: menu()'s initial cursor and the choice */

    for (;;) {
        menu_kind = 0xd;
        escaped = 0;
        menu_choice = sel;                         /* 0x1d168 (1 on the first pass) */
        if (cup_offset == 0) {                    /* cmp/jne, the "" block falls through */
            char c;                           /* DL (0x1d178), the other arm's copy AL (0x1d1be) */

            c = *(char *)"";
            MATCH_KEEP(char, c);            /* a self-copy: weight for c in the allocator */
            menu_text[0] = c;
            menu_text[0x3c] = c;
            menu_text[0x78] = c;
            menu_text[0xb4] = c;
        } else {
            strcpy(&menu_text[0], " BONUS");
            strcpy(&menu_text[0x3c], " BONUS");
            strcpy(&menu_text[0x78], " BONUS");
            strcpy(&menu_text[0xb4], "");
        }
        strcat(&menu_text[0], " BRONZE RACE     ");
        strcat(&menu_text[0x3c], " SILVER RACE     ");
        strcat(&menu_text[0x78], " GOLD RACE       ");
        strcat(&menu_text[0xb4], " LEAVE THIS MENU ");
        while (strlen(&menu_text[0xb4]) < strlen(&menu_text[0]))
            strcat(&menu_text[0xb4], " ");
        sel = menu(4, 0, 0, 0);                         /* 0x1d2de-0x1d2ee, movsx EDI,AX */
        if (esc_pressed != 0)
            escaped = 1;
        if (escaped != 0)
            sel = 4;
        if (sel == 4)
            break;
        scores_show(mode, cup_offset + sel);
    }
    menu_choice = saved;
}

/* 0x1d340: which records of the time trials to show */
void trial_records_menu(void)
{
    char num[0x14];                           /* esp+0x00: itoa's buffer (0x1d590, 0x1d5e7) */
    char metal[0x10];                         /* esp+0x14: " BRONZE " etc., 9 bytes used */
    int saved = menu_choice;                       /* esp+0x2c (0x1d349-0x1d358) */
    int sel = 1;                              /* esp+0x24 */
    int track, i;                             /* esp+0x28, esp+0x30 */

    for (;;) {
        menu_kind = 0xd;
        escaped = 0;
        menu_choice = sel;
        if (cup_offset == 0) {                    /* three stores here, the fourth at the join */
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
        strcat(&menu_text[0], " BRONZE TRIALS   ");
        strcat(&menu_text[0x3c], " SILVER TRIALS   ");
        strcat(&menu_text[0x78], " GOLD TRIALS     ");
        strcat(&menu_text[0xb4], " LEAVE THIS MENU ");
        while (strlen(&menu_text[0xb4]) < strlen(&menu_text[0]))
            strcat(&menu_text[0xb4], " ");
        sel = menu(4, 0, 0, 0);
        if (esc_pressed != 0)
            escaped = 1;
        if (escaped != 0)
            sel = 4;
        if (sel == 4)                               /* 0x1d516 -> 0x1d6f0 */
            break;
        switch (sel) {                              /* the tree 2 / <2 / 3 */
        case 1: strcpy(metal, " BRONZE "); break;
        case 2: strcpy(metal, " SILVER "); break;
        case 3: strcpy(metal, " GOLD   "); break;
        }
        track = 1;
        menu_fade = 0;
        for (;;) {
            menu_choice = track;
            for (i = 1; i <= 5; i++) {              /* 0x1d571, the test at 0x1d643 */
                strcpy(&menu_rows[i][0], metal);
                strcat(&menu_rows[i][0], "TRACK ");
                itoa(i, num, 10);
                strcat(&menu_rows[i][0], num);
                strcat(&menu_rows[i][0], "  ");
            }
            strcpy(&menu_text[0x12c], " LEAVE THIS MENU ");
            track = menu(6, menu_fade, 0, 0);
            if (esc_pressed != 0)
                escaped = 1;
            menu_fade = 0;
            if (escaped != 0)
                track = 6;
            if (track == 6)                         /* 0x1d6a8 -> 0x1d35c */
                break;
            esc_now = 0;
            trial_book(sel + cup_offset, track, 0);
            esc_now = 0;
            menu_fade = 1;
            pcx_load("CHECK.PCX", 0);
        }
    }
    menu_choice = saved;
}

/* 0x1d704: shows the four records of a class and cup */
void scores_show(short which, int row)
{
    char cls[3][40] = { "AMATEUR CLASS", "PRO CLASS", "CHAMP CLASS" };
    char num[0x14];                           /* esp+0x78, itoa 0x1d9d8 */
    short i, y, ystamp, ypts;
    short sx, cls_no;                                 /* esp+0x8c */

    pcx_load("LEAD.PCX", 2);
    pcx_skip = 0;
    {
        short fs;
        pcx_src = screen2;
        fs = page_draw;
        pcx_blit();
        page_draw = fs;
    }
    page_to = 0x7d00;
    page_from = page_draw;
    page_copy();
    page_show();
    if (key_f10) {
        screenshot();
        while (key_f10)
            ;
    }
    if (page_draw == 0)
        page_draw = 0x3e80;
    else
        page_draw = 0;
    wait_release(0);
    MATCH_KEEP(short, which);
    cls_no = which;                           /* the copy stays in memory */
    page_from = 0x7d00;
    page_to = page_draw;
    page_copy();
    if (records_engine == 1)
        strcat(cls[which - 1], " 12 HP");
    else
        strcat(cls[which - 1], " 6 HP");
    msgbox(cls[cls_no - 1], 0x32);
    switch (cls_no) {                          /* the tree 2 / <2 / 3 */
    case 1: cur_score = tbl77758 + row * 0x450; break;
    case 2: cur_score = tbl77758 + row * 0x450 + 0x170; break;
    case 3: cur_score = tbl77758 + row * 0x450 + 0x2e0; break;
    }
    y = 0x53;
    i = 1;                                    /* 0x1d8b2, before the two slot stores */
    ystamp = 0x50;
    ypts = 0x3f;
    for (; i <= 4; i++) {                /* 0x1d8cd, the test at 0x1da43 */
        print_at(10, y, cur_score + 0x1a, 0);    /* the name */
        sprptr = faces[*(short *)(cur_score + 2)].img[0];
        spr_w = 0x26;
        spr_h = 0x1c;
        spr_x = 0x7a;
        spr_y = y - 0xc;
        spr_draw();
        spr_x += 0x30;
        print_at(spr_x, ystamp, cur_score + 6, 0);   /* the stamp, 0x1d94c */
        sprptr = cup_pics[(row - (cup_offset + 1)) * 2];
        spr_w = 0x1c;
        spr_h = 0x17;
        spr_x += 8;
        spr_y = y - 7;
        spr_draw();
        if (i == 1) {
            sx = spr_x;
            print_at(sx, ypts, "POINTS", 0);
            spr_x = sx;
        }
        spr_y = y - 7;
        itoa(*(short *)(cur_score + 4), num, 10);
        if (num[1] == 0) {                    /* one digit: "07"; num[0] is read first (0x1d9f1) */
            char c = num[0];
            num[2] = 0;
            num[0] = '0';
            num[1] = c;
        }
        print_at(spr_x + 0x22, (short)(spr_y + 7), num, 0);  /* 16-bit add + movsx, 0x1da07-0x1da22 */
        ystamp += 0x1a;
        ypts += 0x1a;
        y += 0x1a;
        cur_score += 0x2e;
    }
    page_show();
    if (key_f10) {
        screenshot();
        while (key_f10)
            ;
    }
    wait_input(1);
    if (page_draw == 0)
        page_draw = 0x3e80;
    else
        page_draw = 0;
    wait_release(0);
    while (last_scan == 1)
        ;
}

