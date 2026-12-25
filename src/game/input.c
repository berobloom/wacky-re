/* ---- controls, timing */

extern short joy_cx, joy_cy, joy_lim_l, joy_lim_r, joy_lim_u, joy_lim_d;

void ctl_setup(short which)
{
    joy_skip = 0;
    if (joyfound)
        joy_skip = 1;
    if (which == 0) {
        if (!v7ee4a)
            joy_skip = 1;
        joy_cx = ((short *)cfg7ee1c)[14];
        joy_cy = ((short *)cfg7ee1c)[15];
        joy_lim_l = ((short *)cfg7ee1c)[16];
        joy_lim_r = ((short *)cfg7ee1c)[17];
        joy_lim_u = ((short *)cfg7ee1c)[18];
        joy_lim_d = ((short *)cfg7ee1c)[19];
        joy_xbit = 1;
        joy_ybit = 2;
        joy_bits = 3;
    } else {
        if (((short *)cfg77128)[2])
            joy_skip = 1;
        joy_cx = ((short *)cfg77128)[4];
        joy_cy = ((short *)cfg77128)[5];
        joy_lim_l = ((short *)cfg77128)[6];
        joy_lim_r = ((short *)cfg77128)[7];
        joy_lim_u = ((short *)cfg77128)[8];
        joy_lim_d = ((short *)cfg77128)[9];
        joy_xbit = 4;
        joy_ybit = 8;
        joy_bits = 12;
    }
    joy_poll();
}

int center_x(int w)
{
    return (320 - w) / 2;
}

int center_y(int h)
{
    return (200 - h) / 2;
}

extern volatile int ticks3;
extern int v7edbc;

void wait_ticks3(void)
{
    ticks3 = 0;
    while (ticks3 < v7edbc)
        ;
}

void delay(int n)
{
    int start;

    start = ticks;
    while (ticks - start < n)
        ;
}

extern volatile char last_scan;
extern int v7ebc0, v7ebb0;

void wait_or_key(int n)
{
    ticks = 0;
    ticks2 = 0;
    do {
        if (last_scan == 1 && v7ebc0) {
            v7ebb0 = 1;
            break;
        }
    } while (n > ticks);
}

void joy_reset(void)
{
    joyfound = 0;
    joy_skip = 0;
    joy_poll();
}

extern char v7b6dc, v7b6dd;

void joy_clear_y(void)
{
    if (v7b6dd && (v7b6dc == 0x48 || v7b6dc == 0x50))
        btn_go = 0;
}

/* ---- chat mode */

extern int v7ed34, byte_timeout, noise_timeout;
extern int oldkbd_off;
extern short oldkbd_seg;
extern unsigned char chat_out, keys_out, keys_in;
void kbd_off(void);
void kbd_on(void);
short net_key(unsigned char key, unsigned char flag, int x);

/* MATCH (2026-12-24). Each of these was needed: strcpy(blank, mine) before the four start values, in the order x1, y1, x2, y2;
   spr_y = 10 after center_x in the first line only; net_key's result in a short of its own (q), compared after keys_in is
   read; n2 > 0; n1 = 0 before the redraw after Enter. The declaration order is one of several that give the game's
   frame (found by tools/wcc95/slotsearch.py --heat), not evidence of the original's order. */
