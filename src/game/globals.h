/* globals.h: every variable of the game, once, with its address and, where it is known, its meaning. By the file that
 * uses it first. Some have a second name of another type: the C must read them that way to give the game's code. */

/* ---- serial.c */

extern char lit600a0[];                  /* 0x600a0 */
extern char lit72350[];                  /* 0x72350 */
extern char lit72354[];                  /* 0x72354 */
extern char lit72356[];                  /* 0x72356 */
extern char lit7b238[];                  /* 0x7b238 */
extern char lit7b378[];                  /* 0x7b378 */
extern char medal_file[];                  /* 0x80ace */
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
extern unsigned char txbuf[0x4000];      /* 0x80afa */
extern int rxints;                       /* 0x7edc0 */
extern int txints;                       /* 0x7edc4 */
extern int overruns;                     /* 0x7edc8 */
extern int parityerrs;                   /* 0x7edcc */
extern int framingerrs;                  /* 0x7edd0 */
extern int breaks;                       /* 0x7edfc */
extern short lsr;                        /* 0x63d42 */
extern int sendfail;                     /* 0x7ebb0 */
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
extern char *sfx2data;                   /* 0x7eaec */
extern char pathext[];                   /* 0x80adc */
extern short spr_w;                      /* 0x88b36: width of the sprite or box to draw; the author's `wid` */
extern short spr_h;                      /* 0x88b26: height of the sprite or box to draw; the author's `dep` */
extern short spr_x;                      /* 0x88b32 */
extern short spr_y;                      /* 0x88b34 */
extern short view_on[2];                 /* 0x7eb80: for each player: this computer draws that player's view */
extern char *weapon_icons[];                 /* 0x7c0a4 */
extern char *sprptr;                     /* 0x7d704 */
extern int p2offset;                     /* 0x7ed30 */

/* ---- modem.c */

extern unsigned short page_draw;         /* 0x88b24 */
extern unsigned short page_from;         /* 0x88b1c */
extern unsigned short page_to;           /* 0x88b1a */
extern unsigned short page_shown;        /* 0x88b18 */
extern unsigned short page_draw_kept;            /* 0x88b04 */
extern unsigned short page_from_kept;            /* 0x88b12 */
extern unsigned short page_to_kept;            /* 0x88b06 */
extern int connected;                    /* 0x7ebc0 */
extern int ticks2;                       /* 0x7ec64 */
extern char modeminit[];                 /* 0x7717c */
extern char modemhangup[];               /* 0x771fc */
extern short netgame;                    /* 0x88c0c */
extern short link_game;                   /* 0x88c22 */
extern short net_error;                  /* 0x88c14: what net_key and the waits on the line give back: 1 too many errors, 2 stopped with Esc */
extern short musicon;                    /* 0x7ee46 */
extern int musicpaused;                  /* 0x7ec8c */
extern int linktype;                     /* 0x7ecd4 */
extern int linked;                       /* 0x7ed78: two computers are linked (net_sync sets it) */
extern int powers_kept0;                     /* 0x7ed64 */
extern int powers_kept1;                     /* 0x7ed68 */
extern char netstats[5][60];             /* 0x7c818 */
extern int badcrc;                       /* 0x7ed84 */
extern int timeouts;                     /* 0x7ed7c */
extern int noise;                        /* 0x7ed80 */

/* ---- screen.c */

