/* menu.c: the menu that every screen with a choice uses, and the menus for the detail, the link's speed, the bonus pack
 * and the engines. The callers put the rows in menu_text and the kind in menu_kind. */

void buttons_poll(void);
void screen_keep(void);
void screen_back(void);

/* ---- 0x155c0: a menu of `count` rows, whose text is in menu_text; gives the row chosen. Esc sets esc_pressed.
 *
 * Between two linked computers only the host chooses: each frame both exchange their keys (net_key), and the guest
 * does what the host's keys say. The pointer first turns around, for four frames in which no key counts, and then goes
 * to the next row. */
short menu(short count, short fade, short place, short sponsor_y)
{
    int text_h;
    int step_time;                      /* frames since the corner karts' step began */
    int row_y;
    short next_kart;                    /* the next picture for a corner */
    int two_karts;                      /* the main menu has karts in two corners only */
    int left;
    int is_linked;
    int i;
    int j;                              /* the corner; and the y of the line about the chat */
    int text_x;
    int pointer_y;
    int top_y;
    int line_y;
    short mowers;                       /* lawn mowers in the corners in place of karts */
    int width;
    int turn;                           /* which of the pointer's four pictures */
    int end_link;
    int karts_shown;
    short tmp;                          /* a length, a page and an x */
    int page_kept;
    int half_w;
    int turn_time;
    int top;
    char player_text[ROW_SIZE];
    short distance;                     /* of the corner karts: 9 far away to 0 near */
    char chat_text[0x48];
    int pointer_top;
    int turning;                        /* the pointer turns around, before it goes to another row */
    short row;
    short step;                         /* of the corner karts: 1 come, 2 stay, 3 go, 4 the next ones */

    if (place == AFTER_LINK)
        linked = 0;
    net_calls = 0;
    byte_timeout = 0x440;
    noise_timeout = 0x2a8;
    esc_pressed = 0;
    mowers = 0;
    is_linked = linked != 0;
    end_link = 0;
    karts_shown = 4;
    if (menu_kind == MENU_MAIN) {
        two_karts = 1;
        karts_shown = 2;
    } else
        two_karts = 0;
    if (place == AFTER_LINK) {
        place = ON_PICTURE;
        end_link = 1;
    }
    if (place == ON_PICTURE) {
        if (menu_kind == MENU_MOWERS) {
            mowers = 1;
            row = mower_choice;
        }
        if (menu_kind == MENU_PLAYER)
            row = 1;
        if (menu_kind == MENU_PLAIN || menu_kind == MENU_PLAYER || menu_kind == MENU_LINK)
            row = menu_choice;
        if (menu_kind == MENU_MAIN)
            row = main_choice;
        if (menu_kind == MENU_CLASS)
            row = race_class;
        if (menu_kind == MENU_CUP) {
            mowers = 1;
            row = race_cup;
        }
    } else
        row = 1;
    if (place != ON_PICTURE)
        voices_reset();
    /* the box: a letter is 11 pixels wide, a row 12 high */
    width = strlen(ROW(1)) * 11;
    {
        half_w = SCREEN_W;
        MATCH_CUT(count) ;
        half_w -= width;
        half_w /= 2;
        text_x = half_w;
    }
    text_h = count * 12;
    top = center_y(text_h);
    if (menu_kind == MENU_MAIN)
        top += 30;
    else
        top += 12;
    if (place != ON_PICTURE)
        top = 84;
    left = text_x - 18;
    pointer_y = top - 7 + (row - 1) * 12;
    spr_w = width;
    spr_x = text_x;
    spr_y = top;
    width += 21;
    MATCH_CUT(count) ;
    box_x = left + (width + 20);
    box_w = left + (width + 20) - left;
    box_y = top - 7 + (count - 1) * 12;
    box_h = top - 7 + (count - 1) * 12 + 23 - pointer_y;
    box_x = left;
    spr_h = text_h;
    box_y = pointer_y;
    tmp = strlen(ROW(1));
    ticks = 0;
    ticks2 = 0;
    frame_start = ticks;
    if (place != ON_PICTURE) {
        sprptr = screen2;
        spr_x = box_x;
        spr_y = box_y;
        page_kept = page_draw;
        spr_w = box_w;
        page_draw = PAGE_ONE;
        sprptr += 0x6400;
        spr_h = box_h;
        spr_grab();
        page_draw = page_kept;
    }
    if (place == ON_PICTURE) {
        pcx_skip = 0;
        pcx_src = screen0;
        tmp = page_draw;
        pcx_blit();
        page_draw = tmp;
    }
    spr_x = 0;
    step = place == ON_PICTURE;
    distance = 9;
    step_time = 0;
    if (mowers == 0)
        next_kart = 3;
    else
        next_kart = 8;
    MATCH_KEEP(int, end_link)
    turning = 0;
    turn = 0;
    turn_time = 0;
    {
        row_y = (row - 1) * 12;
        top_y = top - 7;
        top_y += row_y;
        pointer_y = top_y;
    }
    for (line_y = top, i = 1; i <= count; i++) {
        wtext(text_x, line_y, menu_rows[i], 0);
        line_y += 12;
    }
    if (is_linked) {
        strcpy(chat_text, " PRESS 'C' TO CHAT ");
        chat_text[7] = '"';
        chat_text[9] = '"';
        tmp = center_x(strlen(chat_text) * 8);
        j = 180;
        stext((short)tmp, (short)j, chat_text);
    }
    /* the picture with the text is the background of each frame; the pointer and the karts are drawn on it */
    page_to = PAGE_BACK;
    page_from = page_draw;
    page_copy();
    spr_x = left;
    spr_w = 20;
    spr_y = pointer_y;
    sprptr = pointer_left[turn];
    spr_h = 23;
    spr_draw();
    spr_x += width;
    sprptr = pointer_right[turn];
    spr_draw();
    frame_wait();
    if (fade)
        fade_in((unsigned char *)main_pal);
    if (page_draw == PAGE_ONE)
        page_draw = PAGE_TWO;
    else
        page_draw = PAGE_ONE;
    if (end_link)
        net_end(0);
    pointer_top = top - 7;
    page_from = PAGE_BACK;
    for (;;) {
        /* these are for the order of the variables on the stack */
        MATCH_KEEP(short, sponsor_y)
        MATCH_KEEP(short, step)
        MATCH_KEEP(int, turning)
        MATCH_KEEP(int, turning)
        MATCH_KEEP(int, two_karts)
        MATCH_KEEP(int, step_time)
        frame_start = ticks;
        if (linked) {
            if (netgame == HOST) {
                player_keys = keys_one;
                ctl_setup(0);
                buttons_poll();
                joy_clear_y();
                if (key_select)
                    btn_go = 1;
                if (key_down)
                    ctl_down = 1;
                if (key_up)
                    ctl_up = 1;
                if (last_scan == KEY_ESC) {
                    esc_pressed = 1;
                    while (last_scan == KEY_ESC)
                        ;
                } else
                    esc_pressed = 0;
                keys_out = 0;
                if (ctl_up)
                    keys_out = KEYS_UP;
                if (ctl_down)
                    keys_out += KEYS_DOWN;
                if (btn_go)
                    keys_out += KEYS_GO;
                if (esc_pressed)
                    keys_out += KEYS_ESC;
            } else {
                ctl_left = 0;
                ctl_right = 0;
                ctl_up = 0;
                ctl_down = 0;
                btn_go = 0;
                btn_fire = 0;
                btn_brake = 0;
                btn_hop = 0;
                keys_out = 0;
                esc_pressed = 0;
            }
            chat_out = last_scan == KEY_C;
            net_error = net_key(keys_out, chat_out, 0);
            net_calls++;
            if (net_calls > 1) {
                net_calls = 2;
                byte_timeout = 0x88;
                noise_timeout = 0x2a8;
            }
            if (net_error) {
                screen_keep();
                msgbox("EXCESSIVE DATA ERRORS!", 0);
                ticks = 0;
                ticks2 = 0;
                while (ticks <= 300)
                    ;
                screen_back();
                return 1;
            }
            if (*(char *)&chat_in == 1 || chat_out == 1) {
                chat();
                if (net_error == 0)
                    continue;
                screen_keep();
                msgbox("EXCESSIVE DATA ERRORS!", 0);
                ticks = 0;
                ticks2 = 0;
                while (ticks <= 300)
                    ;
                screen_back();
                return 1;
            }
            if (netgame != HOST) {
                ctl_up = KEYS_UP & keys_in;
                ctl_down = KEYS_DOWN & keys_in;
                btn_go = keys_in & KEYS_GO;
                esc_pressed = keys_in & KEYS_ESC;
            }
        }
        if (turning == 0)
            pointer_y = pointer_top + (row - 1) * 12;
        page_to = page_draw;
        page_copy();
        if (place == ON_PICTURE)
            ents_show(distance, 4, 1, mowers, two_karts);
        spr_x = left;
        spr_w = 20;
        spr_y = pointer_y;
        sprptr = pointer_left[turn];
        spr_h = 23;
        spr_draw();
        spr_x += width;
        sprptr = pointer_right[turn];
        spr_draw();
        if (menu_kind == MENU_PLAYER) {
            if (row == 1)
                strcpy(player_text, " PLAYER ONE ");
            else
                strcpy(player_text, " PLAYER TWO ");
            msgbox(player_text, 60);
        }
        if (sponsor_y && netgame == 0)
            msgbox("LEE & JACKSON LAWNMOWERS", sponsor_y);
        if (linked && netgame == GUEST && place == ON_PICTURE)
            msgbox("REMOTE IS CONTROLLING MENU", 58);
        if (baud_shown)
            msgbox("BOTH SIDES MUST USE SAME RATE", 58);
        frame_wait();
        if (page_draw == PAGE_ONE)
            page_draw = PAGE_TWO;
        else
            page_draw = PAGE_ONE;
        while (since(frame_start) < 8)
            ;
        step_time += 1;
        turn_time++;
        /* the karts in the corners */
        switch (step) {
        case 1:
            if (--distance == 0) {
                step_time = 0;
                step = 2;
            }
            break;
        case 2:
            if (step_time > 30) {
                step = 3;
                step_time = 0;
            }
            break;
        case 3:
            if (++distance > 9) {
                distance = 9;
                step = 4;
                step_time = 0;
            }
            break;
        case 4:
            for (j = 0; j < 4; j++) {
                if (karts_shown != 4 && (j == 1 || j == 3))
                    continue;
                ents[j].id = next_kart;
                if (mowers == 0 && j >= 2)
                    ents[j].frame = 7;
                else
                    ents[j].frame = 0;
                next_kart++;
                ents[j].shown = 0;
                if (mowers == 0) {
                    if (next_kart > 7)
                        next_kart = 0;
                } else if (next_kart > 12)
                    next_kart = 5;
            }
            step = 1;
            break;
        }
        /* the pointer turns around before it goes to another row */
        if (turning) {
            idle_frames = 0;
            if (turn_time <= 0)
                continue;
            turn++;
            if (turn > 3) {
                turn = 0;
                turning = 0;
            }
            turn_time = 0;
            continue;
        }
        if (linked == 0) {
            player_keys = keys_one;
            ctl_setup(0);
            buttons_poll();
            joy_clear_y();
            if (key_select)
                btn_go = 1;
            if (last_scan == KEY_ESC) {
                esc_pressed = 1;
                while (last_scan == KEY_ESC)
                    ;
            } else
                esc_pressed = 0;
        }
        if (menu_kind == MENU_MAIN || menu_kind == MENU_LINK) {
            /* the last row is the one that leaves */
            if (esc_pressed)
                row = count;
        } else if (esc_pressed && place == ON_PICTURE) {
            break;
        }
        if (menu_kind == MENU_MAIN) {
            if (btn_go || ctl_down || key_down || key_up)
                idle_frames = 0;
            else {
                idle_frames++;
                if (idle_frames >= 500) {
                    break;
                }
            }
        }
        if (btn_go) {
            break;
        }
        if (ctl_down || key_down) {
            row++;
            turning = 1;
            turn_time = 0;
            if (row > count)
                row = 1;
        }
        if (ctl_up || key_up) {
            turning = 2;
            row--;
            turn_time = 0;
            if (row < 1)
                row = count;
        }
    }
    v88c28 = 0;
    return row;
}

