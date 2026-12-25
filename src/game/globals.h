/* globals.h: every variable of the game, once, with its address and, where it is known, its meaning. By the file that
 * uses it first. Some have a second name of another type: the C must read them that way to give the game's code. */

/* ---- serial.c */

extern char lit600a0[];                  /* 0x600a0 */
extern char win_anim_mem[];              /* 0x7b238: the same */
extern char lose_anim_mem[];             /* 0x7b378: the same */
extern char medal_file[];                /* 0x80ace: the file with the medal of the class */
extern char set_two[];                   /* 0x6e728: the pictures of player two's kart, with dust or not */
extern char set_one[];                   /* 0x70660: the same for player one */
extern char row_table[];                 /* 0x7cbe8: where each row of the screen is */
extern unsigned short crctbl[256];       /* 0x7d380: filled by mk_crctbl */
extern short comport;                    /* 0x88cba: UART base port */
extern short comirq;                     /* 0x88cbe: IRQ number */
extern short uarttype;                   /* 0x88cbc: 1 = 16550 with FIFO, 2 = without */
extern short comvec;                     /* 0x88cc0: comirq + 8 */
extern char hasfifo;                     /* 0x88cf7: FIFO probe result */
extern volatile short txcount;           /* 0x80af8: bytes in txbuf (com_putc) */
extern volatile short txtail;            /* 0x80af6: read index of txbuf (com_putc, the ISR) */
extern volatile short txhead;            /* 0x80af4: write index of txbuf (com_putc) */
extern volatile short rxhead;            /* 0x84afa: zeroed by com_open */
extern volatile short rxtail;            /* 0x84afc: read index of rxbuf (com_getc) */
extern volatile short rxcount;           /* 0x84afe: bytes in rxbuf (com_getc) */
extern unsigned char rxbuf[0x4000];      /* 0x84b00: 16 KB receive ring buffer */
extern int comdelay;                     /* 0x7edbc: ticks of 0x7EA74 com_putc waits after each byte; com_close calls TS_SetTaskRate when set */
extern int comtask;                      /* 0x7ee08: the task that counts ticks3 */
extern unsigned char txbuf[0x4000];      /* 0x80afa: 16 KB transmit ring buffer */
extern int rxints;                       /* 0x7edc0: receive interrupts counted by the ISRs */
extern int txints;                       /* 0x7edc4: transmit-empty interrupts */
extern int overruns;                     /* 0x7edc8: LSR bit 1 */
extern int parityerrs;                   /* 0x7edcc: LSR bit 2 */
extern int framingerrs;                  /* 0x7edd0: LSR bit 3 */
extern int breaks;                       /* 0x7edfc: LSR bit 4 */
extern short lsr;                        /* 0x63d42: last line status read by the ISRs (initialised data) */
extern int sendfail;                     /* 0x7ebb0: set to 1 by sendstr when aborted (objmatch fixup check of T6.C) */
extern volatile int ticks;               /* 0x7e720: zeroed and polled by sendstr's waits */
extern short engine;                     /* 0x7ee5a: the engines chosen: 1 fast 12 HP, 2 slow 6 HP; the high scores have a file for each */
extern int engine_kept;                  /* 0x7eca8: engine, kept during a shoot-out or a demo */
extern int race_engine;                  /* 0x7ea58: the engines of the race that is set up; shoot-outs always have 2 */
extern int comopen;                      /* 0x7eda8: set while the serial port is open */
extern union REGS comregs;               /* : union REGS for int386(0x14) */

/* ---- engine_sound.c */

extern int soundon;                      /* 0x7ecf8: the card can play sampled sounds */
extern struct sfxchan sfxchans[];        /* 0x7b0f8: 16-byte records {active, handle, plays, pitch} */
extern char *sfxdata;                    /* 0x7eae0: the sample sfx_play plays */
extern char *enginedata;                 /* 0x7eb10: the sample engine_start plays */
extern int sfxvol;                       /* 0x7d890: volume for FX_PlayVOC in sfx_play */
extern int enginevol;                    /* 0x774da: volume for the engine sample */
extern short shoot_out;                  /* 0x88be2: the game is TWO PLAYER SHOOT OUT (main_menu, row 3) */
extern short two_race;                   /* 0x88bdc: a race for two players, on one computer or two: 1 head to head, 2 with all cars */
extern char *sfx2data;                   /* 0x7eaec: the sound of the animation in memory: QUACK or BELCH, or a shot-out driver */
extern char pathext[];                   /* 0x80adc: the suffix makepath appends */
extern short spr_w;                      /* 0x88b36: width of the sprite or box to draw; the author's `wid` */
extern short spr_h;                      /* 0x88b26: height of the sprite or box to draw; the author's `dep` */
extern short spr_x;                      /* 0x88b32: where the next picture goes. The original name was scx */
extern short spr_y;                      /* 0x88b34: the same; scy */
extern short view_on[2];                 /* 0x7eb80: for each player: this computer draws that player's view */
extern char *weapon_icons[];             /* 0x7c0a4: the picture of each weapon, for the corner of the screen */
extern char *sprptr;                     /* 0x7d704: the next picture; bsp */
extern int p2offset;                     /* 0x7ed30: subtracted from spr_y for player 2 */

/* ---- modem.c */

extern unsigned short page_draw;         /* 0x88b24: the page that is drawn on */
extern unsigned short page_from;         /* 0x88b1c: page_copy's source page offset (was pal_b; iter 91, from the asm) */
extern unsigned short page_to;           /* 0x88b1a: page_copy's destination page offset (was pal_c; iter 91, from the asm) */
extern unsigned short page_shown;        /* 0x88b18: page_show stores the shown page offset here (was pal_d; iter 91, from the asm) */
extern unsigned short page_draw_kept;    /* 0x88b04: page_draw, during a box on the screen */
extern unsigned short page_from_kept;    /* 0x88b12: page_from, during a box on the screen */
extern unsigned short page_to_kept;      /* 0x88b06: page_to, during a box on the screen */
extern int connected;                    /* 0x7ebc0: set by modem() on success */
extern int ticks2;                       /* 0x7ec64: counts with ticks, but stands still during a pause; tickframes */
extern char modeminit[];                 /* 0x7717c: string sent by modem() before waiting for OK */
extern char modemhangup[];               /* 0x771fc: string sent after "+++" */
extern short netgame;                    /* 0x88c0c: short; net_end does nothing when 0 */
extern short link_game;                  /* 0x88c22: what the host chose in link_menu: 2 a race, 3 the shoot-out, 4 TERMINATE LINK */
extern short net_error;                  /* 0x88c14: what net_key and the waits on the line give back: 1 too many errors, 2 stopped with Esc */
extern short musicon;                    /* 0x7ee46: short; music is paused only when set */
extern int musicpaused;                  /* 0x7ec8c: set after "MUSIC PAUSED" */
extern int linktype;                     /* 0x7ecd4: 1 = modem (net_end hangs up) */
extern int linked;                       /* 0x7ed78: two computers are linked (net_sync sets it) */
extern int powers_kept0;                 /* 0x7ed64: karts[0].powers, kept during a link: linked games have no powers */
extern int powers_kept1;                 /* 0x7ed68: karts[1].powers, kept during a link */
extern char netstats[5][60];             /* 0x7c818: 5 lines of 60 chars */
extern int badcrc;                       /* 0x7ed84: printed after "BAD CRC  =" */
extern int timeouts;                     /* 0x7ed7c: printed after "TIMEOUTS =" */
extern int noise;                        /* 0x7ed80: printed after "NOISE    =" */

/* ---- screen.c */

extern int clipy;                        /* 0x7d878: rows clipped at the bottom */
extern volatile char key_f10;            /* 0x88ccd: F10 is pressed: saves the screen as a picture */
extern unsigned char *palptr;            /* 0x7d760: buffer pointer for getpalette */

/* ---- sound.c */

