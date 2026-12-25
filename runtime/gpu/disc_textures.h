#ifndef HT_GPU_DISC_TEXTURES_H
#define HT_GPU_DISC_TEXTURES_H

/* The pictures in the game's archives (docs/game-notes/archives.md). */

#include <stdint.h>

#include <SDL3/SDL_atomic.h>

#include "textures.h"

typedef struct {
    const char *archive;        /* without its ending */
    Texture texture;            /* the first level, without an address */
    const uint8_t *pixels;
    uint32_t bytes;
} DiscTexture;

/* 0 ends the walk. */
typedef int (*DiscTextureTake)(void *data, const DiscTexture *texture);

/* Every picture in every archive and each frame of the moving ones, by the archives' names so that both discs go
 * alike. `done` of `total` archives, both may be NULL. Returns 0 when the archives cannot be read. */
int disc_textures_each(const char *game_folder, DiscTextureTake take, void *data, SDL_AtomicInt *done,
                       SDL_AtomicInt *total);

#endif
