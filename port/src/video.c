/* video.c: the VGA, and the game's assembler module (src/wwasm.asm, 0x36a4e-0x409ee) in C.
 *
 * The game draws in Mode X: 256 KB of video memory in four planes, where a byte offset holds four
 * pixels next to each other, one in each plane. Here the memory is one array with the pixel at
 * offset * 4 + plane, so the plane masks of the original turn into plain indexing. A row is 80 offsets;
 * the pages (page_draw, page_from, ...) are offsets too, and they wrap at 64 KB as the original's 16-bit
 * registers do.
 *
 * Each function names the routine it stands for. port/tests/asmtest.py runs both on the same memory.
 *
 * Time: the original waits for the screen's beam in its palette routines, and each write to a VGA port
 * takes about half a microsecond on the bus. The game depends on it: menus take Enter from the key's
 * state, so without the 0.3 s of a fade one press goes through two menus. So the routines here take
 * as long as they did (bus(), the beam below), asleep. */
#include <stdio.h>
#include <string.h>
#include <unistd.h>

#include "port.h"

#define ROW 80                          /* offsets in a row */
#define VGA 0xa0000u                    /* where the game has the video memory */
#define PLANAR(at, plane) vram[((at) & 0xffff) * 4 + (plane)]

/* the game's variables (port/game.ld puts them at their addresses) */
extern uint16_t spr_x, spr_y, spr_w, spr_h, page_draw, page_from, page_to, page_shown;
extern uint8_t *sprptr, ink, border;
extern int32_t clipy, *p7d838;
extern uint32_t *rowtab;
extern uint8_t *p7d714, *v7eb54, *v7d99c, *v7eb58, *palptr, *dac_src;
extern uint16_t v88b4a, dac_first, dac_count;
extern uint32_t swap_n, *swap_tmp, *swap_a, *swap_b;
extern uint32_t *tilemap, tiles_base;
extern int32_t curpos, probe_x, probe_y, vec_x, vec_y, vec_k, vec_kx, vec_ky;
extern int32_t v7d6a0, v7d698, *v7d660; /* the ring of view directions, its end, the row distances */
extern uint32_t v7d860, v7d870, surf_class;
extern int32_t v7d998;
extern uint16_t detail_lvl, view_x, view_y;

static uint8_t vram[0x10000 * 4];
static uint8_t dac[256][3];
static uint16_t shown_at;               /* the CRTC's start address */
static uint8_t text[80 * 25 * 2];
static bool text_shown;
static SDL_Mutex *picture;              /* guards what video_snapshot reads against a page flip */

/* ---- time */

#define LINE_NS 31778u                  /* 31.47 kHz */
#define LINES 449u                      /* 400 of them visible: 70 Hz */
#define PORT_READ_NS 1020u              /* DOSBox-X's bus delays, which the original was measured with */
#define PORT_WRITE_NS 765u
#define PORT_WRITE16_NS 495u

static int64_t owed;                    /* what the port writes took on the PC and we did not take yet */

static void sleep_owed(void)
{
    uint64_t before = SDL_GetTicksNS();

    if (owed > 0)
        SDL_DelayNS(owed);
    owed -= (int64_t)(SDL_GetTicksNS() - before);
}

static void bus(unsigned writes)
{
    owed += (int64_t)writes * PORT_WRITE16_NS;
    if (owed > 1000000)
        sleep_owed();
}

static bool beam_blank(uint64_t t)      /* port 0x3da bit 0: no pixels are drawn */
{
    return t / LINE_NS % LINES >= 400 || t % LINE_NS >= LINE_NS * 4 / 5;
}

static bool beam_retrace(uint64_t t)    /* bit 3 */
{
    uint64_t line = t / LINE_NS % LINES;

    return line >= 412 && line < 414;
}

/* the wait before each byte of the palette: up to six reads while the beam is off, then until it is */
static uint64_t wait_blank(uint64_t t)
{
    for (int i = 0; i < 6; i++) {
        t += PORT_READ_NS;
        if (!beam_blank(t))
            break;
    }
    do
        t += PORT_READ_NS;
    while (!beam_blank(t));
    return t;
}

