#ifndef HEROS_TAIL_START_MAP_H
#define HEROS_TAIL_START_MAP_H

#include <stdint.h>

/* Where the game keeps its maps; docs/game-notes/levels.md. */
typedef struct MapList {
    uint32_t maps, count, start;
} MapList;

/* HT_START_MAP=0x01000039 lets a new game begin on that map, 0x0100005B:0x0500000B on the one of several with
 * this second hash. Call it before the game lays out a new game. */
void start_map_choose(const MapList *list);

#endif
