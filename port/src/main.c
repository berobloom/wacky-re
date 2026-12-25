/* main.c: starts the PC the game expects, and the game. */
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <SDL3/SDL_main.h>

#include "port.h"

int game_main(int argc, char **argv);   /* src/ww.c's main, 0x35ca4 */

static const char usage[] =
    "usage: wackywheels [--game FOLDER] [--save FOLDER] [--fullscreen] [--no-sound]\n"
    "                   [--name NAME] [--join ADDRESS] [options of the game]\n"
    "\n"
    "  --game FOLDER   the installed game, with WW.EXE (version 1.1) and WACKY.DAT; without it the current folder,\n"
    "                  or else the program's own\n"
    "  --save FOLDER   where settings and records go; ~/.local/share/wackywheels/ without it\n"
    "  --name NAME     your name on the network, for COMM-BAT PLAY; the computer's name without it\n"
    "  --join ADDRESS  a host for JOIN GAME to list, on a network where the search doesn't find it\n"
    "\n"
    "Alt+Enter changes between the window and the whole screen.\n";

static struct { int argc; char **argv; } game;
static SDL_Window *window;
static bool headless;
static SDL_AtomicInt ended;             /* 1 + the game's exit code */

void die(const char *format, ...)
{
    char message[512];
    va_list args;

    va_start(args, format);
    vsnprintf(message, sizeof message, format, args);
    va_end(args);
    fprintf(stderr, "wackywheels: %s\n", message);
    if (!headless)
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Wacky Wheels", message, NULL);
    os_exit(2);
}

/* ---- the game's thread */

void port_exit(int code)
{
    SDL_SetAtomicInt(&ended, 1 + (code & 0xff));
    for (;;)                            /* the main thread ends the program */
        SDL_Delay(1000);
}

static int SDLCALL game_thread(void *unused)
{
    (void)unused;
    port_exit(game_main(game.argc, game.argv));
    return 0;
}

/* ---- the tests' script (port/tests/check.sh). PORT_KEYS=ms:scancode,... presses keys, PORT_SHOTS=ms:file,...
 * saves pictures, PORT_EXIT=ms stops. Times are from the start. */

static struct action { uint64_t at; unsigned code; char *file; } actions[1024];
static int action_count, action_next;

static void script_read(const char *list, bool keys)
{
    char *copy = list ? SDL_strdup(list) : NULL, *rest, *item;

    for (item = copy ? SDL_strtok_r(copy, ",", &rest) : NULL; item; item = SDL_strtok_r(NULL, ",", &rest)) {
        char *value = strchr(item, ':');
        struct action a = { SDL_strtoull(item, NULL, 10) * SDL_NS_PER_MS, 0, NULL };
        int i;

        if (!value || action_count == (int)SDL_arraysize(actions))
            continue;
        if (keys)
            a.code = (unsigned)SDL_strtoul(value + 1, NULL, 16);
        else
            a.file = SDL_strdup(value + 1);
        for (i = action_count++; i > 0 && actions[i - 1].at > a.at; i--)
            actions[i] = actions[i - 1];
        actions[i] = a;
    }
    SDL_free(copy);
}

void script_run(uint64_t ns)            /* on the timer's thread */
{
    static uint64_t stop;

    if (!stop)
        stop = SDL_getenv("PORT_EXIT") ? SDL_strtoull(SDL_getenv("PORT_EXIT"), NULL, 10) * SDL_NS_PER_MS : UINT64_MAX;
    for (; action_next < action_count && actions[action_next].at <= ns; action_next++) {
        struct action *a = &actions[action_next];

        if (!a->file)
            input_scancode((uint8_t)a->code);
        else if (!video_save_png(a->file))
            fprintf(stderr, "wackywheels: %s: %s\n", a->file, SDL_GetError());
    }
    if (ns >= stop)
        SDL_SetAtomicInt(&ended, 1);
}

/* ---- the window */