static uint64_t now(void) { return SDL_GetTicksNS() + (owed > 0 ? (uint64_t)owed : 0); }

static void sleep_until(uint64_t t)
{
    owed = (int64_t)(t - SDL_GetTicksNS());
    sleep_owed();
}

/* ---- the port's side */

void video_init(void) { picture = SDL_CreateMutex(); }

uint8_t *video_test_memory(uint8_t **palette)   /* for port/tests/asmdriver.c */
{
    *palette = &dac[0][0];
    return vram;
}

void video_set_mode(int mode)           /* int 10h: the BIOS clears the screen */
{
    SDL_LockMutex(picture);
    memset(vram, 0, sizeof vram);
    shown_at = 0;
    if (mode == 3)
        text_shown = false;
    SDL_UnlockMutex(picture);
}

void video_snapshot(uint8_t *pixels, uint8_t *palette)
{
    SDL_LockMutex(picture);
    for (unsigned y = 0; y < SCREEN_H; y++)
        for (unsigned x = 0; x < ROW; x++)
            memcpy(pixels + y * SCREEN_W + x * 4, &PLANAR(shown_at + y * ROW + x, 0), 4);
    for (int i = 0; i < 256; i++) {
        for (int c = 0; c < 3; c++)
            palette[i * 4 + c] = (uint8_t)(dac[i][c] << 2 | dac[i][c] >> 4);
        palette[i * 4 + 3] = 255;
    }
    SDL_UnlockMutex(picture);
}

bool video_save_png(const char *path)
{
    static uint8_t pixels[SCREEN_W * SCREEN_H], palette[256 * 4], rgb[SCREEN_W * SCREEN_H * 3];
    SDL_Surface *s;
    bool ok;

    video_snapshot(pixels, palette);
    for (int i = 0; i < SCREEN_W * SCREEN_H; i++)
        memcpy(rgb + i * 3, palette + pixels[i] * 4, 3);
    s = SDL_CreateSurfaceFrom(SCREEN_W, SCREEN_H, SDL_PIXELFORMAT_RGB24, rgb, SCREEN_W * 3);
    ok = s && SDL_SavePNG(s, path);
    SDL_DestroySurface(s);
    return ok;
}

/* ---- the palette */

static void dac_set(unsigned i, const uint8_t *rgb)
{
    for (int c = 0; c < 3; c++)
        dac[i & 255][c] = rgb[c] & 0x3f;
}

void getpalette(void)                   /* 0x36cca */
{
    uint64_t t = now();

    for (int i = 0; i < 256; i++) {
        t += PORT_WRITE_NS;
        for (int c = 0; c < 3; c++) {
            t = wait_blank(t) + PORT_READ_NS;
            palptr[i * 3 + c] = dac[i][c];
        }
    }
    sleep_until(t);
}

void dac_load(void)                     /* 0x37cf1: dac_count colours from number dac_first */
{
    uint64_t t = now();
    const uint8_t *from = palptr + 3 * (int16_t)dac_first;

    SDL_LockMutex(picture);
    for (unsigned i = 0; i < dac_count; i++) {
        dac_set(dac_first + i, from + 3 * i);
        t += PORT_WRITE_NS;
        for (int c = 0; c < 3; c++)
            t = wait_blank(t) + PORT_WRITE_NS;
    }
    SDL_UnlockMutex(picture);
    sleep_until(t);
}

void dac_put5(void)                     /* 0x37c43: the colours that move (water, lights) */
{
    static const uint8_t to[5] = { 0xa1, 0xa2, 0xa3, 0xa4, 0x94 };

    for (int i = 0; i < 5; i++)
        dac_set(to[i], dac_src + 3 * i);
    bus(20);
}

