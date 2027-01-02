#include "ui.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../letters.h"

#ifdef _WIN32
#include <windows.h>
#endif

#include "../gamepads.h"
#include "../gpu/shader_compiler.h"
#include "../icon.h"
#include "../keys.h"
#include "../log.h"
#include "../pads.h"
#include "../pointer.h"
#include "art.h"

#define PI 3.14159265f

/* Quotes, ellipsis, euro sign, bullet and the French oe, beside Latin-1. */
static const int extras[] = { 0x2018, 0x2019, 0x201A, 0x201C, 0x201D, 0x201E, 0x2026, 0x20AC, 0x2022, 0x0152, 0x0153 };
enum { ASCII = 95, LATIN = 96, EXTRAS = sizeof extras / sizeof *extras, GLYPHS = ASCII + LATIN + EXTRAS };

typedef struct {
    float size;                 /* of the stage */
    float ascent, line;         /* pixels of the window */
    stbtt_packedchar glyphs[GLYPHS];
} Font;
static Font fonts[FONT_COUNT] = { [FONT_SMALL] = { 25 }, [FONT_TEXT] = { 31 }, [FONT_ROW] = { 40 }, [FONT_TITLE] = { 52 } };
static stbtt_fontinfo face;

static const SDL_FColor inks[INK_COUNT] = {
    [INK_WHITE] = { 1, 1, 1, 1 }, [INK_FADED] = { 0.72f, 0.66f, 0.80f, 0.62f }, [INK_GOLD] = { 1, 0.80f, 0.30f, 1 },
    [INK_VIOLET] = { 0.85f, 0.66f, 1, 1 }, [INK_GREEN] = { 0.62f, 1, 0.38f, 1 }, [INK_RED] = { 1, 0.42f, 0.36f, 1 },
    [INK_BURNT] = { 0.16f, 0.055f, 0.03f, 0.92f }
};
static const SDL_FColor edges[EDGE_COUNT] = {
    [EDGE_WHITE] = { 1, 0.97f, 0.92f, 1 }, [EDGE_VIOLET] = { 0.80f, 0.50f, 1, 1 }, [EDGE_GREEN] = { 0.50f, 1, 0.26f, 1 },
    [EDGE_RED] = { 1, 0.36f, 0.30f, 1 }
};
static const SDL_FColor plain = { 1, 1, 1, 1 };
static const float kit_places[KIT_PARTS][4] = KIT_PLACES;

static SDL_Window *window;
static SDL_Renderer *renderer;
static SDL_GPUDevice *device;
/* The atlas has the letters in its upper half and the dark around them, in the same places, in the lower one. In the last
 * rows of the upper half everything is solid, for what has no picture. */
static SDL_Texture *atlas, *kit, *logo, *panel, *discord, *spot;
static int atlas_w, atlas_h, rim;
enum { SOLID_ROWS = 4 };
static SDL_FPoint solid_at;
static float scale, left, top;
static bool calm, resting;

/* The entries of the last frame, for the arrow keys. */
typedef struct { float x, y, w, h; bool sides; } Place;
enum { MOST_ENTRIES = 96 };
static struct {
    Place places[MOST_ENTRIES], last[MOST_ENTRIES];
    int count, last_count, focus, activated, step;
    bool disabled, moved;       /* the mouse did, and takes the choice along */
    bool pointed, keyed;
    float band_top, band_bottom;
} entries;

static struct {
    float x, y, down_x, down_y, up_x, up_y, wheel;
    bool held, released, taken, back;
    bool back_next;             /* from the next frame's beginning, for whoever asks early in it */
    bool pulling;               /* something else than an entry follows the pointer */
    SDL_Keycode keys[16];
    int key_count;
    char wanted[256];           /* the label a test script looks for */
    bool with_pad, no_pad, catching, catching_pad;
    int caught;
    Uint64 repeat_at;           /* when a held stick moves on */
    int cross;                  /* the direction of a cross that is held, 0 for none, on which controller, and when it moves on */
    SDL_JoystickID cross_on;
    Uint64 cross_at;
    int stick_x, stick_y;
    float back_area[4];         /* of the last frame, on the stage */
} input;

static struct {
    float now, step;
    float mouse_x, mouse_y;     /* follows the pointer a little late */
    float sway, glow;
    SceneThing thing, last_thing;
    bool stirring;
} motion;
static SceneState scene;

static char shot_path[1024];

enum { MAX_VERTICES = 9000, MAX_INDICES = 18000 };
static SDL_Vertex vertices[MAX_VERTICES];
static int indices[MAX_INDICES];
static int vertex_count, index_count;
static SDL_Texture *batch_texture;
static bool batch_adds;

static void flush(void)
{
    if (index_count) {
        SDL_SetTextureBlendMode(batch_texture, batch_adds ? SDL_BLENDMODE_ADD_PREMULTIPLIED : SDL_BLENDMODE_BLEND_PREMULTIPLIED);
        SDL_RenderGeometry(renderer, batch_texture, vertices, vertex_count, indices, index_count);
    }
    vertex_count = index_count = 0;
}

static void need(SDL_Texture *texture, bool adds, int more_vertices, int more_indices)
{
    if (texture != batch_texture || adds != batch_adds || vertex_count + more_vertices > MAX_VERTICES
        || index_count + more_indices > MAX_INDICES)
        flush();
    batch_texture = texture;
    batch_adds = adds;
}

/* The surface that is written on: from its own pixels to those of the stage, and back. */
typedef struct {
    float to[9], back[9], alpha;
    bool level;                 /* neither turned nor scaled nor in perspective */
} Surface;
static Surface surfaces[8] = { { { 1, 0, 0, 0, 1, 0, 0, 0, 1 }, { 1, 0, 0, 0, 1, 0, 0, 0, 1 }, 1, true } }, *surface = surfaces;

static void through(const float m[9], float x, float y, float *out_x, float *out_y)
{
    const float w = m[6] * x + m[7] * y + m[8];

    *out_x = (m[0] * x + m[1] * y + m[2]) / w;
    *out_y = (m[3] * x + m[4] * y + m[5]) / w;
}

static void invert(const float m[9], float out[9])
{
    const float a = m[4] * m[8] - m[5] * m[7], b = m[5] * m[6] - m[3] * m[8], c = m[3] * m[7] - m[4] * m[6];
    const float whole = m[0] * a + m[1] * b + m[2] * c;
    const float parts[9] = {
        a, m[2] * m[7] - m[1] * m[8], m[1] * m[5] - m[2] * m[4], b, m[0] * m[8] - m[2] * m[6], m[2] * m[3] - m[0] * m[5],
        c, m[1] * m[6] - m[0] * m[7], m[0] * m[4] - m[1] * m[3]
    };

    for (int i = 0; i < 9; i++)
        out[i] = parts[i] / whole;
}

/* What follows goes through `m` before it goes through the surface there is. */
static void push(const float m[9], float alpha, bool level)
{
    const Surface *before = surface;

    if (surface + 1 < surfaces + SDL_arraysize(surfaces))
        surface++;
    for (int row = 0; row < 3; row++)
        for (int k = 0; k < 3; k++)
            surface->to[3 * row + k] = before->to[3 * row] * m[k] + before->to[3 * row + 1] * m[3 + k] + before->to[3 * row + 2] * m[6 + k];
    invert(surface->to, surface->back);
    surface->alpha = before->alpha * alpha;
    surface->level = before->level && level;
}

void ui_push(float x, float y, float size, float degrees, float alpha)
{
    const float c = cosf(degrees * PI / 180) * size, s = sinf(degrees * PI / 180) * size;
    const float m[9] = { c, -s, x, s, c, y, 0, 0, 1 };

    push(m, alpha, degrees == 0 && size == 1);
}

void ui_push_between(const float p[8], float w, float h)
{
    /* From the top left on clockwise. */
    const float c[8] = { p[0], p[1], p[2], p[3], p[6], p[7], p[4], p[5] };
    const float dx1 = c[2] - c[4], dx2 = c[6] - c[4], dy1 = c[3] - c[5], dy2 = c[7] - c[5];
    const float sx = c[0] - c[2] + c[4] - c[6], sy = c[1] - c[3] + c[5] - c[7], whole = dx1 * dy2 - dx2 * dy1;
    const float g = (sx * dy2 - dx2 * sy) / whole, k = (dx1 * sy - sx * dy1) / whole;
    const float m[9] = {
        (c[2] - c[0] + g * c[2]) / w, (c[6] - c[0] + k * c[6]) / h, c[0],
        (c[3] - c[1] + g * c[3]) / w, (c[7] - c[1] + k * c[7]) / h, c[1], g / w, k / h, 1
    };

    push(m, 1, false);
}

void ui_pop(void)
{
    if (surface > surfaces)
        surface--;
}

/* From the surface to pixels of the window. */
static SDL_FPoint on_screen(float x, float y)
{
    SDL_FPoint out;

    through(surface->to, x, y, &out.x, &out.y);
    out.x = left + out.x * scale;
    out.y = top + out.y * scale;
    return out;
}

