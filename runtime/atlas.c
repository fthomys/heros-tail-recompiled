#include "atlas.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#include "controls.h"
#include "engine.h"
#include "recomp_types.h"

/* docs/game-notes/menus.md */
enum {
    PAGE_NUMBER = 0x16C, PAGE_PARTS = 0x178, PAGE_COUNT = 0x17C, PAGE_MODE = 0x1A4,
    PART_FLAGS = 0x3C, PART_HIDDEN = 0x40, PART_TEXT = 0x28C, PART_STATE = 0x2D8, PART_STANDS = 4, PART_ABOUT = 0x300,
    ABOUT_NUMBER = 0x14,

    MAP_FLAGS = 0xB4, MAP_FOLLOWS_POINTS = 4, MAP_ZOOM = 0x2D8, MAP_X = 0x2DC, MAP_Z = 0x2E4
};

/* What the game's own texts say about themselves. */
static const struct { uint32_t text; MenuAct act; } labels[] = {
    { 0x2800085B, MENU_BACK }, { 0x280001EE, MENU_BACK }, { 0x2800021F, MENU_BACK },
    { 0x2800085E, MENU_CONFIRM }, { 0x280001B5, MENU_CONFIRM }, { 0x280004CE, MENU_CONFIRM },
    { 0x2800085D, MENU_STATUS }, { 0x2800085C, MENU_TASKS },
    { 0x280005AA, MENU_PAGE_BEFORE }, { 0x280005AD, MENU_PAGE_BEFORE },
    { 0x280005AB, MENU_PAGE_NEXT }, { 0x280005AC, MENU_PAGE_NEXT }
};

static bool holds;
static float held_x, held_y;

static bool listing(void)
{
    static int wanted = -1;

    if (wanted < 0)
        wanted = getenv("HT_MENUS") != NULL;
    return wanted;
}

/* HT_MENUS=1 writes down every page with its parts. */
static void list(const MenuAddresses *game, uint32_t page, uint32_t parts, uint32_t count)
{
    static uint32_t last_sum;
    uint32_t sum = page + MEM32(page + PAGE_NUMBER);

    for (uint32_t i = 0; i < count; i++) {
        const uint32_t part = MEM32(parts + 4 * i);

        sum = sum * 31 + MEM32(part + PART_FLAGS) * 7 + MEM32(part + PART_TEXT) + MEM32(part + PART_STATE) * 131;
    }
    if (sum == last_sum)
        return;
    last_sum = sum;
    fprintf(stderr, "[PAGE] %08X, mode %u\n", MEM32(page + PAGE_NUMBER), MEM32(page + PAGE_MODE));
    for (uint32_t i = 0; i < count; i++) {
        const uint32_t part = MEM32(parts + 4 * i), about = MEM32(part + PART_ABOUT);
        const MenuBox box = menu_pointer_box(game, part);

        fprintf(stderr, "[PAGE]   %08X, text %08X, flags %X, state %u, at %d %d, %d x %d\n",
                about ? MEM32(about + ABOUT_NUMBER) : 0, MEM32(part + PART_TEXT), MEM32(part + PART_FLAGS),
                MEM32(part + PART_STATE), box.x, box.y, box.w, box.h);
    }
}

void atlas_page(const MenuAddresses *game)
{
    const uint32_t page = g_ecx, parts = MEM32(page + PAGE_PARTS), count = parts ? MEM32(page + PAGE_COUNT) : 0;

    if (!count)
        return;
    if (listing())
        list(game, page, parts, count);
    menu_pointer_claim();
    for (uint32_t i = 0; i < count; i++) {
        const uint32_t part = MEM32(parts + 4 * i);

        if (MEM32(part + PART_FLAGS) & PART_HIDDEN || MEM32(part + PART_STATE) != PART_STANDS)
            continue;
        for (size_t k = 0; k < sizeof labels / sizeof *labels; k++)
            if (MEM32(part + PART_TEXT) == labels[k].text && menu_pointer_clicks(menu_pointer_box(game, part))) {
                controls_menu_act(labels[k].act);
                return;
            }
    }
}

void atlas_map(const MenuAddresses *game)
{
    /* What the stick does in a frame when it is pushed all the way. */
    const float step = 10;
    const uint32_t map = g_ecx;
    const float zoom = MEMF(map + MAP_ZOOM);
    float x, y, right, forward;

    if (!(zoom > 0) || MEM32(map + MAP_FLAGS) & MAP_FOLLOWS_POINTS)
        return;
    controls_direction(&right, &forward);
    MEMF(map + MAP_X) += right * step / zoom;
    MEMF(map + MAP_Z) += forward * step / zoom;

    if (menu_pointer_clicks(menu_pointer_box(game, map))) {
        holds = true;
        menu_pointer_at(&held_x, &held_y);
    }
    if (!menu_pointer_at(&x, &y))
        holds = false;
    if (!holds)
        return;
    MEMF(map + MAP_X) -= (x - held_x) / zoom;
    MEMF(map + MAP_Z) += (y - held_y) / zoom;
    held_x = x;
    held_y = y;
    if (listing())
        fprintf(stderr, "[MAP] pointer %.1f %.1f, zoom %.4f, to %.2f %.2f\n", x, y, zoom, MEMF(map + MAP_X), MEMF(map + MAP_Z));
}