void dac_put8(void)                     /* 0x37c84 */
{
    static const uint8_t to[4] = { 0xad, 0xac, 0xae, 0xaf };

    for (int i = 0; i < 4; i++) {
        dac_set(to[i], dac_src + 3 * i);
        dac_set(0xa8 + i, dac_src + 0x30 + 3 * i);
    }
    bus(32);
}

/* ---- pages */

void vram_clear(void)                   /* 0x37e23 */
{
    memset(vram, 0, sizeof vram);
}

void modex_init(void)                   /* 0x37e41: the registers it sets are the layout of vram */
{
    vram_clear();
}

void page_show(void)                    /* 0x37de0 */
{
    uint64_t t = now();

    do
        t += PORT_READ_NS;
    while (beam_blank(t));
    page_shown = page_draw;
    SDL_LockMutex(picture);
    shown_at = page_draw;
    SDL_UnlockMutex(picture);
    do
        t += PORT_READ_NS;
    while (!beam_retrace(t));
    sleep_until(t);
}

/* Copies inside the video memory go through the VGA's latches, four pixels at a time and upwards. The
 * original counts in 32 bits: what runs past 64 KB leaves the video memory and is lost. */
static void latch_copy(uint32_t to, uint32_t from, uint32_t n)
{
    for (; n; n--, to++, from++)
        if (to < 0x10000 && from < 0x10000)
            memcpy(&PLANAR(to, 0), &PLANAR(from, 0), 4);
}

void page_copy(void)                    /* 0x36f14 */
{
    latch_copy(page_to, page_from, 200 * ROW);
}

void rows_restore(void)                 /* 0x36e66: spr_w rows at spr_y from the copy at 0xcc60 */
{
    latch_copy((uint16_t)(page_draw + rowtab[spr_y]), 0xcc60, (uint16_t)(spr_w * ROW));
}

void band_mirror(void)                  /* 0x36ec2: 90 rows upside down, by way of 0xbb80 */
{
    uint16_t at = page_draw + spr_y;

    for (int y = 0; y < 90; y++)
        latch_copy(0xbb80 + y * ROW, at + (89 - y) * ROW, ROW);
    latch_copy(at, 0xbb80, 90 * ROW);
}

void horizon_upload(void)               /* 0x36f55: 80 rows from memory to 0x7d00 */
{
    memcpy(&PLANAR(0x7d00, 0), v7eb54, 0x6400);
    bus(0x6400);
}

/* ---- sprites: columns of spr_w pixels, spr_h of them (the original's names are the wrong way round) */

typedef struct { uint16_t at; uint8_t plane; } column;

static uint16_t row_at(uint16_t y) { return (uint16_t)(y < 320 ? rowtab[y] : y * ROW); }

static column first_column(void)
{
    column c = { (uint16_t)(row_at(spr_y) + (spr_x >> 2) + page_draw), spr_x & 3 };

    return c;
}

static void next_column(column *c)
{
    if (++c->plane == 4) {
        c->plane = 0;
        c->at++;
    }
}

/* the original counts a column in a byte: 0 is 256 */
static unsigned column_size(uint16_t n) { return (uint8_t)(n - 1) + 1u; }

static void draw_columns(int transparent, int32_t skip)
{
    const uint8_t *from = sprptr;
    column c = first_column();

    for (unsigned n = spr_h; n; n--, next_column(&c), from += skip)
        for (unsigned y = 0; y < column_size(spr_w); y++, from++)
            if (*from != transparent)
                PLANAR(c.at + y * ROW, c.plane) = *from;
    bus(spr_h);
}

void spr_draw(void) { draw_columns(0, 0); }                     /* 0x36fd0 */
void spr_draw_clip(void) { draw_columns(0, clipy); }            /* 0x3707e */
void spr_draw_key(void) { draw_columns(ink, 0); }               /* 0x37132 */
void spr_draw_opaque(void) { draw_columns(-1, 0); }             /* 0x373ee */

