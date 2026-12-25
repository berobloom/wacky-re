/* input.c: the keyboard. A key of SDL becomes the scancode the PC's keyboard sends, and goes to the
 * game's own table of keys as its interrupt handler does. The joystick is not there. */
#include "port.h"

#include <conio.h>
#include <dos.h>

/* the game's variables: the state of a key, 1 while it is down */
extern volatile uint16_t kbd_busy;
extern volatile uint8_t (*keytab)[2];   /* 12 pairs of a scancode (the player's choice) and its state */
extern volatile uint8_t key_select, key_f10, key_up, key_down, last_scan;
extern volatile uint8_t ctl_left, ctl_right, ctl_up, ctl_down;        /* left, right, up, down */
extern uint16_t joyfound, joy_skip, btn_go, btn_fire, btn_brake, btn_hop;
extern uint8_t *player_keys;

#define E0 0x100                        /* the grey keys send 0xe0 first */

static const uint16_t scancodes[SDL_SCANCODE_COUNT] = {
    [SDL_SCANCODE_ESCAPE] = 0x01, [SDL_SCANCODE_1] = 0x02, [SDL_SCANCODE_2] = 0x03, [SDL_SCANCODE_3] = 0x04,
    [SDL_SCANCODE_4] = 0x05, [SDL_SCANCODE_5] = 0x06, [SDL_SCANCODE_6] = 0x07, [SDL_SCANCODE_7] = 0x08,
    [SDL_SCANCODE_8] = 0x09, [SDL_SCANCODE_9] = 0x0a, [SDL_SCANCODE_0] = 0x0b, [SDL_SCANCODE_MINUS] = 0x0c,
    [SDL_SCANCODE_EQUALS] = 0x0d, [SDL_SCANCODE_BACKSPACE] = 0x0e, [SDL_SCANCODE_TAB] = 0x0f,
    [SDL_SCANCODE_Q] = 0x10, [SDL_SCANCODE_W] = 0x11, [SDL_SCANCODE_E] = 0x12, [SDL_SCANCODE_R] = 0x13,
    [SDL_SCANCODE_T] = 0x14, [SDL_SCANCODE_Y] = 0x15, [SDL_SCANCODE_U] = 0x16, [SDL_SCANCODE_I] = 0x17,
    [SDL_SCANCODE_O] = 0x18, [SDL_SCANCODE_P] = 0x19, [SDL_SCANCODE_LEFTBRACKET] = 0x1a,
    [SDL_SCANCODE_RIGHTBRACKET] = 0x1b, [SDL_SCANCODE_RETURN] = 0x1c, [SDL_SCANCODE_LCTRL] = 0x1d,
    [SDL_SCANCODE_A] = 0x1e, [SDL_SCANCODE_S] = 0x1f, [SDL_SCANCODE_D] = 0x20, [SDL_SCANCODE_F] = 0x21,
    [SDL_SCANCODE_G] = 0x22, [SDL_SCANCODE_H] = 0x23, [SDL_SCANCODE_J] = 0x24, [SDL_SCANCODE_K] = 0x25,
    [SDL_SCANCODE_L] = 0x26, [SDL_SCANCODE_SEMICOLON] = 0x27, [SDL_SCANCODE_APOSTROPHE] = 0x28,
    [SDL_SCANCODE_GRAVE] = 0x29, [SDL_SCANCODE_LSHIFT] = 0x2a, [SDL_SCANCODE_BACKSLASH] = 0x2b,
    [SDL_SCANCODE_Z] = 0x2c, [SDL_SCANCODE_X] = 0x2d, [SDL_SCANCODE_C] = 0x2e, [SDL_SCANCODE_V] = 0x2f,
    [SDL_SCANCODE_B] = 0x30, [SDL_SCANCODE_N] = 0x31, [SDL_SCANCODE_M] = 0x32, [SDL_SCANCODE_COMMA] = 0x33,
    [SDL_SCANCODE_PERIOD] = 0x34, [SDL_SCANCODE_SLASH] = 0x35, [SDL_SCANCODE_RSHIFT] = 0x36,
    [SDL_SCANCODE_KP_MULTIPLY] = 0x37, [SDL_SCANCODE_LALT] = 0x38, [SDL_SCANCODE_SPACE] = 0x39,
    [SDL_SCANCODE_CAPSLOCK] = 0x3a, [SDL_SCANCODE_F1] = 0x3b, [SDL_SCANCODE_F2] = 0x3c,
    [SDL_SCANCODE_F3] = 0x3d, [SDL_SCANCODE_F4] = 0x3e, [SDL_SCANCODE_F5] = 0x3f, [SDL_SCANCODE_F6] = 0x40,
    [SDL_SCANCODE_F7] = 0x41, [SDL_SCANCODE_F8] = 0x42, [SDL_SCANCODE_F9] = 0x43, [SDL_SCANCODE_F10] = 0x44,
    [SDL_SCANCODE_KP_7] = 0x47, [SDL_SCANCODE_KP_8] = 0x48, [SDL_SCANCODE_KP_9] = 0x49,
    [SDL_SCANCODE_KP_MINUS] = 0x4a, [SDL_SCANCODE_KP_4] = 0x4b, [SDL_SCANCODE_KP_5] = 0x4c,
    [SDL_SCANCODE_KP_6] = 0x4d, [SDL_SCANCODE_KP_PLUS] = 0x4e, [SDL_SCANCODE_KP_1] = 0x4f,
    [SDL_SCANCODE_KP_2] = 0x50, [SDL_SCANCODE_KP_3] = 0x51, [SDL_SCANCODE_KP_0] = 0x52,
    [SDL_SCANCODE_KP_PERIOD] = 0x53, [SDL_SCANCODE_F11] = 0x57, [SDL_SCANCODE_F12] = 0x58,
    [SDL_SCANCODE_KP_ENTER] = E0 | 0x1c, [SDL_SCANCODE_RCTRL] = E0 | 0x1d, [SDL_SCANCODE_KP_DIVIDE] = E0 | 0x35,
    [SDL_SCANCODE_RALT] = E0 | 0x38, [SDL_SCANCODE_HOME] = E0 | 0x47, [SDL_SCANCODE_UP] = E0 | 0x48,
    [SDL_SCANCODE_PAGEUP] = E0 | 0x49, [SDL_SCANCODE_LEFT] = E0 | 0x4b, [SDL_SCANCODE_RIGHT] = E0 | 0x4d,
    [SDL_SCANCODE_END] = E0 | 0x4f, [SDL_SCANCODE_DOWN] = E0 | 0x50, [SDL_SCANCODE_PAGEDOWN] = E0 | 0x51,
    [SDL_SCANCODE_INSERT] = E0 | 0x52, [SDL_SCANCODE_DELETE] = E0 | 0x53,
};

