/* lan_race.c: a race for 2 to 8 computers. The game's race for one player runs on each of them (race_run in src/game);
 * the other players stand in players[] where the computer's drivers do. CMakeLists.txt puts the calls into the game.
 *
 * Every computer drives its own kart, and tells the host 11 times a second where it is; the host tells all. The host
 * also drives the computer's drivers. A shot flies on every computer, but only the one that drives the kart decides
 * that it is hit. The host gives the places and ends the race.
 *
 * A seat is a driver's number on the network: 0 the host, then the other players, then the computer's drivers. In the
 * game each player is players[0] on the own computer (local and seat_of below). */
#include <string.h>

#include "lan.h"
#include "port.h"

#pragma pack(push, 1)
#include "../../src/game/structs.h"

/* ---- the game's */

extern struct player players[];
extern struct kart karts[];
extern struct shot shots[61], *curshot;
extern struct ent ents[];
extern struct trkline trklines[];
extern short order_a[], order_b[], grid[], nents, nplayers, nlaps, race_class, race_cup, cup_race, engine, myplayer;
extern short finished, race_over, at_x, at_y, shot_frames, spr_x, spr_y, spr_w, spr_h, nlines, race_state;
extern short btn_go, btn_fire, btn_brake, btn_hop, song_turn, link_game, escaped, resume_game, from_cup_menu, pcx_skip;
extern short musicon, netgame, cur_player, shoot_out, two_race;
extern int race_engine, facing, shot_heading, ticks2, racetime, menusong, countplays, cup_offset, bonus_race;
extern int duck_shoot, kid_mode;
extern uint16_t page_draw;
extern char *vectors, *shot_pic, *hog_pics, *fire_pic, *side_pic, *drop1_pic, *drop2_pic, *drop3_pic, *ice_pics, *hogdata;
extern char *screen0, *pcx_src, *main_pal, driver_names[][12], ink, border, ctl_left, ctl_right, ctl_up, ctl_down;

void shot_fire(short kind, short player);
void show_place(short n);
void box_draw(void);
void print_at(short x, int y, char *text, short mode);
void msgbox(char *text, int y);
void screen_keep(void);
void screen_back(void);
void voice_play(int n);
void voices_reset(void);
void music_start(int song, int loop);
int MUSIC_SongPlaying(void);
int MUSIC_StopSong(void);
void race_load(void);
void race_run(void);
void pcx_load(char *name, int n);
void pcx_blit(void);
void page_show(void);
void fade_out_screen(void);
void fade_in(unsigned char *target);

/* ---- what is said. The first byte is the kind. */

#define SEATS 8
#define TRACKS 15
#define NO_CLOCK 255

struct settings { uint8_t track, laps, engine, drivers; };      /* drivers: 0 none, else their class, 1..3 */
struct state {                          /* of one kart */
    int16_t x, y, pos;
    uint8_t direction, flags, height;
    uint16_t rank;                      /* lap * 1024 + part of the map */
};
#define SPINS 1
#define FROZEN 2
#define WET 4
#define DRIVES 8                        /* else it isn't there any more */

struct lobby_said { uint8_t kind; struct settings set; uint8_t count, you; struct { uint8_t car; char name[LAN_NAME]; } who[SEATS]; };  /* L */
struct start_said { uint8_t kind; struct settings set; uint8_t count, you, cars[SEATS]; };      /* G */
struct one_said { uint8_t kind, a, b, c; };     /* C: another animal; R ready; B begin; T a thing on the track is taken;
                                                 * D over the line; Q a player is gone; N there is no place */
struct hit_said { uint8_t kind, owner, victim; uint16_t number; };                              /* H */
struct shot_said { uint8_t kind, owner, what, frames; uint16_t number; int16_t x, y, facing, heading; };        /* X */
struct mine_said { uint8_t kind; struct state state; };                                         /* M: a player to the host */
struct all_said { uint8_t kind, clock; struct state states[SEATS]; };                           /* S: the host to all */
struct place_said { uint8_t kind, seat, place; int32_t time; };                                 /* P */
struct over_said { uint8_t kind, count; struct { uint8_t seat; int32_t time; } rows[SEATS]; };  /* O */
#pragma pack(pop)

/* ---- who plays */

static struct { struct peer *peer; uint8_t car; char name[LAN_NAME + 1]; bool ready, gone; } racers[SEATS];
static struct peer room[SEATS - 1];     /* the host's connections */
static struct peer *to_host;            /* a player's; NULL: this is the host */
static struct settings settings = { 1, 6, 1, 1 };
static int count, me;                   /* players, and which of them is this one */

