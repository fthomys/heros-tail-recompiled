#include "button_pictures.h"

#include <SDL3/SDL_stdinc.h>

#include "controls.h"
#include "gamepads.h"
#include "gpu/gpu.h"
#include "gpu/textures.h"
#include "key_art.h"
#include "recomp_types.h"
#include "settings.h"

/* docs/game-notes/archives.md */
enum {
    ROWS = 10, ROW = 20, ROW_LETTER = 0, ROW_PICTURE = 4, ROW_WIDTH = 12, ROW_HEIGHT = 16,

    PANEL = 0x01000028, ARCHIVE_FILE = 0x14, FILE_BEGINS = 0x47454F4D,
    FILE_FONTS = 0xB8, FILE_TEXTURES = 0xC8, FILE_TEXTURE_COUNT = 0xC4,
    FONT_ROW_PLACE = 0x08, FONT_PAGES = 0x04, GLYPH_WIDTH = 0x10, GLYPH_HEIGHT = 0x12,
    TEXTURE_ROW = 28, TEXTURE_ROW_PLACE = 0x08, TEXTURE_WIDTH = 0x00, TEXTURE_HEIGHT = 0x02, TEXTURE_PIXELS = 0x28,

    PICTURE = 0x06000000, PLATE = PICTURE | 0x80, FONT_PICTURE = (int)0x8600008E
};

typedef struct { uint8_t picture, width, height; } Look;
typedef struct { char letter; Look look[BUTTONS_KEYS]; } Row;

/* By where a button is on the controller. Black and white are the shoulder buttons of today's. What a console has
 * no picture for stays as on the Xbox. The game shows only the middle of a picture, as much as is said here. */
static const Row rows[] = {
    { 'A', { { 0x64, 16, 16 }, { 0x5D, 24, 24 }, { 0x75, 26, 26 } } },
    { 'B', { { 0x65, 16, 16 }, { 0x5C, 24, 24 }, { 0x79, 24, 28 } } },
    { 'E', { { 0x65, 16, 16 }, { 0x5C, 24, 24 }, { 0x79, 24, 28 } } },
    { 'X', { { 0x68, 16, 16 }, { 0x62, 24, 24 }, { 0x76, 26, 26 } } },
    { 'Y', { { 0x69, 16, 16 }, { 0x63, 24, 24 }, { 0x7A, 26, 24 } } },
    { 'L', { { 0x66, 16, 16 }, { 0x5F, 28, 24 }, { 0x77, 32, 32 } } },
    { 'R', { { 0x67, 16, 16 }, { 0x61, 28, 24 }, { 0x78, 32, 32 } } },
    { 'K', { { 0x7E, 16, 16 }, { 0x5E, 28, 24 }, { 0x7E, 16, 16 } } },
    { 'W', { { 0x7F, 16, 16 }, { 0x60, 28, 24 }, { 0x7B, 30, 18 } } },
    { 'S', { { 0x7D, 32, 24 }, { 0x7D, 32, 24 }, { 0x7D, 32, 24 } } },
};

/* While nobody needs the pictures of the two other consoles, their places hold those of keys. */
static struct { uint8_t picture; int code; Look look; uint32_t used; } places[] = {
    { 0x5C }, { 0x5D }, { 0x5E }, { 0x5F }, { 0x60 }, { 0x61 }, { 0x62 }, { 0x63 },
    { 0x75 }, { 0x76 }, { 0x77 }, { 0x78 }, { 0x79 }, { 0x7A }, { 0x7B }
};
static uint32_t file, font, now;
static int times;

/* The archive as it is on the disc, 0 while it is not loaded. */
static uint32_t panel_file(uint32_t archives)
{
    const uint32_t list = MEM32(archives), count = MEM32(archives - 4);

    for (uint32_t i = 0; list && i < count && i < 4096; i++)
        if (MEM32(list + 8 * i) == PANEL) {
            const uint32_t archive = MEM32(list + 8 * i + 4), at = archive ? MEM32(archive + ARCHIVE_FILE) : 0;

            return at && MEM32(at) == FILE_BEGINS && MEM32(at + 4) == PANEL ? at : 0;
        }
    return 0;
}

static uint32_t header_of(uint32_t picture)
{
    const uint32_t table = file + FILE_TEXTURES + MEM32(file + FILE_TEXTURES);

    for (uint32_t i = 0; i < MEM16(file + FILE_TEXTURE_COUNT); i++)
        if (MEM32(table + TEXTURE_ROW * i) == picture)
            return file + MEM32(table + TEXTURE_ROW * i + TEXTURE_ROW_PLACE);
    return 0;
}

static uint32_t pixels_of(uint32_t header)
{
    return header + TEXTURE_PIXELS + MEM32(header + TEXTURE_PIXELS);
}

