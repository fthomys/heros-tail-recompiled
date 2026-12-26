#ifndef HEROS_TAIL_SAVE_IMPORT_H
#define HEROS_TAIL_SAVE_IMPORT_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "save_convert.h"

/* A game out of a file of an Xbox or of a PlayStation 2, for one of the discs. `common` is what the file has for all of
 * its places, in the form of the Xbox (docs/architecture/saved-games.md). */
enum { SAVE_COMMON = 0xE8 };
typedef struct {
    uint8_t state[SAVE_STATE], common[SAVE_COMMON];
} ImportedGame;

/* Goes by the content. `place` is 0 to 2; false where there is no game, or none we can read. */
bool save_import(const uint8_t *data, size_t size, int place, ImportedGame *game);

#endif