/* a race */
int lan_racing, lan_drivers;            /* the game looks at these */
static struct over_said over;
static uint16_t numbers[61], number;    /* of the shots: their owner's count */
static bool taken[256], told[SEATS], began, menu_open, left, receiving;
static int menu_row, placed;
static uint8_t clock_now;               /* seconds until the end, NO_CLOCK: nobody has finished */
static uint64_t ends, message_until;
static char message_text[40];
static FILE *trace;

static bool hosting(void) { return !to_host; }
static int local(int seat) { return seat == me ? 0 : seat < me ? seat + 1 : seat; }
static int seat_of(int i) { return i == 0 ? me : i <= me ? i - 1 : i; }
static bool ours(int seat) { return seat == me || (hosting() && seat >= count); }       /* driven on this computer */

int lan_remote(int i) { return lan_racing && !ours(seat_of(i)); }
int lan_human(int i) { return lan_racing && seat_of(i) < count; }
int lan_placed(void) { return !lan_racing || players[0].place; }

/* ---- keys: the presses since the last look (input.c) */

static uint8_t pressed[16];
static SDL_AtomicInt pressed_in, pressed_out;

void lan_key(uint8_t code)
{
    int in = SDL_GetAtomicInt(&pressed_in);

    if (in - SDL_GetAtomicInt(&pressed_out) < 16) {
        pressed[in % 16] = code;
        SDL_SetAtomicInt(&pressed_in, in + 1);
    }
}

static int key(void)                    /* 0: none */
{
    int out = SDL_GetAtomicInt(&pressed_out), code;

    if (out == SDL_GetAtomicInt(&pressed_in))
        return 0;
    code = pressed[out % 16];
    SDL_SetAtomicInt(&pressed_out, out + 1);
    return code;
}

static void forget_keys(void) { SDL_SetAtomicInt(&pressed_out, SDL_GetAtomicInt(&pressed_in)); }

enum { ESC = 1, ENTER = 0x1c, SPACE = 0x39, UP = 0x48, DOWN = 0x50, LEFT = 0x4b, RIGHT = 0x4d };

/* ---- sending */

static void to_all(const void *said, int size, int except)      /* the host's */
{
    for (int i = 1; i < count; i++)
        if (i != except && racers[i].peer)
            peer_send(racers[i].peer, said, size);
}

static void tell(const void *said, int size)    /* to everybody: a player's goes by the host */
{
    if (hosting())
        to_all(said, size, -1);
    else
        peer_send(to_host, said, size);
}

static void flush_all(void)
{
    if (!hosting())
        peer_flush(to_host);
    else
        for (int i = 1; i < count; i++)
            if (racers[i].peer)
                peer_flush(racers[i].peer);
}

static void say(const char *who, const char *what)
{
    SDL_snprintf(message_text, sizeof message_text, "%s %s", who, what);
    message_until = SDL_GetTicks() + 3000;
}

/* ---- a race: what comes in */

static void place_give(int seat, int place, int time)
{
    int i = local(seat);

    if (players[i].place)
        return;
    players[i].place = (unsigned short)place;
    if (finished < place)
        finished = (short)place;
    over.rows[place - 1].seat = (uint8_t)seat;
    over.rows[place - 1].time = time;
    if (place <= 3)
        show_place((short)i);
    if (trace)
        fprintf(trace, "place %d %d %d\n", seat, place, time);
}

static void line_crossed(int seat)              /* the host gives the place */
{
    struct place_said said = { 'P', (uint8_t)seat, 0, racetime };

    if (players[local(seat)].place || racers[seat].gone)
        return;
    said.place = (uint8_t)++placed;
    if (placed == 1)
        ends = SDL_GetTicks() + 30000;
    to_all(&said, sizeof said, -1);
    place_give(seat, said.place, said.time);
}

static void player_gone(int seat)
{
    int i = local(seat);

    if (seat >= count || racers[seat].gone)
        return;
    racers[seat].gone = true;
    players[i].x = players[i].y = 0;
    players[i].hit = 0;
    karts[i].rank_score = 0;
    say(racers[seat].name, "IS GONE");
    if (trace)
        fprintf(trace, "gone %d\n", seat);
    if (hosting()) {
        struct one_said said = { 'Q', (uint8_t)seat, 0, 0 };

        to_all(&said, sizeof said, seat);
    }
}

static void state_set(int seat, const struct state *s)
{
    int i = local(seat);
    struct player *p = &players[i];

    if (!began || ours(seat) || racers[seat].gone || !(s->flags & DRIVES))
        return;
    p->x = s->x;
    p->y = s->y;
    if (seat < count)
        p->pos = (uint16_t)s->pos % 1920;       /* the picture comes from it */
    else
        p->direction = s->direction & 7;
    karts[i].rank_score = s->rank;
    karts[i].jump = s->height != 0;
    karts[i].height = s->height;
    p->in_water = (s->flags & WET) != 0;
    if (s->flags & SPINS) {
        if (p->hit != 1) {
            p->hit = 1;
            p->hit_view = p->view[0];
            p->hit_time = ticks2;
        }
    } else if (s->flags & FROZEN) {
        if (p->hit < 2) {
            p->hit = 2;
            p->hit_time = ticks2;
        }
    } else
        p->hit = 0;
}

