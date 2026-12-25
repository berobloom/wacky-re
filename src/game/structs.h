/* structs.h: the records of the game. A field without a known meaning has its offset as its name. */

struct task {
    struct task *next;
    struct task *prev;
    void (*service)(struct task *);
    void *data;
};

struct sfxchan {
    int active;
    int handle;
    int plays;
    int pitch;
};

struct pcxhdr {
    char manufacturer;
    char version;
    char encoding;
    char bpp;
    short xmin, ymin, xmax, ymax;
    short hres, vres;
    char pal16[48];
    char reserved;
    char nplanes;
    short bytesperline;
    short palinfo;
    char filler[58];
};

/* 0x7A9C8, 27 of them */
struct voice {
    char *data;                 /* 0x00 */
    int length;                 /* 0x04: the first long of the sample */
    int pitch;                  /* 0x08 */
    int priority;               /* 0x0c */
    int handle;                 /* 0x10 */
    int plays;                  /* 0x14 */
};

struct datent {                 /* 0x65080: the data file's directory */
    char name[14];
    long size;
    long offset;
};

/* 0x741f8, 0x12e bytes per surface class surf_class (kart_move) */
struct surf {
    char k1[0x80];              /* 0x00: per track [track - 1]: 3 = keep the kart's last animation (kart_draw) */
    char k2[0x80];              /* 0x80: the same for the second animation */
    int dust_id;                /* 0x100: the picture data of the wheels' dust: its place in EFFECTS.SP */
    int spray_id;               /* 0x104: the same for the other pictures, of a turning kart */
    short dust_size;            /* 0x108: bytes of one picture */
    short dust_w;               /* 0x10a */
    short dust_h;               /* 0x10c */
    short f10e;                 /* 0x10e: f108 frame size, */
    short f110;                 /* 0x110: f10a/f10c h/w, f112 frames; f114-f11e the second */
    short dust_frames;          /* 0x112 */
    short spray_size;           /* 0x114 */
    short spray_w;              /* 0x116 */
    short spray_h;              /* 0x118 */
    short f11a;                 /* 0x11a: f10a/f10c h/w, f112 frames; f114-f11e the second */
    short f11c;                 /* 0x11c: f10a/f10c h/w, f112 frames; f114-f11e the second */
    short spray_frames;         /* 0x11e */
    int drag;                   /* 0x120: kart.drag */
    short skid_after;           /* 0x124: kart.skid_after */
    int dust_pics;              /* 0x126: the pictures; of water: the splash */
    int spray_pics;             /* 0x12a: the pictures; of water: the driver in it */
};

