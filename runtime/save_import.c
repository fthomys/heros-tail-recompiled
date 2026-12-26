/* docs/game-notes/saved-games.md has both formats. */

#include "save_import.h"

#include <stdio.h>
#include <string.h>

#include "save_card.h"
#include "save_layout.h"

enum {
    PLACES = 3, PLACE_COUNT = 0x40, STATE_LENGTH = 0x50, COMMON = 0x54, USED = 0x4,
    XBOX_FIRST = 0x13C, XBOX_PLACE = 0xB250, XBOX_STATE = 0x8,
    PS2_FIRST = 0x140, PS2_PLACE = 0xB280, PS2_STATE = 0x10, PS2_LENGTH = 0xB270, PS2_FILE = PS2_FIRST + PLACES * PS2_PLACE,
    PS2_END = 4,
    PS2_MAPS = 0x41B44FCE, OPTIONS = 0x118,

    MARKS = 0x10, MARK = 0x14, MARK_SIZE = 32, MARKS_MOST = 256, WHEN = 0x2014,
    FIGURES = 0x2028, FIGURES_MAP = 0x20B0, FIGURES_LAST = 0x2140, MISSIONS = 0x2144, BITS = 0x21A0, BITS_END = 0x61A8,
    RECORDS = 0x6428, RECORD_SIZE = 100, RECORDS_MOST = 200, RECORD_FIRST = 0x5C, RECORD_BITS = 0x60, NO_BITS = 0x7FFFFFFF,
    /* How much farther behind these are on the PlayStation 2 */
    FIGURES_LATER = 0x8, LAST_LATER = 0x10, REST_LATER = 0x1C
};

/* The PlayStation 2 counts its maps in another order. These were recognised by what there is to collect in them, by their
 * bits and by the places of their marks; others can only be told by their bits. */
static const uint8_t known_maps[][2] = {
    { 17, 32 }, { 18, 30 }, { 19, 31 }, { 20, 20 }, { 21, 21 }, { 22, 22 }, { 23, 23 }, { 24, 24 }, { 28, 38 }, { 29, 34 },
    { 30, 25 }, { 31, 35 }, { 33, 36 }, { 38, 40 }, { 42, 41 }, { 43, 27 }, { 44, 28 }, { 45, 29 }, { 58, 45 }, { 59, 46 },
    { 62, 33 }
};

static uint32_t word(const uint8_t *at)
{
    return (uint32_t)at[0] | (uint32_t)at[1] << 8 | (uint32_t)at[2] << 16 | (uint32_t)at[3] << 24;
}

static void put_word(uint8_t *at, uint32_t value)
{
    for (int i = 0; i < 4; i++)
        at[i] = (uint8_t)(value >> 8 * i);
}

static bool takes(int map, uint32_t bits)
{
    for (size_t i = 0; i < sizeof layout_sizes / sizeof *layout_sizes; i++)
        if (layout_sizes[i].map == map && (uint32_t)layout_sizes[i].bits == bits)
            return true;
    return false;
}

/* The map of the Xbox, -1 when it cannot be told. */
static int map_of(uint32_t map, uint32_t bits)
{
    int found = -1;

    for (size_t i = 0; i < sizeof known_maps / sizeof *known_maps; i++)
        if (known_maps[i][0] == map)
            return bits == NO_BITS || takes(known_maps[i][1], bits) ? known_maps[i][1] : -1;
    if (!bits || bits == NO_BITS)
        return -1;
    for (int there = 0; there < RECORDS_MOST; there++) {
        bool taken = !takes(there, bits);

        for (size_t i = 0; !taken && i < sizeof known_maps / sizeof *known_maps; i++)
            taken = known_maps[i][1] == there;
        if (taken)
            continue;
        if (found >= 0)
            return -1;
        found = there;
    }
    return found;
}