static void shot_start(const struct shot_said *said)
{
    char *pics[6] = { said->frames == 3 ? hog_pics : fire_pic, side_pic, drop1_pic, drop2_pic, drop3_pic, ice_pics };
    short x = at_x, y = at_y;
    int f = facing, h = shot_heading;

    if (said->what > 5 || said->owner >= count || ours(said->owner))
        return;
    at_x = said->x;
    at_y = said->y;
    facing = (uint16_t)said->facing % 1920;
    shot_heading = (uint16_t)said->heading % 1920;
    shot_pic = pics[said->what];
    shot_frames = said->frames == 3 ? 3 : 1;
    receiving = true;
    shot_fire(said->what, (short)local(said->owner));
    receiving = false;
    if (curshot < shots + 61)
        numbers[curshot - shots] = said->number;
    at_x = x;
    at_y = y;
    facing = f;
    shot_heading = h;
}

static void shot_end(const struct hit_said *said)       /* as shots_move does it */
{
    int owner = local(said->owner);

    if (trace)
        fprintf(trace, "hit %d %d %d\n", said->owner, said->number, said->victim);
    for (int i = 0; i < 61; i++) {
        struct shot *s = &shots[i];

        if (!s->on || s->end == 255 || s->owner != owner || numbers[i] != said->number)
            continue;
        voice_play(18);
        if (--players[owner].shots_out < 0)
            players[owner].shots_out = 0;
        s->end = 255;
        s->nframes = 3;
        s->fsize = 234;
        s->frame = 0;
        s->spr = hogdata;
    }
}

static void heard(int from, const uint8_t *m, int size)
{
    const struct one_said *one = (const void *)m;
    bool relay = hosting();

#define IS(letter, type) (m[0] == letter && size == (int)sizeof(struct type))
    if (hosting() && IS('M', mine_said))
        state_set(from, &((const struct mine_said *)m)->state);
    else if (!hosting() && IS('S', all_said)) {
        const struct all_said *all = (const void *)m;

        clock_now = all->clock;
        for (int i = 0; i < lan_drivers; i++)
            state_set(i, &all->states[i]);
    } else if (IS('X', shot_said) && (!relay || ((const struct shot_said *)m)->owner == from)) {
        if (began)
            shot_start((const void *)m);
        if (relay)
            to_all(m, size, from);
    } else if (IS('H', hit_said) && ((const struct hit_said *)m)->owner < SEATS) {
        shot_end((const void *)m);
        if (relay)
            to_all(m, size, from);
    } else if (IS('T', one_said)) {
        if (one->a < nents) {
            taken[one->a] = true;
            ents[one->a].touched = -1;
        }
        if (relay)
            to_all(m, size, from);
    } else if (hosting() && IS('D', one_said))
        line_crossed(from);
    else if (hosting() && IS('R', one_said))
        racers[from].ready = true;
    else if (!hosting() && IS('B', one_said))
        began = true;
    else if (!hosting() && IS('P', place_said)) {
        const struct place_said *p = (const void *)m;

        if (p->seat < lan_drivers && p->place >= 1 && p->place <= SEATS)
            place_give(p->seat, p->place, p->time);
    } else if (!hosting() && IS('Q', one_said))
        player_gone(one->a);
    else if (!hosting() && IS('O', over_said)) {
        over = *(const struct over_said *)m;
        over.count = (uint8_t)lan_drivers;
        left = true;
    }
#undef IS
}

static void listen_all(void)
{
    uint8_t m[255];
    int size;

    if (!hosting()) {
        while (!left && (size = peer_receive(to_host, m)))
            heard(0, m, size);
        return;
    }
    for (int i = 1; i < count; i++) {
        if (!racers[i].peer)
            continue;
        while ((size = peer_receive(racers[i].peer, m)))
            heard(i, m, size);
        if (racers[i].peer->closed) {
            peer_close(racers[i].peer);
            racers[i].peer = NULL;
            player_gone(i);
        }
    }
}

/* ---- a race: what the game calls */

void lan_grid(void)                     /* everybody at the own place of the start */
{
    if (lan_racing)
        for (int i = 0; i < SEATS; i++) {
            players[i].x = order_a[seat_of(i)];
            players[i].y = order_b[seat_of(i)];
        }
}

