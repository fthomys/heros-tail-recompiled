#include "key_art.h"

#include <math.h>
#include <string.h>

#include <SDL3/SDL_keyboard.h>
#include <SDL3/SDL_stdinc.h>

#include "keys.h"

typedef struct { uint32_t *pixels; int side; float unit; const KeyArtSource *source; } Canvas;

static float mixed(float from, float to, float part)
{
    return from + (to - from) * part;
}

/* Lays a colour over a pixel. `alpha` also makes the picture solid there. */
static void lay(uint32_t *pixel, const float color[3], float alpha)
{
    const float below = (float)(*pixel >> 24) / 255, solid = alpha + below * (1 - alpha);
    uint32_t out = (uint32_t)(solid * 255 + 0.5f) << 24;

    if (alpha <= 0)
        return;
    for (int i = 0; i < 3; i++) {
        const int shift = 16 - 8 * i;
        const float before = (float)(*pixel >> shift & 0xFF);

        out |= (uint32_t)SDL_clamp((color[i] * alpha + before * below * (1 - alpha)) / solid + 0.5f, 0.0f, 255.0f) << shift;
    }
    *pixel = out;
}

static void lay_grey(uint32_t *pixel, float grey, float alpha)
{
    lay(pixel, (const float[3]){ grey, grey, grey }, alpha);
}

/* How far a point is outside of a rectangle with round corners; below 0 it is inside. */
static float outside(float x, float y, float w, float h, float round)
{
    const float dx = fabsf(x) - w / 2 + round, dy = fabsf(y) - h / 2 + round;

    return SDL_min(SDL_max(dx, dy), 0.0f) + hypotf(SDL_max(dx, 0.0f), SDL_max(dy, 0.0f)) - round;
}

/* 1 inside, 0 outside, and soft over a pixel between them. */
static float cover(float distance)
{
    return SDL_clamp(0.5f - distance, 0.0f, 1.0f);
}

/* A picture between its pixels, x and y counted in them. */
static void sample(const uint32_t *picture, uint32_t width, uint32_t height, float x, float y, float out[4])
{
    const float u = SDL_clamp(x - 0.5f, 0.0f, (float)width - 1.001f), v = SDL_clamp(y - 0.5f, 0.0f, (float)height - 1.001f);
    const uint32_t left = (uint32_t)u, top = (uint32_t)v;
    const uint32_t right = SDL_min(left + 1, width - 1), bottom = SDL_min(top + 1, height - 1);

    for (int i = 0; i < 4; i++) {
        const int shift = 16 - 8 * i + (i == 3 ? 32 : 0);
        const float a = (float)(picture[top * width + left] >> shift & 0xFF), b = (float)(picture[top * width + right] >> shift & 0xFF);
        const float c = (float)(picture[bottom * width + left] >> shift & 0xFF), d = (float)(picture[bottom * width + right] >> shift & 0xFF);

        out[i] = mixed(mixed(a, b, u - (float)left), mixed(c, d, u - (float)left), v - (float)top);
    }
}

/* The stone of the disc's plate, whose rim is left out, with a dark edge and the light from above. */
static void draw_body(const Canvas *canvas, float x, float y, float w, float h, float round)
{
    enum { PLATE_LEFT = 5, PLATE_TOP = 12, PLATE_WIDTH = 22, PLATE_HEIGHT = 8 };
    const float unit = canvas->unit, edge = 1.1f * unit, rim = 1.4f * unit;

    for (int row = 0; row < canvas->side; row++)
        for (int column = 0; column < canvas->side; column++) {
            const float dx = (float)column + 0.5f - x, dy = (float)row + 0.5f - y, far = outside(dx, dy, w, h, round);
            const float inner = far + edge, light = 0.55f - 0.45f * dy / (h / 2) - 0.12f * dx / (w / 2);
            float stone[4];

            if (far > 1)
                continue;
            sample(canvas->source->plate, KEY_ART_UNITS, KEY_ART_UNITS, PLATE_LEFT + PLATE_WIDTH * (dx / w + 0.5f),
                   PLATE_TOP + PLATE_HEIGHT * (dy / h + 0.5f), stone);
            for (int i = 0; i < 3; i++) {
                stone[i] = mixed(stone[i], stone[i] * (0.55f + 1.35f * light), SDL_clamp(1 + inner / rim, 0.0f, 1.0f));
                stone[i] = mixed(stone[i], 12, SDL_clamp(inner + 0.5f, 0.0f, 1.0f));
            }
            lay(&canvas->pixels[row * canvas->side + column], stone, cover(far));
        }
}

