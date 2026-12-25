#include "d3d.h"
#include "disc.h"
#include "disc_constants.h"
#include "recomp_types.h"
#include "start_map.h"

/* Direct3D calls this with its device right after it made the GPU semaphore. */
static void device_made(void)
{
    d3d_semaphore_created(g_ecx);
}

static void new_game(void)
{
    static const MapList list = { .maps = 0x00446008, .count = 0x00446000, .start = 0x00448AB0 };
    start_map_choose(&list);
}

static const DiscHook hooks[] = {
    HOOK_ENTER(0x00283020, device_made),
    HOOK_ENTER(0x00021D00, new_game),
};

const Disc disc_usa = {
    "usa", USA_TITLE, USA_XBE_SHA256, USA_ALSO_SHA256, USA_REFRESH,
    0, hooks, sizeof hooks / sizeof *hooks
};
