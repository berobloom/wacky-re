/* ---- 0x2d94c, 92 bytes: the received key byte keys_in as the second set of controls (caller
 * 0x31fb9): bits 1/2 keys cd5/cdd, 4..0x20 buttons b40..b46, 0x40 v88cec. Reads keys_in in every
 * statement, no local (iter 93s: the local-c spellings put c in AL; the game's DL is the compiler's
 * own temp for the global, findings/compiler.md). */
void netkeys_in(void)
{
    ctl_left = keys_in & 1;
    ctl_right = keys_in & 2;
    btn_go = keys_in & 4;
    btn_fire = keys_in & 8;
    btn_brake = keys_in & 0x10;
    btn_hop = keys_in & 0x20;
    v88cec = keys_in & 0x40;
}

/* ---- 0x2d9a8, 57 bytes (no caller found): the same byte as keys cd6/cd3, button b40, esc_pressed. */
void netkeys_in1(void)
{
    ctl_up = keys_in & 1;
    ctl_down = keys_in & 2;
    btn_go = keys_in & 4;
    esc_pressed = keys_in & 0x40;
}

/* ---- 0x2d9e4, 65 bytes (no caller found): packs keys cd6/cd3, button b40 and esc_pressed into the
 * byte keys_out to send (chat_out cleared).
 * Builds the byte in keys_out itself, no local (iter 93s: every local-c spelling put c in AL; the
 * game's DL is the compiler's temp for the global, findings/compiler.md). */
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
        keys_out += 0x40;
}

/* ---- 0x2da28, 104 bytes: packs all local controls (keys cd5/cdd, buttons b40..b46, v88cec)
 * into the byte keys_out to send (callers 0x19811, 0x1ac3f); chat_out cleared.
 * Builds the byte in keys_out itself, no local (iter 93s: every local-c spelling put c in AL; the
 * game's DL is the compiler's temp for the global, findings/compiler.md). */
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
        keys_out += 0x10;
    if (btn_hop)
        keys_out += 0x20;
    if (v88cec)
        keys_out += 0x40;
}

/* ---- 0x2da90, 111 bytes: com_getc (inlined) retried until a byte comes or timeout ticks
 * pass; -1 on timeout. int, not short: net_recv uses the inlined result without a cwde. */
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

/* ---- 0x2db00, 312 bytes: receives one packet (caller 0x2de44 in 0x2dd30): six values, the
 * first 'Z', 'D' or 'W' (other leading bytes count as noise; after noise_timeout ticks of noise
 * v7ed60 = v7ed34 and give up), each within byte_timeout ticks. Fewer than six: timeouts, 'N'. The
 * CRC of the first four (crcupdate) must equal the bytes 4 and 5, else badcrc, 'N'. A 'D'
 * packet carries v88cf6 / v88cf5; v88cb0 = value 3; returns the type. v7ed60 counts errors.
 * `crc ^= crc; crc ^= o` is a stand-in for `crc = o`: the game keeps crc live (in CX) past the load of EAX. */
extern int v7ed60;
extern unsigned char v88cf6, v88cf5;
extern short v88cb0;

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
                v7ed60 = v7ed34;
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
        v7ed60++;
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
        v7ed60++;
        return 'N';
    }
    if (buf[0] == 'D') {
        v88cf6 = buf[1];
        v88cf5 = buf[2];
    }
    v88cb0 = buf[3];
    return buf[0];
}

/* ---- 0x2dc38, 247 bytes: sends one packet (callers in 0x2dd30): type, a, b (zero for 'Z' and
 * 'W'), v7ed8c, then the CRC of those four, low byte first. buf[12] puts the CRC at esp+0xc
 * as in the game; the send loop is unrolled by the compiler, which keeps buf in memory. */
extern int v7ed8c;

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
    c3 = v7ed8c;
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

/* ---- 0x2dd30, 576 bytes: one exchange of the control bytes with the other machine (key, flag;
 * x set while racing). A 'D' packet carries ours, the reply 'D' carries theirs (into keys_in /
 * chat_in) and is acknowledged with 'Z'; 'W' means wait. The sequence byte v7ed8c advances when
 * the exchange completes; a stale packet (v88cb0 < v88cae) makes us resend 'W'. With x the game
 * draws (view_box, sprites_build, 0x2f794) while waiting. A half-done exchange is parked in
 * v7ed94 / v7edac / v7edb8 / v88cf1 / v88cf4 and resumed by the next call. Returns 1 once more
 * than v7ed34 errors (v7ed60) pile up, else 0. The inner switch has case 'Z' first (layout).
 * v88cae is the low byte of v7ed8c: `mov ax,[v7ed8c]; xor ah,ah; mov [v88cae],ax` at
 * 0x2dd42-0x2dd4e, so the load goes through a word-typed alias of v7ed8c (w7ed8c). */
extern int v7ed6c, v7ed74, v7edac, v7edb8, v7ed94;
extern short v88cae;
extern short w7ed8c;
#pragma aux w7ed8c "_v7ed8c"
extern unsigned char v88cf1, v88cf4;
extern unsigned char chat_in_b;
#pragma aux chat_in_b "_chat_in"
void race_frame2(void);
void view_box_x(void);
#pragma aux view_box_x "view_box_"
void sprites_build_x(void);
#pragma aux sprites_build_x "sprites_build_"

