#ifndef HEROS_TAIL_DISC_H
#define HEROS_TAIL_DISC_H

#include <stddef.h>

#include "game_library.h"

/* Runs at the start of a game function, or in its place. recomp arrange reads
 * these lines too: one hook a line, with all eight digits of the address. */
typedef struct DiscHook {
    uint32_t address;
    int replaces;
    GuestFunction function;
} DiscHook;
#define HOOK_ENTER(address, function) { address, 0, function }
#define HOOK_REPLACE(address, function) { address, 1, function }

/* What differs from disc to disc; each is in its manual_<version>.c. */
typedef struct Disc {
    /* The second hash is that of a copy somebody changed, empty where none is known. */
    const char *name, *title, *xbe_sha256, *also_sha256;
    int refresh;
    /* When the game was built, as it writes it into its file of saved games. */
    const char *built_day, *built_time;
    /* The checksum of its maps, by which the game knows its own saved games. */
    uint32_t save_maps;
    /* Rows of the console's language and the game's. 0 on a disc in English only. */
    uint32_t languages;
    const DiscHook *hooks;
    size_t hook_count;
} Disc;

extern const Disc disc_europe, disc_usa;
enum { DISCS = 2 };
extern const Disc *const discs[DISCS];

/* The one that is played. Set once, before the game starts. */
extern const Disc *disc;

/* The hash is that of xbe_known_hash(). */
const Disc *disc_by_sha256(const char *digest);

#endif