extern int clipy;                        /* 0x7d878 */
extern volatile char key_f10;            /* 0x88ccd */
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
extern char ctl_left2;                    /* 0x88cc3 */
extern char ctl_right2;                    /* 0x88ccc */
extern char btn_go2;                    /* 0x88cc4 */
extern char btn_fire2;                    /* 0x88cc5 */
extern char btn_brake2;                    /* 0x88cc6 */
extern char btn_hop2;                    /* 0x88cc7 */
extern int ctl775cc;                     /* 0x775cc */
extern int ctl77558;                     /* 0x77558 */
extern int ctl774e4;                     /* 0x774e4 */
extern short ctl775d8;                   /* 0x775d8 */
extern short ctl775dc;                   /* 0x775dc */
extern short ctl775d6;                   /* 0x775d6 */
extern short ctl775da;                   /* 0x775da */
extern int cup_offset;                   /* 0x7ecb4: 0 for the regular cups, 3 for those of the bonus pack; added to race_cup */
extern char cfgname[];                   /* 0x7c0d8 */
extern char cfg_game[0x492];             /* 0x7ee1c */
extern short cfg7ee2a;                   /* 0x7ee2a */
extern struct ctl_key ctl_keys[2][6];              /* 0x7b6d8 */
extern char go_key;                      /* 0x7b6dc */
extern char go_key_down;                      /* 0x7b6dd */
extern char cfg_setup[0x630];             /* 0x77128 */
#pragma aux cfg_setup "_cfg77128w"
extern short sfxon;                      /* 0x7ee4e */
extern struct voice voices[27];          /* 0x7a9c8 */
extern short voicebusy;                  /* 0x88c62 */
extern int duck_shoot;                   /* 0x7ec74: the game is WACKY DUCK SHOOT (main_menu, row 4) */
extern short myplayer;                   /* 0x88b96 */
extern int countplays;                   /* 0x7ecd0 */
extern short joy_skip;                   /* 0x88c8a */
extern short sfxready;                   /* 0x7ee4c */
extern short joyfound;                   /* 0x88c74 */
extern short ctl_device;                     /* 0x7ee4a */
extern short joy_in_use;                     /* 0x7ee44 */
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
extern int boost_from;                     /* 0x7ebc8 */
extern int boost_to;                     /* 0x7ec44 */
extern int ramp_from;                     /* 0x7ebc4 */
extern int ramp_to;                     /* 0x7ec40 */
extern struct kart karts[];              /* 0x68410 */
extern struct kart *curkart;             /* 0x7d5b0 */
extern int facing;                       /* 0x7d5d4 */
extern short *map;                       /* 0x7d5fc */
extern short *mapp;                      /* 0x7d5e0 */
extern short view_x;                     /* 0x88b0a */
extern short view_y;                     /* 0x88b0e */
extern short view_x_kept;                     /* 0x88c6e */
extern short view_y_kept;                     /* 0x88c72 */
extern short myplayer_kept;                     /* 0x88c76 */
extern short view2_x;                     /* 0x88ca2 */
extern short view2_y;                     /* 0x88ca6 */
extern short player_two;                     /* 0x88c6a */
extern short cur_player;                 /* 0x88b7e: the player being handled, 0 or 1: who chooses in the menus, whose view is drawn in a race */
extern int sky_kept;                       /* 0x7d898 */
extern int sky_at;                       /* 0x7d860 */
extern int sky2_at;                       /* 0x7d840 */
extern struct player players[];          /* 0x6aa90 */
extern struct kart *kart_two;           /* 0x7d5bc */
extern struct kart *kart_one;           /* 0x7d5c0 */
extern int demo_state;                       /* 0x7d998 */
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
extern short map_mode;                     /* 0x88ca0 */
extern short split_screen;                     /* 0x88bde */
extern int status_y;                       /* 0x7ec7c */
extern char *medal_pic;                   /* 0x7eb5c */
extern char *map_pic;                   /* 0x7eb3c */
extern char *img7d83c;                   /* 0x7d83c */
extern char *img7eb60;                   /* 0x7eb60 */
extern char *img7d814;                   /* 0x7d814 */
extern char *img7d810;                   /* 0x7d810 */
extern struct rec14 rec7c208[];          /* 0x7c208 */
extern short drv;                     /* 0x88b72 */
extern short demo_no;                     /* 0x88c8e */
extern short pcx_skip;                   /* 0x88b4a: added to the page's address after each row by pcx_blit; always 0 */
extern short v88bf4;                     /* 0x88bf4 */
extern short ncrecs;                     /* 0x88b78 */
extern short lights_shown;                     /* 0x88c38 */
extern short view_on_two;                     /* 0x7eb82 */
extern volatile char key_f10_alias;           /* 0x88ccd */
extern char *pal7d850;                   /* 0x7d850 */
extern char *p6a97c;                     /* 0x6a97c */
extern char *pcx_src;                    /* 0x7d714: the packed picture that pcx_blit and pcx_tiles read */
extern char *p7d718;                     /* 0x7d718 */
extern char *currec;                     /* 0x7d86c */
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
extern char *puff_pics[];                  /* 0x6a538 */
extern char *font3_pics[];                  /* 0x6a548 */
extern char *font_pics[];                  /* 0x6a778 */
extern char *aj_pics[];                  /* 0x6a878 */
extern char *wfont_pics[];                  /* 0x6a888 */
extern char *giggle_pics[];                  /* 0x7b210 */
extern char *icon_pics[];                  /* 0x7c0b0 */
extern char *icon2_pics[];                  /* 0x7c1d8 */
extern char *lap_pics[];                  /* 0x6e410 */
extern char *lives_pics[];                  /* 0x6e440 */
extern char *cup_pics[];                  /* 0x7c800 */
extern char *genef_pics[];                  /* 0x7d6d8 */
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
extern char *gn7eb28;                    /* 0x7eb28 */
extern char *gn7eb2c;                    /* 0x7eb2c */
extern char *gn7eb44;                    /* 0x7eb44 */
extern char *gn7eb48;                    /* 0x7eb48 */
extern char *gn7c7f4;                    /* 0x7c7f4 */
extern char *gn7c7f8;                    /* 0x7c7f8 */
extern char *gn7c7fc;                    /* 0x7c7fc */
extern char *gn7eae8;                    /* 0x7eae8 */
extern char *gn7c528;                    /* 0x7c528 */
extern char *gn7c52c;                    /* 0x7c52c */
extern char *gn7eae4;                    /* 0x7eae4 */
extern short nsprattr;                   /* 0x88b82 */
extern struct ent ents[9];               /* 0x73938 */
extern short nents;                      /* 0x88b8e */
extern short *p7d838;                    /* 0x7d838 */
extern short *p7d764;                    /* 0x7d764 */
extern short *tab6e470[];                /* 0x6e470 */
extern short *tab6e560[];                /* 0x6e560 */
extern int car_locked[];                     /* 0x7d338 */
extern short car_taken;                     /* 0x88c68 */
extern short wfont_w;                     /* 0x88c2e */
extern short wfont_h;                     /* 0x88c10 */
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
extern int com_delay0;                       /* 0x7edbc */
extern volatile char last_scan;          /* 0x88cd0: the last scancode of the keyboard, 0x80 added when released */
extern int net_bad_max;                       /* 0x7ed34 */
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
extern char left_key_down;                      /* 0x7b6d9 */
extern char right_key_down;                      /* 0x7b6db */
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
extern short turn_fast;                     /* 0x88c7c */
extern short turn_slow;                     /* 0x88c7a */
extern short turn_hop;                     /* 0x88c54 */
extern short cpu_speed;                     /* 0x7e794 */
extern short cpu_top;                     /* 0x88b84 */
extern int frame_ticks0;                       /* 0x7ed08 */
extern int frame_ticks;                       /* 0x7ea5c */
extern short finish_x;                     /* 0x88c04 */
extern short finish_y;                     /* 0x88c06 */
extern short nlines;                     /* 0x88b7a */
extern int duck_level;                       /* 0x7eca4 */
extern char menu_rows[][0x3c];           /* 0x7bc00: the same rows as an array that starts at row 0 */
extern short detail_full;                /* 0x7ee58: the detail level for a whole screen: 1 high, 2 medium, 3 low */
extern short detail_split;               /* 0x774de: the detail level for a split screen: 1 high, 2 medium, 3 low */
extern short escaped;                    /* 0x88b9e: a menu was left with Esc; main_menu also uses it as an index of saved_games */
extern short detail_lvl;                 /* 0x88c20 */
extern int link_baud;                    /* 0x7ebd4: the speed of the serial port, 9600 to 57600 */
extern int link_edition;                 /* 0x7ec9c: the lower edition of two linked computers */
extern int edition;                      /* 0x7eca0: 1 shareware, 2 registered, 3 registered and upgraded */
extern int kid_mode;                     /* 0x7edb0: set by KID MODE in the class menu: slow engines, three laps */
extern int records_engine;               /* 0x7ecb8: the engines whose records are loaded (records_load) */

