/* ---- palette entry copier (0x182d0), used by the bonus menus: when a4 != 0
   copy 3*a3 bytes at dst + 3*a2 from palbase + a5 + 3*a2, else self-copy from
   dst + 3*a2 (the callers "flash" entries); callers pass a5 = pal7d84c base.
   CORRECTION: the earlier "dead code, no reference anywhere" note was WRONG,
   xref.py finds ~22 calls inside fn_1832c/fn_193a8; it is a real call in the
   game's bytes (-oe does not inline it).
   MATCH (2026-12-23): a3 is a short and is multiplied in place, `a3 = a3 * 3`. That is the game's
   `mov esi,ebx` 0x182d4 before `imul esi,ebx,3`; a local for the product (about 30 spellings, iter
   16-110) folds the copy away.
   a4 is a WORD in the game (`test cx,cx` 0x182e9), which is why the prototype
   says short a4: all ~24 callers pass 0/1 literals. */

void fn_182d0(char *dst, short a2, short a3, short a4, int a5)
{
    long k;
    char *d;
    char *s;
    short i;

    a3 = a3 * 3;            /* the parameter itself: a local for it lost the game's `mov esi,ebx` */
    k = a2 * 3;
    d = dst + k;
    if (a4 != 0) {
        s = (char *)(k + a5);
        for (i = 1; i <= a3; i++)
            *d++ = *s++;
    } else {
        s = dst;
        i = 1;
        while (i <= a3) {
            *d++ = *s++;
            i++;
        }
    }
}


/* ---- the bonus-races menu (0x1832c), called from 0x1bdd9 / 0x20063.
   Shows " PLEASE SEE MAIN MENU TO / FIND OUT HOW TO ORDER / THESE EXTRA RACES. "
   over the intro screen, loads SBn.PCX (B-prefixed when cup_offset != 0) and puts
   each PCX's palette tail (offset size-0x300) into pal7d84c; race_cup picks the
   race (1..3), v88b88 the sound card (1..5); netgame 1/2 exchange keys via
   net_key. Returns with p7d718 = the worked palette and escaped set when the
   player enters (btn_go) or navigates out.
   MATCH (2026-12-23): rewritten from the game's code. The input block stands in both netgame branches, net_key
   and its error box once after them. After a push the offsets are 4 higher, which had hidden which flag is which:
   a remembered cup (v7ecf0) sets s350 (0x187b7), so the menu goes straight on to the cup choice; the cup's
   highlight blinks with s360 and s358 (0x18f8a). s364 and s354 are cleared after `dac_count = 1`; the compiler
   moves the stores up to 0x18f37. The `{ short c = x; x = c; }` self-copies make no code: they are stand-ins
   for the use weights that order the frame, like the declaration order. */

extern int v7c658, v7ecf0, v7ec80, link_edition, v7e574;
extern short dac_first, dac_count, v88b88, v88c58;
extern char v88cec;
extern char *pal7d84c;
extern char p6aaae[];

extern int v684e0, v685e4;
extern char str7c854[], str7c890[], str7c8cc[];
void pal_6bit(unsigned char *p);
void pal_6bit_x(unsigned char *p);      /* the same, not inlined */
#pragma aux pal_6bit_x "pal_6bit_"
void wait_release(short flag);
void dac_load(void);
void trial_book(int a, int b, int show);

