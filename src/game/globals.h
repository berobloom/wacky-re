/* globals.h: every variable of the game, once, with its address and, where it is known, its meaning. By the file that
 * uses it first. Some have a second name of another type: the C must read them that way to give the game's code. */

/* ---- serial.c */

extern char lit600a0[];                  /* 0x600a0 */
extern char lit6a4b8[];                  /* 0x6a4b8 */
extern char lit6aa68[];                  /* 0x6aa68 */
extern char lit72350[];                  /* 0x72350 */
extern char lit72354[];                  /* 0x72354 */
extern char lit72356[];                  /* 0x72356 */
extern char lit7b238[];                  /* 0x7b238 */
extern char lit7b378[];                  /* 0x7b378 */
extern char lit7d770[];                  /* 0x7d770 */
extern char lit7d7b8[];                  /* 0x7d7b8 */
extern char lit7d9a0[];                  /* 0x7d9a0 */
extern char lit7eb6c[];                  /* 0x7eb6c */
extern char lit80ace[];                  /* 0x80ace */
extern char lit6e728[];                  /* 0x6e728 */
extern char lit70660[];                  /* 0x70660 */
extern char lit7cbe8[];                  /* 0x7cbe8 */
extern unsigned short crctbl[256];       /* 0x7d380 */
extern short comport;                    /* 0x88cba */
extern short comirq;                     /* 0x88cbe */
extern short uarttype;                   /* 0x88cbc */
extern short comvec;                     /* 0x88cc0 */
extern char hasfifo;                     /* 0x88cf7 */
extern volatile short txcount;           /* 0x80af8 */
extern volatile short txtail;            /* 0x80af6 */
extern volatile short txhead;            /* 0x80af4 */
extern volatile short rxhead;            /* 0x84afa */
extern volatile short rxtail;            /* 0x84afc */
extern volatile short rxcount;           /* 0x84afe */
extern unsigned char rxbuf[0x4000];      /* 0x84b00 */
extern int comdelay;                     /* 0x7edbc */
extern int comtask;                      /* 0x7ee08 */
extern volatile int comticks;            /* 0x7ea74 */
extern unsigned char txbuf[0x4000];      /* 0x80afa */
extern int rxints;                       /* 0x7edc0 */
extern int txints;                       /* 0x7edc4 */
extern int overruns;                     /* 0x7edc8 */
extern int parityerrs;                   /* 0x7edcc */
extern int framingerrs;                  /* 0x7edd0 */
extern int breaks;                       /* 0x7edfc */
extern short lsr;                        /* 0x63d42 */
extern int sendfail;                     /* 0x7ebb0 */
extern char aborted;                     /* 0x88cd0 */
extern volatile int ticks;               /* 0x7e720 */
extern short engine;                     /* 0x7ee5a: the engines chosen: 1 fast 12 HP, 2 slow 6 HP; the high scores have a file for each */
extern int engine_kept;                  /* 0x7eca8: engine, kept during a shoot-out or a demo */
extern int race_engine;                  /* 0x7ea58: the engines of the race that is set up; shoot-outs always have 2 */
extern int comopen;                      /* 0x7eda8 */
extern union REGS comregs;

/* ---- engine_sound.c */

extern int soundon;                      /* 0x7ecf8 */
extern struct sfxchan sfxchans[];        /* 0x7b0f8 */
extern char *sfxdata;                    /* 0x7eae0 */
extern char *enginedata;                 /* 0x7eb10 */
extern int sfxvol;                       /* 0x7d890 */
extern int enginevol;                    /* 0x774da */
extern short shoot_out;                  /* 0x88be2: the game is TWO PLAYER SHOOT OUT (main_menu, row 3) */
extern short two_race;                   /* 0x88bdc: a race for two players, on one computer or two: 1 head to head, 2 with all cars */
extern struct car cars[8];               /* 0x68420 */
extern char *sfx2data;                   /* 0x7eaec */
extern char pathext[];                   /* 0x80adc */
extern short spr_w;                      /* 0x88b36: width of the sprite or box to draw; the author's `wid` */
extern short spr_h;                      /* 0x88b26: height of the sprite or box to draw; the author's `dep` */
extern short spr_x;                      /* 0x88b32 */
extern short spr_y;                      /* 0x88b34 */
extern short playing[2];                 /* 0x7eb80 */
extern char *faceimgs[];                 /* 0x7c0a4 */
extern char *sprptr;                     /* 0x7d704 */
extern int p2offset;                     /* 0x7ed30 */

/* ---- modem.c */

extern unsigned short page_draw;         /* 0x88b24 */
extern unsigned short page_from;         /* 0x88b1c */
extern unsigned short page_to;           /* 0x88b1a */
extern unsigned short page_shown;        /* 0x88b18 */
extern unsigned short save_a;            /* 0x88b04 */
extern unsigned short save_b;            /* 0x88b12 */
extern unsigned short save_c;            /* 0x88b06 */
extern int connected;                    /* 0x7ebc0 */
extern int ticks2;                       /* 0x7ec64 */
extern char modeminit[];                 /* 0x7717c */
extern char modemhangup[];               /* 0x771fc */
extern short netgame;                    /* 0x88c0c */
extern short net88c22;                   /* 0x88c22 */
extern short net_error;                  /* 0x88c14: what net_key and the waits on the line give back: 1 too many errors, 2 stopped with Esc */
extern short musicon;                    /* 0x7ee46 */
extern int musicpaused;                  /* 0x7ec8c */
extern int linktype;                     /* 0x7ecd4 */
extern int linked;                       /* 0x7ed78: two computers are linked (net_sync sets it) */
extern int net7ed64;                     /* 0x7ed64 */
extern int net7ed68;                     /* 0x7ed68 */
extern char netstats[5][60];             /* 0x7c818 */
extern int badcrc;                       /* 0x7ed84 */
extern int timeouts;                     /* 0x7ed7c */
extern int noise;                        /* 0x7ed80 */

/* ---- screen.c */

extern int clipy;                        /* 0x7d878 */
extern volatile char shotkey;            /* 0x88ccd */
extern unsigned char *palptr;            /* 0x7d760 */

/* ---- sound.c */

