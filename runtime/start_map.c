#include "start_map.h"

#include <stdio.h>
#include <stdlib.h>

#include "recomp_types.h"

enum { MAP_HASH = 0xDC, SECOND_HASH = 0xE0 };

void start_map_choose(const MapList *list)
{
    const char *wanted = getenv("HT_START_MAP");
    if (!wanted)
        return;
    char *rest;
    uint32_t hash = (uint32_t)strtoul(wanted, &rest, 0);
    uint32_t second = *rest == ':' ? (uint32_t)strtoul(rest + 1, NULL, 0) : 0;
    uint32_t count = MEM32(list->count);
    for (uint32_t i = 0; i < count; i++) {
        uint32_t map = MEM32(list->maps + 4 * i);
        if (MEM32(map + MAP_HASH) == hash && (!second || MEM32(map + SECOND_HASH) == second)) {
            fprintf(stderr, "[MAP] a new game begins on 0x%08X, number %u of %u\n", hash, i, count);
            MEM32(list->start) = i;
            return;
        }
    }
    fprintf(stderr, "[MAP] the game has no map %s. It has\n", wanted);
    for (uint32_t i = 0; i < count; i++) {
        uint32_t map = MEM32(list->maps + 4 * i);
        fprintf(stderr, "[MAP] %2u 0x%08X, second hash 0x%08X, class 0x%08X\n", i, MEM32(map + MAP_HASH),
                MEM32(map + SECOND_HASH), MEM32(map));
    }
}

void start_map_print_kinds(const MapList *list)
{
    enum { KIND_SIZE = 0x28, KIND_BITS = 0x18 };

    if (!getenv("HT_OBJECT_KINDS"))
        return;
    for (uint32_t i = 0; i < MEM32(list->kind_count); i++) {
        const uint32_t kind = MEM32(list->kinds) + KIND_SIZE * i;
        fprintf(stderr, "[KIND] %08X %08X %u\n", MEM32(kind), MEM32(kind + 4), MEM32(kind + KIND_BITS));
    }
}