/* Colours are multiplied by their alpha, as the blend modes want them. */
static SDL_FColor seen(SDL_FColor colour, float alpha)
{
    alpha *= colour.a * surface->alpha;
    return (SDL_FColor){ colour.r * alpha, colour.g * alpha, colour.b * alpha, alpha };
}

static int corner(float x, float y, SDL_FColor colour, float u, float v)
{
    vertices[vertex_count] = (SDL_Vertex){ on_screen(x, y), colour, { u, v } };
    return vertex_count++;
}

static void quad(int a, int b, int c, int d)
{
    const int corners[6] = { a, b, c, b, d, c };

    for (int i = 0; i < 6; i++)
        indices[index_count++] = corners[i];
}

/* From 0 to 1, the same for the same numbers. */
static float speck(int x, int seed)
{
    uint32_t h = (uint32_t)x * 374761393u + (uint32_t)seed * 2246822519u + 668265263u;

    h = (h ^ (h >> 13)) * 1274126177u;
    return (float)((h ^ (h >> 16)) & 0xFFFF) / 65535.0f;
}

static float smooth(float t)
{
    t = SDL_clamp(t, 0.0f, 1.0f);
    return t * t * (3 - 2 * t);
}

/* The dark around the letters: every place takes the most of what is within `rim` pixels. */
static void surround(const unsigned char *from, unsigned char *to, int w, int h)
{
    memset(to, 0, (size_t)w * h);
    for (int dy = -rim; dy <= rim; dy++) {
        const int reach = (int)sqrtf((float)((rim + 0.5f) * (rim + 0.5f) - dy * dy));

        for (int y = SDL_max(0, -dy); y < SDL_min(h, h - dy); y++) {
            const unsigned char *in = from + (size_t)(y + dy) * w;
            unsigned char *out = to + (size_t)y * w;

            for (int x = 0; x < w; x++) {
                if (!in[x])
                    continue;
                for (int k = SDL_max(0, x - reach); k <= SDL_min(w - 1, x + reach); k++)
                    if (out[k] < in[x])
                        out[k] = in[x];
            }
        }
    }
}

static bool pack_fonts(void)
{
    size_t size;
    const unsigned char *file = art_file(ART_MENU_TTF, &size);
    const stbtt_fontinfo *letters = letters_font();

    if (!letters)
        return false;
    face = *letters;
    rim = SDL_clamp((int)(3.1f * scale + 0.5f), 2, 9);
    for (int side = 1024; side <= 4096; side *= 2) {
        unsigned char *alpha = calloc((size_t)side, (size_t)side), *pixels = malloc((size_t)8 * side * side), *dark = malloc((size_t)side * side);
        stbtt_pack_context pack;
        bool fits = alpha && pixels && dark && stbtt_PackBegin(&pack, alpha, side, side - SOLID_ROWS, 0, 2 * rim + 1, NULL);

        for (int i = 0; i < FONT_COUNT && fits; i++) {
            Font *font = &fonts[i];
            const float size_px = font->size * scale, k = stbtt_ScaleForMappingEmToPixels(&face, size_px);
            int ascent, descent, gap;
            stbtt_pack_range ranges[3] = {
                { .font_size = STBTT_POINT_SIZE(size_px), .first_unicode_codepoint_in_range = 32, .num_chars = ASCII, .chardata_for_range = font->glyphs },
                { .font_size = STBTT_POINT_SIZE(size_px), .first_unicode_codepoint_in_range = 160, .num_chars = LATIN, .chardata_for_range = font->glyphs + ASCII },
                { .font_size = STBTT_POINT_SIZE(size_px), .array_of_unicode_codepoints = (int *)extras, .num_chars = EXTRAS, .chardata_for_range = font->glyphs + ASCII + LATIN },
            };

            stbtt_GetFontVMetrics(&face, &ascent, &descent, &gap);
            font->ascent = ascent * k;
            font->line = (ascent - descent + gap) * k;
            fits = stbtt_PackFontRanges(&pack, file, 0, ranges, 3);
        }
        if (fits) {
            stbtt_PackEnd(&pack);
            memset(alpha + (size_t)side * (side - SOLID_ROWS), 0, (size_t)side * SOLID_ROWS);
            surround(alpha, dark, side, side);
            memset(alpha + (size_t)side * (side - SOLID_ROWS), 255, (size_t)side * SOLID_ROWS);
            for (size_t i = 0; i < (size_t)side * side; i++) {
                memset(pixels + 4 * i, alpha[i], 4);
                memset(pixels + 4 * ((size_t)side * side + i), dark[i], 4);
            }
            SDL_DestroyTexture(atlas);
            atlas = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_STATIC, side, 2 * side);
            if (atlas)
                SDL_UpdateTexture(atlas, NULL, pixels, side * 4);
            atlas_w = side;
            atlas_h = 2 * side;
            solid_at = (SDL_FPoint){ 0.5f, (side - SOLID_ROWS / 2.0f) / atlas_h };
        }
        free(alpha);
        free(pixels);
        free(dark);
        if (fits)
            return atlas != NULL;
    }
    return false;
}

static bool fit_window(void)
{
    int width, height;
    float wanted;

    SDL_GetWindowSizeInPixels(window, &width, &height);
    if (width <= 0 || height <= 0)
        return true;
    wanted = SDL_min((float)width / STAGE_W, (float)height / STAGE_H);
    left = floorf((width - STAGE_W * wanted) / 2);
    top = floorf((height - STAGE_H * wanted) / 2);
    if (wanted == scale && atlas)
        return true;
    scale = wanted;
    return pack_fonts();
}

/* A picture with what is solid of it beside it, or one that says so itself, multiplied by that. */
static SDL_Texture *open_picture(ArtFile colour, ArtFile solid)
{
    int w, h, solid_w = 0, solid_h = 0;
    unsigned char *pixels = art_read(colour, 4, &w, &h), *alpha = solid ? art_read(solid, 1, &solid_w, &solid_h) : NULL;
    SDL_Texture *texture = NULL;

    if (pixels && (!solid || (alpha && solid_w == w && solid_h == h))) {
        for (size_t i = 0; i < (size_t)w * h; i++) {
            const int much = alpha ? alpha[i] : pixels[4 * i + 3];

            for (int k = 0; k < 4; k++)
                pixels[4 * i + k] = (unsigned char)((k < 3 ? pixels[4 * i + k] : 255) * much / 255);
        }
        texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_STATIC, w, h);
        if (texture)
            SDL_UpdateTexture(texture, NULL, pixels, 4 * w);
    }
    art_free(pixels);
    art_free(alpha);
    return texture;
}

/* A soft round light. */
static SDL_Texture *open_spot(void)
{
    enum { SIDE = 128 };
    unsigned char *pixels = malloc(4 * SIDE * SIDE);
    SDL_Texture *texture = pixels ? SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_STATIC, SIDE, SIDE) : NULL;

    for (int i = 0; texture && i < SIDE * SIDE; i++) {
        const float x = (i % SIDE + 0.5f) / SIDE * 2 - 1, y = (i / SIDE + 0.5f) / SIDE * 2 - 1;

        memset(pixels + 4 * i, (int)(255 * smooth(1 - sqrtf(x * x + y * y))), 4);
    }
    if (texture)
        SDL_UpdateTexture(texture, NULL, pixels, 4 * SIDE);
    free(pixels);
    return texture;
}

/* A driver that only pretends to be a graphics card is slower than a still picture. */
static bool is_software(const char *card)
{
    static const char *const names[] = { "llvmpipe", "lavapipe", "SwiftShader", "Basic Render" };

    for (size_t i = 0; i < SDL_arraysize(names); i++)
        if (SDL_strcasestr(card, names[i]))
            return true;
    return false;
}

static bool open_on_card(const char *driver)
{
    SDL_GPUShaderFormat formats = shader_formats();
    const char *card;

#ifdef _WIN32
    formats |= SDL_GPU_SHADERFORMAT_DXIL;       /* SDL's own shaders for Direct3D 12 */
#endif
    device = SDL_CreateGPUDevice(formats, false, driver);
    if (!device)
        return false;
    card = SDL_GetStringProperty(SDL_GetGPUDeviceProperties(device), SDL_PROP_GPU_DEVICE_NAME_STRING, "unknown card");
    renderer = is_software(card) ? NULL : SDL_CreateGPURenderer(device, window);
    if (renderer && scene_open(renderer, device) && scene_moves()) {
        log_line(LOG_INFO, "launcher", "drawing with %s, %s", SDL_GetGPUDeviceDriver(device), card);
        return true;
    }
    log_line(LOG_INFO, "launcher", "not drawing with %s, %s: %s", SDL_GetGPUDeviceDriver(device), card, SDL_GetError());
    scene_close();
    SDL_DestroyRenderer(renderer);
    SDL_DestroyGPUDevice(device);
    renderer = NULL;
    device = NULL;
    return false;
}

