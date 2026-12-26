#include "saves.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <SDL3/SDL.h>
#include <xbox/xboxrecomp.h>

#include "disc.h"
#include "engine.h"
#include "recomp_types.h"
#include "save_convert.h"
#include "save_import.h"

/* docs/game-notes/saved-games.md */
#define CONSOLE_FOLDER "UDATA/56550034/4D5C8B0D6357"
enum {
    PLACES = SAVE_PLACES,
    BUILT_TIME = 0x00, BUILT_DAY = 0x20, BUILT_LENGTH = 32, PLACE_COUNT = 0x40, NUMBERS = 0x44, STATE_LENGTH = 0x50,
    COMMON = 0x54, FIRST_PLACE = 0x13C, PLACE = 0xB250, USED = 0x4, STATE = 0x8,
    SIGNED = 0x21A00, SIGNATURE = 20, GAME_FILE = 0x21C00
};

/* Ours, docs/architecture/saved-games.md */
enum {
    HEADER = 0x180, OF_HEADER = 0x08, OF_STATE = 0x0C, OF_CHECK = 0x10, OF_MAP = 0x14, OF_TIME = 0x18, OF_TITLE = 0x20,
    TITLE = SAVE_TITLE, OF_COMMON = 0x80, COMMON_LENGTH = SAVE_COMMON, BACKUPS_KEPT = 100, LOOK_EVERY = 15,
    /* A memory card of 64 MB with its checks. */
    IMPORT_MOST = 70 << 20
};
static const char MAGIC[8] = "HTSAVE01";

typedef struct {
    bool used;
    uint8_t state[SAVE_STATE];
    uint8_t common[COMMON_LENGTH];
    SDL_Time saved;
} Place;

static char folder[1100], backups[1120], imports[1120], console_file[1300];
/* What the game's file holds as far as we know, for this disc, and whether a file of ours has it. */
static Place known[PLACES];
static bool stored[PLACES];
static SDL_Time known_time;

static uint32_t word(const uint8_t *at)
{
    return (uint32_t)at[0] | (uint32_t)at[1] << 8 | (uint32_t)at[2] << 16 | (uint32_t)at[3] << 24;
}

static void put_word(uint8_t *at, uint32_t value)
{
    for (int i = 0; i < 4; i++)
        at[i] = (uint8_t)(value >> 8 * i);
}

static void sign(const uint8_t *data, uint8_t signature[SIGNATURE])
{
    /* Our kernel gives the game a key of zeros. */
    static const UCHAR key[16];

    xbox_XcHMAC(key, sizeof key, (PUCHAR)data, SIGNED, NULL, 0, signature);
}

static bool write_file(const char *path, const void *const *parts, const size_t *sizes, int count)
{
    SDL_IOStream *file = SDL_IOFromFile(path, "wb");
    bool done = file != NULL;

    for (int i = 0; done && i < count; i++)
        done = SDL_WriteIO(file, parts[i], sizes[i]) == sizes[i];
    done = done && SDL_FlushIO(file);
    if (file && !SDL_CloseIO(file))
        done = false;
    if (!done)
        fprintf(stderr, "[SAVES] cannot write %s: %s\n", path, SDL_GetError());
    return done;
}

/* The three places of a file of the game, in the form of the disc it is of. */
static bool read_game_file(const char *path, Place places[PLACES], uint8_t *whole)
{
    SDL_PathInfo info;
    size_t size = 0;
    uint8_t signature[SIGNATURE], *data = SDL_GetPathInfo(path, &info) ? SDL_LoadFile(path, &size) : NULL;
    bool good = data && size == GAME_FILE && word(data + PLACE_COUNT) == PLACES && word(data + STATE_LENGTH) == SAVE_STATE;

    if (good) {
        sign(data, signature);
        good = !memcmp(signature, data + SIGNED, SIGNATURE);
    }
    for (int i = 0; good && i < PLACES; i++) {
        const uint8_t *place = data + FIRST_PLACE + i * PLACE;

        places[i].used = place[USED] != 0;
        places[i].saved = info.modify_time;
        memcpy(places[i].state, place + STATE, SAVE_STATE);
        memcpy(places[i].common, data + COMMON, COMMON_LENGTH);
    }
    if (good && whole)
        memcpy(whole, data, GAME_FILE);
    SDL_free(data);
    return good;
}