void records_load(int n);

/* ---- 0x163fc: how much is drawn in a race on the whole screen */
void detail_full_menu(void)
{
    int chosen;

    strcpy(ROW(1), " HIGH   DETAIL ");
    strcpy(ROW(2), " MEDIUM DETAIL ");
    strcpy(ROW(3), " LOW    DETAIL ");
    menu_choice = detail_full;
    escaped = 0;
    chosen = menu(3, 0, ON_PICTURE, 0);
    if (esc_pressed)
        escaped = 1;
    else
        detail_full = chosen;
}

/* ---- 0x1647c: the same for a race on a split screen */
void detail_split_menu(void)
{
    int chosen;

    strcpy(ROW(1), " HIGH   DETAIL ");
    strcpy(ROW(2), " MEDIUM DETAIL ");
    strcpy(ROW(3), " LOW    DETAIL ");
    menu_choice = detail_split;
    escaped = 0;
    chosen = menu(3, 0, ON_PICTURE, 0);
    if (esc_pressed)
        escaped = 1;
    else
        detail_split = chosen;
}

/* ---- 0x1650c: the speed of the serial port, which must be the same on both computers. 0: left without a choice */
int baud_menu(void)
{
    int chosen;

    menu_kind = MENU_PLAIN;
    baud_shown = 1;
    escaped = 0;
    switch (link_baud) {
    case 9600:
        menu_choice = 1;
        break;
    case 19200:
        menu_choice = 2;
        break;
    case 38400:
        menu_choice = 3;
        break;
    case 57600:
        menu_choice = 4;
        break;
    }
    strcpy(ROW(1), " 9600  BAUD      ");
    strcpy(ROW(2), " 19200 BAUD      ");
    strcpy(ROW(3), " 38400 BAUD      ");
    strcpy(ROW(4), " 57600 BAUD      ");
    strcpy(ROW(5), " LEAVE THIS MENU ");
    chosen = menu(5, 0, ON_PICTURE, 0);
    baud_shown = 0;
    if (esc_pressed)
        escaped = 1;
    if (escaped != 0 || chosen == 5)
        return 0;
    switch (chosen) {
    case 1:
        link_baud = 9600;
        break;
    case 2:
        link_baud = 19200;
        break;
    case 3:
        link_baud = 38400;
        break;
    case 4:
        link_baud = 57600;
        break;
    }
    return 1;
}