static bool open_renderer(const char *driver)
{
    /* Vulkan first, as for the game. */
    if (!SDL_GetHint(SDL_HINT_RENDER_DRIVER)
        && (open_on_card(driver ? driver : "vulkan") || (driver && open_on_card("vulkan")) || open_on_card(NULL)))
        return true;
    renderer = SDL_CreateRenderer(window, SDL_GetHint(SDL_HINT_RENDER_DRIVER) ? NULL : SDL_SOFTWARE_RENDERER);
    if (!renderer || !scene_open(renderer, NULL))
        return false;
    log_line(LOG_INFO, "launcher", "drawing without a graphics card");
    return true;
}

bool ui_open(const char *title, const char *driver)
{
    float density, width;
    SDL_Rect room;

    if (!SDL_Init(SDL_INIT_VIDEO))
        return false;
    if (!SDL_Init(SDL_INIT_GAMEPAD))
        log_line(LOG_WARN, "launcher", "no controllers: %s", SDL_GetError());
    density = SDL_GetDisplayContentScale(SDL_GetPrimaryDisplay());
    if (density <= 0)
        density = 1;
    width = 1280 * density;
    /* Room for the title bar too, so that all of it stays on a small screen. */
    if (SDL_GetDisplayUsableBounds(SDL_GetPrimaryDisplay(), &room) && room.w > 0 && room.h > 0)
        width = SDL_min(SDL_max(width, 0.72f * room.w), SDL_min(0.96f * room.w, (room.h - 40 * density) * STAGE_W / STAGE_H));
    window = SDL_CreateWindow(title, (int)width, (int)(width * STAGE_H / STAGE_W),
                              SDL_WINDOW_HIGH_PIXEL_DENSITY | SDL_WINDOW_HIDDEN | SDL_WINDOW_RESIZABLE);
    if (!window)
        return false;
    icon_give(window);
    SDL_SetWindowAspectRatio(window, (float)STAGE_W / STAGE_H, (float)STAGE_W / STAGE_H);
    SDL_SetWindowMinimumSize(window, 800, 450);
#ifdef _WIN32
    {
        BOOL animated = TRUE;

        SystemParametersInfoW(SPI_GETCLIENTAREAANIMATION, 0, &animated, 0);
        calm = !animated;
    }
#endif
    if (!open_renderer(driver))
        return false;
    SDL_SetRenderVSync(renderer, 1);
    kit = open_picture(ART_KIT_JPG, ART_KIT_PNG);
    logo = open_picture(ART_LOGO_JPG, ART_LOGO_PNG);
    panel = open_picture(ART_PANEL_JPG, (ArtFile)0);
    discord = open_picture(ART_DISCORD_PNG, (ArtFile)0);
    spot = open_spot();
    if (!kit || !logo || !panel || !discord || !spot)
        return false;
    input.x = input.y = -1;
    motion.mouse_x = STAGE_W / 2.0f;
    motion.mouse_y = STAGE_H / 2.0f;
    entries.activated = -1;
    if (!fit_window())
        return false;
    /* Its players sit before a television then. */
    if (SDL_getenv("RECOMPLAUNCHER_MODE") && !SDL_strcmp(SDL_getenv("RECOMPLAUNCHER_MODE"), "bigpicture"))
        SDL_SetWindowFullscreen(window, true);
    /* As for the game's window: a test does everything but show it. */
    if (!SDL_getenv("HT_HIDE_WINDOW"))
        SDL_ShowWindow(window);
    return true;
}

void ui_close(void)
{
    pointer_close();
    scene_close();
    SDL_DestroyTexture(atlas);
    SDL_DestroyTexture(kit);
    SDL_DestroyTexture(logo);
    SDL_DestroyTexture(panel);
    SDL_DestroyTexture(spot);
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    if (device)
        SDL_DestroyGPUDevice(device);
    atlas = kit = logo = panel = spot = NULL;
    renderer = NULL;
    device = NULL;
    window = NULL;
    scale = 0;
}

void ui_rest(void)
{
    if (!resting)
        scene_close();
    resting = true;
}

void ui_wake(void)
{
    if (resting && !scene_open(renderer, device))
        log_line(LOG_ERROR, "launcher", "the valley is gone: %s", SDL_GetError());
    resting = false;
}

SDL_Window *ui_window(void)
{
    return window;
}

bool ui_moves(void)
{
    return scene_moves() && !calm;
}

void ui_calm(bool on)
{
    calm = on;
}

float ui_now(void)
{
    return motion.now;
}

float ui_step(void)
{
    return calm ? 0 : motion.step;
}

float ui_towards(float value, float goal, float speed)
{
    const float next = calm ? goal : value + (goal - value) * (1 - expf(-motion.step * speed));

    if (fabsf(goal - next) < 0.002f)
        return goal;
    motion.stirring = true;
    return next;
}

static bool inside(float px, float py, float x, float y, float w, float h)
{
    if ((px < 0 && py < 0) || (entries.band_bottom > entries.band_top && (py < entries.band_top || py > entries.band_bottom)))
        return false;
    through(surface->back, px, py, &px, &py);
    return px >= x && px < x + w && py >= y && py < y + h;
}

static void to_stage(float x, float y, float *out_x, float *out_y)
{
    const float density = SDL_GetWindowPixelDensity(window);

    *out_x = (x * density - left) / scale;
    *out_y = (y * density - top) / scale;
}

/* The nearest entry in a direction. Past the last one it goes on at the other end. Something that is held stays in its row or column
 * and stops at the end. */
static void move_focus(int dx, int dy, bool held)
{
    const Place *from = entries.focus >= 0 && entries.focus < entries.last_count ? &entries.last[entries.focus] : NULL;
    float best = 1e9f, farthest = -1;
    int next = -1, around = -1;

    entries.keyed = true;
    if (!from) {
        entries.focus = entries.last_count ? 0 : -1;
        return;
    }
    if (dx && from->sides) {
        entries.step = dx;
        return;
    }
    for (int i = 0; i < entries.last_count; i++) {
        const Place *to = &entries.last[i];
        const float right = to->x + to->w / 2 - from->x - from->w / 2, down = to->y + to->h / 2 - from->y - from->h / 2;
        const float along = right * dx + down * dy;
        /* Beside each other counts from edge to edge. */
        const float aside = dx ? SDL_max(0.0f, fabsf(down) - (to->h + from->h) / 2) : SDL_max(0.0f, fabsf(right) - (to->w + from->w) / 2);

        if (i == entries.focus || (held && aside > 0))
            continue;
        if (along > 6 && along + 4 * aside < best) {
            best = along + 4 * aside;
            next = i;
        }
        if (dy && aside <= 0 && -along > farthest) {
            farthest = -along;
            around = i;
        }
    }
    if (next < 0 && !held)
        next = around;
    if (next >= 0)
        entries.focus = next;
}

static void press(SDL_Keycode key, bool shift)
{
    switch (key) {
    case SDLK_TAB:
        entries.keyed = true;
        if (entries.last_count)
            entries.focus = (entries.focus + (shift ? entries.last_count - 1 : 1)) % entries.last_count;
        break;
    case SDLK_DOWN:
        move_focus(0, 1, false);
        break;
    case SDLK_UP:
        move_focus(0, -1, false);
        break;
    case SDLK_LEFT:
        move_focus(-1, 0, false);
        break;
    case SDLK_RIGHT:
        move_focus(1, 0, false);
        break;
    case SDLK_RETURN:
    case SDLK_KP_ENTER:
    case SDLK_SPACE:
        entries.activated = entries.focus;
        break;
    case SDLK_ESCAPE:
    case SDLK_BACKSPACE:
        input.back = true;
        break;
    default:
        break;
    }
    if (input.key_count < (int)SDL_arraysize(input.keys))
        input.keys[input.key_count++] = key;
}

/* Milliseconds until something that is held moves on, and from then on. */
enum { MOVES_ON = 380, MOVES_AGAIN = 130 };

/* The directions of a stick work as those of the cross. */
static void use_stick(void)
{
    const Uint64 now = SDL_GetTicks();
    static int last_x, last_y;
    const bool held = input.stick_x == last_x && input.stick_y == last_y;

    if (held && (now < input.repeat_at || (!last_x && !last_y)))
        return;
    input.repeat_at = now + (held ? MOVES_AGAIN : MOVES_ON);
    last_x = input.stick_x;
    last_y = input.stick_y;
    if (input.stick_x || input.stick_y)
        move_focus(input.stick_x, input.stick_x ? 0 : input.stick_y, held);
}

static void step_cross(int button, bool held)
{
    if (button == SDL_GAMEPAD_BUTTON_DPAD_UP || button == SDL_GAMEPAD_BUTTON_DPAD_DOWN)
        move_focus(0, button == SDL_GAMEPAD_BUTTON_DPAD_UP ? -1 : 1, held);
    else
        move_focus(button == SDL_GAMEPAD_BUTTON_DPAD_LEFT ? -1 : 1, 0, held);
}

