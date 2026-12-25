/* port.h: what the port's own files share. The game (src/game) and its sound library (src/ass) are
 * compiled as they are; these files are the PC below them.
 *
 * Threads:
 *   main    SDL's events and the window (main.c, gpu.c)
 *   game    the game's main(), which waits in loops on counters, as it did on the PC
 *   timer   the tasks the game schedules: its clocks and the song (timer.c)
 *   audio   SDL's own: the OPL2 and the Sound Blaster (audio.c)
 * The last two are interrupts on the PC. They hold the interrupt lock while they run, and so does a
 * key press. */
#ifndef PORT_H
#define PORT_H
#include <SDL3/SDL.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

#define SCREEN_W 320
#define SCREEN_H 200

/* timer.c */
void irq_lock(void);
void irq_unlock(void);
void timer_start(void);

/* os.c: Linux or Windows */
uint8_t *os_memory(uint32_t at, uint32_t size);         /* empty memory at that address, or NULL */
FILE *os_fopen(const char *path, const char *mode);
void os_console(void);
bool os_terminal(void);
SDL_NORETURN void os_exit(int code);                    /* at once: other threads may be in a loop */

/* data.c: the data object of the player's WW.EXE, at the game's own addresses */
#define DATA_BASE 0x60000u
#define DATA_SIZE 0x33100u
bool data_load_exe(const char *path);

/* files.c */
bool files_init(const char *game, const char *save);
char *files_find(const char *folder, const char *name);

/* video.c: the VGA's memory and palette, and the game's assembler routines that draw */
void video_init(void);
uint8_t *video_test_memory(uint8_t **palette);
void video_set_mode(int mode);
bool video_text_shown(void);
void video_print_text(void);
/* The picture as it is now: SCREEN_W * SCREEN_H colour numbers and 256 colours of R, G, B, 255. */
void video_snapshot(uint8_t *pixels, uint8_t *palette);
bool video_save_png(const char *path);

/* input.c */
void input_event(const SDL_KeyboardEvent *key);
void input_release_all(void);
void input_scancode(uint8_t code);

/* lan.c: the link game over the network. The rest of it is called by the game (compat/watcom.h). */
void lan_options(const char *name, const char *address);
void lan_key(uint8_t code);                             /* lan_race.c: a key goes down */

/* gpu.c */
bool gpu_init(SDL_Window *window);
bool gpu_present(SDL_Window *window);
void gpu_quit(void);

/* audio.c */
void audio_start(bool play, const char *wav);
void audio_record(uint64_t ns);
void audio_stop(void);
void opl_write(unsigned port, unsigned value);

/* main.c */
void die(const char *format, ...) SDL_PRINTF_VARARG_FUNC(1);
void script_run(uint64_t ns);
#endif