short net_key(unsigned char key, unsigned char flag, int x)
{
    int state, send, wait, resend, r, seq, t;

    v88cae = w7ed8c & 0xff;
    wait = 0;
    resend = 0;
    if (v7ed94) {
        keys_in = v88cf1;
        chat_in_b = v88cf4;
        v88cf6 = keys_in;
        v88cf5 = chat_in_b;
        net_send('D', key, flag);
        send = 'Z';
        state = send;
        wait = v7edac;
        resend = v7edb8;
    } else {
        state = 'D';
        send = state;
    }
    v7ed94 = 0;
    v7ed60 = 0;
    net_error = 0;
    for (;;) {
        if (!wait) {
            if (!resend)
                net_send(send, key, flag);
            else
                net_send('W', 0, 0);
        }
        if (x) {
            if (!v7ed6c) {
                v7ed6c = 1;
                view_box_x();
                if (v7eb80)
                    floor_draw();
                sprites_build_x();
            }
            if (v7ed6c && !v7ed74)
                race_frame2();
        }
        r = net_recv();
        if (v88cb0 < v88cae && r != 'N') {
            resend = 1;
            continue;
        }
        resend = 0;
        if (wait && (r == 'D' || r == 'Z'))
            wait = 0;
        seq = v7ed8c + 1;
        switch (r) {
        case 'W':
            wait = 1;
            break;
        case 'D':
            t = ticks;
            switch (state) {
            case 'Z':
                if (v88cb0 > v88cae) {
                    v7ed94 = 1;
                    v7edac = wait;
                    v7edb8 = resend;
                    v88cf1 = v88cf6;
                    v88cf4 = v88cf5;
                    v7ed8c = seq;
                    return 0;
                }
                send = 'D';
                break;
            case 'D':
                keys_in = v88cf6;
                send = 'Z';
                state = send;
                chat_in_b = v88cf5;
                break;
            }
            break;
        case 'Z':
            switch (state) {
            case 'D':
                send = 'D';
                break;
            case 'Z':
                v7ed8c = seq;
                return 0;
            }
            break;
        default:
            if (v7ed60 > v7ed34)
                return 1;
        }
    }
}

/* ---- 0x2df70, 152 bytes (no caller found): com_getc until a byte comes; without esc gives up
 * after 0x110 ticks (net_error = 1), with esc when key 0xcd0 is 1 (net_error = 2); 0 then. The
 * start time is left in v7ea68.
 * `c ^= c` and the three self-copies are stand-ins: as in com_expect c (EAX) is still live where the game computes
 * `ticks - t0` in ECX. */
extern int v7ea68;

int com_wait_byte(int esc)
{
    int t0;
    int c;
    int d;

    t0 = ticks;
    for (;;) {
        c = com_getc();
        { int c_ = c; c = c_; }
        if (c != 0xFFFFFFFFu)
            break;
        { int c_ = esc; esc = c_; }
        if (!esc) {
            { int c_ = t0; t0 = c_; }
            d = ticks - t0;
            if (d >= 0x110) {
                net_error = 1;
                c ^= c;
                break;
            }
        } else if (last_scan == 1) {
            net_error = 2;
            c = 0;
            break;
        }
    }
    v7ea68 = t0;
    return c;
}

/* ---- 0x2e008, 158 bytes: com_getc until the byte want arrives (1); key 0xcd0 aborts
 * (net_error = 2, 0); a non-zero timeout gives up after that many ticks (0). v7ea68 = start.
 * `c ^= c` (the same `xor eax,eax`) and the self-copy of want are stand-ins: the game computes `ticks - t0` in
 * ECX because c (EAX) is still live there; a plain `c = 0` leaves EAX free and takes it. */
int com_expect(int want, int timeout)
{
    int t0, c;

    net_error = 0;
    t0 = ticks;
    for (;;) {
        c = com_getc();
        if (last_scan == 1) {
            net_error = 2;
            c = 0;
            break;
        }
        { int c_ = want; want = c_; }
        if (c != -1 && c == want) {
            c = 1;
            break;
        }
        if (timeout && ticks - t0 >= timeout) {
            c ^= c;
            break;
        }
    }
    v7ea68 = t0;
    return c;
}

/* ---- 0x2e0a8, 82 bytes: drops everything in the receive buffer. */
void com_flush(void)
{
    while (com_getc() != -1)
        ;
}

/* ---- 0x2e0fc, 315 bytes: starts a link (caller 0x20a86 in main_menu): clears the packet
 * state and counters, sets the hang-up text NO CARRIER, drains the line, then player one
 * (netgame 1) sends 0x7f until a 0x7f comes back (0x28-tick waits), the other side waits for
 * 0x7f and answers it. Returns 1 when aborted (net_error), else 0 with linked set. */
extern short v88cac, v88cb2;
extern char str7d2d8[];
#pragma aux str7d2d8 "_arr7d2d8"

short net_sync(void)
{
    int r;

    v88cac = 0;
    v88cb2 = 0;
    net_calls = 0;
    v7ed94 = 0;
    v7ed8c = 0;
    v88cb0 = 0;
    badcrc = 0;
    timeouts = 0;
    noise = 0;
    net_error = 0;
    v7ed60 = 0;
    strcpy(str7d2d8, "NO CARRIER");
    com_flush();
    if (netgame == 1) {
        do {
            r = com_expect(0x7f, 0x28);
            if (net_error)
                return 1;
            if (!r) {
                com_putc(0x7f);
                r = com_expect(0x7f, 0x28);
            }
            if (net_error)
                return 1;
        } while (!r);
        com_flush();
    } else {
        com_expect(0x7f, 0);
        if (net_error)
            return 1;
        com_putc(0x7f);
        com_flush();
    }
    linked = 1;
    return 0;
}

