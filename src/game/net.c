/* net.c: the messages of a link */

/* 0x2d94c: the other player's keys, as player one's */
void netkeys_in(void)
{
    ctl_left = keys_in & 1;
    ctl_right = keys_in & 2;
    btn_go = keys_in & 4;
    btn_fire = keys_in & 8;
    btn_brake = keys_in & 0x10;
    btn_hop = keys_in & 0x20;
    esc_now = keys_in & 0x40;
}

/* 0x2d9a8: the same, only up, down, go and Esc. Nobody calls it */
void netkeys_in1(void)
{
    ctl_up = keys_in & 1;
    ctl_down = keys_in & 2;
    btn_go = keys_in & 4;
    esc_pressed = keys_in & 0x40;
}

/* 0x2d9e4: up, down, go and Esc in one byte. Nobody calls it */
void netkeys_out(void)
{
    keys_out = 0;
    chat_out = keys_out;
    if (ctl_up)
        keys_out = 1;
    if (ctl_down)
        keys_out += 2;
    if (btn_go)
        keys_out += 4;
    if (esc_pressed)
        keys_out += 64;
}

/* 0x2da28: all keys in one byte */
void netkeys_pack(void)
{
    keys_out = 0;
    chat_out = keys_out;
    if (ctl_left)
        keys_out = 1;
    if (ctl_right)
        keys_out += 2;
    if (btn_go)
        keys_out += 4;
    if (btn_fire)
        keys_out += 8;
    if (btn_brake)
        keys_out += 16;
    if (btn_hop)
        keys_out += 32;
    if (esc_now)
        keys_out += 64;
}

/* 0x2da90: waits for a byte. -1: too long */
int com_getc_wait(int timeout)
{
    int t0;
    int c;

    t0 = ticks;
    do {
        c = com_getc();
        if (c != -1)
            return c;
    } while (ticks - t0 < timeout);
    return -1;
}

/* 0x2db00: receives a message: Z (got it), D (keys) or W (wait); N: nothing that is good */
int net_recv(void)
{
    int buf[10];
    unsigned short rcrc;
    char *p;
    unsigned short crc;
    int n, t, c, k;

    p = (char *)&rcrc;
    n = 0;
    t = ticks;
    for (;;) {
        c = com_getc_wait(byte_timeout);
        if (c == -1)
            break;
        if (n == 0 && c != 'Z' && c != 'D' && c != 'W') {
            noise++;
            if (ticks - t > noise_timeout) {
                net_bad = net_bad_max;
                break;
            }
            continue;
        }
        t = ticks;
        buf[n] = c;
        if (n == 5)
            break;
        n++;
    }
    if (n < 5) {
        timeouts++;
        net_bad++;
        return 'N';
    }
    rcrc = 0;
    crc = 0;
    for (k = 0; k < 4; k++) {
        { unsigned short o = crcupdate(crc, buf[k]); crc ^= crc; crc ^= o; }
    }
    *p++ = buf[4];
    *p = buf[5];
    if (crc != rcrc) {
        badcrc++;
        net_bad++;
        return 'N';
    }
    if (buf[0] == 'D') {
        recv_keys = buf[1];
        recv_chat = buf[2];
    }
    recv_seq = buf[3];
    return buf[0];
}

/* 0x2dc38: sends a message of 6 bytes: the kind, a, b, the number, and the checksum */
void net_send(int type, unsigned char a, unsigned char b)
{
    unsigned char buf[12];
    unsigned char c3;
    unsigned short crc;
    unsigned char *p;
    int i;

    if (type == 'Z' || type == 'W') {
        a = 0;
        b = 0;
    }
    c3 = net_seq;
    crc = 0;
    crc = crcupdate(crc, type);
    crc = crcupdate(crc, a);
    crc = crcupdate(crc, b);
    crc = crcupdate(crc, c3);
    buf[1] = a;
    buf[2] = b;
    buf[3] = c3;
    p = (unsigned char *)&crc;
    buf[4] = *p;
    p++;
    buf[0] = type;
    buf[5] = *p;
    for (i = 0; i < 6; i++)
        com_putc(buf[i]);
}

void race_frame2(void);
void view_box_x(void);
#pragma aux view_box_x "view_box_"
void sprites_build_x(void);
#pragma aux sprites_build_x "sprites_build_"