/* `title` may be NULL. */
static bool read_own(const char *path, Place *place, char *title)
{
    size_t size = 0;
    uint8_t *data = SDL_LoadFile(path, &size);
    const bool good = data && size >= HEADER + SAVE_STATE && !memcmp(data, MAGIC, sizeof MAGIC)
                      && word(data + OF_HEADER) == HEADER && word(data + OF_STATE) == SAVE_STATE
                      && word(data + OF_CHECK) == SDL_crc32(0, data + OF_MAP, HEADER - OF_MAP + SAVE_STATE);

    if (good) {
        place->used = true;
        place->saved = (SDL_Time)(word(data + OF_TIME) | (Uint64)word(data + OF_TIME + 4) << 32);
        memcpy(place->common, data + OF_COMMON, COMMON_LENGTH);
        memcpy(place->state, data + HEADER, SAVE_STATE);
        if (title)
            SDL_strlcpy(title, (const char *)data + OF_TITLE, TITLE);
    } else {
        fprintf(stderr, "[SAVES] %s is no saved game, or damaged\n", path);
    }
    SDL_free(data);
    return good;
}

static bool belongs_to(const char *name, int number)
{
    return name[0] == '1' + number && !strncmp(name + 1, " - ", 3);
}

static char **list_files(const char *where, int *count)
{
    *count = 0;
    return SDL_GlobDirectory(where, "*.sav", SDL_GLOB_CASEINSENSITIVE, count);
}

/* The newest of a place's files, as a player may have put another one beside it. `title` and `file` may be NULL. */
static bool read_place(int number, Place *place, char *title, char *file)
{
    static Place one;
    char path[1400], called[TITLE];
    int count;
    char **names = list_files(folder, &count);
    bool found = false;

    for (int i = 0; names && i < count; i++) {
        SDL_snprintf(path, sizeof path, "%s/%s", folder, names[i]);
        if (!belongs_to(names[i], number) || !read_own(path, &one, called) || (found && one.saved <= place->saved))
            continue;
        *place = one;
        found = true;
        if (title)
            SDL_strlcpy(title, called, TITLE);
        if (file)
            SDL_strlcpy(file, names[i], SAVE_NAME);
    }
    SDL_free(names);
    return found;
}

static bool write_own(const char *path, const Place *place, const char *title)
{
    uint8_t header[HEADER] = { 0 };

    memcpy(header, MAGIC, sizeof MAGIC);
    put_word(header + OF_HEADER, HEADER);
    put_word(header + OF_STATE, SAVE_STATE);
    put_word(header + OF_MAP, word(place->state + SAVE_MAP));
    put_word(header + OF_TIME, (uint32_t)place->saved);
    put_word(header + OF_TIME + 4, (uint32_t)((Uint64)place->saved >> 32));
    SDL_utf8strlcpy((char *)header + OF_TITLE, title, TITLE);
    memcpy(header + OF_COMMON, place->common, COMMON_LENGTH);
    put_word(header + OF_CHECK, SDL_crc32(SDL_crc32(0, header + OF_MAP, HEADER - OF_MAP), place->state, SAVE_STATE));
    return write_file(path, (const void *const[]){ header, place->state }, (const size_t[]){ HEADER, SAVE_STATE }, 2);
}

static int seconds_played(const Place *place)
{
    const uint32_t seconds = word(place->state + SAVE_PLAYED);
    float played;

    memcpy(&played, &seconds, sizeof played);
    return played >= 0 && played < 1e8f ? (int)played : 0;
}