extern short music88bcc;                 /* 0x88bcc */
extern int cursong;                      /* 0x7eaf0 */
extern int menusong;                     /* 0x7c648 */
extern char ctl_left;                    /* 0x88cd5: steering left, by joystick or key */
extern char ctl_right;                   /* 0x88cdd: steering right, by joystick or key */
extern char ctl_up;                      /* 0x88cd6: joystick up, or the arrow key in menus */
extern char ctl_down;                    /* 0x88cd3: joystick down, or the arrow key in menus */
extern short btn_go;                     /* 0x88b40: the button that accelerates, and chooses in menus */
extern short btn_fire;                   /* 0x88b42: the button that fires */
extern short btn_brake;                  /* 0x88b44: the button that brakes */
extern short btn_hop;                    /* 0x88b46: the button that hops; F1 in the car menu */
extern char key88cc3;                    /* 0x88cc3 */
extern char key88ccc;                    /* 0x88ccc */
extern char key88cc4;                    /* 0x88cc4 */
extern char key88cc5;                    /* 0x88cc5 */
extern char key88cc6;                    /* 0x88cc6 */
extern char key88cc7;                    /* 0x88cc7 */
extern int ctl775cc;                     /* 0x775cc */
extern int ctl77558;                     /* 0x77558 */
extern int ctl774e4;                     /* 0x774e4 */
extern short ctl775d8;                   /* 0x775d8 */
extern short ctl775dc;                   /* 0x775dc */
extern short ctl775d6;                   /* 0x775d6 */
extern short ctl775da;                   /* 0x775da */
extern int cup_offset;                   /* 0x7ecb4: 0 for the regular cups, 3 for those of the bonus pack; added to race_cup */
extern char cfgname[];                   /* 0x7c0d8 */
extern char cfg7ee1c[0x492];             /* 0x7ee1c */
extern short cfg7ee2a;                   /* 0x7ee2a */
extern char cfg7b6d8[0x18];              /* 0x7b6d8 */
extern char cfg77128[0x630];             /* 0x77128 */
#pragma aux cfg77128 "_cfg77128w"
extern short sfxon;                      /* 0x7ee4e */
extern struct voice voices[27];          /* 0x7a9c8 */
extern short voicebusy;                  /* 0x88c62 */
extern int duck_shoot;                   /* 0x7ec74: the game is WACKY DUCK SHOOT (main_menu, row 4) */
extern short myplayer;                   /* 0x88b96 */
extern int countplays;                   /* 0x7ecd0 */
extern short joy_skip;                   /* 0x88c8a */
extern short sfxready;                   /* 0x7ee4c */
extern short joyfound;                   /* 0x88c74 */
extern short v7ee4a;                     /* 0x7ee4a */
extern short v7ee44;                     /* 0x7ee44 */
extern int musicready;                   /* 0x7ed4c */
extern int sfxsoft;                      /* 0x7ed48 */
extern int musiccard;                    /* 0x77408 */
extern int musicaddr;                    /* 0x77420 */
extern int musicvol;                     /* 0x7742c */
extern int fxcard;                       /* 0x77404 */
extern int fxvoices;                     /* 0x77414 */
extern int fxbits;                       /* 0x77418 */
extern int fxvol;                        /* 0x77428 */
extern char fxdevice[];                  /* 0x7ecfc */
extern short joy_xbit;                   /* 0x88be4 */
extern short joy_ybit;                   /* 0x88be6 */
extern short joy_bits;                   /* 0x88be8 */
extern struct datent datdir[];           /* 0x65080 */
extern short datidx;                     /* 0x88b00 */
extern FILE *datfile;                    /* 0x7d584 */
extern char *voicedata;                  /* 0x7eb14 */
extern char *gigdata;                    /* 0x7d5c4 */
extern char *gigs[7];                    /* 0x6a490 */

/* ---- places.c */

extern FILE *errlog;                     /* 0x7eb64 */
extern unsigned track;                   /* 0x7e728 */
extern int trk7ebc8;                     /* 0x7ebc8 */
extern int trk7ec44;                     /* 0x7ec44 */
extern int trk7ebc4;                     /* 0x7ebc4 */
extern int trk7ec40;                     /* 0x7ec40 */
extern struct kart karts[];              /* 0x68410 */
extern struct kart *curkart;             /* 0x7d5b0 */
extern int curpos;                       /* 0x7d5d4 */
extern short *map;                       /* 0x7d5fc */
extern short *mapp;                      /* 0x7d5e0 */
extern short view_x;                     /* 0x88b0a */
extern short view_y;                     /* 0x88b0e */
extern short v88c6e;                     /* 0x88c6e */
extern short v88c72;                     /* 0x88c72 */
extern short v88c76;                     /* 0x88c76 */
extern short v88ca2;                     /* 0x88ca2 */
extern short v88ca6;                     /* 0x88ca6 */
extern short v88c6a;                     /* 0x88c6a */
extern short cur_player;                 /* 0x88b7e: the player being handled, 0 or 1: who chooses in the menus, whose view is drawn in a race */
extern int v7d898;                       /* 0x7d898 */
extern int v7d860;                       /* 0x7d860 */
extern int v7d840;                       /* 0x7d840 */
extern struct player players[];          /* 0x6aa90 */
extern struct kart *kart7d5bc;           /* 0x7d5bc */
extern struct kart *kart7d5c0;           /* 0x7d5c0 */
extern int v7d998;                       /* 0x7d998 */
extern short race_class;                 /* 0x88bb2: 1 amateur, 2 pro, 3 champion, 4 time trial (classes_menu; KID MODE makes it 1) */
extern struct face faces[];              /* 0x73c08 */
extern short nplayers;                   /* 0x88c40 */
extern short curcell;                    /* 0x88bb4 */
extern short ncells;                     /* 0x88ba2 */
extern short nlaps;                      /* 0x88b9c */
extern short finished;                   /* 0x88c60 */
extern int racetime;                     /* 0x7e71c */
extern int lastlap;                      /* 0x7e718 */
extern int laptimes[];                   /* 0x7d358 */

/* ---- race_screen.c */

extern char driver_names[][12];          /* 0x7d228: the names of the eight drivers */
extern short v88ca0;                     /* 0x88ca0 */
extern short v88bde;                     /* 0x88bde */
extern short v7eb80;                     /* 0x7eb80 */
extern int v7ec7c;                       /* 0x7ec7c */
extern char *img7eb5c;                   /* 0x7eb5c */
extern char *img7eb3c;                   /* 0x7eb3c */
extern char *img7d83c;                   /* 0x7d83c */
extern char *img7eb60;                   /* 0x7eb60 */
extern char *img7d814;                   /* 0x7d814 */
extern char *img7d810;                   /* 0x7d810 */
extern struct rec14 rec7c208[];          /* 0x7c208 */
extern short v88b72;                     /* 0x88b72 */
extern short v88c8e;                     /* 0x88c8e */
extern short pcx_skip;                   /* 0x88b4a: added to the page's address after each row by pcx_blit; always 0 */
extern short v88bf4;                     /* 0x88bf4 */
extern short v88b78;                     /* 0x88b78 */
extern short v88c38;                     /* 0x88c38 */
extern short v7eb82;                     /* 0x7eb82 */
extern volatile char key88ccd;           /* 0x88ccd */
extern char *pal7d850;                   /* 0x7d850 */
extern char *p6a97c;                     /* 0x6a97c */
extern char *pcx_src;                    /* 0x7d714: the packed picture that pcx_blit and pcx_tiles read */
extern char *p7d718;                     /* 0x7d718 */
extern char arr79a28[];                  /* 0x79a28 */
extern char *p7d86c;                     /* 0x7d86c */
extern char *anidata;                    /* 0x7ea90 */
extern int anidope;                      /* 0x7ead8 */
extern int anitimer;                     /* 0x7ed24 */
extern int anikick;                      /* 0x7ed40 */
extern int aniphase;                     /* 0x7eaf4 */
extern int aniframe;                     /* 0x7eb18 */
extern int ani7eb0c;                     /* 0x7eb0c */
extern int ani7ea98;                     /* 0x7ea98 */
extern int ani7ea8c;                     /* 0x7ea8c */
extern int ani7ea94;                     /* 0x7ea94 */
extern int anistart;                     /* 0x7ea80 */
extern char *anip1;                      /* 0x7eb34 */
extern char *anip2;                      /* 0x7eb30 */
extern int ani7ea9c;                     /* 0x7ea9c */

/* ---- sprites.c */