extern short music88bcc;                 /* 0x88bcc: set to 0 whenever a song starts. Nobody reads it */
extern int cursong;                      /* 0x7eaf0: song pointer for MUSIC_PlaySong */
extern int menusong;                     /* 0x7c648: restarted by music_jingle */
extern char ctl_left;                    /* 0x88cd5: steering left, by joystick or key */
extern char ctl_right;                   /* 0x88cdd: steering right, by joystick or key */
extern char ctl_up;                      /* 0x88cd6: joystick up, or the arrow key in menus */
extern char ctl_down;                    /* 0x88cd3: joystick down, or the arrow key in menus */
extern short btn_go;                     /* 0x88b40: the button that accelerates, and chooses in menus */
extern short btn_fire;                   /* 0x88b42: the button that fires */
extern short btn_brake;                  /* 0x88b44: the button that brakes */
extern short btn_hop;                    /* 0x88b46: the button that hops; F1 in the car menu */
extern char ctl_left2;                   /* 0x88cc3: player two steers left */
extern char ctl_right2;                  /* 0x88ccc: player two steers right */
extern char btn_go2;                     /* 0x88cc4: player two: go */
extern char btn_fire2;                   /* 0x88cc5: player two: fire */
extern char btn_brake2;                  /* 0x88cc6: player two: brake */
extern char btn_hop2;                    /* 0x88cc7: player two: hop */
extern int saved_two;                    /* 0x775cc: two_race of the saved game of two players */
extern int saved2_on;                    /* 0x77558: saved_games[1].on */
extern int saved1_on;                    /* 0x774e4: saved_games[0].on */
extern short saved2_engine;              /* 0x775d8: engine of the saved game of two players */
extern short saved2_cups;                /* 0x775dc: its cup_offset */
extern short saved1_engine;              /* 0x775d6: engine of the saved game of one player */
extern short saved1_cups;                /* 0x775da: its cup_offset */
extern int cup_offset;                   /* 0x7ecb4: 0 for the regular cups, 3 for those of the bonus pack; added to race_cup */
extern char cfgname[];                   /* 0x7c0d8: the configuration file name */
extern char cfg_game[0x492];             /* 0x7ee1c: the first part of the settings file: the game's own settings */
extern short cfg7ee2a;                   /* 0x7ee2a: short inside cfg7ee1c (+0xE); cleared by save_config(keep) */
extern struct ctl_key ctl_keys[2][6];    /* 0x7b6d8: the keys of both players: scancode and pressed, for K_LEFT to K_HOP in src/game/defs.h */
extern char go_key;                      /* 0x7b6dc: ctl_keys[0][K_GO].key, for joy_clear_y */
extern char go_key_down;                 /* 0x7b6dd: ctl_keys[0][K_GO].down, for joy_clear_y */
extern char cfg_setup[0x630];            /* 0x77128: the last part of the settings file: what SETUP.EXE and the saved games fill */
#pragma aux cfg_setup "_pad_one"
extern short sfxon;                      /* 0x7ee4e: short; voice functions do nothing when 0 */
extern struct voice voices[27];          /* 0x7a9c8: the sounds: 0..7 the animals, then V_PASS and so on */
extern short voicebusy;                  /* 0x88c62: set by voice_check */
extern int duck_shoot;                   /* 0x7ec74: the game is WACKY DUCK SHOOT (main_menu, row 4) */
extern short myplayer;                   /* 0x88b96: short compared with the voice number in voice_play */
extern int countplays;                   /* 0x7ecd0: voice_play counts plays when set */
extern short joy_skip;                   /* 0x88c8a: the joystick is not read */
extern short sfxready;                   /* 0x7ee4c: short, cleared in sound_init */
extern short joyfound;                   /* 0x88c74: short, cleared before joy_detect, tested after */
extern short ctl_device;                 /* 0x7ee4a: 0 keyboard, 1 joystick, 2 gamepad */
extern short joy_in_use;                 /* 0x7ee44: with ctl_device: sound_init leaves the joystick on */
extern int musicready;                   /* 0x7ed4c: set after MUSIC_Init succeeds */
extern int sfxsoft;                      /* 0x7ed48: copy of soundon after FX_Init */
extern int musiccard;                    /* 0x77408: MUSIC_Init card; -1 = none; <=2 picks .KLM songs, else .MID */
extern int musicaddr;                    /* 0x77420: MUSIC_Init address */
extern int musicvol;                     /* 0x7742c: MUSIC_SetVolume */
extern int fxcard;                       /* 0x77404: FX_SetupCard/FX_Init card; -1 = none */
extern int fxvoices;                     /* 0x77414: FX_Init voices */
extern int fxbits;                       /* 0x77418: FX_Init sample bits */
extern int fxvol;                        /* 0x77428: FX_SetVolume, copied to sfxvol */
extern char fxdevice[];                  /* 0x7ecfc: fx_device FX_SetupCard fills */
extern short joy_xbit;                   /* 0x88be4: short = 1 in sound_init */
extern short joy_ybit;                   /* 0x88be6: short = 2 */
extern short joy_bits;                   /* 0x88be8: short = 3 */
extern struct datent datdir[];           /* 0x65080: 0x16-byte entries {name[14], size, ?}; a 0 first byte ends it */
extern short datidx;                     /* 0x88b00: short, the entry datfind found */
extern FILE *datfile;                    /* 0x7d584: the FILE* seekdat/telldat/readdat use */
extern char *voicedata;                  /* 0x7eb14: AUDIOT.FX in memory */
extern char *gigdata;                    /* 0x7d5c4: buffer GIG1-5.VOC are read into */
extern char *gigs[7];                    /* 0x6a490: 7 pointers into gigdata; 5 and 6 repeat 4 */

/* ---- places.c */

extern FILE *errlog;                     /* 0x7eb64: FILE* of ERR.LOG */
extern unsigned track;                   /* 0x7e728: which track, 1.. */
extern int boost_from;                   /* 0x7ebc8: on a boost: the headings between which it works (in_zone) */
extern int boost_to;                     /* 0x7ec44: the same: the last one */
extern int ramp_from;                    /* 0x7ebc4: on a ramp: the headings between which it works */
extern int ramp_to;                      /* 0x7ec40: the same: the last one */
extern struct kart karts[];              /* 0x68410: the player's karts first; all eight have places and laps here */
extern struct kart *curkart;             /* 0x7d5b0: pointer; view2_in/out switch it between kart7d5bc and kart7d5c0 */
extern int facing;                       /* 0x7d5d4: the direction of the kart, 0..1919 */
extern short *map;                       /* 0x7d5fc: short* 64x64 cells of 32 units */
extern short *mapp;                      /* 0x7d5e0: the cell map_at read */
extern short view_x;                     /* 0x88b0a */
extern short view_y;                     /* 0x88b0e */
extern short view_x_kept;                /* 0x88c6e: player one's, while player two's view is in */
extern short view_y_kept;                /* 0x88c72: the same */
extern short myplayer_kept;              /* 0x88c76: the same */
extern short view2_x;                    /* 0x88ca2: player two's view_x while it is out */
extern short view2_y;                    /* 0x88ca6: player two's view_y while it is out */
extern short player_two;                 /* 0x88c6a: the animal of player two */
extern short cur_player;                 /* 0x88b7e: the player being handled, 0 or 1: who chooses in the menus, whose view is drawn in a race */
extern int sky_kept;                     /* 0x7d898: player one's sky_at, while player two's view is in */
extern int sky_at;                       /* 0x7d860: where in the back page the picture of the horizon starts; steering moves it */
extern int sky2_at;                      /* 0x7d840: player two's sky_at while it is out */
extern struct player players[];          /* 0x6aa90: all drivers: where they are on the track, and what they do */
extern struct kart *kart_two;            /* 0x7d5bc: &karts[1] */
extern struct kart *kart_one;            /* 0x7d5c0: &karts[0] */
extern int demo_state;                   /* 0x7d998: 0 no demo, 1 records one, 2 and 3 play one */
extern short race_class;                 /* 0x88bb2: 1 amateur, 2 pro, 3 champion, 4 time trial (classes_menu; KID MODE makes it 1) */
extern struct face faces[];              /* 0x73c08: the pictures of each animal; [9] keeps some for a while */
extern short nplayers;                   /* 0x88c40: short; calc_places loops i <= nplayers */
extern short curcell;                    /* 0x88bb4: short, the map cell under the car car_laps is on */
extern short ncells;                     /* 0x88ba2: the highest number on the map: the last part before the finish */
extern short nlaps;                      /* 0x88b9c: short, laps of the race */
extern short finished;                   /* 0x88c60: short, cars over the line so far (gives players[].place) */
extern int racetime;                     /* 0x7e71c: int; lap times are differences of it */
extern int lastlap;                      /* 0x7e718: racetime at the last lap */
extern int laptimes[];                   /* 0x7d358: the six laps of a time trial */

/* ---- race_screen.c */

