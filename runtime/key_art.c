#include "key_art.h"

#include <math.h>
#include <string.h>

#include <SDL3/SDL_scancode.h>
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

typedef struct {
    float x, y, w, h;
    float round;                /* of the corners */
    float shoulder;             /* of the upper corner on one side: left below 0, right above */
    const float *color;         /* NULL for stone */
} Body;

/* Stone from the disc's plate, whose rim is left out, or one colour, with a dark edge and the light from above. */
static void draw_body(const Canvas *canvas, const Body *body)
{
    const float x = body->x, y = body->y, w = body->w, h = body->h;
    enum { PLATE_LEFT = 5, PLATE_TOP = 12, PLATE_WIDTH = 22, PLATE_HEIGHT = 8 };
    const float unit = canvas->unit, edge = 1.1f * unit, rim = 1.4f * unit;

    for (int row = 0; row < canvas->side; row++)
        for (int column = 0; column < canvas->side; column++) {
            const float dx = (float)column + 0.5f - x, dy = (float)row + 0.5f - y;
            const float far = outside(dx, dy, w, h, dy < 0 && dx * body->shoulder > 0 ? fabsf(body->shoulder) : body->round);
            const float inner = far + edge, light = 0.55f - 0.45f * dy / (h / 2) - 0.12f * dx / (w / 2);
            float stone[4];

            if (far > 1)
                continue;
            sample(canvas->source->plate, KEY_ART_UNITS, KEY_ART_UNITS, PLATE_LEFT + PLATE_WIDTH * (dx / w + 0.5f),
                   PLATE_TOP + PLATE_HEIGHT * (dy / h + 0.5f), stone);
            for (int i = 0; i < 3; i++) {
                stone[i] = body->color ? body->color[i] : stone[i];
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

/* The empty part of a character on one side, in pixels of the font. */
static float blank(const KeyArtSource *source, const float place[4], bool right)
{
    const int left = (int)(place[0] * (float)source->font_width), end = (int)(place[2] * (float)source->font_width);
    const int top = (int)(place[1] * (float)source->font_height), bottom = (int)(place[3] * (float)source->font_height);

    for (int i = 0; i < end - left; i++)
        for (int y = top; y < bottom; y++)
            if (source->font[y * (int)source->font_width + (right ? end - 1 - i : left + i)] >> 24 > 0x60)
                return (float)i;
    return 0;
}

/* A word in the game's font around x, y, as large as it goes in there but not larger than `most` times. */
static void draw_word(const Canvas *canvas, const char *word, float x, float y, float w, float most)
{
    const KeyArtSource *source = canvas->source;
    float wide = 0, high = 0, place[4], width, height, size, first = 0, last = 0;

    for (const char *at = word; *at;)
        if (source->glyph(SDL_StepUTF8(&at, NULL), place, &width, &height)) {
            first = wide > 0 ? first : blank(source, place, false);
            last = blank(source, place, true);
            wide += width;
            high = SDL_max(high, height);
        }
    if (wide <= 0)
        return;
    size = SDL_min(most * canvas->unit, w / wide);
    x += (last - first) * size / 2;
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
                    /* Half a pixel inside, where the next character does not shine in. */
                    sample(source->font, source->font_width, source->font_height,
                           mixed(place[0] * (float)source->font_width + 0.5f, place[2] * (float)source->font_width - 0.5f, u),
                           mixed(place[1] * (float)source->font_height + 0.5f, place[3] * (float)source->font_height - 0.5f, v), ink);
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
    const bool side = code == MOUSE_BACK || code == MOUSE_FORWARD;
    const float w = 17 * unit, h = 23 * unit, round = 8 * unit, y = middle, buttons = y - h / 2 + 10 * unit;

    /* The buttons for the thumb look out from behind the mouse. */
    for (int i = 0; side && i < 2; i++) {
        static const float lit[3] = { 250, 250, 250 }, dark[3] = { 95, 95, 95 };

        draw_body(canvas, &(Body){ .x = middle - w / 2, .y = y + (i ? 4.6f : -2.6f) * unit, .w = 7 * unit, .h = 6.6f * unit,
                                   .round = 2.4f * unit, .color = (code == MOUSE_BACK) == i ? lit : dark });
    }
    draw_body(canvas, &(Body){ .x = middle, .y = middle, .w = w, .h = h, .round = round });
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

/* Lines first dark and wide, then light. */
static void draw_sign(const Canvas *canvas, const char *const lines[2], int columns, int rows)
{
    const float unit = canvas->unit, middle = (float)canvas->side / 2;
    const float x = middle - (float)columns * unit / 2, y = middle - (float)rows * unit / 2;

    for (int pass = 0; pass < 2; pass++)
        for (int i = 0; i < 2 && lines[i]; i++)
            draw_lines(canvas, lines[i], x, y, unit, (pass ? 0.9f : 1.7f) * unit, pass ? 236 : 10);
}

/* What stands on a button and its shape: round, or that of a shoulder button or trigger on one side. */
static const struct { const char *word, *lines[2]; int columns, rows, w, h, shoulder; } buttons[] = {
    [ART_LB - BUTTON_ART] = { "LB", .w = 27, .h = 17, .shoulder = -8 },
    [ART_RB - BUTTON_ART] = { "RB", .w = 27, .h = 17, .shoulder = 8 },
    [ART_LT - BUTTON_ART] = { "LT", .w = 27, .h = 22, .shoulder = -10 },
    [ART_RT - BUTTON_ART] = { "RT", .w = 27, .h = 22, .shoulder = 10 },
    /* Two windows, one behind the other. */
    [ART_VIEW - BUTTON_ART] = { .lines = { "0060650500", "939838" }, .columns = 9, .rows = 8, .w = 22, .h = 22 },
    [ART_SWITCH_A - BUTTON_ART] = { "A", .w = 21, .h = 21 },
    [ART_SWITCH_B - BUTTON_ART] = { "B", .w = 21, .h = 21 },
    [ART_SWITCH_X - BUTTON_ART] = { "X", .w = 21, .h = 21 },
    [ART_SWITCH_Y - BUTTON_ART] = { "Y", .w = 21, .h = 21 },
    [ART_SWITCH_L - BUTTON_ART] = { "L", .w = 25, .h = 17, .shoulder = -8 },
    [ART_SWITCH_R - BUTTON_ART] = { "R", .w = 25, .h = 17, .shoulder = 8 },
    [ART_SWITCH_ZL - BUTTON_ART] = { "ZL", .w = 27, .h = 22, .shoulder = -10 },
    [ART_SWITCH_ZR - BUTTON_ART] = { "ZR", .w = 27, .h = 22, .shoulder = 10 },
    [ART_SWITCH_MINUS - BUTTON_ART] = { .lines = { "0080" }, .columns = 8, .rows = 0, .w = 21, .h = 21 },
    [ART_SELECT - BUTTON_ART] = { "Select", .w = 31, .h = 15 },
    [ART_SHARE - BUTTON_ART] = { "Share", .w = 31, .h = 15 },
    [ART_CREATE - BUTTON_ART] = { "Create", .w = 31, .h = 15 },
};

static void draw_button(const Canvas *canvas, int code, int *width, int *height)
{
    static const float graphite[3] = { 62, 64, 72 };
    const float unit = canvas->unit, middle = (float)canvas->side / 2;
    const int i = code - BUTTON_ART, w = buttons[i].w, h = buttons[i].h;

    draw_body(canvas, &(Body){ .x = middle, .y = middle, .w = (float)w * unit, .h = (float)h * unit, .color = graphite,
                               .round = (buttons[i].shoulder ? 4 : (float)h / 2) * unit, .shoulder = (float)buttons[i].shoulder * unit });
    if (buttons[i].word)
        draw_word(canvas, buttons[i].word, middle, middle, (float)(w - 8) * unit, 0.75f);
    else
        draw_sign(canvas, buttons[i].lines, buttons[i].columns, buttons[i].rows);
    *width = w + 1;
    *height = h + 1;
}

void key_art_make(uint32_t *pixels, int times, int code, const KeyArtSource *source, int *width, int *height)
{
    const Canvas canvas = { pixels, KEY_ART_UNITS * times, (float)times, source };
    const float unit = canvas.unit, middle = (float)canvas.side / 2;
    const Label *label = NULL;
    char name[32] = "?";
    float w;

    memset(pixels, 0, sizeof *pixels * (size_t)canvas.side * (size_t)canvas.side);
    if (code >= BUTTON_ART) {
        draw_button(&canvas, code, width, height);
        return;
    }
    if (code >= MOUSE_LEFT) {
        draw_mouse(&canvas, code);
        *width = code == MOUSE_BACK || code == MOUSE_FORWARD ? 26 : 18;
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
        source->key_name(code, name, sizeof name);

    w = label && label->columns ? (float)SDL_max(label->columns + 11, 21) : SDL_utf8strlen(name) > 1 ? 31.0f : 21.0f;
    draw_body(&canvas, &(Body){ .x = middle, .y = middle, .w = w * unit, .h = 21 * unit, .round = 4 * unit });
    if (label && label->columns)
        draw_sign(&canvas, label->lines, label->columns, label->rows);
    else
        draw_word(&canvas, name, middle, middle, (w - 8) * unit, 0.9f);
    *width = (int)w + 1;
    *height = 22;
}
