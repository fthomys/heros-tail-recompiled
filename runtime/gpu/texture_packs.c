#include "texture_packs.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <SDL3/SDL_filesystem.h>
#include <SDL3/SDL_mutex.h>
#include <SDL3/SDL_stdinc.h>
#include <SDL3/SDL_surface.h>
#include <SDL3/SDL_thread.h>

#include "commands.h"
#include "disc_textures.h"
#include "hash.h"

#define PACKS_FOLDER "Texture packs"
#define WRITTEN_FOLDER "Textures of the game"

enum {
    SLOTS = 8192,               /* a power of 2, far more than the textures of a disc */
    NAME = 80,
    ID = 8,                     /* digits at the end of a name that say which texture it is */
    JOBS = 4096,
    LARGEST = 4096,             /* side of a pack's picture */
    KEEP_FRAMES = 1200,         /* longer than textures.c keeps the game's own */
    UPLOAD_BYTES = 8 << 20,     /* of a picture, sent at once */
    DEEPEST = 4                 /* folders inside a pack */
};

typedef enum { PICTURE_WAITING, PICTURE_LOADING, PICTURE_LOADED, PICTURE_READY, PICTURE_FAILED } PictureState;

typedef struct {
    uint64_t key;               /* 0: a free slot */
    uint32_t id;
    char name[NAME];            /* of its file */
    char *pack_file;            /* NULL when no pack has a picture for it */
    SDL_AtomicInt state;        /* PictureState, of the picture drawn for it */
    int set;                    /* the choice of packs the picture belongs to */
    SDL_Surface *pixels;        /* PICTURE_LOADED */
    SDL_GPUTexture *picture;    /* PICTURE_READY */
    uint32_t used;              /* frame */
    int written;
} Known;

typedef enum { JOB_NAMES, JOB_PACKS, JOB_LOAD, JOB_WRITE } JobKind;

typedef struct {
    JobKind kind;
    int number;                 /* of the texture, or the choice of packs to read */
    int set;
    uint32_t width, height;
    uint32_t *pixels;           /* to write out */
} Job;

static SDL_GPUDevice *device;
static Known known[SLOTS];
static char game_folder[1024], user_folder[1024];
static SDL_AtomicInt ready;
static int chosen_pack, write_out;     /* as in texture_packs_set() */
/* Each choice of packs is a set with a number of its own. pack_file may be looked at only while the set read last is
 * the wanted one. */
static int wanted_set, asked_set, asked_names;
static SDL_AtomicInt read_set;
static uint32_t frame;

static struct {
    SDL_Mutex *lock;
    SDL_Condition *more;
    Job jobs[JOBS];
    uint32_t first, count;
} queue;

static uint64_t key_of(const Texture *texture, const void *first_level, size_t bytes)
{
    /* Never 0, a free slot. */
    return hash_bytes(first_level, bytes, (uint64_t)texture->width << 16 | texture->height) | 1;
}

/* CRC-32 as in PNG and zip, of width and height in 16 bits each and then the first level. */
static uint32_t id_of(const Texture *texture, const uint8_t *first_level, size_t bytes)
{
    static uint32_t table[256];
    const uint8_t size[4] = { (uint8_t)texture->width, (uint8_t)(texture->width >> 8),
                              (uint8_t)texture->height, (uint8_t)(texture->height >> 8) };
    uint32_t sum = 0xFFFFFFFFu;

    for (uint32_t i = 0; !table[255] && i < 256; i++) {
        table[i] = i;
        for (int bit = 0; bit < 8; bit++)
            table[i] = table[i] & 1 ? table[i] >> 1 ^ 0xEDB88320u : table[i] >> 1;
    }
    for (int i = 0; i < 4; i++)
        sum = table[(sum ^ size[i]) & 0xFF] ^ sum >> 8;
    for (size_t i = 0; i < bytes; i++)
        sum = table[(sum ^ first_level[i]) & 0xFF] ^ sum >> 8;
    return ~sum;
}

static void name_of(char *name, const char *archive, uint32_t id)
{
    snprintf(name, NAME, "%.64s-%08X", archive, (unsigned)id);
}

/* The slot with this key or the free one for it. */
static Known *slot_of(uint64_t key)
{
    for (uint32_t i = 0; i < SLOTS; i++) {
        Known *slot = &known[(uint32_t)(key + i) & (SLOTS - 1)];

        if (!slot->key || slot->key == key)
            return slot;
    }
    return NULL;
}