extern char driver_names[][12];          /* 0x7d228: the names of the eight drivers */
extern short map_mode;                   /* 0x88ca0: 0 no small map */
extern short split_screen;               /* 0x88bde: two views above each other */
extern int status_y;                     /* 0x7ec7c: where draw_status left off, for hud_draw */
extern char *medal_pic;                  /* 0x7eb5c: the medal of the class */
extern char *map_pic;                    /* 0x7eb3c: the small map */
extern char *weapon_panel;               /* 0x7d83c: LAP.SP: the panel in the upper left corner */
extern char *duck_panel;                 /* 0x7eb60: GENEF.SP: on the panel in a duck shoot */
extern char *lives_panel;                /* 0x7d814: LAP.SP: the panel for the lives */
extern char *ammo_panel;                 /* 0x7d810: LAP.SP: the panel for the shots */
extern struct rec14 demo_pics[];         /* 0x7c208: the pictures of the demo mode */
extern short drv;                        /* 0x88b72: loop index of many functions, mostly a driver 0..7 */
extern short demo_no;                    /* 0x88c8e: which demo or screen of the demo mode */
extern short pcx_skip;                   /* 0x88b4a: added to the page's address after each row by pcx_blit; always 0 */
extern short bump_now;                   /* 0x88bf4: bump_turn has something to do */
extern short ncrecs;                     /* 0x88b78: how many crecs there are in this frame */
extern short lights_shown;               /* 0x88c38: the starting lights are in view */
extern short view_on_two;                /* 0x7eb82: view_on[1], for race_frame2 */
extern volatile char key_f10_alias;      /* 0x88ccd: key_f10, where the bytes need a second name */
extern char *screen_pal;                 /* 0x7d850: what is on the screen, before a fade */
extern char *back_pic;                   /* 0x6a97c: the picture behind the track */
extern char *pcx_src;                    /* 0x7d714: the packed picture that pcx_blit and pcx_tiles read */
extern char *next_pal;                   /* 0x7d718: the palette of the picture that comes next: the track, a menu */
extern char *currec;                     /* 0x7d86c: the crec being made or drawn */
extern char *anidata;                    /* 0x7ea90: the pictures of the giggles, or of the "dope" animation; gigdat */
extern int anidope;                      /* 0x7ead8: the "dope" animation is in memory, not the giggles */
extern int anitimer;                     /* 0x7ed24 */
extern int anikick;                      /* 0x7ed40: the "dope" animation is on; dopefish */
extern int aniphase;                     /* 0x7eaf4: what it does: up, wait, burp, down */
extern int aniframe;                     /* 0x7eb18: which of its pictures; dope_frame */
extern int ani_y;                        /* 0x7eb0c: the "dope" animation: height of the animal */
extern int ani_x;                        /* 0x7ea98: the same */
extern int burp_on;                      /* 0x7ea8c: 0 no, 1 and 2 it shakes */
extern int burp_x;                       /* 0x7ea94: the burp */
extern int anistart;                     /* 0x7ea80: ticks2 when the phase began; dope_time */
extern char *anip1;                      /* 0x7eb34: its pictures; dope_ptr */
extern char *anip2;                      /* 0x7eb30: the bubble; bubble_ptr */
extern int burp_y;                       /* 0x7ea9c: the same */

/* ---- sprites.c */

extern char *wfont;                      /* 0x7d6c0: buffer the .SP file is read into (sprites_load) */
extern char *ajdata;                     /* 0x7d70c: buffer the .SP file is read into (sprites_load) */
extern char *pufdata;                    /* 0x7d6c4: buffer the .SP file is read into (sprites_load) */
extern char *handledata;                 /* 0x7d6cc: buffer the .SP file is read into (sprites_load) */
extern char *lapdata;                    /* 0x7d834: buffer the .SP file is read into (sprites_load) */
extern char *hogdata;                    /* 0x7d748: buffer the .SP file is read into (sprites_load) */
extern char *sparkdata;                  /* 0x7eb38: buffer the .SP file is read into (sprites_load) */
extern char *ofont;                      /* 0x7d6bc: buffer the .SP file is read into (sprites_load) */
extern char *ofont2;                     /* 0x7ea7c: buffer the .SP file is read into (sprites_load) */
extern char *ofont3;                     /* 0x7d6d4: buffer the .SP file is read into (sprites_load) */
extern char *genef;                      /* 0x7eb50: buffer the .SP file is read into (sprites_load) */
extern char *crackdata;                  /* 0x7eb1c: buffer the .SP file is read into (sprites_load) */
extern char *icons;                      /* 0x7ea88: buffer the .SP file is read into (sprites_load) */
extern char *pointer_left[];             /* 0x6a518: the four pictures of the pointer left of a menu */
extern char *puff_pics[];                /* 0x6a538: PUF.SP: smoke */
extern char *font3_pics[];               /* 0x6a548: OFONT.SP part three */
extern char *font_pics[];                /* 0x6a778: OFONT.SP: the letters of print_at */
extern char *aj_pics[];                  /* 0x6a878: AJ.SP */
extern char *wfont_pics[];               /* 0x6a888: WFONT1.SP: the letters of wtext */
extern char *giggle_pics[];              /* 0x7b210: the seven animations of ani_giggles */
extern char *icon_pics[];                /* 0x7c0b0: ICONS.SP, the first six */
extern char *icon2_pics[];               /* 0x7c1d8: ICONS.SP, ten more */
extern char *lap_pics[];                 /* 0x6e410: LAP.SP: the first ten */
extern char *lives_pics[];               /* 0x6e440: LAP.SP: the digits for the lives */
extern char *cup_pics[];                 /* 0x7c800: GENEF.SP: two for each cup */
extern char *genef_pics[];               /* 0x7d6d8: GENEF.SP: the last eleven */
extern char *speed_panel;                /* 0x7ea84: ICONS.SP: behind the speed */
extern char *hog_pics;                   /* 0x7d740: HOGMIS.SP: a hedgehog */
extern char *fire_pic;                   /* 0x7d73c: HOGMIS.SP: a fireball */
extern char *side_pic;                   /* 0x7d738: HOGMIS.SP: what goes to both sides */
extern char *drop1_pic;                  /* 0x7d734: HOGMIS.SP: weapon 5, left behind */
extern char *drop2_pic;                  /* 0x7d730: HOGMIS.SP: weapon 6, left behind */
extern char *drop3_pic;                  /* 0x7d72c: HOGMIS.SP: weapon 7, left behind */
extern char *marker1_pics;               /* 0x7d724: HOGMIS.SP: marker_draw, mode 0 */
extern char *marker2_pics;               /* 0x7d720: HOGMIS.SP: marker_draw, mode 1 */
extern char *marker3_pics;               /* 0x7d71c: HOGMIS.SP: marker_draw, n above 100 */
extern char *ice_pics;                   /* 0x7d728: HOGMIS.SP: ice */
extern char *wrong_way1;                 /* 0x6e720: LAP.SP: wrong way, it blinks */
extern char *wrong_way2;                 /* 0x6e724: the other picture */
extern char *locked_pic;                 /* 0x7d804: LAP.SP: over an animal that cannot be chosen */
extern char *flag2_pic;                  /* 0x7eb28: flag_pics[1] */
extern char *caret_pic;                  /* 0x7eb2c: GENEF.SP: the cursor of enter_name */
extern char *light2_pic;                 /* 0x7eb44: lights[1] */
extern char *light3_pic;                 /* 0x7eb48: lights[2] */
extern char *boom2_pic;                  /* 0x7c7f4: boom_pics[1] */
extern char *boom3_pic;                  /* 0x7c7f8: boom_pics[2] */
extern char *boom4_pic;                  /* 0x7c7fc: boom_pics[3] */
extern char *taken_pic;                  /* 0x7eae8: GENEF.SP: over the animal that player one chose */
extern char *mark_pic;                   /* 0x7c528: GENEF.SP: rec_marker */
extern char *swipe_pic;                  /* 0x7c52c: GENEF.SP: the three rings round the kart */
extern char *arrow_pic;                  /* 0x7eae4: GENEF.SP: the cursor of the volume menu and the time trials */
extern short nsprattr;                   /* 0x88b82: how many attrs */
extern struct ent ents[9];               /* 0x73938: 12-byte records {id, ?, x, y, ?, frame}; find12 (0x16A7C) searches 8 of them by x, y */
extern short nents;                      /* 0x88b8e: short, 4 after ents_init */
extern short *scalep;                    /* 0x7d838: the table that makes the next picture smaller */
extern short *scale_size;                /* 0x7d764: into it: width and height */
extern short *scales[];                  /* 0x6e470: six sets of tables, for 20 sizes each: the first is for karts */
extern short *scales_ent[];              /* 0x6e560: the set for things and water */
extern int car_locked[];                 /* 0x7d338: for each animal: may not be chosen */
extern short car_taken;                  /* 0x88c68: the animal that player one chose */
extern short wfont_w;                    /* 0x88c2e: size of a letter of wtext */
extern short wfont_h;                    /* 0x88c10: the same */
extern char *sfont[];                    /* 0x6a4c8: sprite pointers indexed by character code (overlaps the other sp6a... tables) */
extern char border;                      /* 0x88ce8: char, box colour for f371e4 */
extern char ink;                         /* 0x88ce9: char, box colour for f371e4 */

