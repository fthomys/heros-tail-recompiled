#include "console.h"
#include "controls.h"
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

static const ControlAddresses controls = {
    .read_pads = 0x001D2FA0, .follow = 0x001444E0, .follow_ball = 0x0013A0F0, .port = 0x0044DC60,
    .breath = 0x0043DCE0, .breaths = 0x0043DD08, .pictures = { .table = 0x00348E78, .archives = 0x0034FC2C }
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
    HOOK_ENTER(0x00283EC0, device_made),
    HOOK_ENTER(0x00022080, new_game),
    HOOK_REPLACE(0x001D2FA0, read_pads),
    HOOK_REPLACE(0x001444E0, follow),
    HOOK_REPLACE(0x0013A0F0, follow_ball),
    HOOK_ENTER(0x0013EDA0, controls_eyes),
    HOOK_ENTER(0x000C5240, controls_figure),
    HOOK_ENTER(0x0007E1D0, controls_ease),
    HOOK_ENTER(0x00033550, controls_title),
    HOOK_ENTER(0x000179C0, language_chosen),
};

const Disc disc_europe = {
    "europe", EUROPE_TITLE, EUROPE_XBE_SHA256, EUROPE_ALSO_SHA256, EUROPE_REFRESH,
    0x0034FD60, hooks, sizeof hooks / sizeof *hooks
};