/* The touchpad that is a cross too. */
static void use_cross(void)
{
    const Uint64 now = SDL_GetTicks();

    if (!input.cross || now < input.cross_at)
        return;
    if (!gamepads_is_down(SDL_GetGamepadFromID(input.cross_on), input.cross)) {
        input.cross = 0;
        return;
    }
    input.cross_at = now + MOVES_AGAIN;
    step_cross(input.cross, true);
}

static void pad_button(int button, SDL_JoystickID on)
{
    input.with_pad = true;
    if (input.catching) {
        if (!input.catching_pad)
            input.back = true;
        else if (input.caught < 0)
            input.caught = button + 1;
        return;
    }
    switch (button) {
    case SDL_GAMEPAD_BUTTON_SOUTH:
    case SDL_GAMEPAD_BUTTON_START:
        entries.activated = entries.focus;
        break;
    case SDL_GAMEPAD_BUTTON_EAST:
    case SDL_GAMEPAD_BUTTON_BACK:
        input.back = true;
        break;
    case SDL_GAMEPAD_BUTTON_WEST:
        press(SDLK_DELETE, false);
        break;
    case SDL_GAMEPAD_BUTTON_DPAD_UP:
    case SDL_GAMEPAD_BUTTON_DPAD_DOWN:
    case SDL_GAMEPAD_BUTTON_DPAD_LEFT:
    case SDL_GAMEPAD_BUTTON_DPAD_RIGHT:
        input.cross = button;
        input.cross_on = on;
        input.cross_at = SDL_GetTicks() + MOVES_ON;
        step_cross(button, false);
        break;
    default:
        break;
    }
}

static bool pad_event(const SDL_Event *event)
{
    enum { PUSHED = 18000, REST = 9000 };
    const int button = gamepads_pressed(event);

    if (button >= 0) {
        pad_button(button, event->type == SDL_EVENT_GAMEPAD_BUTTON_DOWN ? event->gbutton.which : event->gtouchpad.which);
        return true;
    }
    switch (event->type) {
    case SDL_EVENT_GAMEPAD_ADDED:
        SDL_OpenGamepad(event->gdevice.which);
        input.with_pad |= !input.no_pad;
        return true;
    case SDL_EVENT_GAMEPAD_REMOVED:
        SDL_CloseGamepad(SDL_GetGamepadFromID(event->gdevice.which));
        return true;
    case SDL_EVENT_GAMEPAD_AXIS_MOTION:
        if (event->gaxis.axis == SDL_GAMEPAD_AXIS_LEFT_TRIGGER || event->gaxis.axis == SDL_GAMEPAD_AXIS_RIGHT_TRIGGER) {
            if (input.catching && input.catching_pad && input.caught < 0 && event->gaxis.value > PUSHED)
                input.caught = event->gaxis.axis == SDL_GAMEPAD_AXIS_LEFT_TRIGGER ? PAD_LEFT_TRIGGER : PAD_RIGHT_TRIGGER;
            return true;
        }
        if (event->gaxis.axis == SDL_GAMEPAD_AXIS_LEFTX)
            input.stick_x = event->gaxis.value > PUSHED ? 1 : event->gaxis.value < -PUSHED ? -1 : abs(event->gaxis.value) < REST ? 0 : input.stick_x;
        else if (event->gaxis.axis == SDL_GAMEPAD_AXIS_LEFTY)
            input.stick_y = event->gaxis.value > PUSHED ? 1 : event->gaxis.value < -PUSHED ? -1 : abs(event->gaxis.value) < REST ? 0 : input.stick_y;
        input.with_pad |= input.stick_x || input.stick_y;
        return true;
    default:
        return false;
    }
}

static int mouse_code(Uint8 button)
{
    switch (button) {
    case SDL_BUTTON_LEFT:
        return MOUSE_LEFT;
    case SDL_BUTTON_MIDDLE:
        return MOUSE_MIDDLE;
    case SDL_BUTTON_RIGHT:
        return MOUSE_RIGHT;
    case SDL_BUTTON_X1:
        return MOUSE_BACK;
    default:
        return MOUSE_FORWARD;
    }
}

/* While somebody is asked for a key, everything pressed is an answer. */
static bool catch_event(const SDL_Event *event)
{
    if (!input.catching)
        return false;
    if (event->type == SDL_EVENT_KEY_DOWN) {
        if (event->key.key == SDLK_ESCAPE)
            input.back = true;
        else if (!input.catching_pad && input.caught < 0 && !event->key.repeat)
            input.caught = event->key.scancode;
        return true;
    }
    if (event->type == SDL_EVENT_MOUSE_BUTTON_DOWN || event->type == SDL_EVENT_MOUSE_BUTTON_UP) {
        const float *area = input.back_area;
        float px, py;

        to_stage(event->button.x, event->button.y, &px, &py);
        if (input.catching_pad || (event->button.button == SDL_BUTTON_LEFT && inside(px, py, area[0], area[1], area[2], area[3])))
            input.back |= event->type == SDL_EVENT_MOUSE_BUTTON_DOWN;
        else if (event->type == SDL_EVENT_MOUSE_BUTTON_DOWN && input.caught < 0)
            input.caught = mouse_code(event->button.button);
        input.held = false;
        return true;
    }
    if (event->type == SDL_EVENT_MOUSE_WHEEL && !input.catching_pad && input.caught < 0 && event->wheel.y != 0) {
        input.caught = event->wheel.y > 0 ? MOUSE_WHEEL_UP : MOUSE_WHEEL_DOWN;
        return true;
    }
    return false;
}

void ui_event(const SDL_Event *event)
{
    /* Steam's mouse may point here, as there is no camera to turn. */
    if (gamepads_made(event, true))
        return;
    if (pad_event(event) || catch_event(event))
        return;
    switch (event->type) {
    case SDL_EVENT_MOUSE_MOTION:
        to_stage(event->motion.x, event->motion.y, &input.x, &input.y);
        entries.moved = true;
        input.with_pad = false;
        input.no_pad = true;
        break;
    case SDL_EVENT_MOUSE_BUTTON_DOWN:
        to_stage(event->button.x, event->button.y, &input.x, &input.y);
        entries.moved = true;
        if (event->button.button == SDL_BUTTON_LEFT) {
            input.down_x = input.x;
            input.down_y = input.y;
            input.held = true;
        } else if (event->button.button == SDL_BUTTON_RIGHT || event->button.button == SDL_BUTTON_X1) {
            input.back = true;
        }
        break;
    case SDL_EVENT_MOUSE_BUTTON_UP:
        if (event->button.button == SDL_BUTTON_LEFT && input.held) {
            to_stage(event->button.x, event->button.y, &input.up_x, &input.up_y);
            input.held = false;
            input.released = true;
        }
        break;
    case SDL_EVENT_MOUSE_WHEEL:
        input.wheel += event->wheel.y;
        entries.moved = true;
        break;
    case SDL_EVENT_WINDOW_MOUSE_LEAVE:
        input.x = input.y = -1;
        break;
    case SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED:
    case SDL_EVENT_WINDOW_DISPLAY_SCALE_CHANGED:
        fit_window();
        break;
    case SDL_EVENT_KEY_DOWN:
        input.with_pad = false;
        input.no_pad = true;
        press(event->key.key, event->key.mod & SDL_KMOD_SHIFT);
        break;
    default:
        break;
    }
}

bool ui_key(SDL_Keycode key)
{
    for (int i = 0; i < input.key_count; i++)
        if (input.keys[i] == key)
            return true;
    return false;
}

bool ui_take_back(void)
{
    const bool now = input.back && !entries.disabled;

    input.back &= entries.disabled;
    if (now)
        ui_says(SOUND_BACK);
    return now;
}

float ui_wheel(void)
{
    return input.wheel;
}

bool ui_with_pad(void)
{
    return input.with_pad;
}

static SDL_Gamepad *first_pad(void)
{
    int count;
    SDL_JoystickID *ids = SDL_GetGamepads(&count);
    SDL_Gamepad *found = ids && count ? SDL_GetGamepadFromID(ids[0]) : NULL;

    SDL_free(ids);
    return found;
}

bool ui_pad_there(void)
{
    return first_pad() != NULL;
}

SDL_GamepadType ui_pad_type(void)
{
    SDL_Gamepad *pad = first_pad();

    return pad ? SDL_GetGamepadType(pad) : SDL_GAMEPAD_TYPE_UNKNOWN;
}

void ui_catch(bool on, bool pad)
{
    input.catching = on;
    input.catching_pad = pad;
    input.caught = -1;
}

bool ui_caught(int *code)
{
    if (!input.catching || input.caught < 0)
        return false;
    *code = input.caught;
    return true;
}

void ui_point(float x, float y)
{
    input.x = x;
    input.y = y;
    entries.moved = true;
}