/* ---- input.c */

extern short joy_cx;                     /* 0x88b5c: control from the config */
extern short joy_cy;                     /* 0x88b5e */
extern short joy_lim_l;                  /* 0x88b52 */
extern short joy_lim_r;                  /* 0x88b3c */
extern short joy_lim_u;                  /* 0x88b3e */
extern short joy_lim_d;                  /* 0x88b48 */
extern volatile int ticks3;              /* 0x7ea74: volatile int timer */
extern int com_delay0;                   /* 0x7edbc: comdelay from the settings */
extern volatile char last_scan;          /* 0x88cd0: the last scancode of the keyboard, 0x80 added when released */
extern int net_bad_max;                  /* 0x7ed34: net_bad above this ends the link */
extern int byte_timeout;                 /* 0x7ed20: ticks that net_recv waits for a byte */
extern int noise_timeout;                /* 0x7ed1c: ticks of noise after which net_recv gives up */
extern int oldkbd_off;                   /* 0x7d58c: the keyboard interrupt of DOS */
extern short oldkbd_seg;                 /* 0x7d5a4: its selector */
extern unsigned char chat_out;           /* 0x88cf3: the second byte for net_key: in menus 1 asks for the chat, in a race the giggle 1..6 */
extern unsigned char keys_out;           /* 0x88cf0: this computer's keys for net_key: bits KEYS_ and NET_ in src/game/defs.h */
extern unsigned char keys_in;            /* 0x88cef: the other computer's keys, from net_key */

/* ---- menu.c */

extern short menu_kind;                  /* 0x88bb0: which menu it is (MENU_ in src/game/defs.h): where the pointer starts, whether the mowers drive, what Esc does */
extern short mower_choice;               /* 0x88b86: where the pointer starts in menu kind 5; 1 from the start, and no menu has that kind */
extern short race_cup;                   /* 0x88bb6: 1 bronze, 2 silver, 3 gold wheels */
extern short main_choice;                /* 0x88bb8: the row chosen in the main menu, where its pointer starts the next time */
extern short menu_choice;                /* 0x88c80: the row where the pointer of menu() starts; its callers keep the row chosen here too */
extern short v88c28;                     /* 0x88c28: cleared when the menu returns a choice */
extern short chat_in;                    /* 0x88cf2: the other computer's chat_out */
extern short box_h;                      /* 0x88bee: height of a menu's box in a race, for what is behind it */
extern short box_x;                      /* 0x88bf0: its left side */
extern short box_y;                      /* 0x88bf2: its top */
extern short box_w;                      /* 0x88c00: its width */
extern char key_down;                    /* 0x88cd2: the arrow key down */
extern char key_up;                      /* 0x88cdb: the arrow key up */
extern char key_select;                  /* 0x88cce: Enter or the space bar */
extern char left_key_down;               /* 0x7b6d9: ctl_keys[0][K_LEFT].down, where the bytes need a name of its own */
extern char right_key_down;              /* 0x7b6db: ctl_keys[0][K_RIGHT].down, the same */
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
extern short turn_fast;                  /* 0x88c7c: how far steering turns, from the engine */
extern short turn_slow;                  /* 0x88c7a: half of turn_fast */
extern short turn_hop;                   /* 0x88c54: how far while skidding or hopping */
extern short cpu_speed;                  /* 0x7e794: speed of the computer's drivers at the start */
extern short cpu_top;                    /* 0x88b84: their top throttle, from the class */
extern int frame_ticks0;                 /* 0x7ed08: frame_ticks from the command line */
extern int frame_ticks;                  /* 0x7ea5c: a frame takes at least so many ticks */
extern short finish_x;                   /* 0x88c04: a point at the start line */
extern short finish_y;                   /* 0x88c06: the same */
extern short nlines;                     /* 0x88b7a: parts of the driving line */
extern int duck_level;                   /* 0x7eca4: won shoot-outs with ducks: the number of targets grows with it */
extern char menu_rows[][0x3c];           /* 0x7bc00: the same rows as an array that starts at row 0 */
extern short detail_full;                /* 0x7ee58: the detail level for a whole screen: 1 high, 2 medium, 3 low */
extern short detail_split;               /* 0x774de: the detail level for a split screen: 1 high, 2 medium, 3 low */
extern short escaped;                    /* 0x88b9e: a menu was left with Esc; main_menu also uses it as an index of saved_games */
extern short detail_lvl;                 /* 0x88c20: how much detail: 1 all, 2, 3 the least */
extern int link_baud;                    /* 0x7ebd4: the speed of the serial port, 9600 to 57600 */
extern int link_edition;                 /* 0x7ec9c: the lower edition of two linked computers */
extern int edition;                      /* 0x7eca0: 1 shareware, 2 registered, 3 registered and upgraded */
extern int kid_mode;                     /* 0x7edb0: set by KID MODE in the class menu: slow engines, three laps */
extern int records_engine;               /* 0x7ecb8: the engines whose records are loaded (records_load) */

/* ---- race_setup.c */

extern short order_a[];                  /* 0x7d7cc: 8-entry start-order table (positions x) */
extern short order_b[];                  /* 0x7d7e0: 8-entry start-order table (positions y) */
extern short grid[];                     /* 0x70720: the animals in the order of the start */
extern struct trkline trklines[];        /* 0x72350: the driving line, in parts, for the computer's drivers */
#pragma aux trklines "_arr72350"
extern struct trkline *curline;          /* 0x7d7f8: the part of the driving line at work */
extern short fall_pics;                  /* 0x88c4e: how many pictures it has */
extern short win_pics;                   /* 0x88c50: how many */
extern short lose_pics;                  /* 0x88c52: how many */
extern int face_mem;                     /* 0x7d6c8: the memory for the pictures of the players' own animals */
extern int setp;                         /* 0x7d868: into the set at work */
extern int set_now;                      /* 0x7d87c: the set at work */
extern int set_onep;                     /* 0x7d884: set_one */
extern int set_twop;                     /* 0x7d888: set_two */
extern char face_files[];                /* 0x7bba0: the picture file of each animal */
extern char fall_anim_mem[];             /* 0x7b2d0: fall_anim less 8 bytes */
extern char up_anim_mem[];               /* 0x7b324: up_anim less 4 bytes */
extern char lose_anim_less[];            /* 0x7b374: lose_anim less 4 bytes */
extern short link_split;                 /* 0x88bd0: split_screen as chosen for a linked game */
extern short cup_race;                   /* 0x88b88: which race of the cup, 1..5 */
extern short file_found;                 /* 0x88bd6: datfind's answer */
extern short zone;                       /* 0x88c90: which shoot-out zone, 0..5 */
extern int bonus_won;                    /* 0x7ed98: this cup has a bonus race */
extern int bonus_race;                   /* 0x7ec80: 0 no, 1 won one, 2 it was driven */
extern int race_song;                    /* 0x7eb00: the memory with the song of the race */
extern char *page_src;                   /* 0x7eb54: the picture that goes to the page */
extern char placeic_c[];                 /* 0x6e6ec: place_pics, for race_load */
#pragma aux placeic_c "_arr6e6ec"

/* ---- race_menus.c */