int texture_find(const Texture *texture, const void *first_level, size_t bytes)
{
    const Known *slot;

    if (!asked_names || !SDL_GetAtomicInt(&ready))
        return TEXTURE_ASK_AGAIN;
    slot = slot_of(key_of(texture, first_level, bytes));
    return slot && slot->key ? (int)(slot - known) : TEXTURE_UNKNOWN;
}

/* The first archive with a picture gives it its name. */
static int take_name(void *data, const DiscTexture *disc)
{
    int *count = data;
    const uint64_t key = key_of(&disc->texture, disc->pixels, disc->bytes);
    Known *slot = slot_of(key);

    if (!slot)
        return 0;
    if (!slot->key) {
        slot->id = id_of(&disc->texture, disc->pixels, disc->bytes);
        name_of(slot->name, disc->archive, slot->id);
        slot->key = key;
        ++*count;
    }
    return 1;
}

static void read_names(void)
{
    char folder[1200];
    int count = 0;

    if (!disc_textures_each(game_folder, take_name, &count, NULL, NULL))
        fprintf(stderr, "[TEXTURES] cannot read the archives of %s\n", game_folder);
    snprintf(folder, sizeof folder, "%s/" PACKS_FOLDER, user_folder);
    SDL_CreateDirectory(folder);
    fprintf(stderr, "[TEXTURES] %d textures on the disc, packs in %s\n", count, folder);
    SDL_SetAtomicInt(&ready, 1);
}

typedef struct {
    char **names;
    int count, room;
} List;

static SDL_EnumerationResult SDLCALL collect(void *data, const char *folder, const char *name)
{
    List *list = data;

    (void)folder;
    if (list->count == list->room) {
        const int room = list->room ? list->room * 2 : 64;
        char **more = realloc(list->names, sizeof *more * (size_t)room);

        if (!more)
            return SDL_ENUM_FAILURE;
        list->names = more;
        list->room = room;
    }
    list->names[list->count] = SDL_strdup(name);
    list->count += list->names[list->count] != NULL;
    return SDL_ENUM_CONTINUE;
}

static int by_name(const void *a, const void *b)
{
    return SDL_strcasecmp(*(char *const *)a, *(char *const *)b);
}

static void forget(List *list)
{
    for (int i = 0; i < list->count; i++)
        SDL_free(list->names[i]);
    free(list->names);
}

/* Only the digits at the end count, so that a pack may call its pictures what it likes. */
static Known *by_file(const char *file)
{
    const size_t length = strlen(file);
    const char *digits = file + length - 4 - ID;
    uint32_t id = 0;

    if (length < ID + 4 || SDL_strcasecmp(file + length - 4, ".png"))
        return NULL;
    for (int i = 0; i < ID; i++) {
        if (!SDL_isxdigit((unsigned char)digits[i]))
            return NULL;
        id = id << 4 | (uint32_t)(SDL_isdigit((unsigned char)digits[i]) ? digits[i] - '0' : (digits[i] | 0x20) - 'a' + 10);
    }
    for (int i = 0; i < SLOTS; i++)
        if (known[i].key && known[i].id == id)
            return &known[i];
    return NULL;
}

/* The pictures of a folder: first its own files, then its folders by name. The
 * first picture found for a texture is the one drawn. */
static int scan(const char *folder, int depth)
{
    List list = { 0 };
    int found = 0;

    SDL_EnumerateDirectory(folder, collect, &list);
    if (list.count)
        SDL_qsort(list.names, (size_t)list.count, sizeof *list.names, by_name);
    for (int pass = 0; pass < 2; pass++)
        for (int i = 0; i < list.count; i++) {
            char path[1400];
            SDL_PathInfo info;
            Known *slot;

            snprintf(path, sizeof path, "%s/%s", folder, list.names[i]);
            if (!SDL_GetPathInfo(path, &info))
                continue;
            if (pass == 1 && info.type == SDL_PATHTYPE_DIRECTORY && depth < DEEPEST)
                found += scan(path, depth + 1);
            if (pass == 1 || info.type != SDL_PATHTYPE_FILE || !(slot = by_file(list.names[i])) || slot->pack_file)
                continue;
            slot->pack_file = SDL_strdup(path);
            found++;
        }
    forget(&list);
    return found;
}