extern char *wfont;                      /* 0x7d6c0 */
extern char *ajdata;                     /* 0x7d70c */
extern char *pufdata;                    /* 0x7d6c4 */
extern char *handledata;                 /* 0x7d6cc */
extern char *lapdata;                    /* 0x7d834 */
extern char *hogdata;                    /* 0x7d748 */
extern char *sparkdata;                  /* 0x7eb38 */
extern char *ofont;                      /* 0x7d6bc */
extern char *ofont2;                     /* 0x7ea7c */
extern char *ofont3;                     /* 0x7d6d4 */
extern char *genef;                      /* 0x7eb50 */
extern char *crackdata;                  /* 0x7eb1c */
extern char *icons;                      /* 0x7ea88 */
extern char *pointer_left[];             /* 0x6a518: the four pictures of the pointer left of a menu */
extern char *sp6a538[];                  /* 0x6a538 */
extern char *sp6a548[];                  /* 0x6a548 */
extern char *sp6a778[];                  /* 0x6a778 */
extern char *sp6a878[];                  /* 0x6a878 */
extern char *sp6a888[];                  /* 0x6a888 */
extern char *sp7b210[];                  /* 0x7b210 */
extern char *sp7c0b0[];                  /* 0x7c0b0 */
extern char *sp7c1d8[];                  /* 0x7c1d8 */
extern char *sp6e410[];                  /* 0x6e410 */
extern char *sp6e440[];                  /* 0x6e440 */
extern char *sp7c800[];                  /* 0x7c800 */
extern char *sp7d6d8[];                  /* 0x7d6d8 */
extern char *ic7ea84;                    /* 0x7ea84 */
extern char *hm7d740;                    /* 0x7d740 */
extern char *hm7d73c;                    /* 0x7d73c */
extern char *hm7d738;                    /* 0x7d738 */
extern char *hm7d734;                    /* 0x7d734 */
extern char *hm7d730;                    /* 0x7d730 */
extern char *hm7d72c;                    /* 0x7d72c */
extern char *hm7d724;                    /* 0x7d724 */
extern char *hm7d720;                    /* 0x7d720 */
extern char *hm7d71c;                    /* 0x7d71c */
extern char *hm7d728;                    /* 0x7d728 */
extern char *lp6e720;                    /* 0x6e720 */
extern char *lp6e724;                    /* 0x6e724 */
extern char *lp7d804;                    /* 0x7d804 */
extern char *gn7eb24;                    /* 0x7eb24 */
extern char *gn7eb28;                    /* 0x7eb28 */
extern char *gn7eb2c;                    /* 0x7eb2c */
extern char *gn7eb40;                    /* 0x7eb40 */
extern char *gn7eb44;                    /* 0x7eb44 */
extern char *gn7eb48;                    /* 0x7eb48 */
extern char *gn7c7f0;                    /* 0x7c7f0 */
extern char *gn7c7f4;                    /* 0x7c7f4 */
extern char *gn7c7f8;                    /* 0x7c7f8 */
extern char *gn7c7fc;                    /* 0x7c7fc */
extern char *gn7eae8;                    /* 0x7eae8 */
extern char *gn7c528;                    /* 0x7c528 */
extern char *gn7c52c;                    /* 0x7c52c */
extern char *gn7eae4;                    /* 0x7eae4 */
extern short nsprattr;                   /* 0x88b82 */
extern char sprattr[];                   /* 0x72998 */
extern struct ent ents[9];               /* 0x73938 */
extern short nents;                      /* 0x88b8e */
extern short *p7d838;                    /* 0x7d838 */
extern short *p7d764;                    /* 0x7d764 */
extern int v7d878;                       /* 0x7d878 */
extern short *tab6e470[];                /* 0x6e470 */
extern short *tab6e560[];                /* 0x6e560 */
extern int v7d338[];                     /* 0x7d338 */
extern short v88c68;                     /* 0x88c68 */
extern short v88c2e;                     /* 0x88c2e */
extern short v88c10;                     /* 0x88c10 */
extern char *sfont[];                    /* 0x6a4c8 */
extern char border;                      /* 0x88ce8 */
extern char ink;                         /* 0x88ce9 */

/* ---- input.c */

extern short joy_cx;                     /* 0x88b5c */
extern short joy_cy;                     /* 0x88b5e */
extern short joy_lim_l;                  /* 0x88b52 */
extern short joy_lim_r;                  /* 0x88b3c */
extern short joy_lim_u;                  /* 0x88b3e */
extern short joy_lim_d;                  /* 0x88b48 */
extern volatile int ticks3;              /* 0x7ea74 */
extern int v7edbc;                       /* 0x7edbc */
extern volatile char last_scan;          /* 0x88cd0: the last scancode of the keyboard, 0x80 added when released */
extern int v7ebc0;                       /* 0x7ebc0 */
extern int v7ebb0;                       /* 0x7ebb0 */
extern char v7b6dc;                      /* 0x7b6dc */
extern char v7b6dd;                      /* 0x7b6dd */
extern int v7ed34;                       /* 0x7ed34 */
extern int byte_timeout;                 /* 0x7ed20: ticks that net_recv waits for a byte */
extern int noise_timeout;                /* 0x7ed1c: ticks of noise after which net_recv gives up */
extern int oldkbd_off;                   /* 0x7d58c */
extern short oldkbd_seg;                 /* 0x7d5a4 */
extern unsigned char chat_out;           /* 0x88cf3: the second byte for net_key: in menus 1 asks for the chat, in a race the giggle 1..6 */
extern unsigned char keys_out;           /* 0x88cf0: this computer's keys for net_key: bits KEYS_ and NET_ in src/game/defs.h */
extern unsigned char keys_in;            /* 0x88cef: the other computer's keys, from net_key */

/* ---- menu.c */