static bool held[SDL_SCANCODE_COUNT];
static isr_t vector9;                   /* the game's handler, while it has one installed */

/* ---- the BIOS's keyboard, which getch reads and the game types names with */

static uint16_t typed[32];
static unsigned typed_in, typed_out;    /* under the interrupt lock */

static void bios_key(uint8_t code)
{
    static const char ascii[] = "\0\0331234567890-=\b\tqwertyuiop[]\r\0asdfghjkl;'`\0\\zxcvbnm,./\0*\0 ";

    if (code & 0x80 || typed_in - typed_out == SDL_arraysize(typed))
        return;
    typed[typed_in++ % SDL_arraysize(typed)] = (uint16_t)(code << 8 | (code < sizeof ascii ? (uint8_t)ascii[code] : 0));
}

int kbhit(void)
{
    bool any;

    irq_lock();
    any = typed_in != typed_out;
    irq_unlock();
    return any;
}

int getch(void)
{
    static int second = -1;
    int key;

    if (second >= 0) {
        key = second;
        second = -1;
        return key;
    }
    if (video_text_shown())             /* the end screen, "press a key": it is in the terminal by now */
        return '\r';
    while (!kbhit())
        SDL_Delay(1);
    irq_lock();
    key = typed[typed_out++ % SDL_arraysize(typed)];
    irq_unlock();
    if (!(key & 0xff)) {                /* a key without a character: 0, and its scancode the next time */
        second = key >> 8;
        return 0;
    }
    return key & 0xff;
}

/* ---- the game's handler */

static uint8_t port60;

void kbd_isr(void)                      /* 0x40907 */
{
    uint8_t code = port60, sent, down = 1;

    if (kbd_busy == 1)
        return;
    kbd_busy = 1;
    if (code == 0xe0)
        code = last_scan;
    sent = code;
    if (code > 0x52) {
        down = 0;
        code -= 0x80;
    }
    if (code == 0x44)
        key_f10 = down;                 /* F10: a screenshot, and not a key of the player's */
    else {
        if (code == 0x1c || code == 0x39)
            key_select = down;
        else if (code == 0x48)
            key_up = down;
        else if (code == 0x50)
            key_down = down;
        for (int i = 0; i < 12; i++)
            if (keytab[i][0] == code)
                keytab[i][1] = down;
    }
    if (port60 != 0xe0 && code < 0x80) {
        static bool held[0x80];

        if (down && !held[code])
            lan_key(code);
        held[code] = down;
    }
    last_scan = sent;
    kbd_busy = 0;
}

isr_t _dos_getvect(unsigned number) { return number == 9 ? vector9 : NULL; }

void _dos_setvect(unsigned number, isr_t handler)
{
    irq_lock();
    if (number == 9)
        vector9 = handler;
    irq_unlock();
}

/* ---- keys from SDL */

void input_scancode(uint8_t code)
{
    irq_lock();
    port60 = code;
    if (vector9)
        vector9();
    else
        bios_key(code);
    irq_unlock();
}

static void send(SDL_Scancode key, bool down)
{
    uint16_t code = scancodes[key];

    if (!code || held[key] == down)
        return;
    held[key] = down;
    if (code & E0)
        input_scancode(0xe0);
    input_scancode((uint8_t)(code | (down ? 0 : 0x80)));
}

void input_event(const SDL_KeyboardEvent *key)
{
    if (key->scancode < SDL_SCANCODE_COUNT && !key->repeat)
        send(key->scancode, key->down);
}

void input_release_all(void)            /* the window lost the keyboard: it won't hear of the release */
{
    for (int key = 0; key < SDL_SCANCODE_COUNT; key++)
        send((SDL_Scancode)key, false);
}

/* ---- the joystick port, with nothing in it */

void joy_poll(void)                     /* 0x3784b */
{
    ctl_left = ctl_right = ctl_up = ctl_down = 0;
    if (joy_skip != 1)
        joyfound = 1;                   /* it counts to 32768 and gives up: 1 is "not found" */
}

void buttons_poll(void)                 /* 0x377ae: from the player's keys */
{
    btn_go = player_keys[5];
    btn_fire = player_keys[7];
    btn_brake = player_keys[9];
    btn_hop = player_keys[11];
}