extern int song_menu2;                   /* 0x7c658: number of the song in the race menus */
extern int cup_race_kept;                /* 0x7ecf0: the race of the cup for the next time trial, -1 none */
extern int upgrade_lock;                 /* 0x7e574: what only the full version has cannot be chosen */
extern short dac_first;                  /* 0x88b1e: the first colour that dac_load sets */
extern short dac_count;                  /* 0x88b10: short, set to 1 by the bonus menus (palette/ent refresh flag) */
extern short from_cup_menu;              /* 0x88c58: the cup or zone menu was on the screen */
extern char esc_now;                     /* 0x88cec: Esc, for this frame of a menu */
extern char *cup_pal;                    /* 0x7d84c: the palette of cup_menu's pictures */
extern char msg1_alias[];                /* 0x7c854: netstats[1] */
extern char msg2_alias[];                /* 0x7c890: netstats[2] */
extern char msg3_alias[];                /* 0x7c8cc: netstats[3] */
extern char *zone_pal;                   /* 0x7d848: the palette of zone_menu's picture */
extern short zone_choice;                /* 0x88c96: the zone in the menu, 6..11 */
extern int catch_up;                     /* 0x7ece0: how near the computer's drivers stay, from the class */
extern char cls_name[];                  /* 0x6aa40: the class, for the leader board */

/* ---- car_select.c */

extern int v7ecc8;                       /* 0x7ecc8: set to 1 by classes_menu. Nobody reads it */
extern short *scales_text[];             /* 0x6e5b0: the set for the letters of wtext */
extern int hits_target;                  /* 0x7eda0: how many hits win a shoot-out */
extern short no_joy2;                    /* 0x7712c: player two has no joystick */
extern char *fade_pal;                   /* 0x7d854: the palette to fade in */
extern short duck_face_alias;            /* 0x7ec6c: duck_face as a short */
extern short digger_face_alias;          /* 0x7ec70: digger_face as a short */
extern char scores[];                    /* 0x77758: the records */
extern char *cur_score;                  /* 0x7d8a8: the row of tbl77758 at work */
extern char ctl_names[];                 /* 0x77432: the names of the controls, for the help screen */
extern short pad_one;                    /* 0x77128: a game pad, for player one */
extern short pad_two;                    /* 0x7712a: a game pad, for player two */
extern short menu_fade;                  /* 0x88bda: 1 when the next menu has to fade in; the `fade` of menu() */

/* ---- scores.c */

extern int my_points;                    /* 0x7ed5c: the player's points, for the record table */

/* ---- link.c */

extern struct comport comports[];        /* 0x77240: port and interrupt of each serial port */
extern int com_port;                     /* 0x7ec50: the serial port used, an index of comports */
extern char modemdial[];                 /* 0x771bc: what the modem gets before the number */
extern char phone[];                     /* 0x7ebdc: the number to call */
extern short resume_game;                /* 0x88c98: 0 new, 1 the saved game of one player, 2 of two */
extern short demo_count;                 /* 0x88c9a: how many there are */
extern short song_turn;                  /* 0x88bce: which of the cup's three songs is next */
extern short race_next;                  /* 0x88c08: 3 there is another race in this cup, 0 not */
extern int demo_cup;                     /* 0x7ec5c: race_cup of the next demo */
extern int demo_race;                    /* 0x7ec58: cup_race of the next demo */
extern int demo_player;                  /* 0x7ec60: the animal of the next demo */
extern int v7ec90;                       /* 0x7ec90: int, cleared per demo race */
extern int demo_quit;                    /* 0x7ec68: Esc ended the demo */

/* ---- main_menu.c */

extern int test_first;                   /* 0x7eb08: plays test_sound at once */
extern int test_sound;                   /* 0x7eaf8: handle of the sound in the volume menu */
extern char *test_data;                  /* 0x7abc0: voices[21].data */
extern int frame_began;                  /* 0x7e724: ticks at the start of the frame */
extern char credits[][0x2c];             /* 0x632f0: char[][0x2c] credit lines ("PROGRAMMING AND DESIGN" first) */
extern struct cbox cboxes[];             /* 0x7b198: struct {short x, y, x2;}[], one per printed credit line, used from [1] (credits_page) */
extern int link_race;                    /* 0x7ed9c: two_race as chosen for a linked game */
extern short link_detail;                /* 0x88cb8: the lower detail of the two computers */
extern struct saved_game saved_games[];  /* 0x774e4: the saved game: [0] of one player, [1] of two */
#pragma aux saved_games "_saved1_on"
extern struct pbook pbook[];             /* 0x77284: phonebook, 0x30-byte {int, name[0x16], number[0x16]}, [1..6] (main_menu) */
extern int cable_port;                   /* 0x77174: the serial port for a cable */
extern int modem_port;                   /* 0x77178: the serial port with the modem */
extern int v7ebb4;                       /* 0x7ebb4 */
extern int v7ebd0;                       /* 0x7ebd0 */
extern int v7ebd8;                       /* 0x7ebd8 */
extern short after_intro;                /* 0x88bd4: the main menu is shown for the first time */
extern short detail_kept;                /* 0x88c1e: detail_lvl, while a game with two players sets its own */
extern short optmap;                     /* 0x775d0: short, OVERHEAD MAP ON/OFF (main_menu) */
extern short optclock;                   /* 0x775d2: short, CLOCK DISPLAY ON/OFF (main_menu) */
extern short optspeed;                   /* 0x775d4: short, SPEEDOMETER ON/OFF (main_menu) */
extern char *faces_mem;                  /* 0x7d708: the memory for the pictures of all animals */
extern char msg5[];                      /* 0x7c944: netstats[5] */

/* ---- karts.c */

extern char *ent_mem;                    /* 0x7eb20: the memory for the things on the track */
extern char *ent_next;                   /* 0x7eb4c: where the next one goes */
extern int weapon_ent;                   /* 0x7eda4: the thing that gives weapons */
extern struct ent *curent;               /* 0x7d7f4: the thing on the track at work */
extern char entname[];                   /* 0x6a508: the file with the things on the track */
extern short edited;                     /* 0x88bea: own tracks: files next to the game come first and missing ones are allowed */
extern short lx0;                        /* 0x88ba4: short, line start x (line_points), left at the end point */
extern short ly0;                        /* 0x88bc2: short, line start y */
extern short lx1;                        /* 0x88ba6: short, line end x */
extern short ly1;                        /* 0x88bc4: short, line end y */
extern short *linep;                     /* 0x7ed10: short *, output cursor of line_points */
extern short at_x;                       /* 0x88b68: the point of the track that the kart is on */
extern short at_y;                       /* 0x88b6a: the same */
extern short hit_what;                   /* 0x88bae: 0 nothing, 1 the map, 2 a thing, 3 a driver, 4 a ramp */
extern int probe_x;                      /* 0x7d7a4: a point on the track, for surface_at */
extern int probe_y;                      /* 0x7d7a8: the same */
extern int surf_class;                   /* 0x7e568: what surface_at found there: SURF_... */
extern struct player *curdriver;         /* 0x7d800: &players[...] of the driver at work */
extern struct shot shots[61];            /* 0x7f2b0: all shots */
#pragma aux shots "_arr7f2b0"
extern struct shot *curshot;             /* 0x7d874: the shot at work */
extern int spin_anim[][2];               /* 0x7b448: the kart spins round */
extern struct kart *kart_kept;           /* 0x7d5ac: curkart, while shot_hit looks at another */
extern short cur_player_kept;            /* 0x88b02: cur_player, the same */
extern int turn_anim[][2];               /* 0x7b518: the kart turns left and right */
extern short turn_right;                 /* 0x88b90: how far the kart turns in this frame */
extern short turn_left;                  /* 0x88b92: the same */
extern short race_state;                 /* 0x88c44: 0 before the lights, 1 the lights are on, 2 racing */
extern short steer_left;                 /* 0x88b8c: the player steers left */
extern short steer_right;                /* 0x88b98: the player steers right */
extern int skid_from[];                  /* 0x7b4d8: its first picture */
extern int skid_to[];                    /* 0x7b508: its last picture */
extern struct crec crecs[];              /* 0x79a28: what is in view, for sprites_draw */
#pragma aux crecs "_arr79a28"
extern short self_rec;                   /* 0x88c12: the crec of the player's own kart */
extern short race_over;                  /* 0x88c3c: 0 while the race goes on */
extern short bump_speed;                 /* 0x88bf6: a bump that also changes the speed */
extern short swipe_state;                /* 0x88c8c: three rings go up (1) and down (2) round the kart, 3 ready */
extern short fall_state;                 /* 0x88c42: flight of the kart after a crash: 1 up, 2 at the top, 3 down, 4 gone */
extern short fall_pic;                   /* 0x88c32: its picture */
extern short fall_y;                     /* 0x88c1a: its height on the screen */
extern short bump_row;                   /* 0x88bfc: crec.row of who was hit */
extern short bump_side;                  /* 0x88bfe: crec.side of who was hit */
extern short swipe_done;                 /* 0x88c9e: the rings are nearly down */
extern struct sndrec18 voice_plays[];    /* 0x7a9dc: voices[].plays, for kart_bump */
extern struct sndrec10 sfx_plays[];      /* 0x7b100: sfxchans[].plays, for kart_bump */
extern int look_anim[][2];               /* 0x7b418: the driver looks aside */
extern short swipe_y[];                  /* 0x80ae8: where each of the three is */
extern int wall_right;                   /* 0x7e56c: a wall just to the right */
extern int wall_left;                    /* 0x7e570: a wall just to the left */
extern int dir_x;                        /* 0x7d614: the direction ahead, times 65536 */
extern int dir_y;                        /* 0x7d5e4: the same */
extern int vec_k;                        /* 0x7d608: vec_scale: times this */
extern int vec_x;                        /* 0x7d5f8: vec_scale: a direction */
extern int vec_y;                        /* 0x7d5f4: the same */
extern int move_heading;                 /* 0x7d678: the heading of this move */
extern int dirl_x;                       /* 0x7d61c: the direction a little to one side */
extern int dirl_y;                       /* 0x7d5ec: the same */
extern int dirr_x;                       /* 0x7d618: the direction a little to the other side */
extern int dirr_y;                       /* 0x7d5e8: the same */
extern int step_x;                       /* 0x7d768: the view goes round the kart: how far */
extern int step_y;                       /* 0x7d76c: the same */
extern int from_x;                       /* 0x7d798: where it was */
extern int from_y;                       /* 0x7d79c: the same */
extern int *vecp;                        /* 0x7d690: into vectors */
extern char *vectors;                    /* 0x7d6a0: x and y for each of the 1920 headings */
extern short vec_kx;                     /* 0x7d610: vec_scale: the answer */
extern short vec_ky;                     /* 0x7d620: the same */
extern short move_speed;                 /* 0x88b94: the speed of this move */
extern short water_kind;                 /* 0x88bd8: the surface that the kart fell into */
extern struct surf surfs[];              /* 0x741f8: the kinds of ground */
extern struct surf *cursurf;             /* 0x7d89c: the road surface at work */
extern struct surf *water_surf;          /* 0x7d8a0: the surface whose splash the kart gets */
extern short speeds[];                   /* 0x7e730: the speed for each throttle */
extern int shot_heading;                 /* 0x7eb9c: its heading */
extern char *shot_pic;                   /* 0x7eb04: the next shot: its picture */
extern short shot_frames;                /* 0x88bc0: how many pictures */
extern int sky_first;                    /* 0x7d824: the lowest sky_at */
extern int sky_from_last;                /* 0x7d828: the same picture as sky_last, one screen earlier */
extern int sky_from_first;               /* 0x7d82c: the same picture as sky_first, one screen later */
extern int sky_last;                     /* 0x7d830: the highest sky_at */