/* 0x37487: p7d838 has, for each pixel of each column, how far to go on in the sprite */
void spr_draw_scaled(void)
{
    const int32_t *step = p7d838;
    column c = first_column();

    for (unsigned n = spr_h; n; n--, next_column(&c)) {
        const uint8_t *from = sprptr + *step++;

        for (unsigned y = 0; y < column_size(spr_w); y++) {
            if (*from)
                PLANAR(c.at + y * ROW, c.plane) = *from;
            from += *step++;
        }
        step = (const int32_t *)((const char *)step + clipy);
    }
    bus(spr_h);
}

void spr_grab(void)                     /* 0x372c7: the reverse of spr_draw */
{
    uint8_t *to = sprptr;
    column c = first_column();

    for (unsigned n = spr_h; n; n--, next_column(&c))
        for (unsigned y = 0; y < column_size(spr_w); y++)
            *to++ = PLANAR(c.at + y * ROW, c.plane);
    bus(spr_h);
}

void grab32(void)                       /* 0x3735c: 32 x 32 pixels, row by row */
{
    uint8_t *to = sprptr;
    column c = first_column();

    for (unsigned y = 0; y < 32; y++)
        for (unsigned x = 0; x < 32; x++) {
            unsigned p = c.plane + x;
            uint32_t at = c.at + y * ROW + p / 4;       /* 32-bit here: past the end reads nothing */

            *to++ = at < 0x10000 ? PLANAR(at, p & 3) : 0;
        }
    bus(32 * 32);
}

void box_draw(void)                     /* 0x371e4 */
{
    column c = first_column();
    unsigned size = column_size(spr_w);

    for (unsigned n = spr_h; n; n--, next_column(&c)) {
        bool side = n == spr_h || n == 1;

        for (unsigned y = 0; y < size; y++)
            PLANAR(c.at + y * ROW, c.plane) = side || y == 0 || y == size - 1 ? border : ink;
    }
    bus(spr_h);
}

void pixel_plot(void)                   /* 0x37bf0 */
{
    column c = first_column();

    PLANAR(c.at, c.plane) = ink;
    bus(1);
}

/* ---- pictures: PCX, 320 x 200. A run may go on in the next row. */

typedef void put_pixel(unsigned x, unsigned y, uint8_t colour);

static void pcx_decode(const uint8_t *from, put_pixel *put)
{
    unsigned x = 0, y = 0;

    while (y < 200) {
        unsigned n = 1, c = *from++;

        if (c >= 0xc0) {
            n = c & 0x3f;
            c = *from++;
        }
        while (n-- && y < 200) {
            put(x, y, (uint8_t)c);
            if (++x == 320) {
                x = 0;
                y++;
            }
        }
    }
}

static void put_page(unsigned x, unsigned y, uint8_t colour)
{
    PLANAR(page_draw + y * (ROW + v88b4a) + x / 4, x & 3) = colour;
}

static void put_memory(unsigned x, unsigned y, uint8_t colour) { v7d99c[y * 320 + x] = colour; }

void pcx_blit(void)                     /* 0x375cd: p7d714 to the page */
{
    pcx_decode(p7d714, put_page);
    bus(320 * 200);
}

void pcx_tiles(void)                    /* 0x376d7: p7d714 to 54 tiles of 32 x 32, ten in a row */
{
    pcx_decode(p7d714, put_memory);
    for (unsigned t = 0; t < 54; t++)
        for (unsigned y = 0; y < 32; y++)
            memcpy(v7eb58 + (t * 32 + y) * 32, v7d99c + (t / 10 * 32 + y) * 320 + t % 10 * 32, 32);
}

/* ---- the track. The map is 128 x 128 pointers to tiles of 32 x 32 pixels. */

void tilemap_fill(void)                 /* 0x37a06 */
{
    for (int i = 0; i < 0x4000; i++)
        tilemap[i] = tiles_base;
}