/* 0x104 bytes; karts[0] and [1] are those of the players on this computer */
struct kart {
    short looking;              /* 0x00: 1 while the driver looks aside at a kart that comes close */
    short look_time;            /* 0x02: an int: ticks2 at the end of a look aside */
    short f04;                  /* 0x04 */
    short hop;                  /* 0x06: the hop button: 1 to the left, 2 to the right */
    short hop_frames;           /* 0x08: frames of the hop, up to 4 */
    short jump;                 /* 0x0a: on a ramp (surface 10): 1 up, 2 down, 3 landing */
    short jump_frames;          /* 0x0c: counts down from 8 */
    short jump_top;             /* 0x0e: the greatest height */
    short height;               /* 0x10: pixels above the road */
    short f12;                  /* 0x12 */
    short reversed;             /* 0x14: left and right are swapped, after a hit by a shot of kind 4 */
    short weapon;               /* 0x16: the weapon held, 3..8; 0 none (findings/game-loop.md) */
    short anim;                 /* 0x18: which animation runs, 1..14 (findings/game-loop.md); 0 none */
    short anim_frame;           /* 0x1a: its frame: the row in the picture table */
    short anim_end;             /* 0x1c: the frame where animation 5 (steering) stops */
    short gripping;             /* 0x1e: 0 during a spin, 1 when it is over */
    short spin;                 /* 0x20: 1 spins to the left, 2 to the right */
    short left_frames;          /* 0x22: frames that left has been pressed */
    short right_frames;         /* 0x24: frames that right has been pressed */
    short speed;                /* 0x26: from the speed table at `throttle`; the surface slows it down */
    short rev_speed;            /* 0x28: follows twice the speed step by step, for the hud */
    int rank_score;             /* 0x2a: lap * 1024 + map cell: calc_places sorts by it */
    int progress;               /* 0x2e: cells driven since the start */
    int anim_time;              /* 0x32: ticks2 of the last animation frame */
    int drag;                   /* 0x36: how the surface slows down, in 65536ths */
    short skid_after;           /* 0x3a: frames of steering at full speed until a skid; from the surface, 0 spins at once */
    short skid;                 /* 0x3c: 1 skids to the left, 2 to the right */
    short spin_after;           /* 0x3e: frames of steering in a skid until a spin: twice skid_after */
    short skid_left;            /* 0x40: what is left of the skid, counts down by 10 */
    short throttle;             /* 0x42: 0..100, 160 in a boost: the row in the speed table */
    short in_water;             /* 0x44: in surface 6 or 15 */
    short spark;                /* 0x46: the kind of sparks of a bump, by side; 0 none */
    short spark_frame;          /* 0x48: 0..3 */
    char *spark_pic;            /* 0x4a: the picture of this frame */
    int *pic;                   /* 0x4e: where the kart's picture is, in the table of its animation */
    short drift_left;           /* 0x52: sideways steps in a left turn, up to 4; 16 in a hop */
    short drift_right;          /* 0x54: the same to the right */
    int surface;                /* 0x56: the kind of surface under the kart */
    short splash;               /* 0x5a: 1 while the kart falls into the water, 2 when it gets out */
    short splash_frame;         /* 0x5c: 0..3 */
    short water_frame;          /* 0x5e: 0..7 */
    int splash_pics;            /* 0x60: pictures of the splash, 0x428 bytes each */
    int water_pics;             /* 0x64: pictures of the driver in the water, 0x300 bytes each */
    short bob;                  /* 0x68: every other frame, for the shaking of a kart that drives */
    short ammo;                 /* 0x6a: shots left, up to 99 */
    short lives;                /* 0x6c: starts at 3 */
    int dust_id;                /* 0x6e: which dust or spray of the wheels is drawn */
    struct surf *dust;          /* 0x72: the surface it belongs to */
    struct surf *ground;        /* 0x76: the record of `surface` */
    short dust_frame;           /* 0x7a: its frame */
    short touched;              /* 0x7c: touches another kart or something on the track */
    short crashed;              /* 0x7e: out of the race until it is put back */
    short fire_held;            /* 0x80: the fire button is still down */
    char f82[0x86 - 0x82];      /* 0x82 */
    int f86;                    /* 0x86: -1 at the start of a race */
    int reversed_time;          /* 0x8a: ticks2 at the start of `reversed` */
    int fire_time;              /* 0x8e: ticks2 when the fire button went down */
    int wrong_time;             /* 0x92: ticks2 at the start of `wrong_way` */
    char f96[0xa2 - 0x96];      /* 0x96 */
    short fa2;                  /* 0xa2: cleared at race start (race_run) */
    short lap_note;             /* 0xa4: LAST LAP! or the lap is shown */
    short wrong_way;            /* 0xa6: drives in the wrong direction */
    short wrong_blink;          /* 0xa8: which of the two signs for it is drawn */
    short bumped;               /* 0xaa: hit something, or skids, in this frame */
    short place;                /* 0xac: 1 for the first */
    short cell;                 /* 0xae: the cell of the track's map where it was last */
    short backward;             /* 0xb0: crossed the line backwards */
    short lap;                  /* 0xb2 */
    short boost;                /* 0xb4: drives faster, after a boost surface (2) */
    short boost_frames;         /* 0xb6: counts down from 16 */
    int fb8;                    /* 0xb8 */
    int gig_count;              /* 0xbc: giggles used, at most 6 */
    int gig;                    /* 0xc0: the giggle shown (F1..F6), 0 none */
    int gig_there;              /* 0xc4: its picture has reached its place */
    int gig_frame;              /* 0xc8 */
    int gig_step;               /* 0xcc: how far the picture has come */
    int wins;                   /* 0xd0: rounds won in a shoot-out */
    int engine_sound;           /* 0xd4: the handle of the engine's sound, -1 none */
    int gig_sound;              /* 0xd8: the handle of the giggle's sound */
    int gig_playing;            /* 0xdc */
    int powers;                 /* 0xe0: bits: 1 boost and 2 jump by buttons, 4, 8 and 16 endless weapons */
    int banner;                 /* 0xe4: the banner of the last lap: 7, 0 none */
    int fe8;                    /* 0xe8 */
    int banner_gig;             /* 0xec: its sound, an index of gigs */
    int banner_there;           /* 0xf0: it has reached its place */
    int banner_frame;           /* 0xf4 */
    int banner_step;            /* 0xf8: how far it has come */
    int banner_sound;           /* 0xfc: the handle of its sound */
    int banner_playing;         /* 0x100 */
};