/* ---- 0x16664: the regular races or those of the bonus pack, for who has that pack (on both computers of a link). It sets
 * cup_offset. FOR_RACE: with two players it asks only once, after the second. `zones`: the rows say ZONES, not RACES. */
void zones_menu(int why, int zones)
{
    int has_pack, for_race, chosen;

    cup_offset = 0;
    escaped = 0;
    has_pack = 0;
    if (netgame != 0) {
        if (link_edition == UPGRADED)
            has_pack = 1;
    } else {
        if (edition == UPGRADED)
            has_pack = 1;
    }
    if (has_pack == 0)
        return;
    menu_kind = MENU_PLAIN;
    for_race = 0;
    if (why == FOR_RACE)
        for_race = 1;
    if (for_race != 0) {
        if (shoot_out != 0 || two_race != 0)
            if (cur_player != 1)
                return;
    }
    menu_choice = 1;
    if (zones != 0) {
        strcpy(ROW(1), " REGULAR ZONES    ");
        strcpy(ROW(2), " BONUS PACK ZONES ");
    } else {
        strcpy(ROW(1), " REGULAR RACES    ");
        strcpy(ROW(2), " BONUS PACK RACES ");
    }
    chosen = menu(2, 0, ON_PICTURE, 0);
    if (netgame && for_race && net_error != 0)
        return;
    if (esc_pressed != 0)
        escaped = 1;
    if (escaped == 0) {
        ctl_left = 0;
        ctl_right = 0;
        ctl_up = 0;
        ctl_down = 0;
        btn_go = 0;
        btn_fire = 0;
        btn_brake = 0;
        btn_hop = 0;
        if (chosen == 2)
            cup_offset = 3;
    }
}