int texture_pack_key(const char *folder)
{
    return 2 + (int)(hash_bytes(folder, strlen(folder), 0x5041434Bu) % 0x7FFFFFFDu);
}

/* The files are looked for again, so a changed pack needs no restart. */
static void read_packs(int set, int pack)
{
    char folder[1200], path[1300];
    List list = { 0 };
    int found = 0;

    for (int i = 0; i < SLOTS; i++) {
        SDL_free(known[i].pack_file);
        known[i].pack_file = NULL;
    }
    snprintf(folder, sizeof folder, "%s/" PACKS_FOLDER, user_folder);
    if (pack == TEXTURE_PACKS_ALL)
        found = scan(folder, 0);
    else
        SDL_EnumerateDirectory(folder, collect, &list);
    for (int i = 0; i < list.count; i++)
        if (texture_pack_key(list.names[i]) == pack) {
            snprintf(path, sizeof path, "%s/%s", folder, list.names[i]);
            found += scan(path, 1);
        }
    forget(&list);
    fprintf(stderr, "[TEXTURES] %d pictures from packs (texture-packs %d)\n", found, pack);
    SDL_SetAtomicInt(&read_set, set);
}

static void load(int number)
{
    Known *slot = &known[number];
    SDL_Surface *png = slot->pack_file ? SDL_LoadPNG(slot->pack_file) : NULL;
    SDL_Surface *pixels = NULL;

    if (png && (png->w > LARGEST || png->h > LARGEST))
        SDL_SetError("larger than %d", LARGEST);
    else if (png)
        pixels = SDL_ConvertSurface(png, SDL_PIXELFORMAT_ARGB8888);
    /* Without a file the packs were read again since this was asked for. */
    if (!pixels && slot->pack_file)
        fprintf(stderr, "[TEXTURES] %s: %s\n", slot->pack_file, SDL_GetError());
    SDL_DestroySurface(png);
    slot->pixels = pixels;
    SDL_SetAtomicInt(&slot->state, pixels ? PICTURE_LOADED : PICTURE_FAILED);
}

/* Under another name first: half a file would count as written. */
int texture_save_png(SDL_Surface *surface, const char *path)
{
    char draft[1700];

    snprintf(draft, sizeof draft, "%s.new", path);
    if (surface && SDL_SavePNG(surface, draft) && SDL_RenamePath(draft, path))
        return 1;
    fprintf(stderr, "[TEXTURES] cannot write %s: %s\n", path, SDL_GetError());
    return 0;
}

static int save(const char *name, uint32_t width, uint32_t height, uint32_t *pixels)
{
    char folder[1200], path[1300];
    SDL_Surface *surface;
    int saved;

    snprintf(folder, sizeof folder, "%s/" WRITTEN_FOLDER, user_folder);
    snprintf(path, sizeof path, "%s/%s.png", folder, name);
    if (SDL_GetPathInfo(path, NULL))
        return 0;
    SDL_CreateDirectory(folder);
    surface = SDL_CreateSurfaceFrom((int)width, (int)height, SDL_PIXELFORMAT_ARGB8888, pixels, (int)width * 4);
    saved = texture_save_png(surface, path);
    SDL_DestroySurface(surface);
    return saved;
}

typedef struct {
    uint64_t seen[SLOTS];
    TextureTake take;
    void *data;
    int count;
} Walk;

/* The same picture is in many archives. */
static int take_one(void *data, const DiscTexture *disc)
{
    Walk *walk = data;
    const uint64_t key = key_of(&disc->texture, disc->pixels, disc->bytes);
    uint32_t at = (uint32_t)key & (SLOTS - 1), *pixels;
    char name[NAME];
    int more;

    while (walk->seen[at] && walk->seen[at] != key)
        at = (at + 1) & (SLOTS - 1);
    if (walk->seen[at])
        return 1;
    walk->seen[at] = key;
    pixels = malloc(4ull * disc->texture.width * disc->texture.height);
    if (!pixels)
        return 0;
    texture_decode_first(&disc->texture, disc->pixels, NULL, pixels);
    name_of(name, disc->archive, id_of(&disc->texture, disc->pixels, disc->bytes));
    walk->count++;
    more = walk->take(walk->data, name, disc->texture.width, disc->texture.height, pixels);
    free(pixels);
    return more;
}