/* 0x68 bytes; players[] has all drivers in a race, first those of the players on this computer */
struct player {
    short to_line;              /* 0x00: at the start: slides to the track's line, 3 from the one side, 4 from the other */
    short touched;              /* 0x02: 1 in this frame by another kart, 2 out of the race (knocked over or crashed) */
    short pace;                 /* 0x04: of a computer driver: 0 starts, 1 fast after the start, 2 normal, 3 catches up */
    short start_frames;         /* 0x06: how long pace 0 lasts */
    short speed;                /* 0x08: steps along the line in a frame, at pace 2 */
    short fast_speed;           /* 0x0a: the same at pace 1 and 3 */
    short start_speed;          /* 0x0c: the same at pace 0 */
    short fast_frames;          /* 0x0e: how long pace 1 and 3 last */
    short line_left;            /* 0x10: points left in this part of the track's line */
    short shots_out;            /* 0x12: shots on their way: no new one before they are gone */
    short line_off;             /* 0x14: distance to the track's line, gets 4 less in each frame */
    short x;                    /* 0x16 */
    short y;                    /* 0x18 */
    short direction;            /* 0x1a: where the kart points, 0..7: gives its picture */
    short line_part;            /* 0x1c: the part of the track's line, an index of trklines */
    short points;               /* 0x1e: in the cup: the standings */
    unsigned short place;       /* 0x20 */
    short lap;                  /* 0x22 */
    short cell;                 /* 0x24 */
    short face;                 /* 0x26 */
    short glance[2];            /* 0x28: the driver looks at a kart beside: 1 turns, 2 looks, 3 turns back */
    short glance_side[2];       /* 0x2c: 4 or 5 */
    short may_glance[2];        /* 0x30 */
    short glance_frame[2];      /* 0x34 */
    short view[2];              /* 0x38: 0..7: the side that each player sees; 4 is the back */
    int glance_time[2];         /* 0x3c: ticks2 */
    char f44[0x4c - 0x44];      /* 0x44 */
    int hit_time;               /* 0x4c: ticks2 when it was hit */
    int pos;                    /* 0x50 */
    short smoke_step;           /* 0x54: 0..3, for marker_draw */
    short fall_frame;           /* 0x56: of a kart that is out, 0..4 */
    short hit;                  /* 0x58: by a shot: 1 slowed down, 2 and 3 spins (by turns, for the two voices) */
    short hit_view;             /* 0x5a: the side that is seen during `hit`, 0..7 */
    short in_water;             /* 0x5c */
    int line_at;                /* 0x5e: the next point (x, y) of the track's line */
    short smoke;                /* 0x62: frames of the smoke when a kart speeds up, 0 none */
    short duck_lives;           /* 0x64: in the duck shoot: hits a target survives */
    short duck_blink;           /* 0x66: in the duck shoot: was hit but is still there */
};

/* 0x98-byte DAT record (0x73C08) */
struct face {
    char *img[35];              /* 0x00 */
    short f8c;                  /* 0x8c: img tail words if unused */
    short f8e;                  /* 0x8e: img tail words if unused */
    short fall_n;               /* 0x90: pictures of the fall */
    short lose_n;               /* 0x92: pictures after losing */
    int size;                   /* 0x94: bytes in the data file */
};

struct rec14 {
    char name[0x14];            /* 0x00: a file name */
};

struct ent {
    short id;                   /* 0x00 */
    short touched;              /* 0x02: on the track: 1 in this frame, -1 taken or absent. In the car menu 2 or 6: which way it moves */
    short x;                    /* 0x04 */
    short y;                    /* 0x06 */
    short shown;                /* 0x08 */
    short frame;                /* 0x0a */
};

/* SPRITE.ATR, 36 records of 40 bytes: layout and evidence in findings/formats.md "SPRITE.ATR"; the game reads only these offsets */
struct attr {
    short kind;                 /* 0x00: 0 the 12 OB sets, 1 OB1, 2 the 18 H sets, 3..7 one set each * (3 = id 0, in every .SPW); see ents_flags / ent_sprites_load */
    short f02;                  /* 0x02: 10 in all 36 records, never read */
    short w;                    /* 0x04: payload w * h * nframes == the DAT entry's size (census of 36) */
    short h;                    /* 0x06: payload w * h * nframes == the DAT entry's size (census of 36) */
    char f08[0x0C - 8];         /* 0x08: a copy of w,h in all 36 records, never read */
    short size_class;           /* 0x0c: which set of scales */
    short nframes;              /* 0x0e */
    char file[8];               /* 0x10: its entry in the data file */
    char f18[0x24 - 0x18];      /* 0x18: zero in the file, never read */
    char *data;                 /* 0x24: filled by ent_sprites_load 0x2136f */
};

struct trkline {
    short *pts;                 /* 0x00 */
    short n;                    /* 0x04 */
    short direction;            /* 0x06: copied to player.direction */
};

/* one entry of the set setp points at */
struct animset {
    int img;
    short n, f6;
};

struct dosdate {
    unsigned char day;                  /* +0 dl: 1..31 */
    unsigned char month;                /* +1 dh: 1..12 */
    unsigned short year;                /* +2 cx: 1980..; the game reads it as a word (movzx,
                                       * WORD PTR [esp+0x42], 0x1ca75) */
    unsigned char dayofweek;            /* +4 al: 0 = Sunday */
};