/* ---- race_setup.c */

extern short order_a[];                  /* 0x7d7cc */
extern short order_b[];                  /* 0x7d7e0 */
extern short grid[];                   /* 0x70720 */
extern struct trkline trklines[];        /* 0x72350 */
#pragma aux trklines "_arr72350"
extern struct trkline *curline;           /* 0x7d7f8 */
extern short fall_pics;                     /* 0x88c4e */
extern short win_pics;                     /* 0x88c50 */
extern short lose_pics;                     /* 0x88c52 */
extern int face_mem;                       /* 0x7d6c8 */
extern int v7d868;                       /* 0x7d868 */
extern int v7d87c;                       /* 0x7d87c */
extern int v7d884;                       /* 0x7d884 */
extern int v7d888;                       /* 0x7d888 */
extern char face_files[];                  /* 0x7bba0 */
extern char sp7b2d0b[];                  /* 0x7b2d0 */
extern char sp7b324b[];                  /* 0x7b324 */
extern char sp7b374b[];                  /* 0x7b374 */
extern short link_split;                     /* 0x88bd0 */
extern short cup_race;                     /* 0x88b88 */
extern short file_found;                     /* 0x88bd6 */
extern short zone;                     /* 0x88c90 */
extern int bonus_won;                       /* 0x7ed98 */
extern int bonus_race;                       /* 0x7ec80 */
extern int race_song;                       /* 0x7eb00 */
extern char *v7eb54;                     /* 0x7eb54 */
extern char placeic_c[];                 /* 0x6e6ec */
#pragma aux placeic_c "_arr6e6ec"