void chat(void)
{
    int other, y1m, x2, sw;
    char blank[80];
    int t, y2, s34, c8;
    struct SREGS s;
    char theirs[80];
    int n2, y2m;
    char buf[80];
    int key, c9;
    char ch[80];
    int sy, y1, sh, s20, n1, s1c;
    union REGS r;
    int x1, sx;
    char mine[80];

    save_a = page_draw;
    save_b = page_from;
    save_c = page_to;
    page_to = 48000;
    page_draw = page_shown;
    page_from = page_shown;
    page_copy();
    s34 = v7ed34;
    s20 = byte_timeout;
    s1c = noise_timeout;
    sh = spr_w;
    spr_w = 320;
    sw = spr_h;
    spr_h = 200;
    c9 = ink;
    ink = 0x2C;
    c8 = border;
    border = 0x26;
    sx = spr_x;
    spr_x = 0;
    sy = spr_y;
    spr_y = 0;
    box_draw();
    while (last_scan == 0x2E)
        ;
    r.x.eax = 0x2509;
    s.es = 0;
    r.x.edx = oldkbd_off;
    s.ds = oldkbd_seg;
    int386x(0x21, &r, &r, &s);
    kbd_off();
    strcpy(buf, "PRESS ESC TO END CHAT MODE");
    spr_x = center_x(strlen(buf) * 8);
    spr_y = 10;
    print_at(spr_x, spr_y, buf, 0);
    strcpy(buf, "BI-DIRECTIONAL CHITTER CHATTER!");
    spr_y = 0x14;
    spr_x = center_x(strlen(buf) * 8);
    print_at(spr_x, spr_y, buf, 0);
    strcpy(buf, " YOUR GOOD SELF ");
    spr_y = 0x28;
    spr_x = center_x(strlen(buf) * 11);
    wtext(spr_x, spr_y, buf, 0);
    strcpy(buf, " THE OTHER DUDE ");
    spr_y = 0x71;
    spr_x = center_x(strlen(buf) * 11);
    wtext(spr_x, spr_y, buf, 0);
    strcpy(mine, "");
    strcpy(theirs, "");
    while (strlen(mine) < 38)
        strcat(mine, " ");
    while (strlen(theirs) < 38)
        strcat(theirs, " ");
    strcpy(blank, mine);
    x1 = 8;
    y1 = 0x49;
    x2 = 8;
    y2 = 0x8F;
    n1 = 0;
    byte_timeout = 0x1C;
    noise_timeout = 0x220;
    n2 = 0;
    delay(0x18);
    y2m = y2 - 10;
    y1m = y1 - 10;
    net_error = 0;
    for (;;) {
        t = ticks;
        key = 0;
        chat_out = 0;
        if (kbhit())
            key = getch();
        keys_out = key;
        {
            short q = net_key(keys_out, chat_out, 0);

            other = keys_in;
            net_error = q;
            if (key == 27 || other == 27 || q)
                break;
        }
        if (key == 13) {
            stext((short)x1, (short)y1m, mine);
            strcpy(mine, blank);
            n1 = 0;
            stext((short)x1, (short)y1, mine);
        }
        if (other == 13) {
            stext((short)x2, (short)y2m, theirs);
            strcpy(theirs, blank);
            n2 = 0;
            stext((short)x2, (short)y2, theirs);
        }
        if (key == 8 && n1 > 0) {
            stext((short)(x1 + n1 * 8), (short)y1, " ");
            n1 = n1 - 1;
            mine[n1] = ' ';
            stext((short)(x1 + n1 * 8), (short)y1, " ");
        }
        if (other == 8 && n2 > 0) {
            stext((short)(x2 + n2 * 8), (short)y2, " ");
            n2 = n2 - 1;
            theirs[n2] = ' ';
            stext((short)(x2 + n2 * 8), (short)y2, " ");
        }
        if (key >= 0x20 && key <= 0xA8 && n1 <= 0x24) {
            ch[0] = key;
            ch[1] = 0;
            stext((short)(x1 + n1 * 8), (short)y1, ch);
            mine[n1++] = key;
        }
        if (other >= 0x20 && other <= 0xA8 && n2 <= 0x24) {
            ch[0] = other;
            ch[1] = 0;
            stext((short)(x2 + n2 * 8), (short)y2, ch);
            theirs[n2++] = other;
        }
        ink = 0xFF;
        border = 0xFF;
        spr_w = 8;
        spr_h = 8;
        spr_x = x1 + n1 * 8;
        spr_y = y1;
        box_draw();
        spr_x = x2 + n2 * 8;
        spr_y = y2;
        box_draw();
    }
    spr_w = sh;
    spr_h = sw;
    ink = c9;
    border = c8;
    spr_x = sx;
    spr_y = sy;
    byte_timeout = s20;
    noise_timeout = s1c;
    v7ed34 = s34;
    kbd_on();
    input_clear1();
    input_clear2();
    last_scan = 0;
    delay(0x18);
    page_from = 48000;
    page_draw = page_shown;
    page_to = page_shown;
    page_copy();
    page_from = save_b;
    page_to = save_c;
    page_draw = save_a;
}

