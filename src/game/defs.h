/* defs.h: names for the numbers of the game. */

/* last_scan: the keyboard's scancodes */
#define KEY_ESC 1
#define KEY_C 0x2e
#define KEY_F1 0x3b

/* ctl_keys[player][...] */
#define K_LEFT 0
#define K_RIGHT 1
#define K_GO 2
#define K_FIRE 3
#define K_BRAKE 4
#define K_HOP 5

/* keys_out, keys_in: the keys that two linked computers send each other. In a menu */
#define KEYS_UP 1
#define KEYS_DOWN 2
#define KEYS_GO 4
#define KEYS_ESC 0x40
/* and elsewhere */
#define NET_LEFT 1
#define NET_RIGHT 2
#define NET_GO 4
#define NET_FIRE 8
#define NET_BRAKE 0x10
#define NET_HOP 0x20
#define NET_ESC 0x40

/* netgame: which of two linked computers this is */
#define HOST 1                  /* player one: chooses in the menus */
#define GUEST 2

/* menu_kind */
#define MENU_MAIN 1             /* two corner karts, a demo when nobody chooses; Esc goes to the last row */
#define MENU_CUP 2              /* no menu has this kind, or MENU_MOWERS, in version 1.1 */
#define MENU_MOWERS 5
#define MENU_CLASS 6            /* starts at race_class */
#define MENU_PLAIN 0xd          /* starts at menu_choice */
#define MENU_PLAYER 0xe         /* the same, for PLAYER ONE and PLAYER TWO of a link */
#define MENU_LINK 0x10          /* the same, but Esc goes to the last row */

/* menu(): where the menu is */
#define ON_PICTURE 0            /* on a screen of its own */
#define IN_RACE 1               /* in a box over the race */
#define AFTER_LINK 2            /* ON_PICTURE, and ends the link first */

/* link_edition, edition */
#define SHAREWARE 1
#define REGISTERED 2
#define UPGRADED 3              /* registered, with the bonus pack */

/* engine */
#define ENGINE_FAST 1           /* 12 HP */
#define ENGINE_SLOW 2           /* 6 HP */

/* why zones_menu and engines_menu ask */
#define FOR_RECORDS 1
#define FOR_RACE 2
#define FOR_SAVED 3

/* the two pages that are drawn and shown in turn, and the one that keeps the background: addresses in video memory */
#define PAGE_ONE 0
#define PAGE_TWO 16000
#define PAGE_BACK 32000
#define PAGE_KEEP 48000         /* what is behind a box */

#define SCREEN_W 320
#define SCREEN_H 200
#define PALETTE 768             /* bytes: 256 colours of red, green and blue */

/* race_class */
#define AMATEUR 1
#define PRO 2
#define CHAMP 3
#define TIME_TRIAL 4

/* demo_state */
#define DEMO_RECORD 1
#define DEMO_PLAY 2
#define DEMO_IDLE 3             /* plays one because nobody touched the menu */

/* race_state */
#define RACE_WAITS 0
#define RACE_LIGHTS 1           /* the starting lights count down */
#define RACE_ON 2

/* fall_state: the kart after a crash */
#define FALL_UP 1
#define FALL_TOP 2
#define FALL_DOWN 3
#define FALL_GONE 4

/* a full turn, for facing and all other headings */
#define HEADINGS 1920

/* kart.surface, surf_class: kinds of ground. The others are plain ground of the tracks */
#define SURF_BOOST 2
#define SURF_WALL 3
#define SURF_WATER 6
#define SURF_RAMP 10
#define SURF_WATER2 15

/* hit_what */
#define HIT_WALL 1
#define HIT_ENT 2               /* a thing on the track */
#define HIT_DRIVER 3
#define HIT_RAMP 4

/* kart.weapon, when it is not a hedgehog (then it is 0, and kart.ammo counts) */
#define WEAPON_FIRE 3           /* three fireballs */
#define WEAPON_SIDES 4          /* one to each side; they bounce */
#define WEAPON_DROP1 5          /* what stays behind the kart */
#define WEAPON_DROP2 6
#define WEAPON_DROP3 7          /* who hits it steers the wrong way for a while */
#define WEAPON_ICE 8

/* voices: 0..7 the animals, then */
#define V_PASS 8
#define V_BELL 9
#define V_START 10
#define V_GLASS 11
#define V_WARP 12
#define V_BOOM 13
#define V_HORN 14
#define V_SPLASH 15
#define V_PLIP 16
#define V_SKID 17
#define V_PUF 18
#define V_FLAME 19
#define V_HOG 20
#define V_CLANG 21
#define V_SWIPE 22
#define V_DROP 23
#define V_BACKFIRE 24
#define V_STALL 25
#define V_NO 26

/* linktype */
#define LINK_MODEM 1

/* the serial port's registers, from comport: interrupts on, which interrupt (read) or the FIFO (write), line, modem, errors */
#define UART_IER 1
#define UART_IIR 2
#define UART_FCR 2
#define UART_LCR 3
#define UART_MCR 4
#define UART_LSR 5
/* which interrupt */
#define UART_CAN_SEND 2
#define UART_RECEIVED 4
#define UART_LINE 6

#define PIC_COMMAND 0x20        /* the interrupt controller */
#define PIC_MASK 0x21

#define COM_BUF 0x4000          /* bytes in rxbuf and txbuf */

#define ROW_SIZE 0x3c
#define ROW(n) (&menu_text[((n) - 1) * ROW_SIZE])       /* the text of a menu's row, from 1 */

/* They do nothing, and the compiler makes no code of them. But they change how it divides the registers, and without
 * them the bytes are not those of the game (findings/matching-notes.md). Leave them where they are. */
#define MATCH_KEEP(type, x) { type k_ = x; x = k_; }
#define MATCH_CUT(x) if (x)