void lan_begin(void)                    /* before the lights: until all computers are ready */
{
    struct one_said ready = { 'R', 0, 0, 0 }, begin = { 'B', 0, 0, 0 };
    uint64_t start = SDL_GetTicks();
    bool shown = false, all;

    if (!lan_racing)
        return;
    memset(taken, 0, sizeof taken);
    for (int i = 0; i < nents && i < 256; i++)
        taken[i] = ents[i].touched == -1;
    if (!hosting())
        peer_send(to_host, &ready, sizeof ready);
    while (!began && !left) {
        flush_all();
        listen_all();
        if (hosting()) {
            all = true;
            for (int i = 1; i < count; i++)
                all = all && (racers[i].ready || racers[i].gone);
            began = all || SDL_GetTicks() > start + 40000;
        } else if (to_host->closed)
            left = true;
        if (!shown && SDL_GetTicks() > start + 300) {
            shown = true;
            screen_keep();
            msgbox("WAITING FOR THE OTHERS", 0);
        }
        SDL_Delay(1);
    }
    if (shown)
        screen_back();
    if (hosting())
        to_all(&begin, sizeof begin, -1);
    flush_all();
    forget_keys();
}

static struct state state_get(int seat)
{
    int i = local(seat);
    const struct player *p = &players[i];
    struct state s = { p->x, p->y, (int16_t)p->pos, (uint8_t)p->direction, 0, 0, (uint16_t)karts[i].rank_score };

    if (racers[seat].gone && seat < count)
        return s;
    s.flags = DRIVES;
    if (p->hit == 1 || (i == 0 && karts[0].spin))
        s.flags |= SPINS;
    if (p->hit > 1)
        s.flags |= FROZEN;
    if (i == 0 ? karts[0].in_water : p->in_water)
        s.flags |= WET;
    if (karts[i].jump)
        s.height = (uint8_t)SDL_clamp(karts[i].height, 1, 255);
    return s;
}

static void race_finish(void)           /* the host's: who has no place gets one by the distance */
{
    bool done[SEATS] = { false };

    for (int i = 0; i < placed; i++)
        done[over.rows[i].seat] = true;
    for (int row = placed; row < lan_drivers; row++) {
        int best = -1;

        for (int seat = 0; seat < lan_drivers; seat++)
            if (!done[seat] && (best < 0 || karts[local(seat)].rank_score > karts[local(best)].rank_score))
                best = seat;
        done[best] = true;
        over.rows[row].seat = (uint8_t)best;
        over.rows[row].time = 0;
    }
    to_all(&over, sizeof over, -1);
    left = true;
}

int lan_frame(void)                     /* the start of a frame; 1: the race is over */
{
    if (!lan_racing)
        return 0;
    for (int i = 0; i < nents && i < 256; i++)
        if (ents[i].touched == -1 && !taken[i]) {
            struct one_said said = { 'T', (uint8_t)i, 0, 0 };

            taken[i] = true;
            tell(&said, sizeof said);
        }
    if (hosting()) {
        struct all_said said = { .kind = 'S', .clock = NO_CLOCK };
        bool all = true;

        listen_all();
        if (placed) {
            for (int i = 0; i < count; i++)
                all = all && (racers[i].gone || players[local(i)].place);
            if (all && ends > SDL_GetTicks() + 6000)
                ends = SDL_GetTicks() + 6000;           /* time for the winner's dance */
            said.clock = ends > SDL_GetTicks() ? (uint8_t)((ends - SDL_GetTicks()) / 1000) : 0;
        }
        clock_now = said.clock;
        for (int i = 0; i < lan_drivers; i++)
            said.states[i] = state_get(i);
        to_all(&said, sizeof said, -1);
        if (placed && SDL_GetTicks() >= ends && !left)
            race_finish();
    } else {
        struct mine_said said = { 'M', state_get(me) };

        peer_send(to_host, &said, sizeof said);
        peer_flush(to_host);
        listen_all();
        if (to_host->closed)
            left = true;
    }
    flush_all();
    if (karts[0].reversed && ticks2 - karts[0].reversed_time >= 300)    /* the game ends it with two players only */
        karts[0].reversed = 0;
    for (int i = 1; i <= nplayers; i++)                 /* bumps, as in cpu_drive */
        if (lan_remote(i) && !players[i].place && !karts[i].jump && !karts[0].jump && !karts[0].crashed && !race_over
            && SDL_abs(players[i].x - players[0].x) + SDL_abs(players[i].y - players[0].y) < 14)
            players[i].touched = karts[0].touched = 1;
    if (trace) {
        fprintf(trace, "frame %d", ticks2);
        for (int i = 0; i < lan_drivers; i++)
            fprintf(trace, " %d,%d", players[local(i)].x, players[local(i)].y);
        fprintf(trace, "\n");
    }
    return left;
}