void fn_1832c(void)
{
    short j;
    char pcx[0x14];             /* esp+0x300: "SB1.PCX" dat name */
    short i;
    char card[0x14];            /* esp+0x328: "B" or "" */
    char fname[0x14];           /* esp+0x33c */
    short s360;
    short nav;
    char num[0x14];             /* esp+0x314 */
    short n;
    short down;
    short k;
    char pal[0x300];            /* esp+0x000: working palette */
    short s358;
    short up;
    short card_n;
    short s350;
    short s364;
    short s354;

    net_calls = 0;
    byte_timeout = 0x440;
    noise_timeout = 0x2a8;
retry:
    v7ec80 = 0;
    s350 = 0;
    v684e0 = 0;
    v685e4 = 0;
    for (i = 0; i <= 7; i += 1)
        *(short *)(p6aaae + i * 0x68) = 0;
    for (i = 0; i <= 1; ++i) {
        cars[i].f5a = 0;                     /* +0x5a first, then the inc, then .face (0x183a7-0x183b1) */
        cars[i].face = 0;
    }
    if (cursong != v7c658)
        music_start(v7c658, 1);
    strcpy(str7c854, " PLEASE SEE MAIN MENU TO ");
    strcpy(str7c890, " FIND OUT HOW TO ORDER   ");
    v88c58 = 1;
    palptr = pal7d850;
    strcpy(str7c8cc, " THESE EXTRA RACES.      ");
    getpalette();
    fade_out(pal7d850);
    v88b88 = 1;
    page_draw = 0;
    if (cup_offset != 0)
        strcpy(card, "B");
    else
        strcpy(card, "");
    strcpy(pcx, card);
    strcat(pcx, "SB1.PCX");
    {
        char *p_ = pal7d84c;

        datfind(pcx);
        seekdat(telldat() + datsize() - 0x300);
        readdat(p_, 0x300);
        pal_6bit_x((unsigned char *)p_);
    }
    for (card_n = 1; card_n <= 3; card_n++) {
        itoa(card_n, num, 10);
        strcpy(fname, card);
        strcat(fname, "SB");
        strcat(fname, num);
        strcat(fname, ".PCX");
        { short c = s360; s360 = c; }
        pcx_load(fname, 2);
        pcx_skip = 0;
        {
            short fs;
            pcx_src = screen2;
            fs = page_draw;
            pcx_blit();
            page_draw = fs;
        }
        { short c = s350; s350 = c; } { short c = s350; s350 = c; }
        page_draw = page_draw + 16000;
    }
    page_draw = (race_cup - 1) * 16000;
    frame_wait();
    for (k = 0; k <= 0x2ff; k++)
        pal[k] = pal7d84c[k];
    fn_182d0(pal, 0xe9, 1, 0, (int)pal7d84c);
    fn_182d0(pal, 0xec, 1, 0, (int)pal7d84c);
    fn_182d0(pal, 0xef, 1, 0, (int)pal7d84c);
    fn_182d0(pal, race_cup + 0xe8 + (race_cup - 1) * 2, 1, 1, (int)pal7d84c);
    for (j = 5; j <= 9; j++)
        fn_182d0(pal, j, 1, 0, (int)pal7d84c);
    fade_in((unsigned char *)pal);
    wait_release(0);
    if (race_class == 4 && v7ecf0 != -1) {
        v88b88 = v7ecf0;
        palptr = pal;
        dac_first = v88b88 + 4;
        s350 = 1;
        fn_182d0(pal, dac_first, 1, 1, (int)pal7d84c);
        dac_count = 1;
        dac_load();
    }
    if (netgame && net_error) {
        for (k = 0; k <= 0x2ff; k++)
            p7d718[k] = pal[k];
        escaped = 1;
        return;
    }
    palptr = pal;
    escaped = 0;
    ticks = 0;
    ticks2 = 0;
    s354 = 0;
    s364 = 0;
mainloop:
    ticks = 0;
    page_draw = (race_cup - 1) * 16000;
    frame_wait();
    ticks2 = 0;
    v88cec = 0;
    while (8 > ticks) {
        if (last_scan == 1) {
            v88cec = 1;
            break;
        }
    }
    if (netgame == 0) {
        up = 0;
        down = 0;
        nav = 0;
        player_keys = keys_one;
        ctl_setup(0);
        buttons_poll();
        joy_clear_y();
        if (key_select)
            btn_go = 1;
        if (ctl_down || key_down)
            up = 1;
        if (ctl_up || key_up)
            down = 1;
        if (up || down)
            nav = 1;
        goto merged;
    }
    up = 0;
    down = 0;
    nav = 0;
    player_keys = keys_one;
    ctl_setup(0);
    buttons_poll();
    joy_clear_y();
    if (netgame == 1) {
        if (key_select)
            btn_go = 1;
        if (ctl_down || key_down)
            up = 1;
        if (ctl_up || key_up)
            down = 1;
        if (up || down)
            nav = 1;
        if (up)
            ctl_down = 1;
        if (down)
            ctl_up = 1;
        if (netgame && btn_go && link_edition == 1 && race_cup > 1)
            btn_go = 0;
        keys_out = 0;
        chat_out = 0;
        esc_pressed = v88cec;
        if (ctl_up)
            keys_out = 1;
        if (ctl_down)
            keys_out += 2;
        if (btn_go)
            keys_out += 4;
        if (esc_pressed)
            keys_out += 0x40;
    } else {
        ctl_left = 0;
        ctl_right = 0;
        ctl_up = 0;
        ctl_down = 0;
        btn_go = 0;
        btn_fire = 0;
        btn_brake = 0;
        btn_hop = 0;
        v88cec = 0;
        keys_out = 0;
        chat_out = 0;
        esc_pressed = 0;
        up = 0;
        down = 0;
        nav = 0;
    }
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
        for (k = 0; k <= 0x2ff; k++)
            p7d718[k] = pal[k];
        escaped = 1;
        return;
    }
    if (netgame == 2) {
        ctl_up = keys_in & 1;
        ctl_down = keys_in & 2;
        btn_go = keys_in & 4;
        esc_pressed = keys_in & 0x40;
        if (ctl_down)
            up = 1;
        if (ctl_up)
            down = 1;
        if (up || down)
            nav = 1;
        if (esc_pressed)
            v88cec = 1;
        else
            v88cec = 0;
    }