/* Lines from point to point with round ends: a digit for the column and one for the row, past 9 come letters. */
static void draw_lines(const Canvas *canvas, const char *lines, float x, float y, float step, float thick, float grey)
{
    const size_t points = strlen(lines) / 2;
    float at[16][2];

    for (size_t i = 0; i < points && i < 16; i++)
        for (int k = 0; k < 2; k++) {
            const char sign = lines[2 * i + (size_t)k];

            at[i][k] = (k ? y : x) + (float)(sign >= 'a' ? sign - 'a' + 10 : sign - '0') * step;
        }
    for (int row = 0; row < canvas->side; row++)
        for (int column = 0; column < canvas->side; column++) {
            const float px = (float)column + 0.5f, py = (float)row + 0.5f;
            float nearest = 1e9f;

            for (size_t i = 0; i + 1 < points; i++) {
                const float *a = at[i], bx = at[i + 1][0] - a[0], by = at[i + 1][1] - a[1], length = bx * bx + by * by;
                const float t = length > 0 ? SDL_clamp(((px - a[0]) * bx + (py - a[1]) * by) / length, 0.0f, 1.0f) : 0;

                nearest = SDL_min(nearest, hypotf(px - a[0] - t * bx, py - a[1] - t * by));
            }
            lay_grey(&canvas->pixels[row * canvas->side + column], grey, cover(nearest - thick));
        }
}

/* A word in the game's font around x, y, as large as it goes in there but not larger than `most` times. */
static void draw_word(const Canvas *canvas, const char *word, float x, float y, float w, float most)
{
    const KeyArtSource *source = canvas->source;
    float wide = 0, high = 0, place[4], width, height, size;

    for (const char *at = word; *at;)
        if (source->glyph(SDL_StepUTF8(&at, NULL), place, &width, &height)) {
            wide += width;
            high = SDL_max(high, height);
        }
    if (wide <= 0)
        return;
    size = SDL_min(most * canvas->unit, w / wide);
    for (int pass = 0; pass < 9; pass++) {
        /* The dark edge comes first, from all sides. */
        const float angle = (float)pass * SDL_PI_F / 4, off = pass < 8 ? 0.8f * canvas->unit : 0;
        float left = x - wide * size / 2 + off * cosf(angle);
        /* The capitals stand a little above the middle of their line. */
        const float top = y - (high / 2 - 0.5f) * size + off * sinf(angle);

        for (const char *at = word; *at;) {
            if (!source->glyph(SDL_StepUTF8(&at, NULL), place, &width, &height))
                continue;
            for (int row = 0; row < canvas->side; row++)
                for (int column = 0; column < canvas->side; column++) {
                    const float u = ((float)column + 0.5f - left) / (width * size), v = ((float)row + 0.5f - top) / (height * size);
                    float ink[4];

                    if (u < 0 || u > 1 || v < 0 || v > 1)
                        continue;
                    sample(source->font, source->font_width, source->font_height, mixed(place[0], place[2], u) * (float)source->font_width,
                           mixed(place[1], place[3], v) * (float)source->font_height, ink);
                    lay_grey(&canvas->pixels[row * canvas->side + column], pass < 8 ? 10 : 236, ink[3] / 255);
                }
            left += width * size;
        }
    }
}

/* The mouse, with the part that is meant in the colour of the letters. */
static void draw_mouse(const Canvas *canvas, int code)
{
    const float unit = canvas->unit, middle = (float)canvas->side / 2;
    const bool wheel = code == MOUSE_WHEEL_UP || code == MOUSE_WHEEL_DOWN;
    const float w = 17 * unit, h = 23 * unit, round = 8 * unit, y = middle, buttons = y - h / 2 + 10 * unit;

    draw_body(canvas, middle, middle, w, h, round);
    for (int row = 0; row < canvas->side; row++)
        for (int column = 0; column < canvas->side; column++) {
            const float px = (float)column + 0.5f - middle, py = (float)row + 0.5f;
            const float far = outside(px, py - y, w, h, round) + 1.7f * unit;
            const float split = fabsf(px) - 0.5f * unit, end = fabsf(py - buttons) - 0.5f * unit;
            const float scroll = outside(px, py - (y - h / 2 + 6.4f * unit), 3 * unit, 6 * unit, 1.5f * unit);
            uint32_t *pixel = &canvas->pixels[row * canvas->side + column];

            if (py < buttons && ((code == MOUSE_LEFT && px < 0) || (code == MOUSE_RIGHT && px > 0)))
                lay_grey(pixel, 236, cover(SDL_max(far, py - buttons)));
            if (py < buttons)
                lay_grey(pixel, 10, SDL_min(cover(split), cover(far)));
            lay_grey(pixel, 10, SDL_min(cover(end), cover(far)));
            lay_grey(pixel, 10, cover(scroll - 0.8f * unit));
            lay_grey(pixel, code == MOUSE_MIDDLE || wheel ? 236.0f : 110.0f, cover(scroll));
        }
    if (wheel)
        draw_lines(canvas, code == MOUSE_WHEEL_UP ? "044084" : "004480", middle - 2.6f * unit, y + 3 * unit, 0.65f * unit, 0.8f * unit, 236);
    if (code == MOUSE_BACK || code == MOUSE_FORWARD)
        draw_word(canvas, code == MOUSE_BACK ? "4" : "5", middle, y + 4.5f * unit, 9 * unit, 0.6f);
}