static const uint8_t *tile_pixel(uint32_t x, uint32_t y)
{
    uint32_t i = (y >> 5) * 128 + (x >> 5);
    /* The original reads on past the map when the view hangs over the edge of the world, and takes what
     * it finds for a pointer. That can't be done here: the first tile, as tilemap_fill has it. */
    uint32_t tile = i < 0x4000 ? tilemap[i] : tiles_base;

    return (const uint8_t *)(uintptr_t)tile + (y & 31) * 32 + (x & 31);
}

/* a 16.16 product, rounded. The original keeps the low 16 bits only. */
static int32_t scale(int32_t a, int32_t b) { return (int32_t)(((uint32_t)a * (uint32_t)b + 0x8000u) >> 16); }

void path_pt_scale(void)                /* 0x37a21 */
{
    const int32_t *direction = (const int32_t *)(uintptr_t)(v7d6a0 + curpos * 8);

    probe_x = scale(direction[0], *v7d660);
    probe_y = scale(direction[1], *v7d660);
}

void vec_scale(void)                    /* 0x37bb1 */
{
    vec_kx = scale(vec_x, vec_k);
    vec_ky = scale(vec_y, vec_k);
}

/* 0x37b04: what the ground is at (probe_x, probe_y). Each tile has two kinds of ground (v7d870), and a
 * mask of the size of the tile, 0x1b000 further on, says which. */
void surface_at(void)
{
    uint32_t x = (uint32_t)SDL_clamp(probe_x, 0, 0xfff), y = (uint32_t)SDL_clamp(probe_y, 0, 0xfff);
    uint32_t tile = (tilemap[(y >> 5) * 128 + (x >> 5)] - tiles_base) >> 10;
    const uint32_t *kinds = (const uint32_t *)(uintptr_t)(v7d870 + tile * 8);

    surf_class = kinds[tile_pixel(x, y)[0x1b000] ? 1 : 0];
}

/* The floor: 70 rows from the bottom up, in columns. A column looks in one direction, a row has one
 * distance for each column. `wide` pixels share a column: 1, 2 or 4 (detail_lvl). */
static void floor_columns(uint16_t bottom, unsigned wide)
{
    int32_t position = curpos - 160;
    int32_t at = v7d6a0 + (position < 0 ? position + 0x780 : position) * 8;
    const int32_t *distance = v7d660;

    for (unsigned x = 0; x < SCREEN_W; x += wide) {
        const uint32_t *direction = (const uint32_t *)(uintptr_t)at;
        uint16_t to = (uint16_t)(bottom + x / 4);

        for (unsigned row = 0; row < 70; row++) {
            uint32_t d = (uint32_t)*distance++;
            uint8_t c = *tile_pixel((uint16_t)((direction[0] * d >> 16) + view_x),
                                    (uint16_t)((direction[1] * d >> 16) + view_y));

            memset(&PLANAR(to - row * ROW, x & 3), c, wide);
        }
        distance += (wide - 1) * 70;
        at += (int32_t)wide * 8;
        if (at > v7d698)
            at = v7d6a0;
    }
    if (wide < 4)
        bus(SCREEN_W / wide);
}

static void floor_background(uint16_t to)       /* 20 rows out of the panorama, which is four screens wide */
{
    for (unsigned y = 0; y < 20; y++)
        latch_copy(to + y * ROW, (uint16_t)(v7d860 - VGA + y * 4 * ROW), ROW);
}

void floor_draw(void)                   /* 0x37e94 */
{
    uint16_t top = page_draw + 110 * ROW;

    if (detail_lvl == 2 && v7d998 == 2)
        latch_copy(top - 110u * ROW, 0x7d00, 130 * ROW);
    else if (detail_lvl != 1 || v7d998 != 1)
        floor_background(top);
    floor_columns(page_draw + 199 * ROW, detail_lvl == 1 ? 1 : detail_lvl == 2 ? 2 : 4);
}

void floor_draw_upper(void)             /* 0x3c3e9: the other player's half */
{
    floor_background(page_draw + 10 * ROW);
    floor_columns(page_draw + 99 * ROW, detail_lvl == 1 ? 1 : detail_lvl == 2 ? 2 : 4);
}

/* ---- tables and records */