void ui_hold(float x, float y)
{
    ui_point(x, y);
    if (!input.held) {
        input.down_x = x;
        input.down_y = y;
    }
    input.held = true;
}

void ui_click(float x, float y)
{
    ui_hold(x, y);
    input.up_x = x;
    input.up_y = y;
    input.held = false;
    input.released = true;
}

void ui_choose(const char *label)
{
    SDL_strlcpy(input.wanted, label, sizeof input.wanted);
}

bool ui_choosing(void)
{
    return input.wanted[0];
}

static struct { bool wanted; SDL_Texture *page; } kept;

SDL_Texture *ui_film(int width, int height)
{
    return SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGB24, SDL_TEXTUREACCESS_STREAMING, width, height);
}

void ui_film_frame(SDL_Texture *film, const void *pixels, int width)
{
    SDL_UpdateTexture(film, NULL, pixels, 3 * width);
}

void ui_keep(void)
{
    kept.wanted = true;
}

static void keep_page(void)
{
    SDL_Surface *page = kept.wanted ? SDL_RenderReadPixels(renderer, NULL) : NULL;

    SDL_DestroyTexture(kept.page);
    kept.page = page ? SDL_CreateTextureFromSurface(renderer, page) : NULL;
    SDL_SetTextureBlendMode(kept.page, SDL_BLENDMODE_NONE);
    SDL_DestroySurface(page);
    kept.wanted = false;
}

bool ui_again(SDL_Texture *picture, float x, float y, float w, float h, float light)
{
    const SDL_FRect place = { left + x * scale, top + y * scale, w * scale, h * scale };

    if (!kept.page || !picture)
        return false;
    SDL_RenderTexture(renderer, kept.page, NULL, NULL);
    SDL_SetTextureColorModFloat(picture, light, light, light);
    SDL_RenderTexture(renderer, picture, NULL, &place);
    SDL_SetTextureColorModFloat(picture, 1, 1, 1);
    SDL_RenderPresent(renderer);
    return true;
}

/* The screen's own pace */

enum { PACES = 64 };
static struct { Uint64 last; float took[PACES]; uint32_t count; } pace;

static void note_pace(void)
{
    const Uint64 now = SDL_GetTicksNS();

    if (pace.last)
        pace.took[pace.count++ % PACES] = (float)(now - pace.last) / 1e6f;
    pace.last = now;
}

static int SDLCALL shorter_first(const void *a, const void *b)
{
    return (*(const float *)a > *(const float *)b) - (*(const float *)a < *(const float *)b);
}

int ui_screen_rate(void)
{
    static const int usual[] = { 120, 144, 165, 240 };
    const SDL_DisplayMode *mode = SDL_GetDesktopDisplayMode(SDL_GetDisplayForWindow(window));
    const int said = mode ? (int)lroundf(mode->refresh_rate) : 60;
    float took[PACES], seen;

    /* Gamescope tells programs 60 for screens that do more. Nothing holds a hidden window back. */
    if (pace.count < PACES || SDL_GetWindowFlags(window) & (SDL_WINDOW_HIDDEN | SDL_WINDOW_OCCLUDED | SDL_WINDOW_MINIMIZED))
        return said;
    memcpy(took, pace.took, sizeof took);
    SDL_qsort(took, PACES, sizeof *took, shorter_first);
    seen = 1000 / SDL_max(took[PACES / 2], 0.1f);
    for (size_t i = 0; i < SDL_arraysize(usual); i++)
        if (usual[i] > said && fabsf(seen - (float)usual[i]) < 0.04f * (float)usual[i])
            return usual[i];
    return said;
}

void ui_shot(const char *path)
{
    SDL_strlcpy(shot_path, path, sizeof shot_path);
}

void ui_disabled(bool on)
{
    entries.disabled = on;
}

/* The sound of this frame, -1 for none. */
static int says = -1;

void ui_says(LauncherSound sound)
{
    says = sound;
}

static void speak(void)
{
    if (says >= 0)
        sound_play((LauncherSound)says);
    says = -1;
}

int ui_new_page(int focus)
{
    const int before = entries.focus;

    entries.focus = focus;
    entries.activated = -1;
    entries.last_count = 0;
    input.released = false;
    return before;
}

void ui_begin(void)
{
    static Uint64 before;
    const Uint64 now = SDL_GetTicksNS();
    const bool inside = input.x >= 0 && input.y >= 0;

    motion.step = before ? SDL_min((float)(now - before) / 1e9f, 0.1f) : 0;
    before = now;
    motion.now = calm ? 3 : motion.now + motion.step;
    motion.stirring = false;
    motion.mouse_x = ui_towards(motion.mouse_x, inside ? input.x : STAGE_W / 2.0f, 8);
    motion.mouse_y = ui_towards(motion.mouse_y, inside ? input.y : STAGE_H / 2.0f, 8);
    motion.glow = ui_towards(motion.glow, motion.thing != THING_NONE, 10);
    if (motion.thing != THING_NONE)
        motion.last_thing = motion.thing;
    motion.thing = THING_NONE;
    entries.count = 0;
    entries.band_top = entries.band_bottom = 0;
    surface = surfaces;
    use_stick();
    use_cross();
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    SDL_RenderClear(renderer);
}

static float window_left, window_top;

bool ui_board_open(void)
{
    SDL_Texture *board = scene_board();

    if (!board)
        return false;
    flush();
    SDL_SetRenderTarget(renderer, board);
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 0);
    SDL_RenderClear(renderer);
    window_left = left;
    window_top = top;
    left = top = 0;
    ui_push(0, 0, BOARD_FINE / scale, 0, 1);
    return true;
}

void ui_board_close(void)
{
    ui_pop();
    flush();
    SDL_SetRenderTarget(renderer, NULL);
    left = window_left;
    top = window_top;
}

void ui_scene(SceneState *state)
{
    const SDL_FRect all = { left, top, STAGE_W * scale, STAGE_H * scale };

    motion.sway = ui_towards(motion.sway, state->dive > 0 ? 0.0f : 1.0f, 5);
    state->time = motion.now;
    state->x = calm ? STAGE_W / 2.0f : motion.mouse_x;
    state->y = calm ? STAGE_H / 2.0f : motion.mouse_y;
    state->sway = calm ? 0 : motion.sway;
    state->thing = motion.glow > 0 ? motion.last_thing : THING_NONE;
    state->glow = motion.glow;
    scene = *state;
    scene_draw(state, &all, ui_step());
}

bool ui_end(void)
{
    const bool reacted = input.released || input.key_count || input.back || input.wheel || entries.activated >= 0
                         || entries.count != entries.last_count || input.wanted[0] || input.stick_x || input.stick_y;

    flush();
    if (shot_path[0]) {
        SDL_Surface *picture = SDL_RenderReadPixels(renderer, NULL);

        if (!picture || !SDL_SaveBMP(picture, shot_path))
            fprintf(stderr, "Cannot save %s: %s\n", shot_path, SDL_GetError());
        SDL_DestroySurface(picture);
        shot_path[0] = 0;
    }
    if (kept.wanted || kept.page)
        keep_page();
    SDL_RenderPresent(renderer);
    note_pace();
    speak();
    input.released = input.taken = false;
    input.back = input.back_next;
    input.back_next = false;
    input.wheel = 0;
    input.key_count = 0;
    pointer_show(input.held ? POINTER_DOWN : entries.pointed ? POINTER_OVER : POINTER_PLAIN);
    entries.activated = -1;
    entries.step = 0;
    entries.moved = entries.pointed = false;
    memcpy(entries.last, entries.places, sizeof entries.last);
    entries.last_count = entries.count;
    if (entries.focus >= entries.count)
        entries.focus = entries.count - 1;
    return reacted || motion.stirring;
}

static int glyph_of(int codepoint)
{
    if (codepoint >= 32 && codepoint < 32 + ASCII)
        return codepoint - 32;
    if (codepoint >= 160 && codepoint < 160 + LATIN)
        return ASCII + codepoint - 160;
    for (int i = 0; i < EXTRAS; i++)
        if (extras[i] == codepoint)
            return ASCII + LATIN + i;
    return '?' - 32;
}

/* How much closer two letters stand, in units of the font. Kept, because the font takes long to say. */
static int kerning(int before, int after)
{
    enum { UNKNOWN = INT16_MIN };
    static int16_t *known;
    int16_t *pair;

    if (!known) {
        known = malloc(sizeof *known * GLYPHS * GLYPHS);
        for (int i = 0; known && i < GLYPHS * GLYPHS; i++)
            known[i] = UNKNOWN;
    }
    if (!known)
        return 0;
    pair = known + glyph_of(before) * GLYPHS + glyph_of(after);
    if (*pair == UNKNOWN)
        *pair = (int16_t)stbtt_GetCodepointKernAdvance(&face, before, after);
    return *pair;
}