extern short menu_kind;                  /* 0x88bb0: which menu it is (MENU_ in src/game/defs.h): where the pointer starts, whether the mowers drive, what Esc does */
extern short mower_choice;               /* 0x88b86: where the pointer starts in menu kind 5; 1 from the start, and no menu has that kind */
extern short race_cup;                   /* 0x88bb6: 1 bronze, 2 silver, 3 gold wheels */
extern short main_choice;                /* 0x88bb8: the row chosen in the main menu, where its pointer starts the next time */
extern short menu_choice;                /* 0x88c80: the row where the pointer of menu() starts; its callers keep the row chosen here too */
extern short v88c28;                     /* 0x88c28 */
extern short chat_in;                    /* 0x88cf2: the other computer's chat_out */
extern short box_h;                      /* 0x88bee: height of a menu's box in a race, for what is behind it */
extern short box_x;                      /* 0x88bf0: its left side */
extern short box_y;                      /* 0x88bf2: its top */
extern short box_w;                      /* 0x88c00: its width */
extern char key_down;                    /* 0x88cd2 */
extern char key_up;                      /* 0x88cdb */
extern char key_select;                  /* 0x88cce */
extern char v7b6d9;                      /* 0x7b6d9 */
extern char v7b6db;                      /* 0x7b6db */
extern int esc_pressed;                  /* 0x7ecc0: set by menu() from last_scan == 1 (Esc), or from bit 0x40 of the other computer's keys */
extern int net_calls;                    /* 0x7ecc4: exchanges in this menu, up to 2: the first waits longer for an answer */
extern int baud_shown;                   /* 0x7ecac: the baud menu is open: BOTH SIDES MUST USE SAME RATE */
extern int idle_frames;                  /* 0x7ed0c: menu frames without a key; at 500 the main menu starts a demo */
extern int frame_start;                  /* 0x7ea70: ticks at the start of a frame, for the wait at its end */
extern int keys_one;                     /* 0x7d8ac: player one's key table */
extern int player_keys;                  /* 0x7d8a4: the key table that buttons_poll reads: keys_one or keys_two */
extern char *main_pal;                   /* 0x7d85c: the palette that menus, races and results fade in with */
extern char *screen0;                    /* 0x6a978: the first of the picture buffers that pcx_load fills */
extern char *screen2;                    /* 0x6a980: the third of the picture buffers; its place 0x6400 keeps what is behind a menu in a race */
extern char *pointer_right[];            /* 0x6a528: the four pictures of the pointer right of a menu */
extern char menu_text[];                 /* 0x7bc3c: the text of a menu's rows, 0x3c bytes each: row 1 is at 0 (ROW in src/game/defs.h) */
extern short v88c7c;                     /* 0x88c7c */
extern short v88c7a;                     /* 0x88c7a */
extern short v88c54;                     /* 0x88c54 */
extern short v7e794;                     /* 0x7e794 */
extern short v88b84;                     /* 0x88b84 */
extern short w7e730[];                   /* 0x7e730 */
extern short w7e584[];                   /* 0x7e584 */
extern short w7e8c4[];                   /* 0x7e8c4 */
extern int v7ed08;                       /* 0x7ed08 */
extern int v7ea5c;                       /* 0x7ea5c */
extern short race_engine_s;              /* 0x7ea58: race_engine as a short */
extern short v7ecb0;                     /* 0x7ecb0 */
extern short v88c04;                     /* 0x88c04 */
extern short v88c06;                     /* 0x88c06 */
extern short v88b7a;                     /* 0x88b7a */
extern int v7eca4;                       /* 0x7eca4 */
extern char menu_rows[][0x3c];           /* 0x7bc00: the same rows as an array that starts at row 0 */
extern short detail_full;                /* 0x7ee58: the detail level for a whole screen: 1 high, 2 medium, 3 low */
extern short detail_split;               /* 0x774de: the detail level for a split screen: 1 high, 2 medium, 3 low */
extern short escaped;                    /* 0x88b9e: a menu was left with Esc; main_menu also uses it as an index of cfgs */
extern short detail_lvl;                 /* 0x88c20 */
extern int link_baud;                    /* 0x7ebd4: the speed of the serial port, 9600 to 57600 */
extern int link_edition;                 /* 0x7ec9c: the lower edition of two linked computers */
extern int edition;                      /* 0x7eca0: 1 shareware, 2 registered, 3 registered and upgraded */
extern int kid_mode;                     /* 0x7edb0: set by KID MODE in the class menu: slow engines, three laps */
extern int records_engine;               /* 0x7ecb8: the engines whose records are loaded (records_load) */

/* ---- race_setup.c */

extern short order_a[];                  /* 0x7d7cc */
extern short order_b[];                  /* 0x7d7e0 */
extern short v70720[];                   /* 0x70720 */
extern struct trkline trklines[];        /* 0x72350 */
#pragma aux trklines "_arr72350"
extern struct trkline *v7d7f8;           /* 0x7d7f8 */
extern short v88c4e;                     /* 0x88c4e */
extern short v88c50;                     /* 0x88c50 */
extern short v88c52;                     /* 0x88c52 */
extern int v7d6c8;                       /* 0x7d6c8 */
extern int v7d868;                       /* 0x7d868 */
extern int v7d87c;                       /* 0x7d87c */
extern int v7d884;                       /* 0x7d884 */
extern int v7d888;                       /* 0x7d888 */
extern char arr7bba0[];                  /* 0x7bba0 */
extern char sp7b2d0b[];                  /* 0x7b2d0 */
extern char sp7b324b[];                  /* 0x7b324 */
extern char sp7b374b[];                  /* 0x7b374 */
extern char sp7b418b[];                  /* 0x7b418 */
extern char sp7b448b[];                  /* 0x7b448 */
extern char sp7b4d8b[];                  /* 0x7b4d8 */
extern char sp7b518b[];                  /* 0x7b518 */
extern short v88bd0;                     /* 0x88bd0 */
extern short v88b88;                     /* 0x88b88 */
extern short v88bd6;                     /* 0x88bd6 */
extern short v88c90;                     /* 0x88c90 */
extern int v7ed98;                       /* 0x7ed98 */
extern int v7ec80;                       /* 0x7ec80 */
extern int v7eb00;                       /* 0x7eb00 */
extern char *v7eb54;                     /* 0x7eb54 */
extern char placeic_c[];                 /* 0x6e6ec */
#pragma aux placeic_c "_arr6e6ec"
extern char datdir_c[];                  /* 0x65080 */
#pragma aux datdir_c "_datdir"
extern char songs_c[];                   /* 0x7c530 */
#pragma aux songs_c "_arr7c530"

/* ---- race_menus.c */

extern int v7c658;                       /* 0x7c658 */
extern int v7ecf0;                       /* 0x7ecf0 */
extern int v7e574;                       /* 0x7e574 */
extern short dac_first;                  /* 0x88b1e */
extern short dac_count;                  /* 0x88b10 */
extern short v88c58;                     /* 0x88c58 */
extern char v88cec;                      /* 0x88cec */
extern char *pal7d84c;                   /* 0x7d84c */
extern char p6aaae[];                    /* 0x6aaae */
extern int v684e0;                       /* 0x684e0 */
extern int v685e4;                       /* 0x685e4 */
extern char str7c854[];                  /* 0x7c854 */
extern char str7c890[];                  /* 0x7c890 */
extern char str7c8cc[];                  /* 0x7c8cc */
extern char *pal7d848;                   /* 0x7d848 */
extern short v88c96;                     /* 0x88c96 */
extern int v7ece0;                       /* 0x7ece0 */
extern char cls_name[];                  /* 0x6aa40 */

/* ---- car_select.c */

extern int v7ecc8;                       /* 0x7ecc8 */
extern short *tab6e5b0[];                /* 0x6e5b0 */
extern int hits_target;                  /* 0x7eda0 */
extern char v7b6df[];                    /* 0x7b6df */
extern short cfg7712c;                   /* 0x7712c */
extern char *v7d854;                     /* 0x7d854 */
extern char menu_rows_v[][0x3c];         /* 0x7bc00: menu_rows under another type */
#pragma aux menu_rows_v "_menu_rows"
extern short duck_shoot_s;               /* 0x7ec74: duck_shoot as a short */
#pragma aux duck_shoot_s "_duck_shoot"
extern short v7ec6c;                     /* 0x7ec6c */
extern short v7ec70;                     /* 0x7ec70 */
extern char tbl77758[];                  /* 0x77758 */
extern char *v7d8a8;                     /* 0x7d8a8 */
extern char ctl_names77432[];            /* 0x77432 */
extern short cfg77128w;                  /* 0x77128 */
extern short cfg7712a;                   /* 0x7712a */
extern short menu_fade;                  /* 0x88bda: 1 when the next menu has to fade in; the `fade` of menu() */

/* ---- scores.c */

extern int v7ed5c;                       /* 0x7ed5c */

/* ---- link.c */

extern struct comport comports[];        /* 0x77240 */
extern int v7ec50;                       /* 0x7ec50 */
extern char modemdial[];                 /* 0x771bc */
extern char phone[];                     /* 0x7ebdc */
extern short w88c98;                     /* 0x88c98 */
extern short w88c9a;                     /* 0x88c9a */
extern short w88bce;                     /* 0x88bce */
extern short w88c08;                     /* 0x88c08 */
extern int v7ec5c;                       /* 0x7ec5c */
extern int v7ec58;                       /* 0x7ec58 */
extern int v7ec60;                       /* 0x7ec60 */
extern int v7ec90;                       /* 0x7ec90 */
extern int v7ec68;                       /* 0x7ec68 */

/* ---- main_menu.c */