static void events(void)
{
    SDL_Event e;

    while (SDL_PollEvent(&e))
        switch (e.type) {
        case SDL_EVENT_QUIT:
            SDL_SetAtomicInt(&ended, 1);
            break;
        case SDL_EVENT_WINDOW_FOCUS_LOST:
            input_release_all();
            break;
        case SDL_EVENT_KEY_DOWN:
            if (e.key.scancode == SDL_SCANCODE_RETURN && e.key.mod & SDL_KMOD_ALT) {
                bool full = !(SDL_GetWindowFlags(window) & SDL_WINDOW_FULLSCREEN);

                if (!e.key.repeat && SDL_SetWindowFullscreen(window, full))
                    full ? SDL_HideCursor() : SDL_ShowCursor();
                break;
            }
            /* fallthrough */
        case SDL_EVENT_KEY_UP:
            input_event(&e.key);
            break;
        }
}

static void open_window(bool fullscreen)
{
    if (!SDL_Init(SDL_INIT_VIDEO))
        die("No display: %s", SDL_GetError());
    window = SDL_CreateWindow("Wacky Wheels", 960, 720, SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY
                              | (fullscreen ? SDL_WINDOW_FULLSCREEN : 0));
    if (!window || !gpu_init(window))
        die("Can't draw: %s. The port needs a Vulkan driver for 32-bit programs (port/README.md).", SDL_GetError());
    SDL_SetWindowMinimumSize(window, 320, 240);
    if (fullscreen)
        SDL_HideCursor();
}

int main(int argc, char **argv)
{
    const char *folder = NULL, *save = NULL, *name = NULL, *address = NULL;
    bool fullscreen = false, sound = true;
    char *exe;
    int code;

    game.argv = calloc((size_t)argc + 1, sizeof *game.argv);
    game.argv[game.argc++] = "WW.EXE";
    headless = SDL_getenv("PORT_HEADLESS") != NULL;
    os_console();
    SDL_SetHint(SDL_HINT_WINDOWS_CLOSE_ON_ALT_F4, "0");     /* Alt accelerates and F4 is a taunt */
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--game") && i + 1 < argc)
            folder = argv[++i];
        else if (!strcmp(argv[i], "--save") && i + 1 < argc)
            save = argv[++i];
        else if (!strcmp(argv[i], "--name") && i + 1 < argc)
            name = argv[++i];
        else if (!strcmp(argv[i], "--join") && i + 1 < argc)
            address = argv[++i];
        else if (!strcmp(argv[i], "--fullscreen"))
            fullscreen = true;
        else if (!strcmp(argv[i], "--no-sound"))
            sound = false;
        else if (!strncmp(argv[i], "--", 2) || !strcmp(argv[i], "-h")) {
            fputs(usage, stdout);
            return strcmp(argv[i], "--help") && strcmp(argv[i], "-h") ? 2 : 0;
        } else
            game.argv[game.argc++] = argv[i];
    }
    lan_options(name, address);
    SDL_SetAppMetadata("Wacky Wheels", NULL, "wackywheels");

    if (!folder)                        /* where it was started, or where it is */
        folder = (exe = files_find(".", "WW.EXE")) || !SDL_GetBasePath() ? "." : SDL_GetBasePath();
    exe = files_find(folder, "WW.EXE");
    if (!exe)
        die("There is no WW.EXE in %s. Give the folder of the installed game: wackywheels --game FOLDER", folder);
    if (!data_load_exe(exe) || !files_init(folder, save))
        die("%s", SDL_GetError());
    SDL_free(exe);

    script_read(SDL_getenv("PORT_KEYS"), true);
    script_read(SDL_getenv("PORT_SHOTS"), false);
    video_init();
    if (!headless)
        open_window(fullscreen);
    timer_start();
    audio_start(sound && !headless, SDL_getenv("PORT_WAV"));
    if (!SDL_CreateThread(game_thread, "game", NULL))
        die("Can't start the game's thread");

    while (!SDL_GetAtomicInt(&ended)) {
        if (!headless)
            events();
        if (headless || !gpu_present(window))
            SDL_Delay(10);
    }
    code = SDL_GetAtomicInt(&ended) - 1;
    audio_stop();                       /* the game's thread may still be in a loop: os_exit ends it */
    if (!headless) {
        gpu_quit();
        SDL_DestroyWindow(window);
        SDL_Quit();
    }
    if (video_text_shown())
        video_print_text();
    os_exit(code);
}