/* ---- race_menus.c */

extern int song_menu2;                       /* 0x7c658 */
extern int v7ecf0;                       /* 0x7ecf0 */
extern int upgrade_lock;                       /* 0x7e574 */
extern short dac_first;                  /* 0x88b1e */
extern short dac_count;                  /* 0x88b10 */
extern short v88c58;                     /* 0x88c58 */
extern char esc_now;                      /* 0x88cec */
extern char *pal7d84c;                   /* 0x7d84c */
extern char p6aaae[];                    /* 0x6aaae */
extern char str7c854[];                  /* 0x7c854 */
extern char str7c890[];                  /* 0x7c890 */
extern char str7c8cc[];                  /* 0x7c8cc */
extern char *pal7d848;                   /* 0x7d848 */
extern short zone_choice;                     /* 0x88c96 */
extern int catch_up;                       /* 0x7ece0 */
extern char cls_name[];                  /* 0x6aa40 */

/* ---- car_select.c */

extern int v7ecc8;                       /* 0x7ecc8 */
extern short *tab6e5b0[];                /* 0x6e5b0 */
extern int hits_target;                  /* 0x7eda0 */
extern char v7b6df[];                    /* 0x7b6df */
extern short cfg7712c;                   /* 0x7712c */
extern char *v7d854;                     /* 0x7d854 */
extern short duck_face_alias;                     /* 0x7ec6c */
extern short digger_face_alias;                     /* 0x7ec70 */
extern char tbl77758[];                  /* 0x77758 */
extern char *cur_score;                     /* 0x7d8a8 */
extern char ctl_names77432[];            /* 0x77432 */
extern short cfg77128w;                  /* 0x77128 */
extern short cfg7712a;                   /* 0x7712a */
extern short menu_fade;                  /* 0x88bda: 1 when the next menu has to fade in; the `fade` of menu() */

/* ---- scores.c */

extern int my_points;                       /* 0x7ed5c */

/* ---- link.c */

extern struct comport comports[];        /* 0x77240 */
extern int com_port;                       /* 0x7ec50 */
extern char modemdial[];                 /* 0x771bc */
extern char phone[];                     /* 0x7ebdc */
extern short resume_game;                     /* 0x88c98 */
extern short demo_count;                     /* 0x88c9a */
extern short w88bce;                     /* 0x88bce */
extern short w88c08;                     /* 0x88c08 */
extern int demo_cup;                       /* 0x7ec5c */
extern int demo_race;                       /* 0x7ec58 */
extern int demo_player;                       /* 0x7ec60 */
extern int v7ec90;                       /* 0x7ec90 */
extern int v7ec68;                       /* 0x7ec68 */

/* ---- main_menu.c */

extern int test_first;                       /* 0x7eb08 */
extern int test_sound;                       /* 0x7eaf8 */
extern char *test_data;                     /* 0x7abc0 */
extern int frame_began;                       /* 0x7e724 */
extern char credits[][0x2c];             /* 0x632f0 */
extern struct cbox cboxes[];             /* 0x7b198 */
extern int link_race;                       /* 0x7ed9c */
extern short link_detail;                     /* 0x88cb8 */
extern struct saved_game saved_games[];               /* 0x774e4 */
#pragma aux saved_games "_ctl774e4"
extern struct pbook pbook[];             /* 0x77284 */
extern int cfg77174;                     /* 0x77174 */
extern int cfg77178;                     /* 0x77178 */
extern int v7ebb4;                       /* 0x7ebb4 */
extern int v7ebd0;                       /* 0x7ebd0 */
extern int v7ebd8;                       /* 0x7ebd8 */
extern short after_intro;                     /* 0x88bd4 */
extern short v88c1e;                     /* 0x88c1e */
extern short optmap;                     /* 0x775d0 */
extern short optclock;                   /* 0x775d2 */
extern short optspeed;                   /* 0x775d4 */
extern char *faces_mem;                     /* 0x7d708 */
extern char str7c944[];                  /* 0x7c944 */

/* ---- karts.c */