/* All that is needed here is DXT3. */
static uint32_t *decoded(uint32_t picture, uint32_t *width, uint32_t *height)
{
    const uint32_t header = header_of(picture);
    Texture texture = { .format = TEXTURE_FORMAT_DXT3, .levels = 1, .depth = 1 };
    uint32_t *out;

    if (!header)
        return NULL;
    *width = texture.width = MEM16(header + TEXTURE_WIDTH);
    *height = texture.height = MEM16(header + TEXTURE_HEIGHT);
    out = SDL_malloc(4ull * texture.width * texture.height);
    if (out)
        texture_decode_first(&texture, (const uint8_t *)&MEM8(pixels_of(header)), NULL, out);
    return out;
}

static bool glyph(uint32_t character, float place[4], float *width, float *height)
{
    uint32_t at = font + FONT_PAGES + (character >> 8 & 0xFF) * 4;

    for (int step = 0; step < 2; step++) {
        if (!MEM32(at))
            return false;
        at += MEM32(at);
        if (!step)
            at += (character & 0xFF) * 4;
    }
    for (int i = 0; i < 4; i++)
        place[i] = MEMF(at + 4 * i);
    *width = MEM16(at + GLYPH_WIDTH);
    *height = MEM16(at + GLYPH_HEIGHT);
    return true;
}

static void forget_keys(void)
{
    for (size_t i = 0; i < SDL_arraysize(places); i++)
        places[i].code = 0;
    textures_show(0, 0, NULL);
}

/* The picture of a key, made when it is needed for the first time. */
static Look look_of_key(int code)
{
    static KeyArtSource source;
    size_t oldest = 0;
    int width, height;
    uint32_t *pixels;

    for (size_t i = 0; i < SDL_arraysize(places); i++) {
        if (places[i].code == code) {
            places[i].used = now;
            return places[i].look;
        }
        if (places[i].used < places[oldest].used)
            oldest = i;
    }
    if (!source.plate) {
        uint32_t side;

        source.plate = decoded(PLATE, &side, &side);
        source.font = decoded((uint32_t)FONT_PICTURE, &source.font_width, &source.font_height);
        source.glyph = glyph;
    }
    source.german = setting_language() == LANGUAGE_GERMAN;
    pixels = SDL_malloc(4ull * KEY_ART_UNITS * KEY_ART_UNITS * (size_t)times * (size_t)times);
    if (!source.plate || !source.font || !pixels) {
        SDL_free(pixels);
        return rows[0].look[BUTTONS_XBOX];
    }
    key_art_make(pixels, times, code, &source, &width, &height);
    textures_show(pixels_of(header_of(PICTURE | places[oldest].picture)), (uint32_t)(KEY_ART_UNITS * times), pixels);
    SDL_free(pixels);
    places[oldest].code = code;
    places[oldest].used = now;
    places[oldest].look = (Look){ places[oldest].picture, (uint8_t)width, (uint8_t)height };
    return places[oldest].look;
}

static ButtonKind kind_now(void)
{
    const int chosen = setting(SETTING_BUTTON_PICTURES);

    return chosen ? (ButtonKind)(chosen - 1) : controls_by_keys() ? BUTTONS_KEYS : gamepads_buttons();
}

void button_pictures_choose(const ButtonPictureAddresses *game)
{
    static ButtonKind shown = BUTTONS_XBOX;
    const uint32_t found = panel_file(game->archives);
    const int wanted = gpu_picture_scale();
    ButtonKind kind = kind_now();

    now++;
    if (found != file || wanted != times || kind != shown) {
        file = found;
        times = wanted;
        font = file ? file + MEM32(file + FILE_FONTS + MEM32(file + FILE_FONTS) + FONT_ROW_PLACE) : 0;
        forget_keys();
    } else if (kind != BUTTONS_KEYS) {
        return;
    }
    if (kind == BUTTONS_KEYS && !file)
        kind = BUTTONS_XBOX;
    shown = kind;
    for (uint32_t at = game->table; at < game->table + ROWS * ROW; at += ROW)
        for (size_t i = 0; i < SDL_arraysize(rows); i++)
            if (MEM32(at + ROW_LETTER) == (uint32_t)rows[i].letter) {
                const int code = kind == BUTTONS_KEYS ? controls_key_for(rows[i].letter) : 0;
                const Look look = code ? look_of_key(code) : rows[i].look[kind == BUTTONS_KEYS ? BUTTONS_XBOX : kind];

                MEM32(at + ROW_PICTURE) = PICTURE | look.picture;
                MEM32(at + ROW_WIDTH) = look.width;
                MEM32(at + ROW_HEIGHT) = look.height;
            }
}