int lan_finish(int i)                   /* a driver is over the line. 0: not a race of ours, the game gives the place */
{
    struct one_said said = { 'D', 0, 0, 0 };
    int seat = seat_of(i);

    if (!lan_racing)
        return 0;
    if (!told[seat]) {
        told[seat] = true;
        if (hosting())
            line_crossed(seat);
        else
            peer_send(to_host, &said, sizeof said);
    }
    return 1;
}

void lan_shot(void)                     /* curshot was fired just now */
{
    struct shot_said said = { 'X', (uint8_t)me, (uint8_t)curshot->kind, (uint8_t)curshot->nframes, 0, at_x, at_y,
                              (int16_t)facing, (int16_t)shot_heading };

    if (!lan_racing || receiving)
        return;
    said.number = numbers[curshot - shots] = ++number;
    tell(&said, sizeof said);
    if (trace)
        fprintf(trace, "shot %d %d\n", me, number);
}

int lan_not_ours(int i) { return lan_remote(i); }       /* another computer decides whether this one is hit */

void lan_hit(int i)                     /* a driver of ours is hit by curshot */
{
    struct hit_said said = { 'H', 0, 0, 0 };

    if (!lan_racing)
        return;
    said.owner = (uint8_t)seat_of(curshot->owner);
    said.victim = (uint8_t)seat_of(i);
    said.number = numbers[curshot - shots];
    tell(&said, sizeof said);
    if (trace)
        fprintf(trace, "hit %d %d %d\n", said.owner, said.number, said.victim);
}

/* The tests' driver (PORT_LAN_PILOT): steers for a point ahead on the line of the computer's drivers,
 * and fires a weapon that it did not have to find. */
static void pilot(void)
{
    const int *v = (const int *)vectors;
    const struct trkline *line;
    int best = 1 << 30, part = 0, at = 0, dx, dy;
    int64_t ahead, right;

    for (int i = 0; i <= nlines; i++)
        for (int k = 0; k < trklines[i].n; k += 4) {
            int d = SDL_abs(trklines[i].pts[2 * k] - at_x) + SDL_abs(trklines[i].pts[2 * k + 1] - at_y);

            if (d < best) {
                best = d;
                part = i;
                at = k;
            }
        }
    for (at += 110; at >= trklines[part].n; part = part >= nlines ? 0 : part + 1)
        at -= trklines[part].n;
    line = &trklines[part];
    dx = line->pts[2 * at] - at_x;
    dy = line->pts[2 * at + 1] - at_y;
    ahead = (int64_t)dx * v[facing * 2] + (int64_t)dy * v[facing * 2 + 1];
    at = (facing + 480) % 1920;
    right = (int64_t)dx * v[at * 2] + (int64_t)dy * v[at * 2 + 1];
    if (karts[0].reversed)
        right = -right;
    ctl_right = right > 0 && (ahead < 0 || right * 8 > ahead);
    ctl_left = right < 0 && (ahead < 0 || -right * 8 > ahead);
    btn_go = ahead > 0 || karts[0].throttle < 40;
    if (ticks2 % 90 == 89 && !karts[0].weapon)
        karts[0].weapon = (short)(3 + (ticks2 / 90 + me) % 6);          /* each kind by turns */
    btn_fire = ticks2 % 90 == me * 3 && karts[0].weapon;
}

void lan_keys(void)                     /* the keys of this frame: the race's, or its menu's */
{
    int code;

    if (!lan_racing)
        return;
    while ((code = key()))
        if (code == ESC) {
            menu_open = !menu_open;
            menu_row = 0;
        } else if (menu_open && (code == UP || code == DOWN))
            menu_row = !menu_row;
        else if (menu_open && (code == ENTER || code == SPACE)) {
            menu_open = false;
            if (!menu_row)
                continue;
            if (hosting())
                race_finish();
            else {
                peer_close(to_host);
                to_host->closed = left = true;
            }
        }
    if (SDL_getenv("PORT_LAN_PILOT"))
        pilot();
    if (menu_open)
        ctl_left = ctl_right = ctl_up = ctl_down = btn_go = btn_fire = btn_brake = btn_hop = 0;
}

void lan_overlay(void)                  /* on top of a frame */
{
    char text[40];

    if (!lan_racing)
        return;
    if (menu_open) {
        spr_x = 80;
        spr_y = 84;
        spr_w = 160;
        spr_h = 36;
        ink = 44;
        border = 38;
        box_draw();
        print_at(88, 90, menu_row ? "  BACK TO RACE" : "- BACK TO RACE -", 0);
        SDL_snprintf(text, sizeof text, "%s %s", menu_row ? "-" : " ", hosting() ? "END THE RACE" : "LEAVE GAME");
        if (menu_row)
            strcat(text, " -");
        print_at(88, 104, text, 0);
    } else if (SDL_GetTicks() < message_until)
        msgbox(message_text, 40);
    else if (clock_now != NO_CLOCK) {
        SDL_snprintf(text, sizeof text, "THE RACE ENDS IN %d", clock_now);
        msgbox(text, 40);
    }
}