extern char *ent_mem;                     /* 0x7eb20 */
extern char *ent_next;                     /* 0x7eb4c */
extern int weapon_ent;                       /* 0x7eda4 */
extern struct ent *curent;               /* 0x7d7f4 */
extern char entname[];                   /* 0x6a508 */
extern short edited;                     /* 0x88bea */
extern short lx0;                        /* 0x88ba4 */
extern short ly0;                        /* 0x88bc2 */
extern short lx1;                        /* 0x88ba6 */
extern short ly1;                        /* 0x88bc4 */
extern short *linep;                     /* 0x7ed10 */
extern short at_x;                     /* 0x88b68 */
extern short at_y;                     /* 0x88b6a */
extern short hit_what;                     /* 0x88bae */
extern int probe_x;                      /* 0x7d7a4 */
extern int probe_y;                      /* 0x7d7a8 */
extern int surf_class;                   /* 0x7e568 */
extern struct player *curdriver;            /* 0x7d800 */
extern struct shot shots[61];            /* 0x7f2b0 */
#pragma aux shots "_arr7f2b0"
extern struct shot *curshot;              /* 0x7d874 */
extern int tb7b448[][2];                 /* 0x7b448 */
extern struct kart *kart_kept;              /* 0x7d5ac */
extern short cur_player_kept;                     /* 0x88b02 */
extern int tb7b518[][2];                 /* 0x7b518 */
extern short turn_right;                     /* 0x88b90 */
extern short turn_left;                     /* 0x88b92 */
extern short race_state;                     /* 0x88c44 */
extern short steer_left;                     /* 0x88b8c */
extern short steer_right;                     /* 0x88b98 */
extern int tb7b4d8[];                    /* 0x7b4d8 */
extern int tb7b508[];                    /* 0x7b508 */
extern struct crec crecs[];              /* 0x79a28 */
#pragma aux crecs "_arr79a28"
extern short v88c12;                     /* 0x88c12 */
extern short race_over;                     /* 0x88c3c */
extern short v88bf6;                     /* 0x88bf6 */
extern short v88c8c;                     /* 0x88c8c */
extern short fall_state;                     /* 0x88c42 */
extern short fall_pic;                     /* 0x88c32 */
extern short fall_y;                     /* 0x88c1a */
extern short v88bfc;                     /* 0x88bfc */
extern short v88bfe;                     /* 0x88bfe */
extern short v88c9e;                     /* 0x88c9e */
extern struct sndrec18 voice_plays[];         /* 0x7a9dc */
extern struct sndrec10 sfx_plays[];         /* 0x7b100 */
extern int tb7b418[][2];                 /* 0x7b418 */
extern short tb80ae8[];                  /* 0x80ae8 */
extern int wall_right;                       /* 0x7e56c */
extern int wall_left;                       /* 0x7e570 */
extern int dir_x;                       /* 0x7d614 */
extern int dir_y;                       /* 0x7d5e4 */
extern int vec_k;                        /* 0x7d608 */
extern int vec_x;                        /* 0x7d5f8 */
extern int vec_y;                        /* 0x7d5f4 */
extern int move_heading;                       /* 0x7d678 */
extern int dirl_x;                       /* 0x7d61c */
extern int dirl_y;                       /* 0x7d5ec */
extern int dirr_x;                       /* 0x7d618 */
extern int dirr_y;                       /* 0x7d5e8 */
extern int step_x;                       /* 0x7d768 */
extern int step_y;                       /* 0x7d76c */
extern int from_x;                       /* 0x7d798 */
extern int from_y;                       /* 0x7d79c */
extern int *vecp;                      /* 0x7d690 */
extern char *vectors;                     /* 0x7d6a0 */
extern short vec_kx;                     /* 0x7d610 */
extern short vec_ky;                     /* 0x7d620 */
extern short move_speed;                     /* 0x88b94 */
extern short water_kind;                     /* 0x88bd8 */
extern struct surf surfs[];              /* 0x741f8 */
extern struct surf *cursurf;              /* 0x7d89c */
extern struct surf *water_surf;              /* 0x7d8a0 */
extern short speeds[];                 /* 0x7e730 */
extern int shot_heading;                       /* 0x7eb9c */
extern char *shot_pic;                     /* 0x7eb04 */
extern short shot_frames;                     /* 0x88bc0 */
extern int sky_first;                       /* 0x7d824 */
extern int sky_from_last;                       /* 0x7d828 */
extern int sky_from_first;                       /* 0x7d82c */
extern int sky_last;                       /* 0x7d830 */

/* ---- projection.c */

