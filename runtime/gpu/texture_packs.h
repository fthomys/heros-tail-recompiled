#ifndef HT_GPU_TEXTURE_PACKS_H
#define HT_GPU_TEXTURE_PACKS_H

/* The game loads its archives as they are on the disc, so the first level of a texture tells which one it is. That way
 * they can be written out as PNG, or drawn from a pack (docs/architecture/texture-packs.md). */

#include <stddef.h>
#include <stdint.h>

#include <SDL3/SDL_atomic.h>
#include <SDL3/SDL_gpu.h>

#include "textures.h"

enum { TEXTURE_UNKNOWN = -1, TEXTURE_ASK_AGAIN = -2 };

/* The packs are folders in "Texture packs" in the user folder. The disc is only read once a pack is chosen or
 * the textures are written out. */
void texture_packs_start(SDL_GPUDevice *device, const char *game_folder, const char *user_folder);
/* 0 draws no pack, TEXTURE_PACKS_ALL all of them with the first picture of a name, and a
 * folder's texture_pack_key() that one. Another choice reads the files again. */
enum { TEXTURE_PACKS_ALL = 1 };
int texture_pack_key(const char *folder);
void texture_packs_set(int pack, int write_out);

/* The number of a texture by its first level as it is in memory, TEXTURE_UNKNOWN for one that is not on the disc,
 * or TEXTURE_ASK_AGAIN while nobody wants to know or the disc is still being read. */
int texture_find(const Texture *texture, const void *first_level, size_t bytes);
/* What a pack has in its place, NULL for the game's own picture. */
SDL_GPUTexture *texture_pack_picture(int number);
/* Writes the game's picture out once, when that is switched on. */
void texture_write_out(int number, const Texture *texture, const uint8_t *data, const uint32_t *palette);

void texture_packs_next_frame(void);

/* Writes every texture of the disc where texture_write_out() puts them; files that are there stay. `done` of `total`
 * for another thread, both may be NULL. Returns the number written, -1 without a readable disc. */
int texture_packs_write_all(const char *game_folder, const char *user_folder, SDL_AtomicInt *done,
                            SDL_AtomicInt *total);

#endif
