/* defs.h: names for the numbers of the game. */

/* last_scan: the keyboard's scancodes */
#define KEY_ESC 1
#define KEY_C 0x2e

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
