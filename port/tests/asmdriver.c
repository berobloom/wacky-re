/* asmdriver.c: runs one routine of port/src/video.c or input.c on memory it gets, for asmtest.py. Each case
 * on stdin: the routine's name (32 bytes), a scancode (4), the game's data, a heap, the video memory and the
 * palette; back on stdout: the last four as the routine leaves them. */
#include <dos.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#endif

#include "port.h"

#define HEAP 0x10000000
#define HEAP_SIZE 0x100000
#define DATA_MAP 0x34000

void kbd_isr(void);

#define ROUTINES(X) X(getpalette) X(rowtab_init) X(rows_restore) X(band_mirror) X(page_copy) X(horizon_upload) \
    X(rec_swap) X(spr_draw) X(spr_draw_clip) X(spr_draw_key) X(box_draw) X(spr_grab) X(grab32) X(spr_draw_opaque) \
    X(spr_draw_scaled) X(pcx_blit) X(pcx_tiles) X(buttons_poll) X(joy_poll) X(tilemap_fill) X(path_pt_scale) \
    X(surface_at) X(vec_scale) X(pixel_plot) X(dac_put5) X(dac_put8) X(dac_load) X(page_show) X(vram_clear) \
    X(modex_init) X(floor_draw) X(floor_draw_upper)
#define DECLARE(name) void name(void);
#define ENTRY(name) { #name, name },
ROUTINES(DECLARE)
static const struct { const char *name; void (*run)(void); } routines[] = { ROUTINES(ENTRY) };

int wc_rand(void);
void wc_srand(unsigned seed);

/* Watcom's srand and rand: the seed is at the start of the heap, and the numbers replace it */
static void rand_test(void)
{
    uint32_t *heap = (uint32_t *)HEAP;

    if (heap[0])
        wc_srand(heap[0]);
    for (int i = 0; i < 2000; i++)
        heap[i] = (uint32_t)wc_rand();
}

void die(const char *format, ...) { fputs(format, stderr); exit(2); }
void script_run(uint64_t ns) { (void)ns; }
void port_exit(int code) { exit(code); }

int main(void)
{
    uint8_t *palette, *vram = video_test_memory(&palette);
    void *at[2] = { (void *)DATA_BASE, (void *)HEAP };
    struct { void *p; size_t n; } parts[4] = { { at[0], DATA_MAP }, { at[1], HEAP_SIZE }, { vram, 0x40000 }, { palette, 768 } };
    char name[32];
    uint32_t code;

    for (int i = 0; i < 2; i++)
        if (!os_memory((uint32_t)(uintptr_t)at[i], parts[i].n))
            die("no memory\n");
#ifdef _WIN32
    _setmode(0, _O_BINARY);
    _setmode(1, _O_BINARY);
#endif
    video_init();
    while (fread(name, sizeof name, 1, stdin) == 1 && fread(&code, 4, 1, stdin) == 1) {
        bool found = false;

        for (int i = 0; i < 4; i++)
            if (fread(parts[i].p, parts[i].n, 1, stdin) != 1)
                die("a case is cut off\n");
        if (!strcmp(name, "kbd_isr")) {
            _dos_setvect(9, kbd_isr);
            input_scancode((uint8_t)code);
            found = true;
        }
        if (!strcmp(name, "rand")) {
            rand_test();
            found = true;
        }
        for (size_t i = 0; i < SDL_arraysize(routines); i++)
            if (!strcmp(name, routines[i].name)) {
                routines[i].run();
                found = true;
            }
        if (!found)
            die("no such routine\n");
        for (int i = 0; i < 4; i++)
            fwrite(parts[i].p, parts[i].n, 1, stdout);
        fflush(stdout);
    }
    return 0;
}