/* Into the form of the European disc, which has the same objects in its levels. */
static bool from_playstation(const uint8_t *old, uint8_t *state)
{
    int maps[RECORDS_MOST];
    const uint32_t marks = word(old + MARKS);
    uint32_t kept = 0;

    if (word(old) != PS2_MAPS || marks > MARKS_MOST)
        return false;
    save_empty(state, "europe");
    for (int i = 0; i < RECORDS_MOST; i++) {
        const uint8_t *record = old + RECORDS + REST_LATER + i * RECORD_SIZE;
        const uint32_t bits = word(record + RECORD_FIRST) == NO_BITS ? NO_BITS : word(record + RECORD_BITS);

        maps[i] = map_of((uint32_t)i, bits);
        if (bits == NO_BITS)
            continue;
        if (maps[i] < 0 && bits) {
            fprintf(stderr, "[SAVES] map %d of the PlayStation 2 with %u bits is not known\n", i, bits);
            return false;
        }
        if (maps[i] >= 0)
            memcpy(state + RECORDS + maps[i] * RECORD_SIZE, record, RECORD_SIZE);
    }
    for (uint32_t i = 0; i < marks; i++) {
        const uint8_t *mark = old + MARK + i * MARK_SIZE;
        const uint32_t map = word(mark) & 0xFFFF;

        if (map >= RECORDS_MOST || maps[map] < 0)
            continue;
        memcpy(state + MARK + kept * MARK_SIZE, mark, MARK_SIZE);
        put_word(state + MARK + kept++ * MARK_SIZE, (word(mark) & 0xFFFF0000) | (uint32_t)maps[map]);
    }
    put_word(state + MARKS, kept);
    memcpy(state + WHEN, old + WHEN, FIGURES - WHEN);
    memcpy(state + FIGURES, old + FIGURES + FIGURES_LATER, FIGURES_LAST - FIGURES);
    memcpy(state + FIGURES_LAST, old + FIGURES_LAST + LAST_LATER, 4);
    memcpy(state + MISSIONS, old + MISSIONS + REST_LATER, BITS_END - MISSIONS);
    if (word(old + SAVE_MAP) >= RECORDS_MOST || maps[word(old + SAVE_MAP)] < 0) {
        fprintf(stderr, "[SAVES] this game goes on on map %u of the PlayStation 2, which is not known\n", word(old + SAVE_MAP));
        return false;
    }
    put_word(state + SAVE_MAP, (uint32_t)maps[word(old + SAVE_MAP)]);
    if (word(state + FIGURES_MAP) < RECORDS_MOST && maps[word(state + FIGURES_MAP)] >= 0)
        put_word(state + FIGURES_MAP, (uint32_t)maps[word(state + FIGURES_MAP)]);
    return true;
}

static bool is_playstation(const uint8_t *file)
{
    return word(file + PLACE_COUNT) == PLACES && word(file + STATE_LENGTH) == PS2_LENGTH && word(file + COMMON) == 0x010000D3;
}

/* A folder copied from a memory card (.psu) has the file somewhere inside, in one piece. */
static const uint8_t *find_playstation(const uint8_t *data, size_t size)
{
    enum { STEP = 0x200 };

    for (size_t at = 0; at + PS2_FILE <= size; at += STEP)
        if (is_playstation(data + at))
            return data + at;
    return NULL;
}

static bool import_playstation(const uint8_t *file, int place, ImportedGame *game)
{
    const uint8_t *from = file + PS2_FIRST + place * PS2_PLACE;

    if (!from[USED])
        return false;
    /* The minigames are the same there. The options are not, and become those of a new start. */
    memset(game->common, 0, SAVE_COMMON);
    memcpy(game->common, file + COMMON, OPTIONS - COMMON);
    put_word(game->common + OPTIONS - COMMON + 0x04, 0x42B40000);
    put_word(game->common + OPTIONS - COMMON + 0x08, 0x32);
    put_word(game->common + OPTIONS - COMMON + 0x20, 1);
    return from_playstation(from + PS2_STATE, game->state);
}

typedef struct { int place; ImportedGame *game; } Wanted;

static bool take_from_card(const uint8_t *file, void *user)
{
    const Wanted *wanted = user;

    return is_playstation(file) && import_playstation(file, wanted->place, wanted->game);
}

bool save_import(const uint8_t *data, size_t size, int place, ImportedGame *game)
{
    const uint8_t *file, *from;

    if (size >= XBOX_FIRST + PLACES * XBOX_PLACE && word(data + PLACE_COUNT) == PLACES
        && word(data + STATE_LENGTH) == SAVE_STATE) {
        from = data + XBOX_FIRST + place * XBOX_PLACE;
        if (!from[USED])
            return false;
        memcpy(game->common, data + COMMON, SAVE_COMMON);
        memcpy(game->state, from + XBOX_STATE, SAVE_STATE);
        return word(game->state) == save_maps_of("europe") || word(game->state) == save_maps_of("usa");
    }
    if (save_card_is(data, size))
        return save_card_find(data, size, PS2_FILE + PS2_END, take_from_card, &(Wanted){ place, game });
    file = find_playstation(data, size);
    return file && import_playstation(file, place, game);
}