/* ---- 0x167d8: the engines, and loads the high scores that belong to them. Shoot-outs have no choice. `why`:
 *   FOR_RECORDS  to look at the high scores: `engine` stays as it was
 *   FOR_RACE     with two players it asks only once, after the second
 *   FOR_SAVED    a saved race goes on: does not ask */
void engines_menu(int why)
{
    int chosen, kept, for_race;

    menu_kind = MENU_PLAIN;
    escaped = 0;
    if (shoot_out != 0)
        return;
    if (duck_shoot != 0)
        return;
    chosen = 0;
    for_race = 0;
    if (why == FOR_SAVED) {
        chosen = 1;
        why = 0;
    }
    if (why == FOR_RACE) {
        for_race = 1;
        why = 0;
    }
    if (why)
        kept = engine;
    if (kid_mode != 0) {
        engine = ENGINE_SLOW;
        chosen = ENGINE_SLOW;
        goto take;
    }
    if (chosen != 0) {
        chosen = engine;
        goto take;
    }
    if (for_race == 0)
        goto ask;
    if (shoot_out == 0 && two_race == 0)
        goto ask;
    if (cur_player != 1)
        return;
ask:
    strcpy(ROW(1), " FAST 12 HP ENGINES ");
    strcpy(ROW(2), " SLOW 6 HP ENGINES  ");
    menu_choice = engine;
    chosen = menu(2, 0, ON_PICTURE, 78);
    if (netgame && for_race != 0 && net_error != 0)
        return;
    if (esc_pressed != 0)
        escaped = 1;
    if (escaped != 0)
        return;
take:
    records_engine = chosen;
    records_load(chosen);
    {
        int result = chosen;

        if (why)
            result = kept;
        engine = result;
        race_engine = (short)result;
    }
    MATCH_CUT(why) ;
    ctl_left = 0;
    ctl_right = 0;
    ctl_up = 0;
    ctl_down = 0;
    btn_go = 0;
    btn_fire = 0;
    btn_brake = 0;
    btn_hop = 0;
}