int texture_packs_each(const char *game, TextureTake take, void *data, SDL_AtomicInt *done, SDL_AtomicInt *total)
{
    Walk *walk = calloc(1, sizeof *walk);
    int count = -1;

    if (walk) {
        walk->take = take;
        walk->data = data;
        if (disc_textures_each(game, take_one, walk, done, total))
            count = walk->count;
    }
    free(walk);
    if (count < 0)
        fprintf(stderr, "[TEXTURES] cannot read the archives of %s\n", game);
    return count;
}

static int write_one(void *written, const char *name, uint32_t width, uint32_t height, uint32_t *pixels)
{
    *(int *)written += save(name, width, height, pixels);
    return 1;
}

int texture_packs_write_all(const char *game, const char *user, SDL_AtomicInt *done, SDL_AtomicInt *total)
{
    int written = 0;

    SDL_strlcpy(user_folder, user, sizeof user_folder);
    if (texture_packs_each(game, write_one, &written, done, total) < 0)
        return -1;
    fprintf(stderr, "[TEXTURES] %d textures written to %s/" WRITTEN_FOLDER "\n", written, user);
    return written;
}

static int SDLCALL work(void *unused)
{
    (void)unused;
    SDL_SetCurrentThreadPriority(SDL_THREAD_PRIORITY_LOW);
    for (;;) {
        Job job;

        SDL_LockMutex(queue.lock);
        while (!queue.count)
            SDL_WaitCondition(queue.more, queue.lock);
        job = queue.jobs[queue.first];
        queue.first = (queue.first + 1) % JOBS;
        queue.count--;
        SDL_UnlockMutex(queue.lock);
        switch (job.kind) {
        case JOB_NAMES: read_names(); break;
        case JOB_PACKS: read_packs(job.set, job.number); break;
        case JOB_LOAD:  load(job.number); break;
        case JOB_WRITE:
            save(known[job.number].name, job.width, job.height, job.pixels);
            free(job.pixels);
            break;
        }
    }
    return 0;
}

static int push(Job job)
{
    int pushed = 0;

    SDL_LockMutex(queue.lock);
    if (queue.count < JOBS) {
        queue.jobs[(queue.first + queue.count) % JOBS] = job;
        queue.count++;
        pushed = 1;
        SDL_SignalCondition(queue.more);
    }
    SDL_UnlockMutex(queue.lock);
    return pushed;
}

void texture_packs_start(SDL_GPUDevice *gpu, const char *game, const char *user)
{
    SDL_Thread *thread;

    SDL_strlcpy(game_folder, game, sizeof game_folder);
    SDL_strlcpy(user_folder, user, sizeof user_folder);
    queue.lock = SDL_CreateMutex();
    queue.more = SDL_CreateCondition();
    thread = SDL_CreateThread(work, "textures", NULL);
    if (thread) {
        SDL_DetachThread(thread);
        device = gpu;
    }
}

static void release(Known *slot)
{
    const int state = SDL_GetAtomicInt(&slot->state);

    if (state != PICTURE_READY && state != PICTURE_LOADED)
        return;
    if (slot->picture)
        SDL_ReleaseGPUTexture(device, slot->picture);
    SDL_DestroySurface(slot->pixels);
    slot->picture = NULL;
    slot->pixels = NULL;
    SDL_SetAtomicInt(&slot->state, PICTURE_WAITING);
}