merged:
    if (btn_go || up || down || v88cec)
        wait_or_key(20);
    s354++;
    if (s354 > 12) {
        dac_first = race_cup + 0xe8 + (race_cup - 1) * 2;
        if (s364) {
            fn_182d0(pal, dac_first, 1, 1, (int)pal7d84c);
            s364 = 0;
        } else {
            fn_182d0(pal, dac_first, 1, 0, (int)pal7d84c);
            s364 = 1;
        }
        s354 = 0;
        dac_count = 1;
        palptr = pal;
        dac_load();
    }
    if (s350) {
        btn_go = 1;
        nav = 0;
        up = 0;
        down = 0;
    }
    if (btn_go) {
        if (s350 == 0)
            voice_play(0x12);
        else
            s350 = 0;
        k = 0;
        if (v7e574 && race_cup > 1) {
            voice_play(0x1a);
            k = 1;
            showlines(3, 1, 0);
        }
        if (k == 0) {
            if (race_class != 4)
                return;
            palptr = pal;
            { short t = race_cup + 0xe8; t += (race_cup - 1) * 2; dac_first = t; }
            s360 = k;
            s358 = k;
            fn_182d0(pal, dac_first, 1, 1, (int)pal7d84c);
            dac_count = 1;
            dac_load();
            palptr = pal;
            dac_first = v88b88 + 4;
            fn_182d0(pal, dac_first, 1, 1, (int)pal7d84c);
            dac_count = 1;
            dac_load();
            wait_release(0);
            ticks = 0;
joyloop:
            v7ecf0 = v88b88;
            ticks = 0;
            player_keys = keys_one;
            ticks2 = 0;
            ctl_setup(0);
            buttons_poll();
            joy_clear_y();
            if (key_select)
                btn_go = 1;
            while (8 >= ticks) {
                if (last_scan == 1) {
                    while (last_scan == 1)
                        ;
                    palptr = pal;
                    dac_first = v88b88 + 4;
                    fn_182d0(pal, dac_first, 1, 0, (int)pal7d84c);
                    dac_count = 1;
                    s364 = 0;
                    s354 = 0;
                    dac_load();
                    goto mainloop;
                }
            }
            s358++;
            if (s358 > 12) {
                dac_first = v88b88 + 4;
                if (s360) {
                    fn_182d0(pal, dac_first, 1, 1, (int)pal7d84c);
                    s360 = 0;
                } else {
                    fn_182d0(pal, dac_first, 1, 0, (int)pal7d84c);
                    s360 = 1;
                }
                s358 = 0;
                dac_count = 1;
                palptr = pal;
                dac_load();
            }
            n = 0;
            down = 0;
            up = 0;
            if (ctl_down || key_down)
                up = 1;
            if (ctl_up || key_up)
                down = 1;
            if (ctl_left || v7b6d9)
                down = 1;
            if (ctl_right || v7b6db)
                up = 1;
            { short c = up; up = c; }
            if (down || up)
                n = 1;
            if (btn_go || n)
                wait_or_key(20);
            if (btn_go) {
                voice_play(0x12);
                if (race_class != 4)
                    return;
                v88cec = 0;
                trial_book(race_cup + cup_offset, v88b88, 0);
                if (v88cec == 0)
                    return;
                palptr = pal;
                dac_first = v88b88 + 4;
                fn_182d0(pal, dac_first, 1, 0, (int)pal7d84c);
                dac_count = 1;
                dac_load();
                goto retry;
            }
            { short c = n; n = c; }
            if (n) {
                palptr = pal;
                dac_first = v88b88 + 4;
                fn_182d0(pal, dac_first, 1, 0, (int)pal7d84c);
                dac_count = 1;
                dac_load();
            }
            if (down) {
                palptr = pal;
                v88b88--;
                if (v88b88 < 1)
                    v88b88 = 5;
                dac_first = v88b88 + 4;
                fn_182d0(pal, dac_first, 1, 1, (int)pal7d84c);
                dac_count = 1;
                dac_load();
            }
            if (up) {
                palptr = pal;
                v88b88++;
                if (v88b88 > 5)
                    v88b88 = 1;
                dac_first = v88b88 + 4;
                fn_182d0(pal, dac_first, 1, 1, (int)pal7d84c);
                dac_count = 1;
                dac_load();
            }
            goto joyloop;
        }
    }
    if (nav) {
        s364 = 0;
        s354 = 0;
        { short t = race_cup + 0xe8; t += (race_cup - 1) * 2; dac_first = t; }
        dac_count = 1;
        fn_182d0(pal, dac_first, 1, 0, (int)pal7d84c);
        dac_load();
    }
    { short c = up; up = c; }
    if (up) {
        race_cup++;
        if (race_cup > 3)
            race_cup = 1;
    }
    if (down) {
        race_cup--;
        if (race_cup < 1)
            race_cup = 3;
    }
    if (nav) {
        dac_first = race_cup + 0xe8 + (race_cup - 1) * 2;
        fn_182d0(pal, dac_first, 1, 1, (int)pal7d84c);
        dac_load();
    }
    if (v88cec == 0)
        goto mainloop;
    for (k = 0; k <= 0x2ff; k++)
        p7d718[k] = pal[k];
    escaped = 1;
}