/* Pixels of the window, before the surface. Draws the letters, the dark around them, or with neither only measures. */
typedef enum { MEASURE, AROUND, LETTERS } Pen;
static float write_run(const Font *font, float x, float baseline, Pen pen, SDL_FColor colour, const char *text, size_t length)
{
    const float start = x, k = stbtt_ScaleForMappingEmToPixels(&face, font->size * scale);
    const char *at = text;
    int before = 0;

    while (length) {
        const int codepoint = (int)SDL_StepUTF8(&at, &length);
        const float out = pen == AROUND ? (float)rim : 0;
        stbtt_aligned_quad q;
        float y = baseline;
        int first;

        if (!codepoint)
            break;
        /* A Mac may write an accent in a path as a letter of its own, which the font does not have. */
        if (codepoint >= 0x300 && codepoint < 0x370)
            continue;
        if (before)
            x += k * kerning(before, codepoint);
        stbtt_GetPackedQuad(font->glyphs, atlas_w, atlas_h / 2, glyph_of(codepoint), &x, &y, &q, 0);
        before = codepoint;
        if (pen == MEASURE || q.x1 <= q.x0)
            continue;
        need(atlas, false, 4, 6);
        first = vertex_count;
        for (int i = 0; i < 4; i++) {
            const float sx = i & 1 ? 1.0f : -1.0f, sy = i & 2 ? 1.0f : -1.0f;

            corner(((i & 1 ? q.x1 : q.x0) + sx * out) / scale, ((i & 2 ? q.y1 : q.y0) + sy * out) / scale, colour,
                   (i & 1 ? q.s1 : q.s0) + sx * out / atlas_w, (i & 2 ? q.t1 : q.t0) / 2 + sy * out / atlas_h + (pen == AROUND ? 0.5f : 0));
        }
        quad(first, first + 1, first + 2, first + 3);
    }
    return x - start;
}

static float width_of(UiFont font, const char *text, size_t length)
{
    return write_run(&fonts[font], 0, 0, MEASURE, plain, text, length) / scale;
}

float ui_text_width(UiFont font, const char *text)
{
    return width_of(font, text, strlen(text));
}

/* Letters stand on the middle of a line as they do in every program: with the room above and below them. */
static void write_line(UiFont font, float x, float middle, UiInk ink, const char *text, size_t length)
{
    static const SDL_FColor dark = { 0.045f, 0.012f, 0.075f, 0.94f };
    const float baseline = middle * scale - fonts[font].line / 2 + fonts[font].ascent, y = surface->level ? roundf(baseline) : baseline;

    /* On wood there is nothing dark around them. */
    if (ink != INK_BURNT) {
        write_run(&fonts[font], x * scale, y + 2 * scale, AROUND, seen((SDL_FColor){ 0, 0, 0, 0.45f * inks[ink].a }, 1), text, length);
        write_run(&fonts[font], x * scale, y, AROUND, seen(dark, inks[ink].a), text, length);
    }
    write_run(&fonts[font], x * scale, y, LETTERS, seen(inks[ink], 1), text, length);
}

float ui_text(UiFont font, float x, float middle, UiAlign align, UiInk ink, const char *text)
{
    const float w = ui_text_width(font, text);

    write_line(font, x - (align == ALIGN_RIGHT ? w : align == ALIGN_MIDDLE ? w / 2 : 0), middle, ink, text, strlen(text));
    return w;
}

float ui_text_in(UiFont font, float x, float middle, float w, UiAlign align, UiInk ink, const char *text)
{
    const float whole = ui_text_width(font, text);

    if (whole <= w)
        return ui_text(font, x, middle, align, ink, text);
    ui_push(x, middle, w / whole, 0, 1);
    ui_text(font, 0, 0, align, ink, text);
    ui_pop();
    return w;
}

float ui_font_size(UiFont font)
{
    return fonts[font].size;
}

/* How much of a word that is too long for a line, such as a path, fits into it: to the last slash, if there is one. */
static size_t piece_of(UiFont font, const char *word, size_t length, float w)
{
    size_t fits = 0, slash = 0;

    for (size_t i = 1; i < length && width_of(font, word, i) <= w; i++) {
        /* Not in the middle of a letter */
        if (((unsigned char)word[i] & 0xC0) == 0x80)
            continue;
        fits = i;
        if (word[i - 1] == '/' || word[i - 1] == '\\')
            slash = i;
    }
    return slash ? slash : fits ? fits : length;
}

float ui_paragraph(UiFont font, float x, float y, float w, UiInk ink, const char *text)
{
    const float line = fonts[font].size * 1.5f, start = y;

    while (*text) {
        size_t fits = 0, length = 0;

        /* Up to the last space that still fits */
        for (;;) {
            const size_t word = strcspn(text + length, " \n");

            if (fits && width_of(font, text, length + word) > w)
                break;
            length += word;
            fits = length;
            if (text[length] != ' ')
                break;
            length++;
        }
        if (width_of(font, text, fits) > w)
            fits = piece_of(font, text, fits, w);
        if (ink < INK_COUNT)
            write_line(font, x, y + line / 2, ink, text, fits);
        y += line;
        text += fits;
        if (*text == ' ' || *text == '\n')
            text++;
    }
    return y - start;
}

static void draw_part(const float place[4], float x, float y, float w, float h, SDL_FColor tint, bool adds)
{
    int first;

    need(kit, adds, 4, 6);
    first = vertex_count;
    for (int i = 0; i < 4; i++)
        corner(x + (i & 1 ? w : 0), y + (i & 2 ? h : 0), tint, (place[0] + (i & 1 ? place[2] : 0)) / KIT_W, (place[1] + (i & 2 ? place[3] : 0)) / KIT_H);
    quad(first, first + 1, first + 2, first + 3);
}

void ui_part_as(KitPart part, float x, float y, float size, float degrees, SDL_FColor tint)
{
    const float w = kit_places[part][2], h = kit_places[part][3];

    ui_push(x, y, 1, degrees, 1);
    /* A negative size is the part seen in a mirror. */
    draw_part(kit_places[part], -w * size / 2, -h * fabsf(size) / 2, w * size, h * fabsf(size), seen(tint, 1), false);
    ui_pop();
}

void ui_part(KitPart part, float x, float y, float size)
{
    ui_part_as(part, x, y, size, 0, plain);
}

static void draw_around(SDL_Texture *picture, float x, float y, float w, float h)
{
    const SDL_FColor tint = seen(plain, 1);
    int first;

    need(picture, false, 4, 6);
    first = vertex_count;
    for (int i = 0; i < 4; i++)
        corner(x + (i & 1 ? w : -w) / 2, y + (i & 2 ? h : -h) / 2, tint, (float)(i & 1), (float)(i >> 1));
    quad(first, first + 1, first + 2, first + 3);
}

void ui_logo(float x, float y)
{
    draw_around(logo, x, y, 860, 570);
}

void ui_discord(float x, float y, float side)
{
    const float ring = kit_places[KIT_RING][2], hole = 0.70f;

    /* The logo stays as it is, only the ring is ours. */
    draw_around(discord, x, y, side * hole, side * hole);
    ui_part(KIT_RING, x, y, side / ring);
}

void ui_wide_part(KitPart part, float x, float y, float w, float size, SDL_FColor tint)
{
    const float *place = kit_places[part], h = place[3] * size;
    /* As much of both ends as is round stays as it is. */
    const float end = SDL_min(place[3] * 0.62f, place[2] / 2 - 1), ends = SDL_min(end * size, w / 2);

    for (int i = 0; i < 3; i++) {
        const float cut[4] = { place[0] + (i == 0 ? 0 : i == 1 ? end : place[2] - end), place[1], i == 1 ? place[2] - 2 * end : end, place[3] };

        draw_part(cut, x - w / 2 + (i == 0 ? 0 : i == 1 ? ends : w - ends), y - h / 2, i == 1 ? w - 2 * ends : ends, h, seen(tint, 1), false);
    }
}

void ui_glow(float x, float y, float w, float h, float strength)
{
    const float breath = strength * (0.90f + 0.10f * sinf(motion.now * 3.1f));

    for (int layer = 0; layer < 2; layer++) {
        const float reach_x = w * (layer ? 0.36f : 0.56f), reach_y = h * (layer ? 0.62f : 1.05f);
        const SDL_FColor colour = seen(layer ? (SDL_FColor){ 0.92f, 0.60f, 1, 0.40f } : (SDL_FColor){ 0.62f, 0.22f, 1, 0.92f }, breath);
        int first;

        need(spot, layer == 1, 4, 6);
        first = vertex_count;
        for (int i = 0; i < 4; i++)
            corner(x + (i & 1 ? reach_x : -reach_x), y + (i & 2 ? reach_y : -reach_y), layer ? (SDL_FColor){ colour.r, colour.g, colour.b, 0 } : colour,
                   (float)(i & 1), (float)(i >> 1));
        quad(first, first + 1, first + 2, first + 3);
    }
    motion.stirring |= strength > 0 && !ui_moves();
}

