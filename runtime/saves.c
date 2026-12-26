#include "saves.h"

#include <stdio.h>

#include <SDL3/SDL_endian.h>
#include <SDL3/SDL_error.h>
#include <SDL3/SDL_filesystem.h>
#include <SDL3/SDL_iostream.h>
#include <SDL3/SDL_stdinc.h>

#include "disc.h"

/* docs/game-notes/saved-games.md */
#define FOLDER "UDATA/56550034/4D5C8B0D6357"
enum { MAPS = 0x144, PATH = 1300 };

/* The disc the saved games in `folder` are of, "unknown" for none we know, NULL where there are none. */
static const char *owner(const char *folder)
{
    char path[PATH];
    size_t size = 0;
    const char *name = "unknown";
    Uint8 *data;

    SDL_snprintf(path, sizeof path, "%s/Saved Games", folder);
    if (!SDL_GetPathInfo(path, NULL))
        return NULL;
    data = SDL_LoadFile(path, &size);
    if (data && size >= MAPS + 4) {
        const Uint32 maps = SDL_Swap32LE(*(const Uint32 *)(const void *)(data + MAPS));

        for (int i = 0; i < DISCS; i++)
            if (discs[i]->save_maps == maps)
                name = discs[i]->name;
    }
    SDL_free(data);
    return name;
}

static bool move(const char *from, const char *to)
{
    if (SDL_RenamePath(from, to)) {
        fprintf(stderr, "[SAVES] %s is now %s\n", from, to);
        return true;
    }
    fprintf(stderr, "[SAVES] cannot move %s to %s: %s\n", from, to, SDL_GetError());
    return false;
}

bool saves_keep_apart(const char *console)
{
    char folder[PATH], kept[PATH];
    const char *name;

    SDL_snprintf(folder, sizeof folder, "%s/" FOLDER, console);
    name = owner(folder);
    if (name && !SDL_strcmp(name, disc->name))
        return true;
    if (name) {
        SDL_snprintf(kept, sizeof kept, "%s/Saved Games of %s", console, name);
        for (int i = 2; SDL_GetPathInfo(kept, NULL); i++)
            SDL_snprintf(kept, sizeof kept, "%s/Saved Games of %s %d", console, name, i);
        if (!move(folder, kept))
            return false;
    }
    SDL_snprintf(kept, sizeof kept, "%s/Saved Games of %s", console, disc->name);
    return !SDL_GetPathInfo(kept, NULL) || SDL_GetPathInfo(folder, NULL) || move(kept, folder);
}