/* ---- projection.c */

extern char file_name[];                 /* 0x7d7b8: the name of a file to load */
extern char track_name[];                /* 0x7d770: its first part: the number of the track */
extern short thing_x;                    /* 0x88b20: the point that is projected */
extern short thing_y;                    /* 0x88b22: the same */
extern int sight_right;                  /* 0x7d670: the headings at the edges of the view */
extern int sight_left;                   /* 0x7d674: the same */
extern int slopes[];                     /* 0x6e858: for each heading, for in_sector */
extern short view_shown;                 /* 0x88be0: view_on of the current player */
extern struct sprset *sets;              /* 0x7d868: animset or sprset at work */
#pragma aux sets "_setp"
extern short set_found;                  /* 0x88bfa: the picture of the kart is one with dust */
extern int swap_n;                       /* 0x7d864: rec_swap: how many longs */
extern struct crec *swap_tmp;            /* 0x7d894: rec_swap: room for one record */
extern struct crec *swap_a;              /* 0x7d88c: rec_swap: the first record */
extern struct crec *swap_b;              /* 0x7d880: rec_swap: the second record */
extern short sight_x1;                   /* 0x88c16: the box round what is in view */
extern short sight_y1;                   /* 0x88c18: the same */
extern short sight_x2;                   /* 0x88c2a: the same */
extern short sight_y2;                   /* 0x88c2c: the same */
extern short self_hidden;                /* 0x88ca8: the player's own kart is not drawn */
extern int lens[];                       /* 0x6b7f8: for each column of the screen: a correction of the distance */
extern short ground_y[];                 /* 0x6bd00: for each distance: the row where something stands */
extern char *boom_pics[];                /* 0x7c7f0: GENEF.SP: the kart is hit */
#pragma aux boom_pics "_gn7c7f0"
extern struct attr attrs[];              /* 0x72998: the things that can be on a track, and their pictures */
#pragma aux attrs "_sprattr"
extern int shot_from;                    /* 0x7d5d0: the heading of who shoots */
extern short *scales_shot[];             /* 0x6e600: the set for shots */
extern short light;                      /* 0x88c5e: which picture of the starting lights */
extern short lights_x;                   /* 0x88c4a: where the starting lights are on the track */
extern short lights_y;                   /* 0x88c4c: the same */
extern int lights_start;                 /* 0x7eba8: ticks2 when the lights went on */
extern char *lights[];                   /* 0x7eb40: the starting lights */
#pragma aux lights "_gn7eb40"
extern int up_anim[];                    /* 0x7b328: the kart flies up after a crash */
extern int fall_anim[];                  /* 0x7b2d8: the kart comes down after a crash */
extern int fall_time;                    /* 0x7e72c: ticks2 of its last change */

/* ---- files.c */

extern char *screen0_s[];                /* 0x6a978: screen0 under another type */
#pragma aux screen0_s "_screen0"
extern char road_files[2][14];           /* 0x7eabc: the pictures of the road, from the .GAM file */
#pragma aux road_files "_arr7eabc"
extern char road2_files[2][14];          /* 0x7eaa0: the other two */
#pragma aux road2_files "_arr7eaa0"
extern char back_file[];                 /* 0x6a4e0: the picture behind the track */
#pragma aux back_file "_arr6a4e0"
extern char pic_file[];                  /* 0x7d784: gam7eabc[0], which track_load loads */
extern short cycle_wait;                 /* 0x88b60: frames since the last step; 0 the track has none */
extern short cycle_every;                /* 0x88b5a: a step after so many frames */
extern short cycle_rest;                 /* 0x88b4e: the same for step 3 */
extern short cycle4_every;               /* 0x88b4c: a step after so many frames */
extern char *effect_next;                /* 0x7d80c: where the next picture goes */
extern char *effect_mem;                 /* 0x7d820: the memory for EFFECTS.SP */
extern short nsurfs;                     /* 0x88b7c: surfaces, less one */
extern char *road_to;                    /* 0x7eb58: where the next picture of the road goes */
extern char *road_from;                  /* 0x7d99c: screen0 */
extern char *tiles_mem;                  /* 0x7d75c: the pictures of the road */
extern int tiles_size;                   /* 0x7d604: bytes of the pictures of the road */
extern struct rdrec line_rec;            /* 0x7ee0c: a line of the driving line, from the .RD file */
#pragma aux line_rec "_arr7ee0c"
extern char shrink_file[];               /* 0x7eb6c: the SHRINK picture of the track: the map */
#pragma aux shrink_file "_arr7eb6c"
extern char par_file[];                  /* 0x6a4b8: the .PAR file of the track */
#pragma aux par_file "_arr6a4b8"
extern char sin_table[0x6c][8];          /* 0x7ad88: the .SIN file of the track */
#pragma aux sin_table "_arr7ad88"
extern char *sin_start;                  /* 0x7d870: sin_table */
extern char *tiles_base;                 /* 0x7d64c: the first picture of the ground */
extern char *tilemap;                    /* 0x7d6a4: the picture of each piece of the ground */
extern int scale_w;                      /* 0x7d648: 128: the same */
extern int *tilep;                       /* 0x7d688: into tilemap */
extern short *line_mem;                  /* 0x7ed14: the memory for the points of the driving line */
extern short quarter_cells;              /* 0x88ba0: ncells / 4. Nobody reads it */
extern struct kartset kartsets[];        /* 0x7d8b4: the files with the scales */
#pragma aux kartsets "_arr7d8b4"
extern short *scale_mem;                 /* 0x7d844: the memory for scales */
extern short *kartfr[][20];              /* 0x6e470: scales, by set and size */
#pragma aux kartfr "_scales"
extern int scalep_add;                   /* 0x7d838: scalep as a number */
#pragma aux scalep_add "_scalep"
extern char map_dot_x[];                 /* 0x802cc: where a point of the track is on the small map */
#pragma aux map_dot_x "_map_dot_x"
extern char map_dot_y[];                 /* 0x7faca: the same */
#pragma aux map_dot_y "_map_dot_y"
extern char *ndist;                      /* 0x7d660: NDIST from the data file */
extern int vectors_size;                 /* 0x7d640: bytes of vectors */
extern int ndist_size;                   /* 0x7d658: its size */
extern int tilemap_size;                 /* 0x7d600: bytes of tilemap */
extern int kartsets_size;                /* 0x7d628: bytes of the pictures of the karts */
extern int vectors_at;                   /* 0x7d6a0: vectors, as a number */
#pragma aux vectors_at "_vectors"
extern int ndist_at;                     /* 0x7d660: ndist, as a number */
#pragma aux ndist_at "_ndist"
extern int tilemap_at;                   /* 0x7d6a4: tilemap, as a number */
#pragma aux tilemap_at "_v7d6a4"
extern int scale_mem_at;                 /* 0x7d844: scale_mem, as a number */
#pragma aux scale_mem_at "_scale_mem"
extern int tiles_mem_at;                 /* 0x7d75c: tiles_mem, as a number */
#pragma aux tiles_mem_at "_tiles_mem"
extern int vectors_y_at;                 /* 0x7d69c: vectors + 4: the y of the first one */
#pragma aux vectors_y_at "_v7d69c"
extern int a698;                         /* 0x7d698 */
#pragma aux a698 "_v7d698"
extern int big_mem_at;                   /* 0x7d750: big_mem, as a number */
#pragma aux big_mem_at "_v7d750"
extern short banner_steps;               /* 0x88b80: the points in gig7b548 */