extern int v7eb08;                       /* 0x7eb08 */
extern int v7eaf8;                       /* 0x7eaf8 */
extern char *p7abc0;                     /* 0x7abc0 */
extern int v7e724;                       /* 0x7e724 */
extern char credits[][0x2c];             /* 0x632f0 */
extern struct cbox cboxes[];             /* 0x7b198 */
extern int v7ed9c;                       /* 0x7ed9c */
extern short w88cb8;                     /* 0x88cb8 */
extern struct cfgp cfgs[];               /* 0x774e4 */
#pragma aux cfgs "_ctl774e4"
extern struct pbook pbook[];             /* 0x77284 */
extern int cfg77174;                     /* 0x77174 */
extern int cfg77178;                     /* 0x77178 */
extern int v7ebb4;                       /* 0x7ebb4 */
extern int v7ebd0;                       /* 0x7ebd0 */
extern int v7ebd8;                       /* 0x7ebd8 */
extern short v88bd4;                     /* 0x88bd4 */
extern short v88c1e;                     /* 0x88c1e */
extern short optmap;                     /* 0x775d0 */
extern short optclock;                   /* 0x775d2 */
extern short optspeed;                   /* 0x775d4 */
extern char *v7d708;                     /* 0x7d708 */
extern char str7c908[];                  /* 0x7c908 */
extern char str7c944[];                  /* 0x7c944 */

/* ---- karts.c */

extern char *v7eb20;                     /* 0x7eb20 */
extern char *v7eb4c;                     /* 0x7eb4c */
extern int v7eda4;                       /* 0x7eda4 */
extern struct ent *v7d7f4;               /* 0x7d7f4 */
extern char entname[];                   /* 0x6a508 */
extern short v88bea;                     /* 0x88bea */
extern short lx0;                        /* 0x88ba4 */
extern short ly0;                        /* 0x88bc2 */
extern short lx1;                        /* 0x88ba6 */
extern short ly1;                        /* 0x88bc4 */
extern short *linep;                     /* 0x7ed10 */
extern short v88b68;                     /* 0x88b68 */
extern short v88b6a;                     /* 0x88b6a */
extern short v88bae;                     /* 0x88bae */
extern int probe_x;                      /* 0x7d7a4 */
extern int probe_y;                      /* 0x7d7a8 */
extern int surf_class;                   /* 0x7e568 */
extern struct player *v7d800;            /* 0x7d800 */
extern struct shot shots[61];            /* 0x7f2b0 */
#pragma aux shots "_arr7f2b0"
extern struct shot *v7d874;              /* 0x7d874 */
extern int tb7b448[][2];                 /* 0x7b448 */
extern struct kart *v7d5ac;              /* 0x7d5ac */
extern short v88b02;                     /* 0x88b02 */
extern int tb7b518[][2];                 /* 0x7b518 */
extern short v88b90;                     /* 0x88b90 */
extern short v88b92;                     /* 0x88b92 */
extern short v88c44;                     /* 0x88c44 */
extern short v88b8c;                     /* 0x88b8c */
extern short v88b98;                     /* 0x88b98 */
extern int tb7b4d8[];                    /* 0x7b4d8 */
extern int tb7b508[];                    /* 0x7b508 */
extern struct crec crecs[];              /* 0x79a28 */
#pragma aux crecs "_arr79a28"
extern short v88c12;                     /* 0x88c12 */
extern short v88c3c;                     /* 0x88c3c */
extern short v88bf6;                     /* 0x88bf6 */
extern short v88c8c;                     /* 0x88c8c */
extern short v88c42;                     /* 0x88c42 */
extern short v88c32;                     /* 0x88c32 */
extern short v88c1a;                     /* 0x88c1a */
extern short v88bfc;                     /* 0x88bfc */
extern short v88bfe;                     /* 0x88bfe */
extern short v88c9e;                     /* 0x88c9e */
extern struct sndrec18 s7a9dc[];         /* 0x7a9dc */
extern struct sndrec10 s7b100[];         /* 0x7b100 */
extern int tb7b418[][2];                 /* 0x7b418 */
extern short tb80ae8[];                  /* 0x80ae8 */
extern int v7e56c;                       /* 0x7e56c */
extern int v7e570;                       /* 0x7e570 */
extern int v7d614;                       /* 0x7d614 */
extern int v7d5e4;                       /* 0x7d5e4 */
extern int vec_k;                        /* 0x7d608 */
extern int vec_x;                        /* 0x7d5f8 */
extern int vec_y;                        /* 0x7d5f4 */
extern int v7d678;                       /* 0x7d678 */
extern int v7d61c;                       /* 0x7d61c */
extern int v7d5ec;                       /* 0x7d5ec */
extern int v7d618;                       /* 0x7d618 */
extern int v7d5e8;                       /* 0x7d5e8 */
extern int v7d768;                       /* 0x7d768 */
extern int v7d76c;                       /* 0x7d76c */
extern int v7d798;                       /* 0x7d798 */
extern int v7d79c;                       /* 0x7d79c */
extern int *v7d690;                      /* 0x7d690 */
extern char *v7d6a0;                     /* 0x7d6a0 */
extern short vec_kx;                     /* 0x7d610 */
extern short vec_ky;                     /* 0x7d620 */
extern short v88b94;                     /* 0x88b94 */
extern short v88bd8;                     /* 0x88bd8 */
extern struct surf surfs[];              /* 0x741f8 */
extern struct surf *v7d89c;              /* 0x7d89c */
extern struct surf *v7d8a0;              /* 0x7d8a0 */
extern short tbl7e730[];                 /* 0x7e730 */
extern int v7eb9c;                       /* 0x7eb9c */
extern char *v7eb04;                     /* 0x7eb04 */
extern short v88bc0;                     /* 0x88bc0 */
extern int v7d824;                       /* 0x7d824 */
extern int v7d828;                       /* 0x7d828 */
extern int v7d82c;                       /* 0x7d82c */
extern int v7d830;                       /* 0x7d830 */

/* ---- projection.c */

extern char str7d7b8[];                  /* 0x7d7b8 */
extern char str7d770[];                  /* 0x7d770 */
extern short v88b20;                     /* 0x88b20 */
extern short v88b22;                     /* 0x88b22 */
extern int v7d670;                       /* 0x7d670 */
extern int v7d674;                       /* 0x7d674 */
extern int tbl6e858[];                   /* 0x6e858 */
extern short v88be0;                     /* 0x88be0 */
extern struct sprset *sets;              /* 0x7d868 */
#pragma aux sets "_v7d868"
extern short v88bfa;                     /* 0x88bfa */
extern int swap_n;                       /* 0x7d864 */
extern struct crec *swap_tmp;            /* 0x7d894 */
extern struct crec *swap_a;              /* 0x7d88c */
extern struct crec *swap_b;              /* 0x7d880 */
extern struct carv carv[];               /* 0x68400 */
#pragma aux carv "_arr68400"
extern short v88c16;                     /* 0x88c16 */
extern short v88c18;                     /* 0x88c18 */
extern short v88c2a;                     /* 0x88c2a */
extern short v88c2c;                     /* 0x88c2c */
extern short v88ca8;                     /* 0x88ca8 */
extern int tb6b7f8[];                    /* 0x6b7f8 */
extern short tb6bd00[];                  /* 0x6bd00 */
extern char *gnspr[];                    /* 0x7c7f0 */
#pragma aux gnspr "_gn7c7f0"
extern struct attr attrs[];              /* 0x72998 */
#pragma aux attrs "_sprattr"
extern int v7d5d0;                       /* 0x7d5d0 */
extern short *tab6e600[];                /* 0x6e600 */
extern short v88c5e;                     /* 0x88c5e */
extern short v88c4a;                     /* 0x88c4a */
extern short v88c4c;                     /* 0x88c4c */
extern int v7eba8;                       /* 0x7eba8 */
extern char *lights[];                   /* 0x7eb40 */
#pragma aux lights "_gn7eb40"
extern int tb7b328[];                    /* 0x7b328 */
extern int tb7b2d8[];                    /* 0x7b2d8 */
extern int v7e72c;                       /* 0x7e72c */