/* ---- the lobby and the results */

static void race(void)
{
    short music = musicon;
    int powers = karts[0].powers;

    if (SDL_getenv("PORT_LAN_TRACE"))
        trace = fopen(SDL_getenv("PORT_LAN_TRACE"), "a");
    if (trace)
        setvbuf(trace, NULL, _IOLBF, 4096);
    if (trace)
        fprintf(trace, "race %d of %d, drivers %d, track %d\n", me, count, lan_drivers, settings.track);
    memset(&over, 0, sizeof over);
    over.kind = 'O';
    over.count = (uint8_t)lan_drivers;
    memset(told, 0, sizeof told);
    memset(numbers, 0, sizeof numbers);
    number = 0;
    began = menu_open = left = false;
    placed = 0;
    clock_now = NO_CLOCK;
    ends = message_until = 0;
    for (int i = 0; i < SEATS; i++)
        racers[i].ready = racers[i].gone = false;

    if (MUSIC_SongPlaying())            /* none in a race: the start isn't the same moment everywhere */
        MUSIC_StopSong();
    musicon = 0;
    duck_shoot = kid_mode = cup_offset = bonus_race = 0;
    netgame = 0;                        /* it is no link of the game's own */
    shoot_out = two_race = link_game = song_turn = escaped = resume_game = from_cup_menu = pcx_skip = cur_player = 0;
    race_class = settings.drivers ? settings.drivers : 1;
    race_cup = (short)((settings.track - 1) / 5 + 1);
    cup_race = (short)((settings.track - 1) % 5 + 1);
    nlaps = settings.laps;
    engine = settings.engine;
    race_engine = engine;
    for (int i = 0; i < SEATS; i++) {
        grid[local(i)] = racers[i].car;
        players[i].points = 0;
    }
    myplayer = racers[me].car;
    karts[0].powers = karts[0].ammo = karts[0].weapon = 0;

    lan_racing = 1;
    race_load();
    countplays = 1;
    race_run();
    countplays = 0;
    lan_racing = 0;
    voices_reset();

    karts[0].powers = powers;
    karts[0].ammo = karts[0].weapon = 0;
    escaped = 0;
    musicon = music;
    if (trace) {
        fprintf(trace, "over");
        for (int i = 0; i < over.count; i++)
            fprintf(trace, " %d:%d", over.rows[i].seat, over.rows[i].time);
        fprintf(trace, "\n");
        fclose(trace);
        trace = NULL;
    }
    fade_out_screen();
    pcx_load("CHECK.PCX", 0);
}

static void picture(void)               /* the menus', on the page that isn't shown */
{
    uint16_t page = page_draw;

    pcx_skip = 0;
    pcx_src = screen0;
    pcx_blit();
    page_draw = page;
}

static void flip(void)
{
    page_show();
    page_draw = page_draw ? 0 : 16000;
}

static void box(int x, int y, int w, int h)
{
    spr_x = (short)x;
    spr_y = (short)y;
    spr_w = (short)w;
    spr_h = (short)h;
    ink = 44;
    border = 38;
    box_draw();
}

static void centered(int y, char *text) { print_at((short)((320 - 8 * (int)strlen(text)) / 2), y, text, 0); }

static bool black;                      /* the screen, after a race */

static void show(void)
{
    flip();
    if (black)
        fade_in((unsigned char *)main_pal);
    black = false;
}

static const char *const cups[] = { "BRONZE", "SILVER", "GOLD" };
static const char *const classes[] = { "NONE", "AMATEUR", "PRO", "CHAMPION" };
static const uint8_t laps[] = { 3, 6, 8, 10 };

static void lobby_draw(int row)
{
    char text[60], value[5][24];
    const char *names[5] = { "ANIMAL", "TRACK", "LAPS", "ENGINES", "COMPUTER DRIVERS" };

    picture();
    box(20, 8, 280, 98);
    centered(12, "RACE FOR 2 TO 8");
    for (int i = 0; i < SEATS; i++) {
        SDL_snprintf(text, sizeof text, "%d %-17s%-8s%s", i + 1, i < count ? racers[i].name : "",
                     i < count ? driver_names[racers[i].car] : "", i == me ? " YOU" : "");
        print_at(32, 26 + 9 * i, text, 0);
    }
    SDL_strlcpy(value[0], driver_names[racers[me].car], 24);
    SDL_snprintf(value[1], 24, "%s %d", cups[(settings.track - 1) / 5], (settings.track - 1) % 5 + 1);
    SDL_snprintf(value[2], 24, "%d", settings.laps);
    SDL_strlcpy(value[3], settings.engine == 1 ? "FAST 12 HP" : "SLOW 6 HP", 24);
    SDL_strlcpy(value[4], classes[settings.drivers], 24);
    box(20, 110, 280, 72);
    for (int i = 0; i < 5; i++) {
        SDL_snprintf(text, sizeof text, "%s %-17s%s", row == i ? "-" : " ", names[i], value[i]);
        print_at(24, 114 + 11 * i, text, 0);
    }
    if (!hosting())
        centered(169, "PLAYER ONE STARTS THE RACE");
    else if (count < 2)
        centered(169, "WAITING FOR PLAYERS");
    else
        print_at(24, 169, row == 5 ? "- START THE RACE -" : "  START THE RACE", 0);
    centered(188, hosting() ? "ARROWS ENTER ESC" : "ARROWS ESC");
    show();
}