/* ---- the bonus-zones menu (0x193a8), called twice from fn_1f858 (0x20286, 0x2049e).
   Same shape as fn_1832c but the selection is a zone number v88c96 (6..0xb, wrapped
   at 0x19aa5/0x19b23) and the PCX is one file, "BSBCS.PCX" when cup_offset != 0 else
   "SBCS.PCX", read from the dat at size-0x300 into the palette pal7d848 points at.
   Navigation is through ctl_left/ctl_right (also fed from the cfg bytes v7b6d9/v7b6db
   and from the peer's keys_in bits when netgame == 2) instead of ctl_down/ctl_up;
   the entry voice for a bonus zone is 0x1a plus showlines(3) when v7e574 and v88c96 > 7.
   Exits set p7d718 = the worked palette and escaped = 1, except the btn_go entry
   path, which returns without them. The wait at 0x199c7 is wait_or_key's body, which
   the game has inline here (no call to 0x14c7c anywhere in this function).
   MATCH (2026-12-23). The input block (player_keys to the v7b6dd test) stands in both netgame branches, as
   the game has it: with it once in front, the constant 20 took EBP, where the game keeps v7ebc0.
   pal7d848 is read into a local before datfind; pal_6bit is called through its alias. */

extern char *pal7d848;
extern short v88c96;
extern char key_down, key_up;
void netkeys_pack(void);
void buttons_poll(void);
void dac_load(void);