static int upload(Known *slot)
{
    SDL_Surface *pixels = slot->pixels;
    const uint32_t width = (uint32_t)pixels->w, height = (uint32_t)pixels->h;
    const uint32_t rows_at_once = UPLOAD_BYTES / (width * 4) ? UPLOAD_BYTES / (width * 4) : 1;
    SDL_GPUTextureCreateInfo info = {
        .type = SDL_GPU_TEXTURETYPE_2D, .format = SDL_GPU_TEXTUREFORMAT_B8G8R8A8_UNORM,
        .usage = SDL_GPU_TEXTUREUSAGE_SAMPLER | SDL_GPU_TEXTUREUSAGE_COLOR_TARGET,
        .width = width, .height = height, .layer_count_or_depth = 1, .num_levels = 1
    };
    int done = 1;

    while ((width > height ? width : height) >> info.num_levels)
        info.num_levels++;
    slot->picture = SDL_CreateGPUTexture(device, &info);
    for (uint32_t y = 0; slot->picture && done && y < height; y += rows_at_once) {
        const uint32_t rows = height - y < rows_at_once ? height - y : rows_at_once;
        const SDL_GPUTextureRegion region = { .texture = slot->picture, .y = y, .w = width, .h = rows, .d = 1 };
        uint8_t *room = commands_upload(&region, width * 4 * rows, width);

        done = room != NULL;
        for (uint32_t row = 0; done && row < rows; row++)
            memcpy(room + 4ull * width * row, (uint8_t *)pixels->pixels + (size_t)pixels->pitch * (y + row),
                   4ull * width);
    }
    SDL_DestroySurface(pixels);
    slot->pixels = NULL;
    if (!slot->picture || !done) {
        fprintf(stderr, "[TEXTURES] no picture for %s: %s\n", slot->name, SDL_GetError());
        if (slot->picture)
            SDL_ReleaseGPUTexture(device, slot->picture);
        slot->picture = NULL;
        SDL_SetAtomicInt(&slot->state, PICTURE_FAILED);
        return 0;
    }
    if (info.num_levels > 1)
        commands_mipmaps(slot->picture);
    SDL_SetAtomicInt(&slot->state, PICTURE_READY);
    return 1;
}

SDL_GPUTexture *texture_pack_picture(int number)
{
    Known *slot;

    if (!chosen_pack || SDL_GetAtomicInt(&read_set) != wanted_set || number < 0 || !known[number].pack_file)
        return NULL;
    slot = &known[number];
    if (slot->set != wanted_set) {
        /* What an earlier choice is still loading has to arrive first. */
        if (SDL_GetAtomicInt(&slot->state) == PICTURE_LOADING)
            return NULL;
        release(slot);
        slot->set = wanted_set;
        SDL_SetAtomicInt(&slot->state, PICTURE_WAITING);
    }
    switch (SDL_GetAtomicInt(&slot->state)) {
    case PICTURE_WAITING:
        SDL_SetAtomicInt(&slot->state, PICTURE_LOADING);
        if (!push((Job){ .kind = JOB_LOAD, .number = number }))
            SDL_SetAtomicInt(&slot->state, PICTURE_WAITING);
        return NULL;
    case PICTURE_LOADED:
        if (!upload(slot))
            return NULL;
        break;
    case PICTURE_READY:
        break;
    default:
        return NULL;
    }
    slot->used = frame;
    return slot->picture;
}

void texture_write_out(int number, const Texture *texture, const uint8_t *data, const uint32_t *palette)
{
    Texture meant = *texture;
    uint32_t *pixels;

    if (!write_out || number < 0 || known[number].written)
        return;
    pixels = malloc(4ull * texture->width * texture->height);
    if (!pixels)
        return;
    /* As disc_textures.c reads them. */
    if (meant.format == TEXTURE_FORMAT_R5G6B5 || meant.format == TEXTURE_FORMAT_X1R5G5B5) {
        meant.format = meant.format == TEXTURE_FORMAT_R5G6B5 ? TEXTURE_FORMAT_LIN_R5G6B5 : TEXTURE_FORMAT_LIN_X1R5G5B5;
        meant.pitch = meant.width * 2;
    }
    texture_decode_first(&meant, data, palette, pixels);
    if (push((Job){ .kind = JOB_WRITE, .number = number, .width = texture->width, .height = texture->height,
                    .pixels = pixels }))
        known[number].written = 1;
    else
        free(pixels);
}

void texture_packs_set(int pack, int write)
{
    if (!device)
        return;
    write_out = write;
    if (pack != chosen_pack) {
        commands_finish();
        for (int i = 0; i < SLOTS; i++)
            release(&known[i]);
        chosen_pack = pack;
        wanted_set++;
    }
    /* A full queue takes both in a later frame. */
    if ((pack || write) && !asked_names)
        asked_names = push((Job){ .kind = JOB_NAMES });
    if (pack && asked_names && asked_set != wanted_set
        && push((Job){ .kind = JOB_PACKS, .number = pack, .set = wanted_set }))
        asked_set = wanted_set;
}

void texture_packs_next_frame(void)
{
    frame++;
    if (frame % 64)
        return;
    for (int i = 0; i < SLOTS; i++)
        if (known[i].picture && known[i].used + KEEP_FRAMES < frame)
            release(&known[i]);
}