void rowtab_init(void)                  /* 0x36d42 */
{
    for (unsigned y = 0; y < 320; y++)
        rowtab[y] = y * ROW;
}

void rec_swap(void)                     /* 0x36f8c */
{
    memcpy(swap_tmp, swap_a, swap_n * 4);
    memmove(swap_a, swap_b, swap_n * 4);
    memcpy(swap_b, swap_tmp, swap_n * 4);
}

/* ---- the text screen the game leaves behind: the window is gone then, so it goes to the terminal */

void textscreen_show(void)              /* 0x36a4e */
{
    memcpy(text, p7d714, sizeof text);
    text_shown = true;
}

bool video_text_shown(void) { return text_shown; }

void video_print_text(void)
{
    /* DOS's characters (code page 437) */
    static const char *const cp437[256] = {
        " ", "☺", "☻", "♥", "♦", "♣", "♠", "•", "◘", "○", "◙", "♂", "♀", "♪", "♫", "☼",
        "►", "◄", "↕", "‼", "¶", "§", "▬", "↨", "↑", "↓", "→", "←", "∟", "↔", "▲", "▼",
        " ", "!", "\"", "#", "$", "%", "&", "'", "(", ")", "*", "+", ",", "-", ".", "/",
        "0", "1", "2", "3", "4", "5", "6", "7", "8", "9", ":", ";", "<", "=", ">", "?",
        "@", "A", "B", "C", "D", "E", "F", "G", "H", "I", "J", "K", "L", "M", "N", "O",
        "P", "Q", "R", "S", "T", "U", "V", "W", "X", "Y", "Z", "[", "\\", "]", "^", "_",
        "`", "a", "b", "c", "d", "e", "f", "g", "h", "i", "j", "k", "l", "m", "n", "o",
        "p", "q", "r", "s", "t", "u", "v", "w", "x", "y", "z", "{", "|", "}", "~", "⌂",
        "Ç", "ü", "é", "â", "ä", "à", "å", "ç", "ê", "ë", "è", "ï", "î", "ì", "Ä", "Å",
        "É", "æ", "Æ", "ô", "ö", "ò", "û", "ù", "ÿ", "Ö", "Ü", "¢", "£", "¥", "₧", "ƒ",
        "á", "í", "ó", "ú", "ñ", "Ñ", "ª", "º", "¿", "⌐", "¬", "½", "¼", "¡", "«", "»",
        "░", "▒", "▓", "│", "┤", "╡", "╢", "╖", "╕", "╣", "║", "╗", "╝", "╜", "╛", "┐",
        "└", "┴", "┬", "├", "─", "┼", "╞", "╟", "╚", "╔", "╩", "╦", "╠", "═", "╬", "╧",
        "╨", "╤", "╥", "╙", "╘", "╒", "╓", "╫", "╪", "┘", "┌", "█", "▄", "▌", "▐", "▀",
        "α", "ß", "Γ", "π", "Σ", "σ", "µ", "τ", "Φ", "Θ", "Ω", "δ", "∞", "φ", "ε", "∩",
        "≡", "±", "≥", "≤", "⌠", "⌡", "÷", "≈", "°", "∙", "·", "√", "ⁿ", "²", "■", " ",
    };
    static const char ansi[] = "04261537";              /* the VGA's order of colours to the terminal's */
    bool colour = isatty(STDOUT_FILENO);

    for (int y = 0; y < 25; y++) {
        for (int x = 0; x < 80; x++) {
            uint8_t c = text[(y * 80 + x) * 2], a = text[(y * 80 + x) * 2 + 1];
            bool hidden = (a & 15) == (a >> 4 & 7);     /* WWREG.BIN has a menu of its editor in there */

            if (colour)
                printf("\033[0;%d%c;4%cm", a & 8 ? 9 : 3, ansi[a & 7], ansi[a >> 4 & 7]);
            fputs(hidden ? " " : cp437[c], stdout);
        }
        puts(colour ? "\033[0m" : "");
    }
}