static void name_file(int number, const Place *place, const char *title, char *name, size_t size)
{
    char level[TITLE + 4] = "";
    SDL_DateTime at = { 0 };
    const int played = seconds_played(place);

    if (*title)
        SDL_snprintf(level, sizeof level, "%s - ", title);
    for (char *c = level; *c; c++)
        if ((unsigned char)*c < ' ' || strchr("/\\:*?\"<>|", *c))
            *c = '-';
    SDL_TimeToDateTime(place->saved, &at, true);
    SDL_snprintf(name, size, "%d - %s%dh%02d - %04d-%02d-%02d.sav", number + 1, level, played / 3600, played / 60 % 60,
                 at.year, at.month, at.day);
}

static int SDLCALL by_name(const void *a, const void *b)
{
    return strcmp(*(char *const *)a, *(char *const *)b);
}

/* Their names begin with the time. */
static void drop_old_backups(void)
{
    char path[1400];
    int count;
    char **names = list_files(backups, &count);

    if (names)
        SDL_qsort(names, (size_t)count, sizeof *names, by_name);
    for (int i = 0; names && i < count - BACKUPS_KEPT; i++) {
        SDL_snprintf(path, sizeof path, "%s/%s", backups, names[i]);
        SDL_RemovePath(path);
    }
    SDL_free(names);
}

static bool back_up(const char *name)
{
    char from[1400], to[1500];
    SDL_DateTime at = { 0 };
    SDL_Time now = 0;

    SDL_GetCurrentTime(&now);
    SDL_TimeToDateTime(now, &at, true);
    SDL_snprintf(from, sizeof from, "%s/%s", folder, name);
    SDL_snprintf(to, sizeof to, "%s/%04d-%02d-%02d %02d-%02d-%02d.%03d, %s", backups, at.year, at.month, at.day, at.hour,
                 at.minute, at.second, at.nanosecond / 1000000, name);
    if (SDL_CreateDirectory(backups) && SDL_CopyFile(from, to))
        return true;
    fprintf(stderr, "[SAVES] cannot back up %s: %s\n", from, SDL_GetError());
    return false;
}

/* The new file is complete before the old one goes. */
static bool store(int number, const Place *place, const char *title)
{
    char draft[1200], name[256], path[1400];
    int count;
    char **names;
    bool done = true;

    name_file(number, place, title, name, sizeof name);
    SDL_snprintf(draft, sizeof draft, "%s/new.tmp", folder);
    SDL_snprintf(path, sizeof path, "%s/%s", folder, name);
    if (!SDL_CreateDirectory(folder) || !write_own(draft, place, title))
        return false;
    names = list_files(folder, &count);
    for (int i = 0; done && names && i < count; i++)
        if (belongs_to(names[i], number))
            done = back_up(names[i]);
    done = done && SDL_RenamePath(draft, path);
    for (int i = 0; done && names && i < count; i++)
        if (belongs_to(names[i], number) && strcmp(names[i], name)) {
            SDL_snprintf(path, sizeof path, "%s/%s", folder, names[i]);
            SDL_RemovePath(path);
        }
    SDL_free(names);
    if (!done)
        SDL_RemovePath(draft);
    drop_old_backups();
    if (done)
        fprintf(stderr, "[SAVES] %s\n", name);
    return done;
}

/* A build of 2026-12-26 put the games of the other disc aside. They take the places that are free. */
static void take_what_was_put_aside(const char *console)
{
    static Place other[PLACES];
    char path[1300];

    for (int d = 0; d < DISCS; d++) {
        SDL_snprintf(path, sizeof path, "%s/Saved Games of %s/Saved Games", console, discs[d]->name);
        if (!SDL_GetPathInfo(path, NULL) || !read_game_file(path, other, NULL))
            continue;
        for (int i = 0; i < PLACES; i++)
            for (int k = 0; other[i].used && k < PLACES; k++)
                if (!known[k].used) {
                    known[k] = other[i];
                    other[i].used = false;
                }
    }
}