/* ---- drivers.c */

extern int heading_plus;                 /* 0x7d5c8: the heading of dirl or dirr */
extern int heading_minus;                /* 0x7d5cc: the same */
extern short cycle4_step;                /* 0x88b38: which of the four */
extern short cycle_step;                 /* 0x88b3a: which of the nine */
extern short cycle4_wait;                /* 0x88b50: frames since the last of the four */
extern char *dac_src;                    /* 0x7d744: the colours for dac_put5 and dac_put8 */
extern char *cycle_pal;                  /* 0x7d758: the colours that move */
extern char *cycle4_pal;                 /* 0x7d6d0: its second part: four steps of four colours */
extern short octant;                     /* 0x88c0e: a heading in 8 (or 16) directions */
extern short octant_view[];              /* 0x7d328: the picture for each octant */
#pragma aux octant_view "_arr7d328"
extern short my_octant;                  /* 0x88c30: octant of the player who looks */
extern short side_seen[][8];             /* 0x706a0: which picture of a kart: my_octant and its direction */
#pragma aux side_seen "_arr706a0"
extern int duck_face;                    /* 0x7ec6c: the face of a target of the duck shoot */
#pragma aux duck_face "_duck_face_alias"
extern int duck_score;                   /* 0x7edb4: hits in the duck shoot */
extern short cpu_steps;                  /* 0x88c24: how many steps along the line a driver makes */
extern short hop_speed;                  /* 0x7e85c: the speed during a jump */
extern short cheers;                     /* 0x88c9c: how often the animal called after losing */
extern short lose_pic;                   /* 0x88c5c: the picture of the animal that lost */
extern short end_rounds;                 /* 0x88c3a: how often the last animation was shown */
extern short win_pic;                    /* 0x88c5a: the picture of the animal that won */
extern short end_anim;                   /* 0x88c36: the animation of the animal after the finish */
extern int skid_anim[][2];               /* 0x7b4d8: a skid */
#pragma aux skid_anim "_skid_from"
extern int lose_anim[];                  /* 0x7b378: the animal that lost */
#pragma aux lose_anim "_arr7b378"
extern int win_anim[][2];                /* 0x7b238: the animal that won */
#pragma aux win_anim "_arr7b238"
extern int vec_kx_alias;                 /* 0x7d610: vec_kx as an int */
#pragma aux vec_kx_alias "_v7d610"
extern int vec_ky_alias;                 /* 0x7d620: vec_ky as an int */
#pragma aux vec_ky_alias "_v7d620"

/* ---- hud.c */

extern char *small_digits[];             /* 0x6e380: digits of 10 by 9, by character */
#pragma aux small_digits "_arr6e380"
extern int song_over;                    /* 0x7c650: number of the song at game over */
extern char *time_digits[];              /* 0x7d618: digits of the clock, by character */
#pragma aux time_digits "_arr7d618"
extern struct gigpt banner_path[];       /* 0x7b548: how a banner moves */
#pragma aux banner_path "_arr7b548"
extern int total_time;                   /* 0x7eccc: the time of the race */
extern int duck_time;                    /* 0x7ec88: the length of the duck shoot */
extern int time_up;                      /* 0x7ec84: the time is over */
extern short msg_shown;                  /* 0x88c48: result_msg set a text */
extern short msg_x;                      /* 0x88b66: where it goes */
extern char msg_text[];                  /* 0x6aa18: the text */
#pragma aux msg_text "_arr6aa18"
extern char *speed_digits[];             /* 0x7c118: digits of the speed, by character */
#pragma aux speed_digits "_arr7c118"
extern char *place_pics[];               /* 0x6e6ec: the place in the race */
#pragma aux place_pics "_arr6e6ec"

/* ---- results.c */

extern struct standing standings[];      /* 0x799d8: the drivers by points */
#pragma aux standings "_arr799d8"
extern char racename[];                  /* 0x6aa68: the name of the cup */
#pragma aux racename "_arr6aa68"
extern char *big_digits[];               /* 0x6e350: digits of 22 by 29, by character */
#pragma aux big_digits "_arr6e350"
extern struct hiscore duckfame[4];       /* 0x6e768: the four best of the duck shoot */
#pragma aux duckfame "_arr6e768"
extern int song_win;                     /* 0x7c64c: number of the song of the results */
extern int digger_face;                  /* 0x7ec70: the other one */
#pragma aux digger_face "_digger_face_alias"
extern char *flag_pics[];                /* 0x7eb24: GENEF.SP */
#pragma aux flag_pics "_gn7eb24"
extern volatile char ctl_left_v;         /* 0x88cd5: ctl_left as a volatile */
#pragma aux ctl_left_v "_ctl_left"
extern volatile char ctl_right_v;        /* 0x88cdd: ctl_right as a volatile */
#pragma aux ctl_right_v "_ctl_right"
extern volatile char ctl_up_v;           /* 0x88cd6: ctl_up as a volatile */
#pragma aux ctl_up_v "_ctl_up"
extern volatile char ctl_down_v;         /* 0x88cd3: ctl_down as a volatile */
#pragma aux ctl_down_v "_ctl_down"
extern char *work_pal;                   /* 0x7d858: a palette that is changed or kept */
extern short cup_first;                  /* 0x88bec: the first of this cup in cup_pics */
extern char praise1[][0x28];             /* 0x63d44: the texts for the first place, by race */
#pragma aux praise1 "_arr63d44"
extern char praise2[][0x28];             /* 0x63e0c: for the second */
#pragma aux praise2 "_arr63e0c"
extern char praise3[][0x28];             /* 0x63ed4: for the third */
#pragma aux praise3 "_arr63ed4"

/* ---- shots.c */

extern unsigned char gig_asked;          /* 0x88ce0: player one wants giggle 1..6 */

/* ---- net.c */

extern int net_bad;                      /* 0x7ed60: messages in a row that were wrong */
extern unsigned char recv_keys;          /* 0x88cf6: the message that came in: keys */
extern unsigned char recv_chat;          /* 0x88cf5: the same: giggle or letter */
extern short recv_seq;                   /* 0x88cb0: the same: number */
extern int net_seq;                      /* 0x7ed8c: number of the message to send */
extern int view_done;                    /* 0x7ed6c: what player one sees was drawn, while net_key waited */
extern int rest_done;                    /* 0x7ed74: the rest of the frame too */
extern int wait_kept;                    /* 0x7edac: net_key's wait */
extern int resend_kept;                  /* 0x7edb8: net_key's resend */
extern int net_waits;                    /* 0x7ed94: waits for an answer */
extern short seq_low;                    /* 0x88cae: its low byte */
extern unsigned char keys_next;          /* 0x88cf1: the keys that count in the next frame */
extern unsigned char chat_next;          /* 0x88cf4: the same for the giggle or letter */
extern unsigned char chat_in_b;          /* 0x88cf2: chat_in as a byte */
#pragma aux chat_in_b "_chat_in"
extern int com_start;                    /* 0x7ea68: when com_wait_byte or com_expect began */
extern short v88cac;                     /* 0x88cac */
extern short v88cb2;                     /* 0x88cb2 */
extern char hangup_text[];               /* 0x7d2d8: NO CARRIER */
#pragma aux hangup_text "_arr7d2d8"