extern char file_name[];                  /* 0x7d7b8 */
extern char track_name[];                  /* 0x7d770 */
extern short thing_x;                     /* 0x88b20 */
extern short thing_y;                     /* 0x88b22 */
extern int sight_right;                       /* 0x7d670 */
extern int sight_left;                       /* 0x7d674 */
extern int slopes[];                   /* 0x6e858 */
extern short view_shown;                     /* 0x88be0 */
extern struct sprset *sets;              /* 0x7d868 */
#pragma aux sets "_v7d868"
extern short v88bfa;                     /* 0x88bfa */
extern int swap_n;                       /* 0x7d864 */
extern struct crec *swap_tmp;            /* 0x7d894 */
extern struct crec *swap_a;              /* 0x7d88c */
extern struct crec *swap_b;              /* 0x7d880 */
extern short sight_x1;                     /* 0x88c16 */
extern short sight_y1;                     /* 0x88c18 */
extern short sight_x2;                     /* 0x88c2a */
extern short sight_y2;                     /* 0x88c2c */
extern short self_hidden;                     /* 0x88ca8 */
extern int tb6b7f8[];                    /* 0x6b7f8 */
extern short tb6bd00[];                  /* 0x6bd00 */
extern char *gnspr[];                    /* 0x7c7f0 */
#pragma aux gnspr "_gn7c7f0"
extern struct attr attrs[];              /* 0x72998 */
#pragma aux attrs "_sprattr"
extern int shot_from;                       /* 0x7d5d0 */
extern short *tab6e600[];                /* 0x6e600 */
extern short light;                     /* 0x88c5e */
extern short lights_x;                     /* 0x88c4a */
extern short lights_y;                     /* 0x88c4c */
extern int lights_start;                       /* 0x7eba8 */
extern char *lights[];                   /* 0x7eb40 */
#pragma aux lights "_gn7eb40"
extern int tb7b328[];                    /* 0x7b328 */
extern int tb7b2d8[];                    /* 0x7b2d8 */
extern int fall_time;                       /* 0x7e72c */

/* ---- files.c */

extern char *screen0_s[];                /* 0x6a978: screen0 under another type */
#pragma aux screen0_s "_screen0"
extern char gam7eabc[2][14];             /* 0x7eabc */
#pragma aux gam7eabc "_arr7eabc"
extern char gam7eaa0[2][14];             /* 0x7eaa0 */
#pragma aux gam7eaa0 "_arr7eaa0"
extern char back_file[];                  /* 0x6a4e0 */
#pragma aux back_file "_arr6a4e0"
extern char pic_file[];                  /* 0x7d784 */
extern short cycle_wait;                     /* 0x88b60 */
extern short cycle_every;                     /* 0x88b5a */
extern short cycle_rest;                     /* 0x88b4e */
extern short cycle4_every;                     /* 0x88b4c */
extern char *effect_next;                     /* 0x7d80c */
extern char *effect_mem;                     /* 0x7d820 */
extern short nsurfs;                     /* 0x88b7c */
extern char *v7eb58;                     /* 0x7eb58 */
extern char *v7d99c;                     /* 0x7d99c */
extern char *tiles_mem;                     /* 0x7d75c */
extern int tiles_size;                       /* 0x7d604 */
extern struct rdrec rd7ee0c;             /* 0x7ee0c */
#pragma aux rd7ee0c "_arr7ee0c"
extern char shrink_file[];                  /* 0x7eb6c */
#pragma aux shrink_file "_arr7eb6c"
extern char par_file[];                  /* 0x6a4b8 */
#pragma aux par_file "_arr6a4b8"
extern char sin7ad88[0x6c][8];           /* 0x7ad88 */
#pragma aux sin7ad88 "_arr7ad88"
extern char *v7d870;                     /* 0x7d870 */
extern char *tiles_base;                 /* 0x7d64c */
extern char *tilemap;                    /* 0x7d6a4 */
extern int scale_w;                       /* 0x7d648 */
extern int *tilep;                      /* 0x7d688 */
extern short *v7ed14;                    /* 0x7ed14 */
extern short v88ba0;                     /* 0x88ba0 */
extern struct kartset kartsets[];        /* 0x7d8b4 */
#pragma aux kartsets "_arr7d8b4"
extern short *v7d844;                    /* 0x7d844 */
extern short *kartfr[][20];              /* 0x6e470 */
#pragma aux kartfr "_tab6e470"
extern int a7d838x;                      /* 0x7d838 */
#pragma aux a7d838x "_p7d838"
extern char map_dot_x[];                  /* 0x802cc */
#pragma aux map_dot_x "_map_dot_x"
extern char map_dot_y[];                  /* 0x7faca */
#pragma aux map_dot_y "_map_dot_y"
extern char *v7d660;                     /* 0x7d660 */
extern int vectors_size;                       /* 0x7d640 */
extern int v7d658;                       /* 0x7d658 */
extern int tilemap_size;                       /* 0x7d600 */
extern int kartsets_size;                       /* 0x7d628 */
extern int a6a0;                         /* 0x7d6a0 */
#pragma aux a6a0 "_vectors"
extern int a660;                         /* 0x7d660 */
#pragma aux a660 "_v7d660"
extern int a6a4;                         /* 0x7d6a4 */
#pragma aux a6a4 "_v7d6a4"
extern int a844;                         /* 0x7d844 */
#pragma aux a844 "_v7d844"
extern int a75c;                         /* 0x7d75c */
#pragma aux a75c "_tiles_mem"
extern int a69c;                         /* 0x7d69c */
#pragma aux a69c "_v7d69c"
extern int a698;                         /* 0x7d698 */
#pragma aux a698 "_v7d698"
extern int a750;                         /* 0x7d750 */
#pragma aux a750 "_v7d750"
extern short banner_steps;                     /* 0x88b80 */

