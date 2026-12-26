/* The two discs differ in a few objects of some levels, and in how fine the explored part of one map is. Everything
 * behind such a place lies elsewhere in a saved game (docs/game-notes/saved-games.md#objects). */

#include "save_convert.h"

#include <stdlib.h>
#include <string.h>

#include "disc.h"
#include "save_layout.h"

enum {
    MARKS = 0x10, MARK = 0x14, MARK_SIZE = 32, MARKS_MOST = 256,
    BITS = 0x21A0, BITS_SIZE = 0x4000, BITS_USED = BITS + BITS_SIZE,
    RECORDS = 0x6428, RECORD_SIZE = 100, RECORDS_MOST = 200, RECORD_FIRST = 0x5C, RECORD_BITS = 0x60, NO_BITS = 0x7FFFFFFF,
    HASHES = 0x01000000,    /* numbers from here on are no objects */
    PLACES_ON_MAP = 80,     /* bits between the explored maps and the levels */
    USA = 0, EUROPE = 1
};

/* The explored part of the one map that differs: its first bit, and the squares, which are 20 and 16 wide and begin at
 * -900 and -940. */
enum { GRID = 4134 };
static const struct { int columns, rows, square, left, all; } grids[] = {
    [USA] = { 26, 18, 20, -900, 12020 }, [EUROPE] = { 34, 22, 16, -940, 12300 }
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

static bool bit(const uint8_t *bits, uint32_t at)
{
    return at < 8 * BITS_SIZE && bits[at / 8] >> at % 8 & 1;
}

static void copy_bits(uint8_t *to, uint32_t to_at, const uint8_t *from, uint32_t at, uint32_t count)
{
    for (uint32_t i = 0; i < count && to_at + i < 8 * BITS_SIZE; i++)
        if (bit(from, at + i))
            to[(to_at + i) / 8] |= (uint8_t)(1 << (to_at + i) % 8);
}

uint32_t save_maps_of(const char *disc)
{
    for (int i = 0; i < DISCS; i++)
        if (!strcmp(discs[i]->name, disc))
            return discs[i]->save_maps;
    return 0;
}

/* The row of layout_levels for a map whose objects take this many bits, -1 when both discs have the same. Without a
 * number the first one counts. */
static int level_of(int map, int side, uint32_t bits)
{
    for (int i = 0; i < (int)(sizeof layout_levels / sizeof *layout_levels); i++)
        if (layout_levels[i].map == map && (bits == NO_BITS || layout_levels[i].bits[side] == (int)bits))
            return i;
    return -1;
}

static void convert_grid(uint8_t *to, const uint8_t *from, int side, int other)
{
    const int columns = grids[other].columns, rows = grids[other].rows;

    for (int y = 0; y < rows; y++)
        for (int x = 0; x < columns; x++) {
            const int middle_x = grids[other].left + x * grids[other].square + grids[other].square / 2;
            const int middle_y = y * grids[other].square + grids[other].square / 2;
            const int old_x = (middle_x - grids[side].left) / grids[side].square, old_y = middle_y / grids[side].square;

            if (middle_x >= grids[side].left && old_x < grids[side].columns && old_y < grids[side].rows)
                copy_bits(to, (uint32_t)(GRID + y * columns + x), from,
                          (uint32_t)(GRID + old_y * grids[side].columns + old_x), 1);
        }
}

/* The bits of one level. Returns how many they are on the other disc. */
static uint32_t convert_level(uint8_t *to, uint32_t to_at, const uint8_t *from, uint32_t at, uint32_t count, int level,
                              int side, int other)
{
    uint32_t done = 0, made = 0;

    for (int i = 0; level >= 0 && i < layout_levels[level].count; i++) {
        const int row = layout_levels[level].first + i;
        const uint32_t same = (uint32_t)layout_changes[row].disc[side].bit - done;

        copy_bits(to, to_at + made, from, at + done, same);
        made += same;
        for (int k = 0; k < layout_changes[row].disc[other].bits; k++)
            if (layout_changes[row].disc[other].fresh >> k & 1)
                to[(to_at + made + (uint32_t)k) / 8] |= (uint8_t)(1 << (to_at + made + (uint32_t)k) % 8);
        made += (uint32_t)layout_changes[row].disc[other].bits;
        done += same + (uint32_t)layout_changes[row].disc[side].bits;
    }
    copy_bits(to, to_at + made, from, at + done, count - done);
    return made + count - done;
}

/* The number of an object on the other disc, -1 when it is not there. */
static int object_there(int level, int object, int side, int other)
{
    int moved = 0;

    for (int i = 0; level >= 0 && i < layout_levels[level].count; i++) {
        const int row = layout_levels[level].first + i, first = layout_changes[row].disc[side].object;

        if (object < first)
            break;
        if (object < first + layout_changes[row].disc[side].objects)
            return -1;
        moved += layout_changes[row].disc[other].objects - layout_changes[row].disc[side].objects;
    }
    return object + moved;
}

static bool convert(uint8_t *state, const uint8_t *old, int side, int other)
{
    const uint8_t *from = old + BITS;
    uint8_t *to = state + BITS;
    const uint32_t used = word(old + BITS_USED), marks = word(old + MARKS);
    uint32_t at = (uint32_t)grids[side].all + PLACES_ON_MAP, to_at = (uint32_t)grids[other].all + PLACES_ON_MAP;
    const uint32_t behind = GRID + (uint32_t)(grids[side].columns * grids[side].rows);
    const uint32_t behind_there = GRID + (uint32_t)(grids[other].columns * grids[other].rows);
    uint32_t kept = 0;

    if (marks > MARKS_MOST || used < at || used >= 8 * BITS_SIZE)
        return false;
    memset(to, 0, BITS_SIZE);
    copy_bits(to, 0, from, 0, GRID);
    convert_grid(to, from, side, other);
    copy_bits(to, behind_there, from, behind, at - behind);

    /* A level gets its bits at the first visit, so they follow one another in that order and without gaps. */
    while (at < used) {
        int map = 0;
        uint8_t *record;
        uint32_t count, made;

        while (map < RECORDS_MOST && (word(old + RECORDS + map * RECORD_SIZE + RECORD_FIRST) != at
                                      || !word(old + RECORDS + map * RECORD_SIZE + RECORD_BITS)))
            map++;
        if (map == RECORDS_MOST)
            return false;
        record = state + RECORDS + map * RECORD_SIZE;
        count = word(record + RECORD_BITS);
        if (count > used - at || (level_of(map, side, NO_BITS) >= 0 && level_of(map, side, count) < 0))
            return false;
        made = convert_level(to, to_at, from, at, count, level_of(map, side, count), side, other);
        put_word(record + RECORD_FIRST, to_at);
        put_word(record + RECORD_BITS, made);
        at += count;
        to_at += made;
    }
    /* Levels without any bits have a place among the others all the same. Where the figure starts is a hash, or an object
     * of the level by its number. */
    for (int map = 0; map < RECORDS_MOST; map++) {
        const uint8_t *before = old + RECORDS + map * RECORD_SIZE;
        const uint32_t bits = word(before + RECORD_FIRST) == NO_BITS ? NO_BITS : word(before + RECORD_BITS);

        if (word(before) < HASHES) {
            const int object = object_there(level_of(map, side, bits), (int)word(before), side, other);

            put_word(state + RECORDS + map * RECORD_SIZE, object < 0 ? 0xFFFFFFFF : (uint32_t)object);
        }

        if (word(before + RECORD_FIRST) != NO_BITS && !word(before + RECORD_BITS))
            put_word(state + RECORDS + map * RECORD_SIZE + RECORD_FIRST, (uint32_t)grids[other].all + PLACES_ON_MAP);
    }
    put_word(state + BITS_USED, to_at);

    memset(state + MARK, 0, MARKS_MOST * MARK_SIZE);
    for (uint32_t i = 0; i < marks; i++) {
        const uint8_t *mark = old + MARK + i * MARK_SIZE;
        const int map = (int)(word(mark) & 0xFFFF);
        const uint32_t bits = map < RECORDS_MOST ? word(old + RECORDS + map * RECORD_SIZE + RECORD_BITS) : NO_BITS;
        const int level = level_of(map, side, bits == 0xFFFFFFFF ? NO_BITS : bits);
        const int object = object_there(level, (int)(word(mark) >> 16), side, other);

        if (object < 0)
            continue;
        memcpy(state + MARK + kept * MARK_SIZE, mark, MARK_SIZE);
        put_word(state + MARK + kept++ * MARK_SIZE, (uint32_t)object << 16 | (uint32_t)map);
    }
    put_word(state + MARKS, kept);
    return true;
}

bool save_convert(uint8_t state[SAVE_STATE], const char *disc)
{
    const uint32_t maps = word(state), wanted = save_maps_of(disc);
    const int side = maps == save_maps_of("europe") ? EUROPE : USA;
    uint8_t *old;
    bool done;

    if (maps == wanted)
        return true;
    if (maps != save_maps_of("europe") && maps != save_maps_of("usa"))
        return false;
    old = malloc(SAVE_STATE);
    if (!old)
        return false;
    memcpy(old, state, SAVE_STATE);
    done = convert(state, old, side, 1 - side);
    if (done)
        put_word(state, wanted);
    else
        memcpy(state, old, SAVE_STATE);
    free(old);
    return done;
}

void save_empty(uint8_t state[SAVE_STATE], const char *disc)
{
    static const struct { int at; uint32_t value; } values[] = {
        { 0x4, 1 }, { SAVE_MAP, 22 }, { 0x2028, 1 }, { 0x202C, 0xA0 }, { 0x2038, 0x30100 }, { 0x203C, 0x320A00 },
        { 0x2040, 0x140400 }, { 0x2044, 0x641400 }, { 0x2048, 0xA0200 }, { 0x204C, 0x140000 }, { 0x206C, 0x45E10000 },
        { 0x2140, 1 }, { 0x219C, 1 }, { BITS_USED + 4, 0xFFFFFFFF }
    };
    /* What there is to collect in a level, by its map. */
    static const uint8_t items[][4] = {
        { 20, 4, 9, 6 }, { 21, 3, 10, 8 }, { 22, 3, 6, 6 }, { 27, 4, 9, 7 }, { 30, 3, 8, 7 }, { 32, 3, 8, 6 }, { 34, 5, 9, 7 },
        { 35, 5, 8, 7 }, { 36, 0, 8, 6 }, { 38, 2, 6, 5 }, { 40, 3, 5, 3 }, { 41, 1, 2, 2 }, { 45, 3, 6, 5 }, { 46, 1, 6, 5 }
    };
    const int side = save_maps_of(disc) == save_maps_of("europe") ? EUROPE : USA;

    memset(state, 0, SAVE_STATE);
    put_word(state, save_maps_of(disc));
    for (size_t i = 0; i < sizeof values / sizeof *values; i++)
        put_word(state + values[i].at, values[i].value);
    put_word(state + BITS_USED, (uint32_t)grids[side].all + PLACES_ON_MAP);
    for (int map = 0; map < RECORDS_MOST; map++) {
        uint8_t *record = state + RECORDS + map * RECORD_SIZE;

        put_word(record, 0xFFFFFFFF);
        for (int i = 2; i < 12; i++)
            put_word(record + 4 * i, 0xFFFFFFFF);
        put_word(record + RECORD_FIRST, NO_BITS);
        put_word(record + RECORD_BITS, 0xFFFFFFFF);
    }
    for (size_t i = 0; i < sizeof items / sizeof *items; i++)
        for (int k = 0; k < 3; k++)
            put_word(state + RECORDS + items[i][0] * RECORD_SIZE + 8 + 4 * k, items[i][1 + k]);
}