struct score {                        /* 0x2e = 46 bytes, 24 per row of 0x450 */
    short row;                        /* +0 */
    short player;                     /* +2 */
    short score;                      /* +4 */
    char stamp[20];                   /* +6 */
    char name[20];                    /* +0x1a */
};

/* 12 bytes, 0x77240 (0x1db4b-0x1db61) */
struct comport {
    int port;
    int irq;
    int f08;
};

/* 6 bytes */
struct cbox {
    short x, y, x2;
};

/* 0x774e4, 0x74 bytes, [0] one-player and [1] split-screen saved game */
struct saved_game {
    int on;                     /* 0x00 */
    int myplayer;               /* 0x04 */
    int other;                  /* 0x08: the animal of player two */
    int laps;                   /* 0x0c */
    int cls;                    /* 0x10: race_class */
    int cup;                    /* 0x14: race_cup */
    int track;                  /* 0x18: which race of the cup, 1..5 */
    int points[8];              /* 0x1c: of each driver */
    int seats[8];               /* 0x3c: the animals in the order of the start */
    int ammo0;                  /* 0x5c: of player one */
    int weapon0;                /* 0x60 */
    int wins0;                  /* 0x64 */
    int ammo1;                  /* 0x68: of player two */
    int weapon1;                /* 0x6c */
    int wins1;                  /* 0x70 */
};

/* 0x77284, 0x30 bytes, [1..6] */
struct pbook {
    int f00;
    char name[0x16];
    char number[0x16];
};

struct shot {
    short owner;                /* 0x00 */
    short kind;                 /* 0x02 */
    short on;                   /* 0x04: in use */
    short end;                  /* 0x06: 0xff while it bursts */
    short fresh;                /* 0x08: still at the kart that fired it, and cannot hit that one */
    short x;                    /* 0x0a */
    short y;                    /* 0x0c */
    short frame;                /* 0x0e: animation (shots_move) */
    short nframes;              /* 0x10: animation (shots_move) */
    short fsize;                /* 0x12: animation (shots_move) */
    short range;                /* 0x14: kinds 0/5 stop when dist reaches it */
    short speed;                /* 0x16: -> vec_k (shot_step) */
    short dist;                 /* 0x18 */
    char *spr;                  /* 0x1a */
    int dir;                    /* 0x1e: track direction 0..0x77f (shot_step) */
};

struct crec {
    short w;                    /* 0x00: width on the screen */
    short h;                    /* 0x02: height on the screen */
    short x;                    /* 0x04 */
    short y;                    /* 0x06 */
    short *scaling;             /* 0x08: the table that makes the picture small */
    int pic;                    /* 0x0c: the picture */
    int depth;                  /* 0x10: distance: sprites_draw starts with the farthest */
    int clip;                   /* 0x14: bytes of the table that are below the screen */
    short player;               /* 0x18: an index of players, or -1 */
    short size;                 /* 0x1a: the step of the size, 0 the largest */
    short touched;              /* 0x1c: copied from the player or the thing */
    short row;                  /* 0x1e: next to the own kart: 1 behind it, 2 in front, 3 level (by the lower edge) */
    short side;                 /* 0x20: next to the own kart: 3 the same place, 4 left, 5 right */
    short thing;                /* 0x22: an index of ents */
    short kind;                 /* 0x24: 1 a kart, -1 a thing on the track */
    char f26[0x28 - 0x26];      /* 0x26 */
};

struct sndrec18 {
    int n;
    char f04[0x18 - 4];
};

struct sndrec10 {
    int n;
    char f04[0x10 - 4];
};

struct sprset {
    char *spr;                  /* 0x00 */
    short dust_x;               /* 0x04: where the dust goes, from the left of the kart */
    short f06;                  /* 0x06 */
};

struct rdrec {
    short x0;                   /* 0x00 */
    short y0;                   /* 0x02 */
    short x1;                   /* 0x04 */
    short y1;                   /* 0x06 */
    short f08;                  /* 0x08 */
    short direction;            /* 0x0a: copied to trkline.direction */
    short f0c;                  /* 0x0c */
};

struct kartset {
    int size;                   /* 0x00: bytes */
    char name[0x12];            /* 0x04 */
};

struct gigpt {
    short x, y;
};

struct standing {
    short score, player;
    int f04;
};

struct hiscore {
    char name[0x14];
    int score;
};

struct ptgroup {
    int n;
    int pl[10];
};

struct podium {
    short x, y, n;
    short pl[10];
    short g, gx, gy, gyend, done;
};

struct demorun {
    short n;
    unsigned char k;
};

struct trialrec {
    char lapname[4][20];
    int lap[4];
    char racename[20];
    int race;
};

/* a scancode, and whether it is pressed */
struct ctl_key {
    char key, down;
};