/* ---- drivers.c */

extern int heading_plus;                       /* 0x7d5c8 */
extern int heading_minus;                       /* 0x7d5cc */
extern short cycle4_step;                     /* 0x88b38 */
extern short cycle_step;                     /* 0x88b3a */
extern short cycle4_wait;                     /* 0x88b50 */
extern char *dac_src;                    /* 0x7d744 */
extern char *cycle_pal;                     /* 0x7d758 */
extern char *cycle4_pal;                     /* 0x7d6d0 */
extern short octant;                     /* 0x88c0e */
extern short octant_view[];               /* 0x7d328 */
#pragma aux octant_view "_arr7d328"
extern short v88c30;                     /* 0x88c30 */
extern short dirtab706a0[][8];           /* 0x706a0 */
#pragma aux dirtab706a0 "_arr706a0"
extern int duck_face;                       /* 0x7ec6c */
#pragma aux duck_face "_duck_face_alias"
extern int duck_score;                       /* 0x7edb4 */
extern short cpu_steps;                     /* 0x88c24 */
extern short hop_speed;                     /* 0x7e85c */
extern short v88c9c;                     /* 0x88c9c */
extern short lose_pic;                     /* 0x88c5c */
extern short v88c3a;                     /* 0x88c3a */
extern short win_pic;                     /* 0x88c5a */
extern short end_anim;                     /* 0x88c36 */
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
extern int song_over;                       /* 0x7c650 */
extern char *font7d618[];                /* 0x7d618 */
#pragma aux font7d618 "_arr7d618"
extern struct gigpt banner_path[];          /* 0x7b548 */
#pragma aux banner_path "_arr7b548"
extern int total_time;                       /* 0x7eccc */
extern int duck_time;                       /* 0x7ec88 */
extern int time_up;                       /* 0x7ec84 */
extern short msg_shown;                     /* 0x88c48 */
extern short msg_x;                     /* 0x88b66 */
extern char msg_text[];                  /* 0x6aa18 */
#pragma aux msg_text "_arr6aa18"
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
extern int song_win;                       /* 0x7c64c */
extern int digger_face;                       /* 0x7ec70 */
#pragma aux digger_face "_digger_face_alias"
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

extern unsigned char gig_asked;             /* 0x88ce0 */

/* ---- net.c */

extern int net_bad;                       /* 0x7ed60 */
extern unsigned char recv_keys;             /* 0x88cf6 */
extern unsigned char recv_chat;             /* 0x88cf5 */
extern short recv_seq;                     /* 0x88cb0 */
extern int net_seq;                       /* 0x7ed8c */
extern int v7ed6c;                       /* 0x7ed6c */
extern int v7ed74;                       /* 0x7ed74 */
extern int v7edac;                       /* 0x7edac */
extern int v7edb8;                       /* 0x7edb8 */
extern int net_waits;                       /* 0x7ed94 */
extern short seq_low;                     /* 0x88cae */
extern unsigned char keys_next;             /* 0x88cf1 */
extern unsigned char chat_next;             /* 0x88cf4 */
extern unsigned char chat_in_b;          /* 0x88cf2: chat_in as a byte */
#pragma aux chat_in_b "_chat_in"
extern int v7ea68;                       /* 0x7ea68 */
extern short v88cac;                     /* 0x88cac */
extern short v88cb2;                     /* 0x88cb2 */
extern char str7d2d8[];                  /* 0x7d2d8 */
#pragma aux str7d2d8 "_arr7d2d8"

/* ---- demo.c */

