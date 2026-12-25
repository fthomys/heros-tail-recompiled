#include "console.h"
#include "d3d.h"
#include "disc.h"
#include "disc_constants.h"
#include "imports.h"
#include "recomp_types.h"
#include "start_map.h"

/* Direct3D calls this with its device right after it made the GPU semaphore. */
static void device_made(void)
{
    d3d_semaphore_created(g_ecx);
}

static void new_game(void)
{
    static const MapList list = { .maps = 0x00446FD8, .count = 0x00446FD0, .start = 0x00449A80 };
    start_map_choose(&list);
}

static void language_chosen(void)
{
    console_language_chosen(ARGUMENT(0));
}

static const DiscHook hooks[] = {
    HOOK_ENTER(0x00283EC0, device_made),
    HOOK_ENTER(0x00022080, new_game),
    HOOK_ENTER(0x000179C0, language_chosen),
};

const Disc disc_europe = {
    "europe", EUROPE_TITLE, EUROPE_XBE_SHA256, EUROPE_ALSO_SHA256, EUROPE_REFRESH,
    0x0034FD60, hooks, sizeof hooks / sizeof *hooks
};