/* ---- files.c */

extern char *screen0_s[];                /* 0x6a978: screen0 under another type */
#pragma aux screen0_s "_screen0"
extern char gam7eabc[2][14];             /* 0x7eabc */
#pragma aux gam7eabc "_arr7eabc"
extern char gam7eaa0[2][14];             /* 0x7eaa0 */
#pragma aux gam7eaa0 "_arr7eaa0"
extern char gam6a4e0[];                  /* 0x6a4e0 */
#pragma aux gam6a4e0 "_arr6a4e0"
extern char str7d784[];                  /* 0x7d784 */
extern short v88b60;                     /* 0x88b60 */
extern short v88b5a;                     /* 0x88b5a */
extern short v88b4e;                     /* 0x88b4e */
extern short v88b4c;                     /* 0x88b4c */
extern char *v7d80c;                     /* 0x7d80c */
extern char *v7d820;                     /* 0x7d820 */
extern short v88b7c;                     /* 0x88b7c */
extern char *v7eb58;                     /* 0x7eb58 */
extern char *v7d99c;                     /* 0x7d99c */
extern char *v7d75c;                     /* 0x7d75c */
extern int v7d604;                       /* 0x7d604 */
extern struct rdrec rd7ee0c;             /* 0x7ee0c */
#pragma aux rd7ee0c "_arr7ee0c"
extern char str7eb6c[];                  /* 0x7eb6c */
#pragma aux str7eb6c "_arr7eb6c"
extern char str6a4b8[];                  /* 0x6a4b8 */
#pragma aux str6a4b8 "_arr6a4b8"
extern char sin7ad88[0x6c][8];           /* 0x7ad88 */
#pragma aux sin7ad88 "_arr7ad88"
extern char *v7d870;                     /* 0x7d870 */
extern char *tiles_base;                 /* 0x7d64c */
extern char *tilemap;                    /* 0x7d6a4 */
extern int v7d648;                       /* 0x7d648 */
extern int *v7d688;                      /* 0x7d688 */
extern short *v7ed14;                    /* 0x7ed14 */
extern short v88ba0;                     /* 0x88ba0 */
extern struct kartset kartsets[];        /* 0x7d8b4 */
#pragma aux kartsets "_arr7d8b4"
extern short *v7d844;                    /* 0x7d844 */
extern short *kartfr[][20];              /* 0x6e470 */
#pragma aux kartfr "_tab6e470"
extern int a7d838x;                      /* 0x7d838 */
#pragma aux a7d838x "_p7d838"
extern char arr802cc[];                  /* 0x802cc */
#pragma aux arr802cc "_arr802cc"
extern char arr7faca[];                  /* 0x7faca */
#pragma aux arr7faca "_arr7faca"
extern char arr7b548[];                  /* 0x7b548 */
#pragma aux arr7b548 "_arr7b548"
extern char *v7d660;                     /* 0x7d660 */
extern int v7d640;                       /* 0x7d640 */
extern int v7d658;                       /* 0x7d658 */
extern int v7d600;                       /* 0x7d600 */
extern int v7d628;                       /* 0x7d628 */
extern int a6a0;                         /* 0x7d6a0 */
#pragma aux a6a0 "_v7d6a0"
extern int a660;                         /* 0x7d660 */
#pragma aux a660 "_v7d660"
extern int a6a4;                         /* 0x7d6a4 */
#pragma aux a6a4 "_v7d6a4"
extern int a844;                         /* 0x7d844 */
#pragma aux a844 "_v7d844"
extern int a75c;                         /* 0x7d75c */
#pragma aux a75c "_v7d75c"
extern int a69c;                         /* 0x7d69c */
#pragma aux a69c "_v7d69c"
extern int a698;                         /* 0x7d698 */
#pragma aux a698 "_v7d698"
extern int a750;                         /* 0x7d750 */
#pragma aux a750 "_v7d750"
extern short v88b80;                     /* 0x88b80 */

/* ---- drivers.c */

extern int v7d5c8;                       /* 0x7d5c8 */
extern int v7d5cc;                       /* 0x7d5cc */
extern short v88b38;                     /* 0x88b38 */
extern short v88b3a;                     /* 0x88b3a */
extern short v88b50;                     /* 0x88b50 */
extern char *dac_src;                    /* 0x7d744 */
extern char *v7d758;                     /* 0x7d758 */
extern char *v7d6d0;                     /* 0x7d6d0 */
extern short v88c0e;                     /* 0x88c0e */
extern short dirfr7d328[];               /* 0x7d328 */
#pragma aux dirfr7d328 "_arr7d328"
extern short v88c30;                     /* 0x88c30 */
extern short dirtab706a0[][8];           /* 0x706a0 */
#pragma aux dirtab706a0 "_arr706a0"
extern int i7ec6c;                       /* 0x7ec6c */
#pragma aux i7ec6c "_v7ec6c"
extern int v7edb4;                       /* 0x7edb4 */
extern short v88c24;                     /* 0x88c24 */
extern short v7e85c;                     /* 0x7e85c */
extern short v88c9c;                     /* 0x88c9c */
extern short v88c5c;                     /* 0x88c5c */
extern short v88c3a;                     /* 0x88c3a */
extern short v88c5a;                     /* 0x88c5a */
extern short v88c36;                     /* 0x88c36 */
extern int kd7b4d8[][2];                 /* 0x7b4d8 */
#pragma aux kd7b4d8 "_tb7b4d8"
extern int kd7b378[];                    /* 0x7b378 */
#pragma aux kd7b378 "_arr7b378"
extern int kd7b238[][2];                 /* 0x7b238 */
#pragma aux kd7b238 "_arr7b238"
extern int i7d610;                       /* 0x7d610 */
#pragma aux i7d610 "_v7d610"
extern int i7d620;                       /* 0x7d620 */
#pragma aux i7d620 "_v7d620"

/* ---- hud.c */

extern char *font6e380[];                /* 0x6e380 */
#pragma aux font6e380 "_arr6e380"
extern int v7c650;                       /* 0x7c650 */
extern char *font7d618[];                /* 0x7d618 */
#pragma aux font7d618 "_arr7d618"
extern struct gigpt gig7b548[];          /* 0x7b548 */
#pragma aux gig7b548 "_arr7b548"
extern short viewer7eb80[];              /* 0x7eb80 */
#pragma aux viewer7eb80 "_v7eb80"
extern int v7eccc;                       /* 0x7eccc */
extern int v7ec88;                       /* 0x7ec88 */
extern int v7ec84;                       /* 0x7ec84 */
extern short v88c48;                     /* 0x88c48 */
extern short v88b66;                     /* 0x88b66 */
extern char str6aa18[];                  /* 0x6aa18 */
#pragma aux str6aa18 "_arr6aa18"
extern char *font7c118[];                /* 0x7c118 */
#pragma aux font7c118 "_arr7c118"
extern char *sp6e6ec[];                  /* 0x6e6ec */
#pragma aux sp6e6ec "_arr6e6ec"