void fn_193a8(void)
{
    char pal[0x300];            /* esp+0x000: working palette */
    char name[0x28];            /* esp+0x300: "(B)SBCS.PCX"; 0x28 = the game's frame (flash at esp+0x328) */
    short flash;                  /* esp+0x328: fn_182d0 a4 toggle */
    short i, idx;

    net_calls = 0;
    byte_timeout = 0x550;
    noise_timeout = 0x2a8;
    if (cursong != v7c658)
        music_start(v7c658, 1);
    strcpy(str7c854, " PLEASE SEE MAIN MENU TO ");
    strcpy(str7c890, " FIND OUT HOW TO ORDER   ");
    v88c58 = 1;
    palptr = pal7d850;
    strcpy(str7c8cc, " THESE EXTRA ZONES.      ");
    getpalette();
    fade_out(pal7d850);
    page_draw = 0;
    if (cup_offset != 0)
        strcpy(name, "BSBCS.PCX");
    else
        strcpy(name, "SBCS.PCX");
    { char *p_ = pal7d848; datfind(name);
    seekdat(telldat() + datsize() - 0x300);
    readdat(p_, 0x300);
    pal_6bit_x((void *)p_); }

    pcx_load(name, 2);
    pcx_skip = 0;
    {
        short fs;
        pcx_src = screen2;
        fs = page_draw;
        pcx_blit();
        page_draw = fs;
    }
    page_show();
    if (key88ccd) {
        screenshot();
        if (key88ccd)
            while (key88ccd)
                ;
    }
    for (i = 0; i <= 0x2ff; i++)
        pal[i] = pal7d848[i];
    for (i = 5; i <= 0xa; i++)
        fn_182d0(pal, i, 1, 0, (int)pal7d848);
    fn_182d0(pal, v88c96 - 1, 1, 1, (int)pal7d848);
    fade_in((unsigned char *)pal);
    flash = 0;
    wait_release(0);
    escaped = 0;
    ticks = 0;
    ticks2 = 0;
    i = 0;
    dac_count = 1;
    palptr = pal;
    if (netgame && net_error) {
        for (; i <= 0x2ff; i++)
            p7d718[i] = pal[i];
        escaped = 1;
        return;
    }
mainloop:
    ticks = 0;
    ticks2 = 0;
    v88cec = 0;
    while (8 > ticks) {
        if (last_scan == 1) {
            v88cec = 1;
            break;
        }
    }
    if (netgame == 0) {
    player_keys = keys_one;
    ctl_setup(0);
    buttons_poll();
    if (v7b6dd && (v7b6dc == 0x48 || v7b6dc == 0x50))
        btn_go = 0;
        if (key_select)
            btn_go = 1;
        if (v7b6d9)
            ctl_left = 1;
        if (v7b6db)
            ctl_right = 1;
        if (ctl_down || key_down)
            ctl_right = 1;
        if (ctl_up || key_up)
            ctl_left = 1;
        goto joined;
    }
    player_keys = keys_one;
    ctl_setup(0);
    buttons_poll();
    if (v7b6dd && (v7b6dc == 0x48 || v7b6dc == 0x50))
        btn_go = 0;
    if (netgame == 1) {
        if (key_select)
            btn_go = 1;
        if (v7b6d9)
            ctl_left = 1;
        if (v7b6db)
            ctl_right = 1;
        if (ctl_down || key_down)
            ctl_right = 1;
        if (ctl_up || key_up)
            ctl_left = 1;
        if (netgame && link_edition == 1 && v88c96 > 7)
            btn_go = 0;
        netkeys_pack();
    } else {
        ctl_left = 0;
        ctl_right = 0;
        ctl_up = 0;
        ctl_down = 0;
        btn_go = 0;
        btn_fire = 0;
        btn_brake = 0;
        btn_hop = 0;
        v88cec = 0;
        keys_out = 0;
        chat_out = 0;
    }
    net_error = net_key(keys_out, chat_out, 0);
    net_calls++;
    if (net_calls > 1) {
        net_calls = 2;
        byte_timeout = 0x88;
        noise_timeout = 0x220;
    }
    if (net_error) {
        screen_keep();
        msgbox("EXCESSIVE DATA ERRORS!", 0);
        ticks = 0;
        ticks2 = 0;
        while (ticks <= 300)
            ;
        screen_back();
        for (i = 0; i <= 0x2ff; i++)
            p7d718[i] = pal[i];
        escaped = 1;
        return;
    }
    if (netgame == 2) {
        ctl_left = keys_in & 1;
        ctl_right = keys_in & 2;
        btn_go = keys_in & 4;
        btn_fire = keys_in & 8;
        btn_brake = keys_in & 0x10;
        btn_hop = keys_in & 0x20;
        v88cec = keys_in & 0x40;
    }
joined:
    if (ctl_left || ctl_right || v88cec || btn_go) {
        ticks = 0;
        ticks2 = 0;
        do {
            if (last_scan == 1 && v7ebc0) {
                v7ebb0 = 1;
                break;
            }
        } while (ticks < 20);
    }
    idx = v88c96 - 1;
    i++;
    dac_first = idx;
    if (i > 12) {
        if (flash) {
            fn_182d0(pal, idx, 1, 1, (int)pal7d848);
            flash = 0;
        } else {
            fn_182d0(pal, idx, 1, 0, (int)pal7d848);
            flash = 1;
        }
        dac_load();
        i = 0;
    }
    if (ctl_left) {
        fn_182d0(pal, idx, 1, 0, (int)pal7d848);
        flash = 0;
        dac_load();
        v88c96--;
        i = 0;
        if (v88c96 < 6)
            v88c96 = 0xb;
        fn_182d0(pal, v88c96 - 1, 1, 1, (int)pal7d848);
        dac_first = v88c96 - 1;
        dac_load();
    }
    if (ctl_right) {
        fn_182d0(pal, idx, 1, 0, (int)pal7d848);
        flash = 0;
        dac_load();
        v88c96++;
        i = 0;
        if (v88c96 > 0xb)
            v88c96 = 6;
        fn_182d0(pal, v88c96 - 1, 1, 1, (int)pal7d848);
        dac_first = v88c96 - 1;
        dac_load();
    }
    if (btn_go) {
        voice_play(0x12);
        idx = 0;
        if (netgame == 0 && v7e574 && v88c96 > 7) {
            voice_play(0x1a);
            idx = 1;
            showlines(3, 1, 0);
        }
        if (idx == 0)
            return;
    }
    if (v88cec == 0)
        goto mainloop;
    if (netgame) {
        screen_keep();
        msgbox("ESCAPE PRESSED", 0);
        ticks = 0;
        ticks2 = 0;
        while (ticks <= 300)
            ;
        screen_back();
    }
    for (i = 0; i <= 0x2ff; i++)
        p7d718[i] = pal[i];
    escaped = 1;
}

