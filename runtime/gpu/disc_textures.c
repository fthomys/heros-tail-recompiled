#include "disc_textures.h"

#include <stdio.h>
#include <string.h>

#include <SDL3/SDL_endian.h>
#include <SDL3/SDL_iostream.h>
#include <SDL3/SDL_stdinc.h>

#define BUILD_DATA "Spyro/Binary/_bin_xb/BuildData"

enum {
    NAME = 64,
    LISTS = 16,                 /* Filelist.000 and the ones after it */
    MOST_ARCHIVES = 4096, MOST_PICTURES = 4096,
    HEAD = 0xC8, PICTURE_ROW = 28, PICTURE_HEAD = 0x28,
    LARGEST = 2048,
    CFI_FIRST = 14, CFI_WORDS = 36, CFI_HASH = 24
};

typedef struct {
    char name[NAME];
    uint32_t hash, length, start, list;
} Archive;

static uint32_t read32(const uint8_t *at)
{
    uint32_t value;

    memcpy(&value, at, 4);
    return SDL_Swap32LE(value);
}

static uint32_t read16(const uint8_t *at)
{
    return at[0] | (uint32_t)at[1] << 8;
}

static void *load(const char *game_folder, const char *name, size_t *size)
{
    char path[1200];

    snprintf(path, sizeof path, "%s/" BUILD_DATA "/%s", game_folder, name);
    return SDL_LoadFile(path, size);
}

static int by_hash(const void *a, const void *b)
{
    const uint32_t left = ((const Archive *)a)->hash, right = ((const Archive *)b)->hash;

    return (left > right) - (left < right);
}

static int by_name(const void *a, const void *b)
{
    const int order = SDL_strcasecmp(((const Archive *)a)->name, ((const Archive *)b)->name);

    return order ? order : by_hash(a, b);
}

/* Filelist.bin: where each archive lies. */
static int read_places(const char *game_folder, Archive *archives)
{
    size_t size, at = 20;
    uint8_t *list = load(game_folder, "Filelist.bin", &size);
    int count = 0;

    if (!list)
        return 0;
    for (uint32_t left = size >= at ? read32(list + 8) : 0; left && count < MOST_ARCHIVES && at + 28 <= size; left--) {
        const uint32_t places = read32(list + at + 16);
        Archive *archive = &archives[count++];

        *archive = (Archive){ .length = read32(list + at), .hash = read32(list + at + 4),
                              .start = read32(list + at + 20), .list = read32(list + at + 24) };
        snprintf(archive->name, sizeof archive->name, "%08x", (unsigned)archive->hash);
        if (places > (size - at - 20) / 8)
            break;
        at += 20 + 8 * (size_t)places;
    }
    SDL_free(list);
    return count;
}

/* Filelist.cfi: what each was called when the game was made. */
static void read_names(const char *game_folder, Archive *archives, int count)
{
    size_t size, at = CFI_FIRST;
    uint8_t *list = load(game_folder, "Filelist.cfi", &size);

    if (!list)
        return;
    SDL_qsort(archives, (size_t)count, sizeof *archives, by_hash);
    while (at < size && at + 1 + list[at] + CFI_WORDS <= size) {
        const uint32_t length = list[at];
        const char *path = (const char *)list + at + 1;
        const Archive wanted = { .hash = read32((const uint8_t *)path + length + CFI_HASH) };
        Archive *found = SDL_bsearch(&wanted, archives, (size_t)count, sizeof *archives, by_hash);
        uint32_t from = length, to = length;

        while (from && path[from - 1] != '\\')
            from--;
        for (uint32_t i = from; i < length; i++)
            if (path[i] == '.')
                to = i;
        if (found && to > from && to - from < NAME) {
            memcpy(found->name, path + from, to - from);
            found->name[to - from] = 0;
        }
        at += 1 + length + CFI_WORDS;
    }
    SDL_free(list);
}

