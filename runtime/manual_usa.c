#include "controls.h"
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

static const ControlAddresses controls = {
    .read_pads = 0x001D2200, .follow = 0x00143BE0, .follow_ball = 0x001397B0, .port = 0x0044CC90,
    .breath = 0x0043CD10, .breaths = 0x0043CD38, .pictures = { .table = 0x00347F10, .archives = 0x0034ECA4 }
};

static void read_pads(void)
{
    controls_read(&controls);
}

static void follow(void)
{
    controls_follow(controls.follow);
}

static void follow_ball(void)
{
    controls_follow(controls.follow_ball);
}

static const DiscHook hooks[] = {
    HOOK_ENTER(0x00283020, device_made),
    HOOK_ENTER(0x00021D00, new_game),
    HOOK_REPLACE(0x001D2200, read_pads),
    HOOK_REPLACE(0x00143BE0, follow),
    HOOK_REPLACE(0x001397B0, follow_ball),
    HOOK_ENTER(0x0013E3E0, controls_eyes),
    HOOK_ENTER(0x000C4A20, controls_figure),
    HOOK_ENTER(0x0007DAF0, controls_ease),
    HOOK_ENTER(0x00033190, controls_title),
};

const Disc disc_usa = {
    "usa", USA_TITLE, USA_XBE_SHA256, USA_ALSO_SHA256, USA_REFRESH,
    0, hooks, sizeof hooks / sizeof *hooks
};