/* 0x2dd30: swaps the keys with the other computer. x: draws the rest of the frame while it waits. Not 0: the link is lost */
short net_key(unsigned char key, unsigned char flag, int x)
{
    int state, send, wait, resend, r, seq, t;

    seq_low = net_seq & 0xff;
    wait = 0;
    resend = 0;
    if (net_waits) {
        keys_in = keys_next;
        chat_in_b = chat_next;
        recv_keys = keys_in;
        recv_chat = chat_in_b;
        net_send('D', key, flag);
        send = 'Z';
        state = send;
        wait = wait_kept;
        resend = resend_kept;
    } else {
        state = 'D';
        send = state;
    }
    net_waits = 0;
    net_bad = 0;
    net_error = 0;
    for (;;) {
        if (!wait) {
            if (!resend)
                net_send(send, key, flag);
            else
                net_send('W', 0, 0);
        }
        if (x) {
            if (!view_done) {
                view_done = 1;
                view_box_x();
                if (view_on[0])
                    floor_draw();
                sprites_build_x();
            }
            if (view_done && !rest_done)
                race_frame2();
        }
        r = net_recv();
        if (recv_seq < seq_low && r != 'N') {
            resend = 1;
            continue;
        }
        resend = 0;
        if (wait && (r == 'D' || r == 'Z'))
            wait = 0;
        seq = net_seq + 1;
        switch (r) {
        case 'W':
            wait = 1;
            break;
        case 'D':
            t = ticks;
            switch (state) {
            case 'Z':
                if (recv_seq > seq_low) {
                    net_waits = 1;
                    wait_kept = wait;
                    resend_kept = resend;
                    keys_next = recv_keys;
                    chat_next = recv_chat;
                    net_seq = seq;
                    return 0;
                }
                send = 'D';
                break;
            case 'D':
                keys_in = recv_keys;
                send = 'Z';
                state = send;
                chat_in_b = recv_chat;
                break;
            }
            break;
        case 'Z':
            switch (state) {
            case 'D':
                send = 'D';
                break;
            case 'Z':
                net_seq = seq;
                return 0;
            }
            break;
        default:
            if (net_bad > net_bad_max)
                return 1;
        }
    }
}

/* 0x2df70: waits for a byte. Nobody calls it */
int com_wait_byte(int esc)
{
    int t0;
    int c;
    int d;

    t0 = ticks;
    for (;;) {
        c = com_getc();
        MATCH_KEEP(int, c);
        if (c != 0xFFFFFFFFu)
            break;
        MATCH_KEEP(int, esc);
        if (!esc) {
            MATCH_KEEP(int, t0);
            d = ticks - t0;
            if (d >= 272) {
                net_error = 1;
                c ^= c;
                break;
            }
        } else if (last_scan == KEY_ESC) {
            net_error = 2;
            c = 0;
            break;
        }
    }
    com_start = t0;
    return c;
}

/* 0x2e008: waits until this byte comes. 0: too long or Esc */
int com_expect(int want, int timeout)
{
    int t0, c;

    net_error = 0;
    t0 = ticks;
    for (;;) {
        c = com_getc();
        if (last_scan == KEY_ESC) {
            net_error = 2;
            c = 0;
            break;
        }
        MATCH_KEEP(int, want);
        if (c != -1 && c == want) {
            c = 1;
            break;
        }
        if (timeout && ticks - t0 >= timeout) {
            c ^= c;
            break;
        }
    }
    com_start = t0;
    return c;
}

/* 0x2e0a8: forgets what came in */
void com_flush(void)
{
    while (com_getc() != -1)
        ;
}

/* 0x2e0fc: both computers find each other and start to count at 0. 1: Esc */
short net_sync(void)
{
    int r;

    v88cac = 0;
    v88cb2 = 0;
    net_calls = 0;
    net_waits = 0;
    net_seq = 0;
    recv_seq = 0;
    badcrc = 0;
    timeouts = 0;
    noise = 0;
    net_error = 0;
    net_bad = 0;
    strcpy(hangup_text, "NO CARRIER");
    com_flush();
    if (netgame == HOST) {
        do {
            r = com_expect(127, 40);
            if (net_error)
                return 1;
            if (!r) {
                com_putc(127);
                r = com_expect(127, 40);
            }
            if (net_error)
                return 1;
        } while (!r);
        com_flush();
    } else {
        com_expect(127, 0);
        if (net_error)
            return 1;
        com_putc(127);
        com_flush();
    }
    linked = 1;
    return 0;
}