/* Every game in the folder for them that was not taken over before goes into a free place. The files are only read. */
static void import_games(void)
{
    static ImportedGame game;
    char list[1200], path[1400], line[1500], check[16];
    int count = 0;
    char **names, *done;
    SDL_IOStream *notes;

    if (!SDL_CreateDirectory(imports))
        return;
    SDL_snprintf(list, sizeof list, "%s/Imported.txt", imports);
    done = SDL_LoadFile(list, NULL);
    names = SDL_GlobDirectory(imports, NULL, 0, &count);
    if (names)
        SDL_qsort(names, (size_t)count, sizeof *names, by_name);
    notes = names && count ? SDL_IOFromFile(list, "ab") : NULL;
    for (int i = 0; notes && i < count; i++) {
        SDL_PathInfo info;
        size_t size = 0;
        uint8_t *data;

        SDL_snprintf(path, sizeof path, "%s/%s", imports, names[i]);
        if (!SDL_GetPathInfo(path, &info) || info.type != SDL_PATHTYPE_FILE || info.size > IMPORT_MOST)
            continue;
        data = SDL_LoadFile(path, &size);
        for (int k = 0; data && k < PLACES; k++) {
            int place = 0;

            if (!save_import(data, size, k, &game))
                continue;
            SDL_snprintf(check, sizeof check, "%08X", (unsigned)SDL_crc32(0, game.state, SAVE_STATE));
            if (done && strstr(done, check))
                continue;
            while (place < PLACES && known[place].used)
                place++;
            if (place == PLACES) {
                fprintf(stderr, "[SAVES] no place is free for game %d of %s\n", k + 1, names[i]);
                continue;
            }
            known[place].used = true;
            known[place].saved = info.modify_time;
            memcpy(known[place].state, game.state, SAVE_STATE);
            memcpy(known[place].common, game.common, COMMON_LENGTH);
            stored[place] = false;
            SDL_snprintf(line, sizeof line, "%s  game %d of %s is in place %d\n", check, k + 1, names[i], place + 1);
            SDL_WriteIO(notes, line, strlen(line));
            fprintf(stderr, "[SAVES] imported %s", line);
        }
        SDL_free(data);
    }
    if (notes)
        SDL_CloseIO(notes);
    SDL_free(names);
    SDL_free(done);
}

static bool write_game_file(uint8_t *data)
{
    static const char name[] = "Name=Saved Games\r\n";
    uint8_t meta[2 + 2 * (sizeof name - 1)] = { 0xFF, 0xFE };
    char where[1300];

    put_word(data + PLACE_COUNT, PLACES);
    put_word(data + STATE_LENGTH, SAVE_STATE);
    memset(data + BUILT_TIME, 0x51, 2 * BUILT_LENGTH);
    SDL_strlcpy((char *)data + BUILT_TIME, disc->built_time, BUILT_LENGTH);
    SDL_strlcpy((char *)data + BUILT_DAY, disc->built_day, BUILT_LENGTH);
    for (int i = 0; i < PLACES; i++) {
        uint8_t *place = data + FIRST_PLACE + i * PLACE;
        const uint32_t number = known[i].used ? SDL_crc32(0, known[i].state, SAVE_STATE) >> 1 | 1 : 0;

        put_word(data + NUMBERS + 4 * i, number);
        memset(place, 0, STATE);
        put_word(place, number);
        place[USED] = known[i].used;
        if (known[i].used)
            memcpy(place + STATE, known[i].state, SAVE_STATE);
        else
            save_empty(place + STATE, disc->name);
    }
    sign(data, data + SIGNED);
    for (size_t i = 0; i < sizeof name - 1; i++)
        meta[2 + 2 * i] = (uint8_t)name[i];
    SDL_strlcpy(where, console_file, sizeof where);
    *strrchr(where, '/') = 0;
    if (!SDL_CreateDirectory(where))
        return false;
    SDL_strlcat(where, "/SaveMeta.xbx", sizeof where);
    return write_file(where, (const void *const[]){ meta }, (const size_t[]){ sizeof meta }, 1)
           && write_file(console_file, (const void *const[]){ data }, (const size_t[]){ GAME_FILE }, 1);
}