static void lobby_tell(void)
{
    struct lobby_said said = { .kind = 'L', .set = settings, .count = (uint8_t)count };

    for (int i = 0; i < count; i++) {
        said.who[i].car = racers[i].car;
        memcpy(said.who[i].name, racers[i].name, LAN_NAME);
    }
    for (int i = 1; i < count; i++) {
        said.you = (uint8_t)i;
        peer_send(racers[i].peer, &said, sizeof said);
    }
}

static void car_next(int seat, int step)        /* the next animal that nobody has */
{
    int car = racers[seat].car;
    bool free;

    do {
        car = (car + step) & 7;
        free = true;
        for (int i = 0; i < count; i++)
            free = free && (i == seat || racers[i].car != car);
    } while (!free);
    racers[seat].car = (uint8_t)car;
}

static void setting(int row, int step)
{
    int i = 0;

    if (row == 1)
        settings.track = (uint8_t)((settings.track - 1 + step + TRACKS) % TRACKS + 1);
    else if (row == 2) {
        while (laps[i] != settings.laps)
            i++;
        settings.laps = laps[(i + step) & 3];
    } else if (row == 3)
        settings.engine = (uint8_t)(3 - settings.engine);
    else if (row == 4)
        settings.drivers = (settings.drivers + step) & 3;
}

static void race_tell(void)             /* the host starts: the players have their animals, the others get what is left */
{
    struct start_said said = { .kind = 'G', .set = settings, .count = (uint8_t)count };
    int seat = count;

    for (int left_over = 8, car = SDL_rand(8); left_over; left_over--, car = (car + 1) & 7) {
        bool free = true;

        for (int i = 0; i < count; i++)
            free = free && racers[i].car != car;
        if (free)
            racers[seat++].car = (uint8_t)car;
    }
    for (int i = 0; i < SEATS; i++)
        said.cars[i] = racers[i].car;
    for (int i = 1; i < count; i++) {
        said.you = (uint8_t)i;
        peer_send(racers[i].peer, &said, sizeof said);
    }
    flush_all();
    lan_drivers = settings.drivers ? SEATS : count;
}

static bool settings_good(const struct settings *s)
{
    return s->track >= 1 && s->track <= TRACKS && s->laps >= 1 && s->laps <= 10 && (s->engine == 1 || s->engine == 2)
        && s->drivers <= 3;
}

/* What the host says between races. 1: something new to draw, 2: the race starts, -1: there was no place. */
static int host_said(void)
{
    uint8_t m[255];
    int size, result = 0;

    while ((size = peer_receive(to_host, m))) {
        const struct lobby_said *l = (const void *)m;
        const struct start_said *g = (const void *)m;

        if (m[0] == 'N')
            return -1;
        if (m[0] == 'L' && size == sizeof *l && settings_good(&l->set) && l->count <= SEATS && l->you < l->count) {
            settings = l->set;
            count = l->count;
            me = l->you;
            for (int i = 0; i < count; i++) {
                racers[i].car = l->who[i].car & 7;
                memcpy(racers[i].name, l->who[i].name, LAN_NAME);
                racers[i].name[LAN_NAME] = 0;
            }
            result = 1;
        } else if (m[0] == 'G' && size == sizeof *g && settings_good(&g->set) && g->count <= SEATS && g->you < g->count) {
            settings = g->set;
            count = g->count;
            me = g->you;
            for (int i = 0; i < SEATS; i++)
                racers[i].car = g->cars[i] & 7;
            lan_drivers = settings.drivers ? SEATS : count;
            return 2;
        }
    }
    return result;
}