/* ---- demo.c */

extern struct demorun demo_runs[];       /* 0x7d9a0: the demo: keys and for how many frames */
#pragma aux demo_runs "_arr7d9a0"
extern int demo_at;                      /* 0x7d994: which of demo_runs */
extern int demo_left;                    /* 0x7e564: frames that it still lasts */
extern FILE *demo_out;                   /* 0x7eb68: the file with a new demo */
extern unsigned char demo_keys;          /* 0x88cca: the keys of this frame */
extern struct trialrec trials[];         /* 0x70730: the time trial records */
#pragma aux trials "_arr70730"

/* ---- race.c */

extern short player1_x;                  /* 0x6aaa6: players[0].x, for view_at_curpos */
#pragma aux player1_x "_v6aaa6"
extern short player1_y;                  /* 0x6aaa8: players[0].y, the same */
#pragma aux player1_y "_v6aaa8"
extern int scan_now;                     /* 0x7ed90: last_scan, for the giggles */
extern unsigned char gig_asked2;         /* 0x88cdf: the same for player two */
extern short joy_updown;                 /* 0x774e0: up and down of the joystick are hop and brake */
#pragma aux joy_updown "_v774e0"
extern volatile unsigned char last_scan_u; /* 0x88cd0: last_scan as an unsigned */
#pragma aux last_scan_u "_last_scan"
extern volatile unsigned char keys_in_v; /* 0x88cef: keys_in as a volatile */
#pragma aux keys_in_v "_keys_in"
extern int keys_two;                     /* 0x7d8b0: player two's key table on the same computer */
extern int down2_kept;                   /* 0x7ed70: ctl_down of the joystick of player two */
extern int up2_kept;                     /* 0x7ed88: ctl_up of the joystick of player two */
extern int heading2;                     /* 0x7d5dc: curpos of player two */
extern short first_frame;                /* 0x88c56: race_frame2 has done its first frame */
extern int nplayers_all;                 /* 0x7ecb0: nplayers as an int */
#pragma aux nplayers_all "_v7ecb0"
extern short v88b62;                     /* 0x88b62 */
extern short v88b64;                     /* 0x88b64 */
extern short joy_updown2;                /* 0x774e2: the same for player two */
#pragma aux joy_updown2 "_v774e2"
extern int surf_start;                   /* 0x7ed18: surf_class at the start. Nobody reads it */
extern int pts_first;                    /* 0x7ed58: points for the first place */
extern int pts_second;                   /* 0x7ed54: points for the second */
extern int pts_third;                    /* 0x7ed50: points for the third */
extern int race_began;                   /* 0x7ea64: ticks at the start. Nobody reads it */
extern int over_time;                    /* 0x7ea6c: ticks when the race was over */
extern int ticks_kept;                   /* 0x7ec4c: ticks during a pause */
extern int ticks2_kept;                  /* 0x7ebac: ticks2 during a pause */
extern char key88cd1;                    /* 0x88cd1 */
extern char v88ce1;                      /* 0x88ce1 */
extern short split_x;                    /* 0x88c92: edge of the arena for player one */
extern short split_y;                    /* 0x88c94: the same */
extern int song_demo;                    /* 0x7c654: number of the song in the demo */
extern unsigned char brake_key_down;     /* 0x7b6e1: ctl_keys[0][K_BRAKE].down, unsigned */
extern unsigned char hop_key_down;       /* 0x7b6e3: ctl_keys[0][K_HOP].down, unsigned */

/* ---- resources.c */

extern int scale_h;                      /* 0x7d644: 128: size of the table of render_scales */
extern int v7d664;                       /* 0x7d664 */
extern int v7d634;                       /* 0x7d634 */
extern int ioldkbd_seg;                  /* 0x7d5a4: oldkbd_seg as an int */
#pragma aux ioldkbd_seg "_oldkbd_seg"
extern char v88cd9;                      /* 0x88cd9 */
extern char v88ce2;                      /* 0x88ce2 */
extern char v88cd7;                      /* 0x88cd7 */
extern char v88cda;                      /* 0x88cda */
extern char v88cd4;                      /* 0x88cd4 */
extern char v88cdc;                      /* 0x88cdc */
extern short fade_step_alias;            /* 0x88c46: fade_step as a short */
#pragma aux fade_step_alias "_fade_step"
extern short fade_song;                  /* 0x88caa: fade_out also fades the music */
extern char fade_step;                   /* 0x88c46: how much a fade changes each colour at a time */
extern char song_files[][14];            /* 0x7c530: the songs of the five races */
#pragma aux song_files "_arr7c530"
extern int mem_total;                    /* 0x7ebb8: bytes that were asked for */
extern char *menusongs[];                /* 0x7c648: the songs of the menus */
#pragma aux menusongs "_menusong"

/* ---- startup.c */

extern char *big_mem;                    /* 0x7d750: the memory that data_load divides */
#pragma aux big_mem "_v7d750"
extern char *v7d710;                     /* 0x7d710 */
extern char *line_mem_set;               /* 0x7ed14: line_mem, for mem_alloc */
#pragma aux line_mem_set "_line_mem"
extern char *v7ec98;                     /* 0x7ec98 */
extern int mem_need;                     /* 0x7eb88: the size of the piece that is asked for */
extern int map_size;                     /* 0x7d62c: bytes of map */
extern int ent_size;                     /* 0x7eba4: its size, from the settings */
extern int effect_size;                  /* 0x7eba0: its size, from the settings */
extern int skip_intro;                   /* 0x7ecbc: from the command line */
extern int intro_sound;                  /* 0x7aa98: voices[8].handle */
extern char savedir[];                   /* 0x7c158: directory prefix of the .TIM / .HI save files */
#pragma aux savedir "_arr7c158"
extern struct task *task_ticks;          /* 0x7ee00: counts ticks */
#pragma aux task_ticks "_v7ee00"
extern struct task *task_race;           /* 0x7ee04: counts racetime */
#pragma aux task_race "_v7ee04"
extern struct task *comtask_t;           /* 0x7ee08: comtask, with its type */
#pragma aux comtask_t "_comtask"
extern int v7ecdc;                       /* 0x7ecdc */
extern int v7ec78;                       /* 0x7ec78 */
extern int keytab;                       /* 0x7d990: ctl_keys, for the keyboard interrupt */
extern int v7ec54;                       /* 0x7ec54 */
extern int rowtab;                       /* 0x7eb84: where each row of the screen is */
extern int v7d81c;                       /* 0x7d81c */
extern int v7d818;                       /* 0x7d818 */
extern int cfg_comdelay;                 /* 0x775e6: comdelay in the settings file */
#pragma aux cfg_comdelay "_v775e6"
extern short v88c78;                     /* 0x88c78 */
extern short v88c1c;                     /* 0x88c1c */
extern short kbd_busy;                   /* 0x88b30: the keyboard interrupt is at work */
extern short octant_view_set[8];         /* 0x7d328: octant_view, for main */
#pragma aux octant_view_set "_arr7d328"
extern int powers1;                      /* 0x684f0: karts[0].powers: the cheat words of the command line */
#pragma aux powers1 "_v684f0"
extern int powers2;                      /* 0x685f4: karts[1].powers */
#pragma aux powers2 "_v685f4"
extern short side_seen_set[8][8];        /* 0x706a0: side_seen, for main */
#pragma aux side_seen_set "_arr706a0"
extern short speeds_slow[200];           /* 0x7e8c4: speeds of the 6 HP engine */
#pragma aux speeds_slow "_arr7e8c4"
extern short speeds_fast[200];           /* 0x7e584: speeds of the 12 HP engine */
#pragma aux speeds_fast "_arr7e584"
extern char slopes_mem[];                /* 0x6e858: slopes, to load them */
#pragma aux slopes_mem "_arr6e858"
extern short cfg_check;                  /* 0x77430: 250 in a good settings file */
#pragma aux cfg_check "_v77430"