void saves_open(const char *user_dir)
{
    SDL_snprintf(folder, sizeof folder, "%s/Saved games", user_dir);
    SDL_snprintf(backups, sizeof backups, "%s/Backups", folder);
    SDL_snprintf(imports, sizeof imports, "%s/Import", folder);
}

void saves_to_console(const char *user_dir, const char *console)
{
    static uint8_t data[GAME_FILE];
    static Place there[PLACES];
    SDL_PathInfo info;
    bool have, ours, any = false, differs = false;
    int count;

    saves_open(user_dir);
    SDL_snprintf(console_file, sizeof console_file, "%s/" CONSOLE_FOLDER "/Saved Games", console);
    SDL_free(list_files(folder, &count));
    ours = count > 0;
    have = read_game_file(console_file, there, data);
    if (!have && SDL_GetPathInfo(console_file, &info)) {
        /* Not ours to judge: the game says what is wrong with it. */
        fprintf(stderr, "[SAVES] %s cannot be read and stays as it is\n", console_file);
        known_time = info.modify_time;
        return;
    }
    for (int i = 0; i < PLACES; i++)
        if (ours)
            stored[i] = read_place(i, &known[i], NULL, NULL);
        else if (have)
            known[i] = there[i];
    if (!ours)
        take_what_was_put_aside(console);
    import_games();
    for (int i = 0; i < PLACES; i++) {
        if (known[i].used && !save_convert(known[i].state, disc->name)) {
            fprintf(stderr, "[SAVES] place %d cannot be converted for this disc and is left out\n", i + 1);
            known[i].used = false;
        }
        any |= known[i].used;
        differs |= !have || known[i].used != there[i].used
                   || (known[i].used && memcmp(known[i].state, there[i].state, SAVE_STATE));
    }
    if (any && !have)
        for (int i = PLACES - 1; i >= 0; i--)
            if (known[i].used)
                memcpy(data + COMMON, known[i].common, COMMON_LENGTH);
    if (any && differs)
        write_game_file(data);
    if (SDL_GetPathInfo(console_file, &info))
        known_time = info.modify_time;
}

/* False while the game has not loaded its texts yet. */
static bool title_of(const SaveAddresses *game, const Place *place, char *title, size_t size)
{
    const uint32_t map = word(place->state + SAVE_MAP);
    uint32_t object, number, text;
    size_t at = 0;

    *title = 0;
    if (!game || map >= MEM32(game->map_count))
        return true;
    object = MEM32(game->maps + 4 * map);
    number = engine_call(game->map_title, object, 2, (const uint32_t[2]){ 0, 0 });
    if (number == 0xFFFFFFFF)
        return true;
    text = engine_call(game->text, game->texts, 3, (const uint32_t[3]){ number, 0, 0 });
    for (; text && MEM16(text) && at + 5 < size; text += 2) {
        char *end = SDL_UCS4ToUTF8(MEM16(text), title + at);
        at = (size_t)(end - title);
        title[at] = 0;
    }
    return text != 0;
}

void saves_from_console(const SaveAddresses *game)
{
    static Place now[PLACES];
    static int wait;
    static SDL_SpinLock busy;
    SDL_PathInfo info;
    char title[TITLE];

    if (!*console_file || (game && (wait-- > 0 || !MEM32(game->map_count))))
        return;
    wait = LOOK_EVERY;
    /* The end comes on the window's thread. */
    if (!SDL_TryLockSpinlock(&busy))
        return;
    /* A file the game is still writing has no right signature yet. */
    if (SDL_GetPathInfo(console_file, &info) && info.modify_time != known_time && read_game_file(console_file, now, NULL)) {
        known_time = info.modify_time;
        for (int i = 0; i < PLACES; i++) {
            if (!now[i].used || (known[i].used && !memcmp(now[i].state, known[i].state, SAVE_STATE)))
                continue;
            known[i] = now[i];
            stored[i] = false;
        }
    }
    for (int i = 0; i < PLACES; i++)
        if (known[i].used && !stored[i]) {
            if (title_of(game, &known[i], title, sizeof title) || !game)
                stored[i] = store(i, &known[i], title);
        }
    SDL_UnlockSpinlock(&busy);
}