typedef struct { int code; const char *word, *german, *lines[2]; int columns, rows; } Label;

/* What stands on the key of a real keyboard, a sign where many keyboards have one. */
static const Label labels[] = {
    { SDL_SCANCODE_SPACE, .lines = { "0204j4j2" }, .columns = 19, .rows = 5 },
    { SDL_SCANCODE_LSHIFT, .lines = { "50053539797535a550" }, .columns = 10, .rows = 9 },
    { SDL_SCANCODE_RSHIFT, .lines = { "50053539797535a550" }, .columns = 10, .rows = 9 },
    { SDL_SCANCODE_RETURN, .lines = { "a0a505", "410549" }, .columns = 10, .rows = 9 },
    { SDL_SCANCODE_KP_ENTER, .lines = { "a0a505", "410549" }, .columns = 10, .rows = 9 },
    { SDL_SCANCODE_BACKSPACE, .lines = { "a404", "400448" }, .columns = 10, .rows = 8 },
    { SDL_SCANCODE_UP, .lines = { "404a", "044084" }, .columns = 8, .rows = 10 },
    { SDL_SCANCODE_DOWN, .lines = { "404a", "064a86" }, .columns = 8, .rows = 10 },
    { SDL_SCANCODE_LEFT, .lines = { "a404", "400448" }, .columns = 10, .rows = 8 },
    { SDL_SCANCODE_RIGHT, .lines = { "04a4", "60a468" }, .columns = 10, .rows = 8 },
    { SDL_SCANCODE_TAB, "Tab" }, { SDL_SCANCODE_ESCAPE, "Esc" }, { SDL_SCANCODE_CAPSLOCK, "Caps" },
    { SDL_SCANCODE_LCTRL, "Ctrl", "Strg" }, { SDL_SCANCODE_RCTRL, "Ctrl", "Strg" },
    { SDL_SCANCODE_LALT, "Alt" }, { SDL_SCANCODE_RALT, "Alt" },
    { SDL_SCANCODE_INSERT, "Ins", "Einf" }, { SDL_SCANCODE_DELETE, "Del", "Entf" },
    { SDL_SCANCODE_HOME, "Home", "Pos1" }, { SDL_SCANCODE_END, "End", "Ende" },
    { SDL_SCANCODE_PAGEUP, "PgUp", "Bild+" }, { SDL_SCANCODE_PAGEDOWN, "PgDn", "Bild-" },
};

void key_art_make(uint32_t *pixels, int times, int code, const KeyArtSource *source, int *width, int *height)
{
    const Canvas canvas = { pixels, KEY_ART_UNITS * times, (float)times, source };
    const float unit = canvas.unit, middle = (float)canvas.side / 2;
    const Label *label = NULL;
    char name[32] = "?";
    float w;

    memset(pixels, 0, sizeof *pixels * (size_t)canvas.side * (size_t)canvas.side);
    if (code >= MOUSE_LEFT) {
        draw_mouse(&canvas, code);
        *width = 18;
        *height = 24;
        return;
    }
    for (size_t i = 0; i < SDL_arraysize(labels); i++)
        if (labels[i].code == code)
            label = &labels[i];
    if (label && label->word)
        SDL_strlcpy(name, source->german && label->german ? label->german : label->word, sizeof name);
    else if (code >= SDL_SCANCODE_KP_1 && code <= SDL_SCANCODE_KP_0)
        SDL_snprintf(name, sizeof name, "Num%d", (code - SDL_SCANCODE_KP_1 + 1) % 10);
    else if (code >= SDL_SCANCODE_1 && code <= SDL_SCANCODE_0)
        SDL_snprintf(name, sizeof name, "%d", (code - SDL_SCANCODE_1 + 1) % 10);
    else if (!label)
        SDL_strlcpy(name, SDL_GetKeyName(SDL_GetKeyFromScancode((SDL_Scancode)code, SDL_KMOD_NONE, false)), sizeof name);

    w = label && label->columns ? (float)SDL_max(label->columns + 11, 21) : SDL_utf8strlen(name) > 1 ? 31.0f : 21.0f;
    draw_body(&canvas, middle, middle, w * unit, 21 * unit, 4 * unit);
    if (label && label->columns) {
        const float x = middle - (float)label->columns * unit / 2, y = middle - (float)label->rows * unit / 2;

        for (int pass = 0; pass < 2; pass++)
            for (int i = 0; i < 2 && label->lines[i]; i++)
                draw_lines(&canvas, label->lines[i], x, y, unit, (pass ? 0.9f : 1.7f) * unit, pass ? 236 : 10);
    } else {
        draw_word(&canvas, name, middle, middle, (w - 8) * unit, 0.9f);
    }
    *width = (int)w + 1;
    *height = 22;
}