/* ---- 0x16984: the two menus for the detail, and then saves the settings */
void details_menu(void)
{
    int start, chosen;

    start = 1;
    for (;;) {
        strcpy(ROW(1), " SINGLE SCREEN DETAIL ");
        strcpy(ROW(2), " SPLIT SCREEN DETAIL  ");
        menu_choice = start;
        escaped = 0;
        strcpy(ROW(3), " LEAVE THIS MENU      ");
        menu_kind = MENU_PLAIN;
        chosen = menu(3, 0, ON_PICTURE, 0);
        start = chosen;
        if (esc_pressed != 0)
            escaped = 1;
        if (escaped != 0)
            break;
        if (chosen == 3)
            break;
        switch (chosen) {
        case 1:
            detail_full_menu();
            break;
        case 2:
            detail_split_menu();
            break;
        default:
            break;
        }
    }
    save_config(1);
    detail_lvl = detail_full;
    escaped = 0;
    race_engine = engine;
}

/* ---- 0x16a7c: the animal whose picture is at x, y in the car menu (the first eight of ents); -1: none */
short car_at(short x, short y)
{
    int i;

    for (i = 0; i <= 7; i++) {
        if (x == ents[i].x && y == ents[i].y)
            return ents[i].id;
    }
    return -1;
}

/* ---- 0x16aac */
void driver_names_init(void)
{
    strcpy(driver_names[0], "UNO");
    strcpy(driver_names[1], "SULTAN");
    strcpy(driver_names[2], "MORRIS");
    strcpy(driver_names[3], "PEGGLES");
    strcpy(driver_names[4], "RAZER");
    strcpy(driver_names[5], "RINGO");
    strcpy(driver_names[6], "BLOMBO");
    strcpy(driver_names[7], "TIGI");
}

/* ---- 0x16b38: the name and the motto of a driver, in the first two rows */
void driver_text(short driver)
{
    switch (driver) {
    case 0:
        strcpy(ROW(1), "       UNO       ");
        strcpy(ROW(2), "  CUTE AND FAST  ");
        break;
    case 1:
        strcpy(ROW(1), "      SULTAN     ");
        strcpy(ROW(2), " ONE HUMP OR TWO ");
        break;
    case 2:
        strcpy(ROW(1), "      MORRIS     ");
        strcpy(ROW(2), "   OLD RELIABLE  ");
        break;
    case 3:
        strcpy(ROW(1), "     PEGGLES     ");
        strcpy(ROW(2), "  TURBO SQUAWK!  ");
        break;
    case 4:
        strcpy(ROW(1), "      RAZER      ");
        strcpy(ROW(2), "  KILLER WHEELS  ");
        break;
    case 5:
        strcpy(ROW(1), "      RINGO      ");
        strcpy(ROW(2), "   RAPID RASCAL  ");
        break;
    case 6:
        strcpy(ROW(1), "     BLOMBO      ");
        strcpy(ROW(2), "  NEVER FORGETS  ");
        break;
    case 7:
        strcpy(ROW(1), "      TIGI       ");
        strcpy(ROW(2), "  VROOM! GROWL!  ");
        break;
    default:
        break;
    }
}

