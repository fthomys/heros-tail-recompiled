#ifndef HEROS_TAIL_SAVES_H
#define HEROS_TAIL_SAVES_H

#include <stdint.h>

/* A file for each of the game's three places, shared by both discs (docs/architecture/saved-games.md). The game still
 * reads and writes its own file on the console's hard disk. */

typedef struct SaveAddresses {
    uint32_t maps, map_count;           /* the list of maps */
    uint32_t map_title, text, texts;    /* the number of a map's title, and what finds a text */
} SaveAddresses;

/* Before the game starts: makes its file from ours, for the disc that is played. */
void saves_to_console(const char *user_dir, const char *console);
/* Once a frame on the game's thread, and at the end without addresses: takes over what the game wrote. */
void saves_from_console(const SaveAddresses *game);

#endif