static bool guests(void)                /* the host's: who comes, who goes, and who wants another animal */
{
    static struct peer extra;
    struct one_said full = { 'N', 0, 0, 0 };
    struct peer *p = &extra;
    uint8_t m[255];
    int size;
    bool changed = false;

    for (int i = 1; i < count; i++) {
        while (racers[i].peer && (size = peer_receive(racers[i].peer, m)))
            if (m[0] == 'C' && size == sizeof(struct one_said)) {
                car_next(i, m[1] ? 1 : -1);
                changed = true;
            }
        if (racers[i].peer && !racers[i].peer->closed)
            continue;
        if (racers[i].peer)
            peer_close(racers[i].peer);
        count--;
        memmove(&racers[i], &racers[i + 1], sizeof *racers * (size_t)(count - i));
        i--;
        changed = true;
    }
    for (int i = 0; i < SEATS - 1; i++) {
        bool used = false;

        for (int k = 1; k < count; k++)
            used = used || racers[k].peer == &room[i];
        if (!used && count < SEATS)
            p = &room[i];
    }
    if (lan_accept(p)) {
        if (p == &extra) {
            peer_send(p, &full, sizeof full);
            peer_close(p);
        } else {
            racers[count].peer = p;
            SDL_strlcpy(racers[count].name, p->name, sizeof racers->name);
            racers[count].car = 7;
            car_next(count++, 1);
            changed = true;
        }
    }
    return changed;
}

/* true: a race starts */
static bool lobby(void)
{
    static int row;
    int code, news;
    bool draw = true;

    if (hosting())
        lobby_tell();
    else if (row)
        row = 0;
    forget_keys();
    for (;;) {
        if (hosting()) {
            if (guests()) {
                lobby_tell();
                draw = true;
            }
        } else {
            news = host_said();
            if (news == 2)
                return true;
            if (news < 0 || to_host->closed) {
                lan_notice(news < 0 ? "THERE IS NO PLACE LEFT" : "THE HOST IS GONE");
                return false;
            }
            draw = draw || news;
        }
        while ((code = key())) {
            int step = code == RIGHT ? 1 : code == LEFT ? -1 : 0;

            if (code == ESC)
                return false;
            if (hosting() && (code == UP || code == DOWN))
                row = (row + (code == UP ? 5 : 1)) % 6;
            else if (step && !hosting()) {
                struct one_said said = { 'C', step > 0, 0, 0 };

                peer_send(to_host, &said, sizeof said);
            } else if (step && row == 0)
                car_next(0, step);
            else if (step)
                setting(row, step);
            else if (hosting() && row == 5 && code == ENTER && count > 1) {
                race_tell();
                return true;
            } else
                continue;
            if (hosting())
                lobby_tell();
            draw = true;
        }
        flush_all();
        if (draw && count)
            lobby_draw(hosting() ? row : 0);
        draw = draw && !count;
        SDL_Delay(5);
    }
}

static bool results(void)               /* true: the next race starts already */
{
    char text[60];
    int code, news = 0;

    picture();
    box(20, 30, 280, 130);
    centered(38, "RESULTS");
    for (int i = 0; i < over.count && i < SEATS; i++) {
        int seat = over.rows[i].seat & 7;

        SDL_snprintf(text, sizeof text, "%d %-17s%-8s", i + 1, seat < count ? racers[seat].name : "COMPUTER",
                     driver_names[racers[seat].car]);
        print_at(28, 56 + 11 * i, text, 0);
        if (over.rows[i].time) {
            SDL_snprintf(text, sizeof text, "%d:%02d.%d", over.rows[i].time / 600, over.rows[i].time / 10 % 60, over.rows[i].time % 10);
            print_at(242, 56 + 11 * i, text, 0);
        } else if (seat < count && racers[seat].gone)
            print_at(242, 56 + 11 * i, "GONE", 0);
    }
    centered(148, "PRESS ENTER");
    show();
    forget_keys();
    while ((code = key()) != ENTER && code != SPACE && code != ESC) {
        if (!hosting() && (news = host_said()) == 2)
            return true;
        if (!hosting() && to_host->closed)
            break;
        SDL_Delay(5);
    }
    return false;
}

void lan_race(struct peer *joined)
{
    bool start;

    to_host = joined;
    count = me = 0;
    black = false;
    if (hosting()) {
        racers[0].peer = NULL;
        racers[0].car &= 7;
        SDL_strlcpy(racers[0].name, lan_name(), sizeof racers->name);
        count = 1;
    }
    start = lobby();
    while (start) {
        race();
        black = true;
        music_start(menusong, 1);
        if (!over.rows[0].time && !over.rows[1].seat && !over.rows[0].seat)     /* nobody said how it ended */
            start = false;
        else
            start = results();
        if (!start && !hosting() && to_host->closed) {
            bool gone = to_host->s >= 0;                /* or this player left */

            picture();
            show();
            if (gone)
                lan_notice("THE HOST IS GONE");
            break;
        }
        start = start || lobby();
    }
    if (hosting())
        for (int i = 1; i < count; i++)
            peer_close(racers[i].peer);
    else
        peer_close(to_host);
    count = 0;
    picture();
    show();
}