/* The size of the first level, 0 for a format the disc does not use. */
static uint32_t use_format(Texture *texture, uint8_t format)
{
    const uint32_t blocks = (texture->width + 3) / 4 * ((texture->height + 3) / 4);

    switch (format) {
    /* The game takes these two for swizzled and draws them scrambled. */
    case 0: texture->format = TEXTURE_FORMAT_LIN_R5G6B5; break;
    case 1: texture->format = TEXTURE_FORMAT_LIN_X1R5G5B5; break;
    case 2:
    case 3: texture->format = TEXTURE_FORMAT_DXT1; return blocks * 8;
    case 4: texture->format = TEXTURE_FORMAT_DXT3; return blocks * 16;
    case 5: texture->format = TEXTURE_FORMAT_A4R4G4B4; break;
    case 6: texture->format = TEXTURE_FORMAT_A8R8G8B8; return texture->width * texture->height * 4;
    default: return 0;
    }
    texture->pitch = texture_is_linear(texture->format) ? texture->width * 2 : 0;
    return texture->width * texture->height * 2;
}

static int read_at(SDL_IOStream *file, const Archive *archive, uint32_t place, void *out, uint32_t bytes)
{
    return place <= archive->length && bytes <= archive->length - place
           && SDL_SeekIO(file, (Sint64)archive->start + place, SDL_IO_SEEK_SET) >= 0
           && SDL_ReadIO(file, out, bytes) == bytes;
}

/* All frames of one picture. */
static int take_picture(SDL_IOStream *file, const Archive *archive, uint32_t at, DiscTextureTake take, void *data)
{
    uint8_t head[PICTURE_HEAD], frame[4], *pixels;
    DiscTexture picture = { .archive = archive->name };
    int going = 1;

    if (!read_at(file, archive, at, head, sizeof head))
        return 1;
    picture.texture.width = read16(head);
    picture.texture.height = read16(head + 2);
    picture.texture.levels = 1;
    if (!picture.texture.width || !picture.texture.height || picture.texture.width > LARGEST
        || picture.texture.height > LARGEST)
        return 1;
    picture.bytes = use_format(&picture.texture, head[0x13]);
    if (!picture.bytes || picture.bytes != read32(head + 0x24) || !(pixels = SDL_malloc(picture.bytes)))
        return 1;
    picture.pixels = pixels;
    for (uint32_t i = 0; going && i < head[0x0C]; i++) {
        const uint32_t place = at + PICTURE_HEAD + 4 * i;

        if (read_at(file, archive, place, frame, 4)
            && read_at(file, archive, place + read32(frame), pixels, picture.bytes))
            going = take(data, &picture);
    }
    SDL_free(pixels);
    return going;
}

static int take_archive(SDL_IOStream *file, const Archive *archive, DiscTextureTake take, void *data)
{
    uint8_t head[HEAD + 4], *rows;
    uint32_t count, at;
    int going = 1;

    if (!read_at(file, archive, 0, head, sizeof head) || memcmp(head, "MOEG", 4))
        return 1;
    count = read16(head + 0xC4);
    at = HEAD + read32(head + HEAD);
    if (!count || count > MOST_PICTURES || !(rows = SDL_malloc(count * PICTURE_ROW)))
        return 1;
    if (read_at(file, archive, at, rows, count * PICTURE_ROW))
        for (uint32_t i = 0; going && i < count; i++)
            going = take_picture(file, archive, read32(rows + i * PICTURE_ROW + 8), take, data);
    SDL_free(rows);
    return going;
}

int disc_textures_each(const char *game_folder, DiscTextureTake take, void *data, SDL_AtomicInt *done,
                       SDL_AtomicInt *total)
{
    SDL_IOStream *lists[LISTS] = { 0 };
    Archive *archives = SDL_calloc(MOST_ARCHIVES, sizeof *archives);
    const int count = archives ? read_places(game_folder, archives) : 0;

    if (total)
        SDL_SetAtomicInt(total, count);
    if (count) {
        read_names(game_folder, archives, count);
        SDL_qsort(archives, (size_t)count, sizeof *archives, by_name);
    }
    for (int i = 0, going = 1; going && i < count; i++) {
        const Archive *archive = &archives[i];
        char path[1200];

        if (archive->list < LISTS && !lists[archive->list]) {
            snprintf(path, sizeof path, "%s/" BUILD_DATA "/Filelist.%03u", game_folder, (unsigned)archive->list);
            lists[archive->list] = SDL_IOFromFile(path, "rb");
        }
        if (archive->list < LISTS && lists[archive->list])
            going = take_archive(lists[archive->list], archive, take, data);
        if (done)
            SDL_SetAtomicInt(done, i + 1);
    }
    for (int i = 0; i < LISTS; i++)
        if (lists[i])
            SDL_CloseIO(lists[i]);
    SDL_free(archives);
    return count > 0;
}