const char *saves_folder(void)
{
    return folder;
}

static void describe(const Place *place, SavedGame *game)
{
    const uint8_t *begun = place->state + SAVE_STARTED;

    game->seconds = seconds_played(place);
    game->saved = place->saved;
    game->year = begun[0] | begun[1] << 8;
    game->month = begun[2];
    game->day = begun[3];
}

bool saves_look(int number, SavedGame *game)
{
    static Place place;

    SDL_zerop(game);
    if (!read_place(number, &place, game->title, game->file))
        return false;
    describe(&place, game);
    return true;
}

/* A backup's name is the time it was replaced and the name it had (back_up()). */
static bool replaced_at(const char *name, SDL_Time *when)
{
    SDL_DateTime at = { 0 };
    int thousandth;

    if (SDL_sscanf(name, "%4d-%2d-%2d %2d-%2d-%2d.%3d, ", &at.year, &at.month, &at.day, &at.hour, &at.minute, &at.second, &thousandth) != 7)
        return false;
    at.nanosecond = thousandth * 1000000;
    /* They are written in the time of the computer. */
    if (!SDL_DateTimeToTime(&at, when))
        return false;
    SDL_TimeToDateTime(*when, &at, true);
    *when -= SDL_SECONDS_TO_NS(at.utc_offset);
    return true;
}

int saves_backups(int number, SavedGame *games, int most)
{
    static Place place;
    char path[1500];
    int count, found = 0;
    char **names = list_files(backups, &count);

    if (names)
        SDL_qsort(names, (size_t)count, sizeof *names, by_name);
    for (int i = count - 1; names && i >= 0 && found < most; i--) {
        const char *before = strstr(names[i], ", ");
        SavedGame *game = &games[found];

        SDL_zerop(game);
        SDL_snprintf(path, sizeof path, "%s/%s", backups, names[i]);
        if (!before || !belongs_to(before + 2, number) || !replaced_at(names[i], &game->replaced) || !read_own(path, &place, game->title))
            continue;
        SDL_strlcpy(game->file, names[i], sizeof game->file);
        describe(&place, game);
        found++;
    }
    SDL_free(names);
    return found;
}

bool saves_restore(int number, const SavedGame *backup)
{
    static Place place;
    char path[1500], title[TITLE];

    SDL_snprintf(path, sizeof path, "%s/%s", backups, backup->file);
    return read_own(path, &place, title) && store(number, &place, title);
}

/* Game `number` of a file, 0 to 2. One of ours has only one. */
static bool read_any(const char *path, int number, Place *place, char *title)
{
    static ImportedGame game;
    SDL_PathInfo info;
    size_t size = 0;
    uint8_t *data;
    bool found;

    *title = 0;
    if (!SDL_GetPathInfo(path, &info) || info.type != SDL_PATHTYPE_FILE || info.size > IMPORT_MOST)
        return false;
    data = SDL_LoadFile(path, &size);
    if (data && size >= sizeof MAGIC && !memcmp(data, MAGIC, sizeof MAGIC)) {
        SDL_free(data);
        return !number && read_own(path, place, title);
    }
    found = data && save_import(data, size, number, &game);
    SDL_free(data);
    if (!found)
        return false;
    place->used = true;
    place->saved = info.modify_time;
    memcpy(place->state, game.state, SAVE_STATE);
    memcpy(place->common, game.common, COMMON_LENGTH);
    return true;
}

int saves_in_file(const char *path, SavedGame games[SAVE_PLACES], int numbers[SAVE_PLACES])
{
    static Place place;
    int found = 0;

    for (int i = 0; i < PLACES; i++) {
        SDL_zero(games[found]);
        if (!read_any(path, i, &place, games[found].title))
            continue;
        describe(&place, &games[found]);
        numbers[found++] = i;
    }
    return found;
}

bool saves_take(const char *path, int number, int into)
{
    static Place place;
    char title[TITLE];

    return read_any(path, number, &place, title) && store(into, &place, title);
}