void ui_spot(float x, float y, float w, float h, SDL_FColor colour, bool adds)
{
    const SDL_FColor there = seen(colour, 1);
    int first;

    need(spot, adds, 4, 6);
    first = vertex_count;
    for (int i = 0; i < 4; i++)
        corner(x + (i & 1 ? w : -w) / 2, y + (i & 2 ? h : -h) / 2, adds ? (SDL_FColor){ there.r, there.g, there.b, 0 } : there,
               (float)(i & 1), (float)(i >> 1));
    quad(first, first + 1, first + 2, first + 3);
}

SDL_Texture *ui_picture(SDL_Surface *surface)
{
    SDL_Texture *texture;

    SDL_PremultiplySurfaceAlpha(surface, false);
    texture = SDL_CreateTextureFromSurface(renderer, surface);
    SDL_DestroySurface(surface);
    return texture;
}

void ui_picture_draw(SDL_Texture *picture, float x, float y, float w, float h, float u0, float u1)
{
    int first;

    if (!picture || u1 <= u0)
        return;
    need(picture, false, 4, 6);
    first = vertex_count;
    for (int i = 0; i < 4; i++)
        corner(x + w * (i & 1 ? u1 : u0), y + (i & 2 ? h : 0), seen(plain, 1), i & 1 ? u1 : u0, (float)(i >> 1));
    quad(first, first + 1, first + 2, first + 3);
}

void ui_shadow(float x, float y, float w, float h, float strength, float soft)
{
    const SDL_FColor solid = seen((SDL_FColor){ 0, 0, 0, strength }, 1), clear = { 0 };
    int at;

    need(atlas, false, 8, 30);
    at = vertex_count;
    for (int i = 0; i < 8; i++) {
        const float away = i < 4 ? 0 : soft;

        corner(x + (i & 1 ? w + away : -away), y + (i & 2 ? h + away : -away), i < 4 ? solid : clear, solid_at.x, solid_at.y);
    }
    quad(at, at + 1, at + 2, at + 3);
    quad(at + 4, at + 5, at, at + 1);
    quad(at + 2, at + 3, at + 6, at + 7);
    quad(at + 4, at, at + 6, at + 2);
    quad(at + 1, at + 5, at + 3, at + 7);
}

/* The outline of a crooked box, clockwise from the top left. */
enum { MOST_POINTS = 160 };
typedef struct { float x, y, out_x, out_y; } Point;

static int crooked(Point *points, float x, float y, float w, float h, int seed)
{
    const float corners[5][2] = { { x, y }, { x + w, y }, { x + w, y + h }, { x, y + h }, { x, y } };
    int count = 0;

    for (int side = 0; side < 4; side++) {
        const float dx = corners[side + 1][0] - corners[side][0], dy = corners[side + 1][1] - corners[side][1];
        const float length = fabsf(dx) + fabsf(dy), ax = dx / length, ay = dy / length;
        const int parts = SDL_clamp((int)(length / 54), 2, MOST_POINTS / 4 - 1);

        for (int i = 0; i < parts && count < MOST_POINTS; i++) {
            const int id = 64 * side + i;
            const float along = (i + (i ? 0.6f * (speck(id, seed) - 0.5f) : 0)) / parts * length;
            /* The corners stick out, the sides go in and out. */
            const float off = i ? 9.5f * (speck(id, seed + 1) - 0.5f) : 4 + 5 * speck(id, seed + 2);
            const float back = i ? 0 : 4 + 5 * speck(id, seed + 3);

            points[count++] = (Point){ corners[side][0] + ax * (along - back) + ay * off, corners[side][1] + ay * (along - back) - ax * off, 0, 0 };
        }
    }
    for (int i = 0; i < count; i++) {
        const Point *a = &points[(i + count - 1) % count], *b = &points[(i + 1) % count];
        const float length = hypotf(b->x - a->x, b->y - a->y) + 0.001f;

        points[i].out_x = (b->y - a->y) / length;
        points[i].out_y = -(b->x - a->x) / length;
    }
    return count;
}

/* A closed band along the outline, from `from` to `to` pixels outwards, each side with a colour of its own. Bands with
 * the same seed are thick and thin at the same places, so that they fit together. */
static void band(const Point *points, int count, float from, float to, int seed, SDL_FColor inner, SDL_FColor outer)
{
    int first;

    need(atlas, false, 2 * count, 6 * count);
    first = vertex_count;
    for (int i = 0; i < count; i++) {
        const float thick = seed ? 0.62f + 0.80f * speck(i, seed) : 1;

        corner(points[i].x + points[i].out_x * from * thick, points[i].y + points[i].out_y * from * thick, inner, solid_at.x, solid_at.y);
        corner(points[i].x + points[i].out_x * to * thick, points[i].y + points[i].out_y * to * thick, outer, solid_at.x, solid_at.y);
    }
    for (int i = 0; i < count; i++) {
        const int a = first + 2 * i, b = first + 2 * ((i + 1) % count);

        quad(a, a + 1, b, b + 1);
    }
}

void ui_box(float x, float y, float w, float h, UiEdge edge, int seed)
{
    static const SDL_FColor clear = { 0 };
    Point points[MOST_POINTS];
    const int count = crooked(points, x, y, w, h, seed * 7919);
    const float soft = 1.1f / scale;
    const SDL_FColor colour = edges[edge], leather = seen((SDL_FColor){ 1, 1, 1, 0.94f }, 1);
    const SDL_FColor bright = seen(colour, 1), shade = seen((SDL_FColor){ colour.r * 0.66f, colour.g * 0.60f, colour.b * 0.74f, 1 }, 1);
    const SDL_FColor dark = seen((SDL_FColor){ 0.03f, 0.005f, 0.05f, 0.85f }, 1);
    /* A piece of the leather of the size of the box, each from another place. */
    const float wide = SDL_max(1280.0f, w + 60), high = wide * 0.75f, from_x = 0.02f + (0.96f - w / wide) * speck(1, seed), from_y = 0.02f + (0.96f - h / high) * speck(2, seed);
    int middle;

    ui_shadow(x + 6, y + 12, w - 12, h, 0.42f, 34);
    need(panel, false, count + 1, 3 * count);
    middle = corner(x + w / 2, y + h / 2, leather, from_x + w / 2 / wide, from_y + h / 2 / high);
    for (int i = 0; i < count; i++) {
        corner(points[i].x, points[i].y, leather, from_x + (points[i].x - x) / wide, from_y + (points[i].y - y) / high);
        indices[index_count++] = middle;
        indices[index_count++] = middle + 1 + i;
        indices[index_count++] = middle + 1 + (i + 1) % count;
    }
    /* Darker towards the edge, then the edge itself: a dark line, and a bright one that is thicker and thinner. */
    band(points, count, -54, 0, 0, clear, seen((SDL_FColor){ 0.01f, 0, 0.02f, 0.62f }, 1));
    band(points, count, -8.5f, 0, seed + 9, dark, dark);
    band(points, count, 0, 9, seed + 9, dark, dark);
    band(points, count, 9, 9 + soft, seed + 9, dark, clear);
    band(points, count, -4.6f - soft, -4.6f, seed + 9, clear, shade);
    band(points, count, -4.6f, 0, seed + 9, shade, bright);
    band(points, count, 0, 4.4f, seed + 9, bright, bright);
    band(points, count, 4.4f, 4.4f + soft, seed + 9, bright, clear);
}

/* A part of a ring, whose light goes from `begin` on clockwise. */
static void arc(float x, float y, float inner, float outer, float begin, float length, SDL_FColor first_colour, SDL_FColor last_colour)
{
    const int parts = SDL_max(2, (int)(fabsf(length) * 14));
    int first;

    need(atlas, false, 4 * (parts + 1), 18 * parts);
    first = vertex_count;
    for (int i = 0; i <= parts; i++) {
        const float t = (float)i / parts, a = begin + t * length, c = sinf(a), s = -cosf(a), soft = 1.1f / scale;
        const SDL_FColor colour = {
            first_colour.r + t * (last_colour.r - first_colour.r), first_colour.g + t * (last_colour.g - first_colour.g),
            first_colour.b + t * (last_colour.b - first_colour.b), first_colour.a + t * (last_colour.a - first_colour.a)
        };
        const float reaches[4] = { inner - soft, inner, outer, outer + soft };

        for (int k = 0; k < 4; k++)
            corner(x + c * reaches[k], y + s * reaches[k], k == 0 || k == 3 ? (SDL_FColor){ 0 } : colour, solid_at.x, solid_at.y);
        for (int k = 0; i && k < 3; k++) {
            const int now = first + 4 * i + k;

            quad(now - 4, now - 3, now, now + 1);
        }
    }
}