/* ---- results.c */

extern struct standing standings[];      /* 0x799d8 */
#pragma aux standings "_arr799d8"
extern char racename[];                  /* 0x6aa68 */
#pragma aux racename "_arr6aa68"
extern char *font6e350[];                /* 0x6e350 */
#pragma aux font6e350 "_arr6e350"
extern struct hiscore duckfame[4];       /* 0x6e768 */
#pragma aux duckfame "_arr6e768"
extern int v7c64c;                       /* 0x7c64c */
extern int i7ec70;                       /* 0x7ec70 */
#pragma aux i7ec70 "_v7ec70"
extern char *flags7eb24[];               /* 0x7eb24 */
#pragma aux flags7eb24 "_gn7eb24"
extern volatile char ctl_left_v;         /* 0x88cd5: ctl_left as a volatile */
#pragma aux ctl_left_v "_ctl_left"
extern volatile char ctl_right_v;        /* 0x88cdd: ctl_right as a volatile */
#pragma aux ctl_right_v "_ctl_right"
extern volatile char ctl_up_v;           /* 0x88cd6: ctl_up as a volatile */
#pragma aux ctl_up_v "_ctl_up"
extern volatile char ctl_down_v;         /* 0x88cd3: ctl_down as a volatile */
#pragma aux ctl_down_v "_ctl_down"
extern char *v7d858;                     /* 0x7d858 */
extern short v88bec;                     /* 0x88bec */
extern char praise1[][0x28];             /* 0x63d44 */
#pragma aux praise1 "_arr63d44"
extern char praise2[][0x28];             /* 0x63e0c */
#pragma aux praise2 "_arr63e0c"
extern char praise3[][0x28];             /* 0x63ed4 */
#pragma aux praise3 "_arr63ed4"

/* ---- shots.c */

extern unsigned char v88ce0;             /* 0x88ce0 */

/* ---- net.c */

extern int v7ed60;                       /* 0x7ed60 */
extern unsigned char v88cf6;             /* 0x88cf6 */
extern unsigned char v88cf5;             /* 0x88cf5 */
extern short v88cb0;                     /* 0x88cb0 */
extern int v7ed8c;                       /* 0x7ed8c */
extern int v7ed6c;                       /* 0x7ed6c */
extern int v7ed74;                       /* 0x7ed74 */
extern int v7edac;                       /* 0x7edac */
extern int v7edb8;                       /* 0x7edb8 */
extern int v7ed94;                       /* 0x7ed94 */
extern short v88cae;                     /* 0x88cae */
extern short w7ed8c;                     /* 0x7ed8c */
#pragma aux w7ed8c "_v7ed8c"
extern unsigned char v88cf1;             /* 0x88cf1 */
extern unsigned char v88cf4;             /* 0x88cf4 */
extern unsigned char chat_in_b;          /* 0x88cf2: chat_in as a byte */
#pragma aux chat_in_b "_chat_in"
extern int v7ea68;                       /* 0x7ea68 */
extern short v88cac;                     /* 0x88cac */
extern short v88cb2;                     /* 0x88cb2 */
extern char str7d2d8[];                  /* 0x7d2d8 */
#pragma aux str7d2d8 "_arr7d2d8"

/* ---- demo.c */

extern struct demorun demo7d9a0[];       /* 0x7d9a0 */
#pragma aux demo7d9a0 "_arr7d9a0"
extern int v7d994;                       /* 0x7d994 */
extern int v7e564;                       /* 0x7e564 */
extern FILE *v7eb68;                     /* 0x7eb68 */
extern unsigned char v88cca;             /* 0x88cca */
extern struct trialrec trial70730[];     /* 0x70730 */
#pragma aux trial70730 "_arr70730"

/* ---- race.c */

extern short w6aaa6;                     /* 0x6aaa6 */
#pragma aux w6aaa6 "_v6aaa6"
extern short w6aaa8;                     /* 0x6aaa8 */
#pragma aux w6aaa8 "_v6aaa8"
extern int v7ed90;                       /* 0x7ed90 */
extern unsigned char v88cdf;             /* 0x88cdf */
extern short w774e0;                     /* 0x774e0 */
#pragma aux w774e0 "_v774e0"
extern volatile unsigned char last_scan_u; /* 0x88cd0: last_scan as an unsigned */
#pragma aux last_scan_u "_last_scan"
extern volatile unsigned char keys_in_v; /* 0x88cef: keys_in as a volatile */
#pragma aux keys_in_v "_keys_in"
extern int keys_two;                     /* 0x7d8b0: player two's key table on the same computer */
extern int v7ed70;                       /* 0x7ed70 */
extern int v7ed88;                       /* 0x7ed88 */
extern int v7d5dc;                       /* 0x7d5dc */
extern char v7b6e5;                      /* 0x7b6e5 */
extern char v7b6e7;                      /* 0x7b6e7 */
extern char v7b6e9;                      /* 0x7b6e9 */
extern char v7b6eb;                      /* 0x7b6eb */
extern char v7b6ed;                      /* 0x7b6ed */
extern char v7b6ef;                      /* 0x7b6ef */
extern short v88c56;                     /* 0x88c56 */
extern short av7eb80[];                  /* 0x7eb80 */
#pragma aux av7eb80 "_v7eb80"
extern struct rsave rsave774e8[2];       /* 0x774e8 */
#pragma aux rsave774e8 "_arr774e8"
extern int iv7ecb0;                      /* 0x7ecb0 */
#pragma aux iv7ecb0 "_v7ecb0"
extern short v88b62;                     /* 0x88b62 */
extern short v88b64;                     /* 0x88b64 */
extern short w774e2;                     /* 0x774e2 */
#pragma aux w774e2 "_v774e2"
extern int v7ed18;                       /* 0x7ed18 */
extern int v7ed58;                       /* 0x7ed58 */
extern int v7ed54;                       /* 0x7ed54 */
extern int v7ed50;                       /* 0x7ed50 */
extern int v7ea64;                       /* 0x7ea64 */
extern int v7ea6c;                       /* 0x7ea6c */
extern int v7ec4c;                       /* 0x7ec4c */
extern int v7ebac;                       /* 0x7ebac */
extern char key88cd1;                    /* 0x88cd1 */
extern char v88ce1;                      /* 0x88ce1 */
extern short v88c92;                     /* 0x88c92 */
extern short v88c94;                     /* 0x88c94 */
extern int v7c654;                       /* 0x7c654 */
extern unsigned char v7b6e1;             /* 0x7b6e1 */
extern unsigned char v7b6e3;             /* 0x7b6e3 */

/* ---- resources.c */

extern int v7d644;                       /* 0x7d644 */
extern int v7d664;                       /* 0x7d664 */
extern int v7d634;                       /* 0x7d634 */
extern int iv7ec70;                      /* 0x7ec70 */
#pragma aux iv7ec70 "_v7ec70"
extern int iv7ec6c;                      /* 0x7ec6c */
#pragma aux iv7ec6c "_v7ec6c"
extern int ioldkbd_seg;                  /* 0x7d5a4 */
#pragma aux ioldkbd_seg "_oldkbd_seg"
extern char v88cd9;                      /* 0x88cd9 */
extern char v88ce2;                      /* 0x88ce2 */
extern char v88cd7;                      /* 0x88cd7 */
extern char v88cda;                      /* 0x88cda */
extern char v88cd4;                      /* 0x88cd4 */
extern char v88cdc;                      /* 0x88cdc */
extern char kv7b6df;                     /* 0x7b6df */
#pragma aux kv7b6df "_v7b6df"
extern char kv7b6e1;                     /* 0x7b6e1 */
#pragma aux kv7b6e1 "_v7b6e1"
extern char kv7b6e3;                     /* 0x7b6e3 */
#pragma aux kv7b6e3 "_v7b6e3"
extern short w88c46;                     /* 0x88c46 */
#pragma aux w88c46 "_v88c46"
extern short v88caa;                     /* 0x88caa */
extern char v88c46;                      /* 0x88c46 */
extern char songs7c530[][14];            /* 0x7c530 */
#pragma aux songs7c530 "_arr7c530"
extern int v7ebb8;                       /* 0x7ebb8 */
extern char *menusongs[];                /* 0x7c648 */
#pragma aux menusongs "_menusong"

