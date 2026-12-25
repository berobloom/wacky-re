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

struct car {
    short f00, f02, f04;        /* 0x02/0x04 cleared per race (shots_clear 0x2d4fc) */
    short face;
    char f08[0x1a - 8];
    int score;
    int score2;
    char f22[0x5a - 0x22];
    short f5a;                  /* 0x5a: cleared with .face per race (fn_1dac0, fn_1832c 0x1839c) */
    char f5c[0x82 - 0x5c];
    int f82;
    char f86[0x94 - 0x86];
    short f94, f96, f98, f9a;
    short place;
    short lastcell;
    short backward;
    short lap;
    char fa4[0xb0 - 0xa4];
    int fb0, fb4, fb8, fbc;     /* 0xb0-0xbc: the second banner, as fd4/fe0/fe4/fe8 (overlay_draw) */
    int fc0;                    /* 0xc0: v684e0 / v685e4 for cars 0 and 1 */
    int sndhandle;
    int fc8, fcc;               /* 0xc8/0xcc: that banner's sound handle and playing flag */
    int fd0;
    int fd4;
    int fd8;
    int fdc;
    int fe0;
    int fe4;
    int fe8;
    int fec;
    int ff0;
    char ff4[0x104 - 0xf4];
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

struct voice {                  /* 0x7A9C8, 27 of them */
    char *data;
    int f04;
    int pitch;
    int priority;
    int handle;
    int plays;
};

struct datent {                 /* 0x65080: the data file's directory */
    char name[14];
    long size;
    long offset;
};

struct surf {                   /* 0x741f8, 0x12e bytes per surface class surf_class (kart_move) */
    char k1[0x80];              /* per track [track - 1]: 3 = keep the kart's last animation (kart_draw) */
    char k2[0x80];              /* the same for the second animation */
    int f100, f104;             /* animation ids = their offsets in EFFECTS.SP (effects_load) */
    short f108, f10a, f10c, f10e;   /* f108 frame size, */
    short f110, f112, f114, f116, f118, f11a, f11c, f11e;   /* f10a/f10c h/w, f112 frames; f114-f11e the second */
    int f120;                   /* -> kart f36 */
    short f124;                 /* -> kart f3a */
    int f126, f12a;             /* -> kart f60, f64 */
};

struct kart {                   /* karts[] 0x68410, 0x104 bytes: the same records as cars[] (0x68420), seen
                                 * 0x10 earlier (cars[].sndhandle +0xc4 = +0xd4 here); curkart points in */
    short f00, f02, f04;
    short f06;                  /* 0x06: 1 or 2 = short spin, counted by f08 (kart_state) */
    short f08;
    short f0a;
    short f0c, f0e, f10;        /* 0x0C-0x10: set to 8, 0x28, 8 by kart_hit 0x216a0 */
    short f12, f14, f16, f18, f1a, f1c, f1e, f20, f22, f24;
    short f26;                  /* 0x26: speed, decays by f36 (16.16) each call (kart_state) */
    short f28, f2a, f2c;
    int f2e;                    /* 0x2E: race progress, compared with karts[0] (kart_catchup) */
    int f32;                    /* 0x32: ticks2 stamp (shot_hit) */
    int f36;
    short f3a, f3c, f3e, f40;   /* 0x3A-0x40: charge threshold, phase, doubled threshold, countdown */
    short f42, f44;
    short f46, f48;             /* 0x46: spark kind by side (kart_bump) */
    char *f4a;                  /* 0x4A: sparkdata (kart_bump) */
    int *f4e;                   /* 0x4E: &tb7b448[f1a][player] (shot_hit) */
    short f52, f54;             /* 0x52/0x54: drift counters left/right, 0..4 or 0x10 in a spin (kart_move) */
    int f56;                    /* 0x56: surface class surf_class under the kart (kart_move) */
    short f5a, f5c, f5e;
    int f60, f64;               /* 0x60/0x64: from the surface record +0x126/+0x12a (kart_move) */
    short f68;                  /* 0x68: toggles each frame while driving (self_project bob) */
    short f6a;                  /* 0x6A: counts up by 4 per pickup, at most 99 (kart_bump) */
    short f6c;
    int f6e;                    /* 0x6E: id of the surface animation playing (kart_draw) */
    struct surf *f72;           /* 0x72: its surface record */
    struct surf *f76;           /* 0x76: &surfs[f56] (kart_move) */
    short f7a;                  /* 0x7A: its frame (kart_draw) */
    short f7c;                  /* 0x7C: set to 1 on touching an entity or another player (kart_hit) */
    short f7e;                  /* 0x7E: set by a shot hit in a human-player race (shot_hit) */
    short f80;                  /* 0x80: fire held (kart_fire) */
    char f82[0x86 - 0x82];
    int f86;                    /* 0x86: -1 at race start (race_run) */
    int f8a;                    /* 0x8A: ticks2 stamp of f14 */
    int f8e;                    /* 0x8E: ticks2 when fire was pressed (kart_fire) */
    char f92[0xa2 - 0x92];
    short fa2, fa4, fa6, fa8;   /* cleared at race start (race_run) */
    short faa;                  /* 0xAA: 1 when the move hit something or f3c was set (kart_move) */
    short fac;                  /* 0xAC: 1..3 picks the catch-up step (kart_catchup) */
    short fae;                  /* 0xAE: map cell under the kart (race_run) */
    short fb0, fb2;             /* 0xB2: laps done (race_run: nlaps + 1 ends the race) */
    short fb4;
    short fb6;                  /* 0xB6: set to 0x10 with fb4 (kart_boost) */
    int fb8, fbc, fc0, fc4, fc8, fcc, fd0;  /* 0xC0-0xCC = cars[].fb0-fbc (second banner) */
    int fd4;                    /* 0xD4: = cars[].sndhandle */
    int fd8, fdc;               /* = cars[].fc8 / fcc: banner sound handle, playing */
    unsigned char fe0;          /* 0xE0: bits 0x10 / 8 pick weapon 3 / 8 when f16 is 0 (kart_fire) */
    char fe1[0xe4 - 0xe1];
    int fe4, fe8, fec;
    char ff0[0x100 - 0xf0];
    int f100;
};

struct player {                 /* 0x68 bytes; base 0x6AA90 (CONFIRMED by menu sprptr code) */
    short f00, f02, f04, f06, f08, f0a, f0c, f0e;
    short f10, f12, f14;
    short x, y;                 /* 0x16, 0x18 */
    short f1a;                  /* 0x1A: set from [0x72356], then fn_16d68 table writes */
    short f1c, f1e;
    unsigned short place;       /* 0x20 */
    short lap, cell, face;      /* 0x22, 0x24, 0x26 */
    short f28[2], f2c[2], f30[2], f34[2];   /* 0x28-0x37: per viewing player [cur_player] (kart_bump) */
    short f38[2];               /* 0x38: per-player values, [cur_player] (shot_hit) */
    int f3c[2];                 /* 0x3C: ticks2 stamps (kart_bump) */
    char f44[0x4c - 0x44];
    int f4c;                    /* 0x4C: ticks2 stamp of f58 (shot_hit) */
    int pos;                    /* 0x50 */
    short f54, f56, f58, f5a, f5c;
    int f5e;                    /* 0x5E: animation cursor (fn_16d68) */
    short f62, f64, f66;
};

struct face {                 /* 0x98-byte DAT record (0x73C08) */
    char *img[35];
    short f8c, f8e;           /* img tail words if unused */
    short f90, f92;           /* frame counts (0x73C98 / 0x73C9A) */
    int f94;                  /* record byte size (0x73C9C) */
};

struct rec14 { char f00[0x14]; };

struct ent {
    short id;
    short f2;
    short x, y;
    short shown;
    short frame;
};

struct attr {                   /* SPRITE.ATR, 36 records of 40 bytes: layout and evidence in
                                 * findings/formats.md "SPRITE.ATR"; the game reads only these offsets */
    short kind;                 /* 0 the 12 OB sets, 1 OB1, 2 the 18 H sets, 3..7 one set each
                                 * (3 = id 0, in every .SPW); see ents_flags / ent_sprites_load */
    short f02;                  /* 10 in all 36 records, never read */
    short w, h;                 /* payload w * h * nframes == the DAT entry's size (census of 36) */
    char f08[0x0C - 8];         /* a copy of w,h in all 36 records, never read */
    short f0c;                  /* size class: tab6e470[f0c * 20 + step] (ents_project 0x25c73);
                                 * 3 = 32x24, 2 = 14x28, 1 = 28x28 */
    short nframes;
    char f10[8];                /* the WACKY.DAT entry to load: H1..H25.SP (no H3/H13) then OB1..OB13.SP */
    char f18[0x24 - 0x18];      /* zero in the file, never read */
    char *data;                 /* filled by ent_sprites_load 0x2136f */
};

struct trkline { short *pts; short n, f06; };

struct animset { int img; short n, f6; };       /* one entry of the set v7d868 points at */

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

struct comport { int port; int irq; int f08; };   /* 12 bytes, 0x77240 (0x1db4b-0x1db61) */

struct cbox { short x, y, x2; };     /* 6 bytes */

struct cfgp {                       /* 0x774e4, 0x74 bytes, [0] one-player and [1] split-screen saved game */
    int on;
    int myplayer, f08, laps, f10, f14, f18;
    int f1c[8];                     /* -> players[i].f1e */
    int f3c[8];                     /* -> v70720[i] */
    int f5c, f60, f64, f68, f6c, f70;
};

struct pbook { int f00; char name[0x16]; char number[0x16]; };   /* 0x77284, 0x30 bytes, [1..6] */

struct shot {
    short owner, kind, f04, f06, f08, x, y;
    short frame, nframes, fsize;    /* 0x0E-0x12: animation (shots_move) */
    short range;                /* 0x14: kinds 0/5 stop when dist reaches it */
    short speed;                /* 0x16: -> vec_k (shot_step) */
    short dist;                 /* 0x18 */
    char *spr;                  /* 0x1A */
    int dir;                    /* 0x1E: track direction 0..0x77f (shot_step) */
};

struct crec {
    short f00, f02, f04, f06;
    short *f08;
    int f0c;                    /* sprite */
    int f10;                    /* depth: sprites_draw sorts records 1..v88b78 by it */
    int f14;
    short f18, f1a, f1c, f1e, f20, f22, f24;   /* f18 player, f24 > 0 marks a kart */
    char f26[0x28 - 0x26];
};

struct sndrec18 { int n; char f04[0x18 - 4]; };

struct sndrec10 { int n; char f04[0x10 - 4]; };

struct sprset { char *spr; short f04, f06; };

struct carv {                   /* the 0x104-byte car records seen from 0x68400 */
    char f00[0x1a];
    short f1a;
    char f1c[0x20 - 0x1c];
    short f20;
    char f22[0x54 - 0x22];
    short f54;
    char f56[0x6e - 0x56];
    short f6e;
    char f70[0x74 - 0x70];
    char *f74;
    char f78[0x8c - 0x78];
    short f8c;                  /* cleared for cars 0 and 1 every tick (anim_tick) */
    short f8e;
    char f90[0x104 - 0x90];
};

struct rdrec { short x0, y0, x1, y1, f08, f0a, f0c; };

struct kartset { int f00; char name[0x12]; };

struct gigpt { short x, y; };

struct standing { short score, player; int f04; };

struct hiscore { char name[0x14]; int score; };

struct ptgroup { int n; int pl[10]; };

struct podium { short x, y, n; short pl[10]; short g, gx, gy, gyend, done; };

struct demorun { short n; unsigned char k; };

struct trialrec {
    char lapname[4][20];
    int lap[4];
    char racename[20];
    int race;
};

struct rsave {
    int myplayer, other, laps, cls, metal, track;
    int f1e[8];
    int seat[8];
    int f5a0, face0, hits0, f5a1, face1, hits1;
    int pad;
};
