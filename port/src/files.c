/* files.c: the game's files. It opens them by their DOS names, in the current folder, and writes its
 * settings and records next to them. Here the game folder is only read: what the game writes goes to the
 * save folder, and a file that is there is the one it reads back. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "port.h"

static char *game_folder, *save_folder;

struct search { const char *name; char *found; };

static SDL_EnumerationResult SDLCALL compare(void *user, const char *folder, const char *name)
{
    struct search *s = user;

    if (SDL_strcasecmp(name, s->name))
        return SDL_ENUM_CONTINUE;
    SDL_asprintf(&s->found, "%s%s", folder, name);
    return SDL_ENUM_SUCCESS;
}

/* the path of a file whose name is written in any case, or NULL */
char *files_find(const char *folder, const char *name)
{
    struct search s = { name, NULL };

    SDL_EnumerateDirectory(folder, compare, &s);
    return s.found;
}

bool files_init(const char *game, const char *save)
{
    game_folder = SDL_strdup(game);
    save_folder = save ? SDL_strdup(save) : SDL_GetPrefPath(NULL, "wackywheels");
    return game_folder && save_folder && SDL_CreateDirectory(save_folder);
}

FILE *port_fopen(const char *path, const char *mode)
{
    const char *name = path, *p;
    char *real = NULL;
    FILE *f;

    for (p = path; *p; p++)             /* it has no folders of its own: C:\WACKY\ and the like go */
        if (*p == '\\' || *p == '/' || *p == ':')
            name = p + 1;
    if (strpbrk(mode, "wa+"))
        SDL_asprintf(&real, "%s/%s", save_folder, name);
    else if (!(real = files_find(save_folder, name)))
        real = files_find(game_folder, name);
    f = real ? os_fopen(real, mode) : NULL;
    SDL_free(real);
    return f;
}
