/* scores.c: the records */

void scores_write(int n);
void scores_show();

/* 0x1ce14: after a cup: asks for a name when the points are a record, then shows the records */
void scores_screen(void)
{
    long sc[10];
    char name[0x14];
    char stamp[0x14];
    short which;
    short j, i;
    int k;
    int better;
    struct score *dst;

    pcx_load("LEAD.PCX", 2);
    { char *v = screen_pal; palptr = v; }
    getpalette();
    fade_out(screen_pal);
    pcx_skip = 0;
    {
        short fs;
        pcx_src = screen2;
        fs = page_draw;
        pcx_blit();
        page_draw = fs;
    }
    enter_name(name, "", 0xb);
    which = race_class;
    switch (which) {
    case 1:
        for (i = 0; i <= 3; i++) {
            int n, row, col;

            row = (race_cup + cup_offset) * 1104;
            n = i;
            col = n * 46;
            sc[n] = *(short *)(row + (scores + col) + 4);
        }
        break;
    case 2:
        for (i = 0; i <= 3; i++) {
            int n, row, col;

            row = (race_cup + cup_offset) * 1104;
            n = i;
            col = n * 46;
            sc[n] = *(short *)(row + (scores + col) + 368 + 4);
        }
        break;
    case 3:
        for (i = 0; i <= 3; i++) {
            int n, row, col;

            row = (cup_offset + race_cup) * 1104;
            n = i;
            col = n * 46;
            sc[n] = *(short *)(row + (scores + col) + 736 + 4);
        }
        break;
    }
    better = 1;
    for (i = 0; i <= 3; i++)
        if (my_points >= sc[i])
            better = 0;
    if (better != 0)
        sc[3] = my_points - 1;
    date_text(stamp);
    for (j = 0; j <= 3; j++) {
        if (my_points >= sc[j]) {
            if (j != 3)
                for (k = 3; k >= j + 1; k--) {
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
                    strcpy(dst->name, ((struct score *)cur_score)->name);             /* +0x1a first */
                    MATCH_CUT(dst);
                    strcpy(dst->stamp, ((struct score *)cur_score)->stamp);           /* +6 second */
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
        music_start(menusong, 1);
    scores_show(race_class, race_cup + cup_offset);
}

/* 0x1d13c: which records to show */
void race_records_menu(int mode)
{
    int saved = menu_choice;
    int sel = 1;                              /* menu()'s initial cursor and the choice */

    for (;;) {
        menu_kind = MENU_PLAIN;
        escaped = 0;
        menu_choice = sel;
        if (cup_offset == 0) {
            char c;

            c = *(char *)"";
            MATCH_KEEP(char, c);
            menu_text[0] = c;
            menu_text[60] = c;
            menu_text[120] = c;
            menu_text[180] = c;
        } else {
            strcpy(&menu_text[0], " BONUS");
            strcpy(&menu_text[60], " BONUS");
            strcpy(&menu_text[120], " BONUS");
            strcpy(&menu_text[180], "");
        }
        strcat(&menu_text[0], " BRONZE RACE     ");
        strcat(&menu_text[60], " SILVER RACE     ");
        strcat(&menu_text[120], " GOLD RACE       ");
        strcat(&menu_text[180], " LEAVE THIS MENU ");
        while (strlen(&menu_text[180]) < strlen(&menu_text[0]))
            strcat(&menu_text[180], " ");
        sel = menu(4, 0, 0, 0);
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
    char num[0x14];                           /* itoa's buffer */
    char metal[0x10];                         /* " BRONZE " etc., 9 bytes used */
    int saved = menu_choice;
    int sel = 1;
    int track, i;

    for (;;) {
        menu_kind = MENU_PLAIN;
        escaped = 0;
        menu_choice = sel;
        if (cup_offset == 0) {                    /* three stores here, the fourth at the join */
            strcpy(&menu_text[0], "");
            strcpy(&menu_text[60], "");
            strcpy(&menu_text[120], "");
            strcpy(&menu_text[180], "");
        } else {
            strcpy(&menu_text[0], " BONUS");
            strcpy(&menu_text[60], " BONUS");
            strcpy(&menu_text[120], " BONUS");
            strcpy(&menu_text[180], "");
        }
        strcat(&menu_text[0], " BRONZE TRIALS   ");
        strcat(&menu_text[60], " SILVER TRIALS   ");
        strcat(&menu_text[120], " GOLD TRIALS     ");
        strcat(&menu_text[180], " LEAVE THIS MENU ");
        while (strlen(&menu_text[180]) < strlen(&menu_text[0]))
            strcat(&menu_text[180], " ");
        sel = menu(4, 0, 0, 0);
        if (esc_pressed != 0)
            escaped = 1;
        if (escaped != 0)
            sel = 4;
        if (sel == 4)
            break;
        switch (sel) {
        case 1: strcpy(metal, " BRONZE "); break;
        case 2: strcpy(metal, " SILVER "); break;
        case 3: strcpy(metal, " GOLD   "); break;
        }
        track = 1;
        menu_fade = 0;
        for (;;) {
            menu_choice = track;
            for (i = 1; i <= 5; i++) {
                strcpy(&menu_rows[i][0], metal);
                strcat(&menu_rows[i][0], "TRACK ");
                itoa(i, num, 10);
                strcat(&menu_rows[i][0], num);
                strcat(&menu_rows[i][0], "  ");
            }
            strcpy(&menu_text[300], " LEAVE THIS MENU ");
            track = menu(6, menu_fade, 0, 0);
            if (esc_pressed != 0)
                escaped = 1;
            menu_fade = 0;
            if (escaped != 0)
                track = 6;
            if (track == 6)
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
    char num[0x14];
    short i, y, ystamp, ypts;
    short sx, cls_no;

    pcx_load("LEAD.PCX", 2);
    pcx_skip = 0;
    {
        short fs;
        pcx_src = screen2;
        fs = page_draw;
        pcx_blit();
        page_draw = fs;
    }
    page_to = PAGE_BACK;
    page_from = page_draw;
    page_copy();
    page_show();
    if (key_f10) {
        screenshot();
        while (key_f10)
            ;
    }
    if (page_draw == PAGE_ONE)
        page_draw = PAGE_TWO;
    else
        page_draw = PAGE_ONE;
    wait_release(0);
    MATCH_KEEP(short, which);
    cls_no = which;                           /* the copy stays in memory */
    page_from = PAGE_BACK;
    page_to = page_draw;
    page_copy();
    if (records_engine == ENGINE_FAST)
        strcat(cls[which - 1], " 12 HP");
    else
        strcat(cls[which - 1], " 6 HP");
    msgbox(cls[cls_no - 1], 50);
    switch (cls_no) {
    case 1: cur_score = scores + row * 1104; break;
    case 2: cur_score = scores + row * 1104 + 368; break;
    case 3: cur_score = scores + row * 1104 + 736; break;
    }
    y = 83;
    i = 1;
    ystamp = 80;
    ypts = 63;
    for (; i <= 4; i++) {
        print_at(10, y, cur_score + 26, 0);    /* the name */
        sprptr = faces[*(short *)(cur_score + 2)].img[0];
        spr_w = 38;
        spr_h = 28;
        spr_x = 122;
        spr_y = y - 12;
        spr_draw();
        spr_x += 48;
        print_at(spr_x, ystamp, cur_score + 6, 0);   /* the stamp */
        sprptr = cup_pics[(row - (cup_offset + 1)) * 2];
        spr_w = 28;
        spr_h = 23;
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
        if (num[1] == 0) {                    /* one digit: "07"; num[0] is read first */
            char c = num[0];
            num[2] = 0;
            num[0] = '0';
            num[1] = c;
        }
        print_at(spr_x + 0x22, (short)(spr_y + 7), num, 0);
        ystamp += 26;
        ypts += 26;
        y += 26;
        cur_score += 46;
    }
    page_show();
    if (key_f10) {
        screenshot();
        while (key_f10)
            ;
    }
    wait_input(1);
    if (page_draw == PAGE_ONE)
        page_draw = PAGE_TWO;
    else
        page_draw = PAGE_ONE;
    wait_release(0);
    while (last_scan == KEY_ESC)
        ;
}