/* ---- the car-select screen's control label (called from 0x1a437) */

void ctl_label(char *label, char *line)
{
    int num = v88b7e;
    int dev;

    if (netgame) {
        num = 0;
        if (netgame == 1) {
            if (v88b7e == 1) {
                strcpy(label, "");
                strcpy(line, "REMOTE IS CHOOSING A CAR");
                return;
            }
        } else if (v88b7e == 0) {
            strcpy(label, "");
            strcpy(line, "REMOTE IS CHOOSING A CAR");
            return;
        }
    }
    if (v88b7e == 0 || netgame != 0) {
        dev = v7ee4a;
        if (dev && ((short *) cfg77128)[0])
            dev = 2;
    } else {
        if (((short *) cfg77128)[2] == 0) {
            dev = 1;
        } else {
            dev = 0;
        }
        if (dev && ((short *) cfg77128)[1])
            dev = 2;
    }
    if (dev != 0) {
        if (dev == 1)
            strcpy(label, "JOYSTICK #");
        else
            strcpy(label, "GAME PAD #");
    } else
        strcpy(label, "KEYBOARD");
    if (dev != 0) {
        itoa(num + 1, line, 10);
        strcat(label, line);
    }
    strcpy(line, "PRESS F1 TO VIEW YOUR CONTROLS");
}

/* ---- the class line, score bonus and 0x7e730 index for the race (called from 0x3039e) */

extern int v7ece0;
extern short v88b84;
extern char cls_name[];

/* The game's jump table is at 0x19da8 (index race_class-1) and reads [0x19e02, 0x19e37, 0x19e6f, 0x19dde],
 * i.e. the case bodies are emitted for race_class = 4,1,2,3 - which pins the labels (findings/classes.md).
 * MATCH (2026-12-23): the allocator oracle asked for a heavier switch value: race_class in a local with three self-copies and a
 * block cut gets EAX (0x19dc2), and the AMATEUR line number goes through a short. Self-copies and cut are stand-ins. */
void fn_19db8(void)
{
    short keep = v88b84;
    short sel = race_class;

    { short k = sel; sel = k; }     /* self-copies: weight for `sel` in the allocator, see the note */
    { short k = sel; sel = k; }
    { short k = sel; sel = k; }
    if (sel)
        ;                           /* no code; ends the block */
    switch (sel) {
    case 4:                      /* TIME TRIAL (0x19eac's menu): no class line */
        v7ece0 = 20;
        keep = 0x54;
        strcpy(cls_name, "");
        break;
    case 1:                      /* AMATEUR CLASS */
        v7ece0 = 8;
        {
            short line = 0x59 + (engine != 1);

            keep = line;
        }
        strcpy(cls_name, "AMATEUR. ");
        break;
    case 2:                      /* PRO CLASS */
        v7ece0 = 4;
        if (engine == 1)
            keep = 0x5e;
        else
            keep = 0x5c;
        strcpy(cls_name, "PRO. ");
        break;
    case 3:                      /* CHAMPION CLASS */
        v7ece0 = 1;
        if (engine == 1)
            keep = 0x63;
        else
            keep = 0x5e;
        strcpy(cls_name, "CHAMPION. ");
        break;
    }
    v88b84 = keep;
}