void ui_ring(float x, float y, float size, float done)
{
    const float r = size / 200;

    ui_part(KIT_RING, x, y, r);
    if (done > 0) {
        const float turn = SDL_min(done, 1.0f) * 2 * PI;

        arc(x, y, 72 * r, 88 * r, 0, turn, seen((SDL_FColor){ 0.10f, 0.62f, 0.10f, 1 }, 1), seen((SDL_FColor){ 0.72f, 1, 0.30f, 1 }, 1));
        arc(x, y, 78 * r, 81 * r, 0, turn, seen((SDL_FColor){ 0.5f, 1, 0.4f, 0.1f }, 1), seen((SDL_FColor){ 1, 1, 0.9f, 0.9f }, 1));
        ui_glow(x + sinf(turn) * 80 * r, y - cosf(turn) * 80 * r, 60 * r, 34 * r, 0.8f);
    }
}

void ui_bar(float x, float y, float w, float done)
{
    const float inside = w - 40, reach = inside * SDL_clamp(done, 0.0f, 1.0f);

    ui_wide_part(KIT_BAR, x, y, w, 1, plain);
    if (reach > 4) {
        const SDL_FColor from = seen((SDL_FColor){ 0.12f, 0.62f, 0.10f, 1 }, 1), to = seen((SDL_FColor){ 0.70f, 1, 0.28f, 1 }, 1);
        int first;

        need(atlas, false, 4, 6);
        first = vertex_count;
        for (int i = 0; i < 4; i++)
            corner(x - inside / 2 + (i & 1 ? reach : 0), y + (i & 2 ? 9 : -9), i & 1 ? to : from, solid_at.x, solid_at.y);
        quad(first, first + 1, first + 2, first + 3);
        ui_glow(x - inside / 2 + reach, y, 60, 30, 0.7f);
    }
}

void ui_line(float x0, float y0, float x1, float y1, float width, UiInk ink)
{
    const float length = hypotf(x1 - x0, y1 - y0) + 0.001f, nx = -(y1 - y0) / length, ny = (x1 - x0) / length, soft = 1.1f / scale;
    const float reaches[4] = { -width / 2 - soft, -width / 2, width / 2, width / 2 + soft };
    int first;

    need(atlas, false, 8, 18);
    first = vertex_count;
    for (int i = 0; i < 8; i++)
        corner((i < 4 ? x0 : x1) + nx * reaches[i % 4], (i < 4 ? y0 : y1) + ny * reaches[i % 4],
               i % 4 == 0 || i % 4 == 3 ? (SDL_FColor){ 0 } : seen(inks[ink], 1), solid_at.x, solid_at.y);
    for (int k = 0; k < 3; k++)
        quad(first + k, first + k + 1, first + 4 + k, first + 5 + k);
}

void ui_band(float top, float bottom, bool moves)
{
    float unused;

    through(surface->to, 0, top, &unused, &entries.band_top);
    through(surface->to, 0, bottom, &unused, &entries.band_bottom);
    if (moves && !entries.keyed)
        entries.moved = true;
}

bool ui_pointed(float x, float y, float w, float h, bool *clicked)
{
    const bool over = !entries.disabled && inside(input.x, input.y, x, y, w, h);

    *clicked = !entries.disabled && input.released && !input.taken && inside(input.down_x, input.down_y, x, y, w, h)
               && inside(input.up_x, input.up_y, x, y, w, h);
    input.taken |= *clicked;
    entries.pointed |= over;
    return over;
}

bool ui_back_area(float x, float y, float w, float h, bool *down)
{
    bool clicked;
    const bool over = ui_pointed(x, y, w, h, &clicked);
    float end_x, end_y;

    *down = over && input.held && inside(input.down_x, input.down_y, x, y, w, h);
    input.back_next |= clicked;
    if (!entries.disabled) {
        through(surface->to, x, y, &input.back_area[0], &input.back_area[1]);
        through(surface->to, x + w, y + h, &end_x, &end_y);
        input.back_area[2] = end_x - input.back_area[0];
        input.back_area[3] = end_y - input.back_area[1];
    }
    return over && !input.with_pad;
}

bool ui_pulled(float x, float y, float w, float h, float *at)
{
    const float px = input.held ? input.x : input.up_x, py = input.held ? input.y : input.up_y;
    const bool mine = !entries.disabled && (input.held || (input.released && !input.taken)) && inside(input.down_x, input.down_y, x, y, w, h);
    float along, unused;

    input.pulling = mine && input.held;
    entries.pointed |= mine || (!entries.disabled && inside(input.x, input.y, x, y, w, h));
    /* Both are negative while the pointer is outside the window. */
    if (!mine || (px < 0 && py < 0))
        return false;
    input.taken |= input.released;
    through(surface->back, px, py, &along, &unused);
    *at = SDL_clamp((along - x) / w, 0.0f, 1.0f);
    return true;
}

/* How far left or right is held on anything there is, from -1 to 1. */
static float held_aside(void)
{
    const bool *keys = SDL_GetKeyboardState(NULL);
    float aside = (float)keys[SDL_SCANCODE_RIGHT] - (float)keys[SDL_SCANCODE_LEFT];
    int count = 0;
    SDL_JoystickID *ids = SDL_GetGamepads(&count);

    for (int i = 0; i < count; i++) {
        SDL_Gamepad *pad = SDL_GetGamepadFromID(ids[i]);
        const float x = SDL_GetGamepadAxis(pad, SDL_GAMEPAD_AXIS_LEFTX) / 32767.0f, y = SDL_GetGamepadAxis(pad, SDL_GAMEPAD_AXIS_LEFTY) / 32767.0f;
        const float rest = 0.2f, tilt = SDL_max(0.0f, fabsf(x) - rest) / (1 - rest);

        aside += (float)SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_DPAD_RIGHT) - (float)SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_DPAD_LEFT);
        /* Up and down lead away from here, and no thumb goes there quite straight. */
        if (fabsf(x) > fabsf(y))
            aside += x < 0 ? -tilt : tilt;
    }
    SDL_free(ids);
    return SDL_clamp(aside, -1.0f, 1.0f);
}

float ui_nudged(const UiTouch *touch)
{
    static bool goes_on;
    const float held = touch->hot ? held_aside() : 0;
    /* The frame before the first one may be long ago. */
    const float step = goes_on ? motion.step : SDL_min(motion.step, 1 / 60.0f);

    goes_on = held != 0;
    motion.stirring |= goes_on;
    if (touch->step)
        says = -1;
    /* Pressed and let go again between two frames. */
    return goes_on ? held * step : 0.04f * (float)touch->step;
}

/* `over` is where the pointer is, `from` and `to` where the button went down and up. */
static UiTouch entry(Place place, bool over, bool from, bool to, const char *label)
{
    UiTouch touch = { .x = -1, .y = -1 };
    int id;

    if (entries.disabled || entries.count == MOST_ENTRIES)
        return touch;
    id = entries.count++;
    entries.places[id] = place;
    if (over && entries.moved && !input.pulling) {
        entries.focus = id;
        entries.keyed = false;
    }
    if (input.wanted[0] && !strcmp(input.wanted, label)) {
        input.wanted[0] = 0;
        entries.focus = id;
        touch.chosen = true;
    }
    touch.hot = entries.focus == id;
    touch.keyed = touch.hot && entries.keyed;
    if (touch.hot) {
        touch.step = entries.step;
        touch.chosen |= entries.activated == id;
    }
    entries.pointed |= over;
    /* One click chooses one entry only: a page it opens may have another under the pointer. */
    if (input.released && !input.taken && from && to) {
        input.taken = true;
        entries.focus = id;
        touch.hot = touch.chosen = true;
        touch.x = input.up_x;
        touch.y = input.up_y;
    }
    if (touch.chosen || touch.step)
        ui_says(place.sides ? SOUND_CHANGE : SOUND_SELECT);
    return touch;
}

UiTouch ui_touch(float x, float y, float w, float h, const char *label, bool sides)
{
    Place place = { .sides = sides };
    float end_x, end_y;
    UiTouch touch;

    through(surface->to, x, y, &place.x, &place.y);
    through(surface->to, x + w, y + h, &end_x, &end_y);
    place.w = end_x - place.x;
    place.h = end_y - place.y;
    touch = entry(place, inside(input.x, input.y, x, y, w, h), inside(input.down_x, input.down_y, x, y, w, h),
                  inside(input.up_x, input.up_y, x, y, w, h), label);
    if (touch.x >= 0) {
        through(surface->back, touch.x, touch.y, &touch.x, &touch.y);
        touch.x -= x;
        touch.y -= y;
    }
    return touch;
}

UiTouch ui_thing(SceneThing thing, const char *label)
{
    static const float gate[4] = SCENE_GATE;
    const Place place = { gate[0] - gate[2], gate[1] - gate[3], 2 * gate[2], 2 * gate[3], false };
    const UiTouch touch = entry(place, scene_thing_at(&scene, input.x, input.y) == thing, scene_thing_at(&scene, input.down_x, input.down_y) == thing,
                                scene_thing_at(&scene, input.up_x, input.up_y) == thing, label);

    if (touch.hot)
        motion.thing = thing;
    return touch;
}