extern struct demorun demo_runs[];       /* 0x7d9a0 */
#pragma aux demo_runs "_arr7d9a0"
extern int demo_at;                       /* 0x7d994 */
extern int demo_left;                       /* 0x7e564 */
extern FILE *demo_out;                     /* 0x7eb68 */
extern unsigned char demo_keys;             /* 0x88cca */
extern struct trialrec trials[];     /* 0x70730 */
#pragma aux trials "_arr70730"

/* ---- race.c */

extern short w6aaa6;                     /* 0x6aaa6 */
#pragma aux w6aaa6 "_v6aaa6"
extern short w6aaa8;                     /* 0x6aaa8 */
#pragma aux w6aaa8 "_v6aaa8"
extern int scan_now;                       /* 0x7ed90 */
extern unsigned char gig_asked2;             /* 0x88cdf */
extern short w774e0;                     /* 0x774e0 */
#pragma aux w774e0 "_v774e0"
extern volatile unsigned char last_scan_u; /* 0x88cd0: last_scan as an unsigned */
#pragma aux last_scan_u "_last_scan"
extern volatile unsigned char keys_in_v; /* 0x88cef: keys_in as a volatile */
#pragma aux keys_in_v "_keys_in"
extern int keys_two;                     /* 0x7d8b0: player two's key table on the same computer */
extern int down2_kept;                       /* 0x7ed70 */
extern int up2_kept;                       /* 0x7ed88 */
extern int heading2;                       /* 0x7d5dc */
extern short v88c56;                     /* 0x88c56 */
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
extern int ticks_kept;                       /* 0x7ec4c */
extern int ticks2_kept;                       /* 0x7ebac */
extern char key88cd1;                    /* 0x88cd1 */
extern char v88ce1;                      /* 0x88ce1 */
extern short split_x;                     /* 0x88c92 */
extern short split_y;                     /* 0x88c94 */
extern int song_demo;                       /* 0x7c654 */
extern unsigned char brake_key_down;             /* 0x7b6e1 */
extern unsigned char hop_key_down;             /* 0x7b6e3 */

/* ---- resources.c */

extern int scale_h;                       /* 0x7d644 */
extern int v7d664;                       /* 0x7d664 */
extern int v7d634;                       /* 0x7d634 */
extern int ioldkbd_seg;                  /* 0x7d5a4 */
#pragma aux ioldkbd_seg "_oldkbd_seg"
extern char v88cd9;                      /* 0x88cd9 */
extern char v88ce2;                      /* 0x88ce2 */
extern char v88cd7;                      /* 0x88cd7 */
extern char v88cda;                      /* 0x88cda */
extern char v88cd4;                      /* 0x88cd4 */
extern char v88cdc;                      /* 0x88cdc */
extern short fade_step_alias;                     /* 0x88c46 */
#pragma aux fade_step_alias "_fade_step"
extern short fade_song;                     /* 0x88caa */
extern char fade_step;                      /* 0x88c46 */
extern char song_files[][14];            /* 0x7c530 */
#pragma aux song_files "_arr7c530"
extern int mem_total;                       /* 0x7ebb8 */
extern char *menusongs[];                /* 0x7c648 */
#pragma aux menusongs "_menusong"

/* ---- startup.c */

extern char *A_v7d750;                   /* 0x7d750 */
#pragma aux A_v7d750 "_v7d750"
extern char *v7d710;                   /* 0x7d710 */
extern char *A_v7ed14;                   /* 0x7ed14 */
#pragma aux A_v7ed14 "_v7ed14"
extern char *v7ec98;                   /* 0x7ec98 */
extern int mem_need;                       /* 0x7eb88 */
extern int map_size;                       /* 0x7d62c */
extern int ent_size;                       /* 0x7eba4 */
extern int effect_size;                       /* 0x7eba0 */
extern int skip_intro;                       /* 0x7ecbc */
extern int intro_sound;                       /* 0x7aa98 */
extern char savedir[];                   /* 0x7c158 */
#pragma aux savedir "_arr7c158"
extern struct task *task_ticks;              /* 0x7ee00 */
#pragma aux task_ticks "_v7ee00"
extern struct task *task_race;              /* 0x7ee04 */
#pragma aux task_race "_v7ee04"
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
extern short speeds_slow[200];              /* 0x7e8c4 */
#pragma aux speeds_slow "_arr7e8c4"
extern short speeds_fast[200];            /* 0x7e584 */
#pragma aux speeds_fast "_arr7e584"
extern char slp6e858[];                  /* 0x6e858 */
#pragma aux slp6e858 "_arr6e858"
extern short w77430;                     /* 0x77430 */
#pragma aux w77430 "_v77430"