/* ---- startup.c */

extern char *A_voicedata;                /* 0x7eb14 */
#pragma aux A_voicedata "_voicedata"
extern char *A_enginedata;               /* 0x7eb10 */
#pragma aux A_enginedata "_enginedata"
extern char *A_sfx2data;                 /* 0x7eaec */
#pragma aux A_sfx2data "_sfx2data"
extern char *A_gigdata;                  /* 0x7d5c4 */
#pragma aux A_gigdata "_gigdata"
extern char *A_sfxdata;                  /* 0x7eae0 */
#pragma aux A_sfxdata "_sfxdata"
extern char *A_v7d750;                   /* 0x7d750 */
#pragma aux A_v7d750 "_v7d750"
extern char *A_v7d708;                   /* 0x7d708 */
#pragma aux A_v7d708 "_v7d708"
extern char *A_map;                      /* 0x7d5fc */
#pragma aux A_map "_map"
extern char *A_pal7d848;                 /* 0x7d848 */
#pragma aux A_pal7d848 "_pal7d848"
extern char *A_pal7d84c;                 /* 0x7d84c */
#pragma aux A_pal7d84c "_pal7d84c"
extern char *A_pal7d850;                 /* 0x7d850 */
#pragma aux A_pal7d850 "_pal7d850"
extern char *A_v7d858;                   /* 0x7d858 */
#pragma aux A_v7d858 "_v7d858"
extern char *A_screen0;                  /* 0x6a978: screen0, as mem_alloc writes it */
#pragma aux A_screen0 "_screen0"
extern char *A_p6a97c;                   /* 0x6a97c */
#pragma aux A_p6a97c "_p6a97c"
extern char *A_p6a980;                   /* 0x6a980 */
#pragma aux A_p6a980 "_screen2"
extern char *A_icons;                    /* 0x7ea88 */
#pragma aux A_icons "_icons"
extern char *A_hogdata;                  /* 0x7d748 */
#pragma aux A_hogdata "_hogdata"
extern char *A_crackdata;                /* 0x7eb1c */
#pragma aux A_crackdata "_crackdata"
extern char *A_v7eb20;                   /* 0x7eb20 */
#pragma aux A_v7eb20 "_v7eb20"
extern char *A_v7d820;                   /* 0x7d820 */
#pragma aux A_v7d820 "_v7d820"
extern char *A_v7d710;                   /* 0x7d710 */
#pragma aux A_v7d710 "_v7d710"
extern char *A_p7d718;                   /* 0x7d718 */
#pragma aux A_p7d718 "_p7d718"
extern char *A_v7d758;                   /* 0x7d758 */
#pragma aux A_v7d758 "_v7d758"
extern char *A_v7d85c;                   /* 0x7d85c */
#pragma aux A_v7d85c "_main_pal"
extern char *A_wfont;                    /* 0x7d6c0 */
#pragma aux A_wfont "_wfont"
extern char *A_ofont;                    /* 0x7d6bc */
#pragma aux A_ofont "_ofont"
extern char *A_ofont3;                   /* 0x7d6d4 */
#pragma aux A_ofont3 "_ofont3"
extern char *A_anidata;                  /* 0x7ea90 */
#pragma aux A_anidata "_anidata"
extern char *A_ofont2;                   /* 0x7ea7c */
#pragma aux A_ofont2 "_ofont2"
extern char *A_ajdata;                   /* 0x7d70c */
#pragma aux A_ajdata "_ajdata"
extern char *A_pufdata;                  /* 0x7d6c4 */
#pragma aux A_pufdata "_pufdata"
extern char *A_handledata;               /* 0x7d6cc */
#pragma aux A_handledata "_handledata"
extern char *A_lapdata;                  /* 0x7d834 */
#pragma aux A_lapdata "_lapdata"
extern char *A_sparkdata;                /* 0x7eb38 */
#pragma aux A_sparkdata "_sparkdata"
extern char *A_genef;                    /* 0x7eb50 */
#pragma aux A_genef "_genef"
extern char *A_img7eb5c;                 /* 0x7eb5c */
#pragma aux A_img7eb5c "_img7eb5c"
extern char *A_img7eb3c;                 /* 0x7eb3c */
#pragma aux A_img7eb3c "_img7eb3c"
extern char *A_v7ed14;                   /* 0x7ed14 */
#pragma aux A_v7ed14 "_v7ed14"
extern char *A_v7ec98;                   /* 0x7ec98 */
#pragma aux A_v7ec98 "_v7ec98"
extern int v7eb88;                       /* 0x7eb88 */
extern int v7d62c;                       /* 0x7d62c */
extern int v7eba4;                       /* 0x7eba4 */
extern int v7eba0;                       /* 0x7eba0 */
extern int v7ecbc;                       /* 0x7ecbc */
extern int v7aa98;                       /* 0x7aa98 */
extern char savedir[];                   /* 0x7c158 */
#pragma aux savedir "_arr7c158"
extern struct task *t7ee00;              /* 0x7ee00 */
#pragma aux t7ee00 "_v7ee00"
extern struct task *t7ee04;              /* 0x7ee04 */
#pragma aux t7ee04 "_v7ee04"
extern struct task *comtask_t;           /* 0x7ee08 */
#pragma aux comtask_t "_comtask"
extern int v7ecdc;                       /* 0x7ecdc */
extern int v7ec78;                       /* 0x7ec78 */
extern int keytab;                       /* 0x7d990 */
extern int v7ec54;                       /* 0x7ec54 */
extern int rowtab;                       /* 0x7eb84 */
extern int v7d81c;                       /* 0x7d81c */
extern int v7d818;                       /* 0x7d818 */
extern int w775e6;                       /* 0x775e6 */
#pragma aux w775e6 "_v775e6"
extern short v88c78;                     /* 0x88c78 */
extern short v88c1c;                     /* 0x88c1c */
extern short kbd_busy;                   /* 0x88b30 */
extern short w7d328[8];                  /* 0x7d328 */
#pragma aux w7d328 "_arr7d328"
extern int kfe0_684f0;                   /* 0x684f0 */
#pragma aux kfe0_684f0 "_v684f0"
extern int kfe0_685f4;                   /* 0x685f4 */
#pragma aux kfe0_685f4 "_v685f4"
extern short tab706a0[8][8];             /* 0x706a0 */
#pragma aux tab706a0 "_arr706a0"
extern short vel7e8c4[200];              /* 0x7e8c4 */
#pragma aux vel7e8c4 "_arr7e8c4"
extern short vel2_7e584[200];            /* 0x7e584 */
#pragma aux vel2_7e584 "_arr7e584"
extern char slp6e858[];                  /* 0x6e858 */
#pragma aux slp6e858 "_arr6e858"
extern short w77430;                     /* 0x77430 */
#pragma aux w77430 "_v77430"
