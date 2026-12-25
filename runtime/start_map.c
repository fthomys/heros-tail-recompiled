#include "start_map.h"

#include <stdio.h>
#include <stdlib.h>

#include "recomp_types.h"

enum { MAP_HASH = 0xDC };

void start_map_choose(const MapList *list)
{
    const char *wanted = getenv("HT_START_MAP");
    if (!wanted)
        return;
    uint32_t hash = (uint32_t)strtoul(wanted, NULL, 0);
    uint32_t count = MEM32(list->count);
    for (uint32_t i = 0; i < count; i++) {
        uint32_t found = MEM32(MEM32(list->maps + 4 * i) + MAP_HASH);
        if (found == hash) {
            fprintf(stderr, "[MAP] a new game begins on 0x%08X, number %u of %u\n", hash, i, count);
            MEM32(list->start) = i;
            return;
        }
    }
    fprintf(stderr, "[MAP] the game has no map 0x%08X. It has", hash);
    for (uint32_t i = 0; i < count; i++)
        fprintf(stderr, " 0x%08X", MEM32(MEM32(list->maps + 4 * i) + MAP_HASH));
    fprintf(stderr, "\n");
}
