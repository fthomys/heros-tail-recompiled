#include "atlas.h"
#include "controls.h"
#include "d3d.h"
#include "disc.h"
#include "disc_constants.h"
#include "game_menu.h"
#include "menu_pointer.h"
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
    .breath = 0x0043CD10, .breaths = 0x0043CD38,
    .turret_angle = 0x000A93A0, .cannon_angle = 0x0007DE20, .sparx_flight = 0x00114AB0,
    .pads = 0x0046FF98, .frame_time = 0x0034EC5C, .sparx_invert = 0x00347618,
    .pictures = { .table = 0x00347F10, .archives = 0x0034ECA4 }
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

static void turret_angle(void)
{
    controls_turret_angle(controls.turret_angle);
}

static void cannon_angle(void)
{
    controls_cannon_angle(controls.cannon_angle);
}

static void sparx_flight(void)
{
    controls_sparx_flight(&controls);
}

static const MenuAddresses menus = {
    .pads = 0x0046FF98, .port = 0x0044CC90, .choose = 0x001AE780, .place = 0x001AB100, .sound = 0x001542E0, .bar_frame = 0x000157A0, .choice_frame = 0x00014C60,
    .question = 0x0034E6C0, .saving = 0x00348578
};

static void menu_frame(void)
{
    menu_pointer_menu(&menus);
}

static void atlas_frame(void)
{
    atlas_page(&menus);
}

static void atlas_scroll(void)
{
    atlas_map(&menus);
}

static void menu_asks(void)
{
    controls_menu_asks(0x00157550);
}

static const GameMenuAddresses more_options = {
    .text = 0x00017610, .language = 0x0042ADD4, .row_table = 0x002EF1FC, .row_class = 0x0033627C,
    .row_frame = 0x001AE260, .lay_out = 0x001AB240,
    .choice_table = 0x002EF5A8, .choice_make = 0x00015150, .menu_table = 0x002EF4F8,
    .menu_init = 0x000125F0, .menu_setup = 0x00014210, .menu_frame = 0x001AE640, .menu_rows = 0x001AECC0,
    .title_make = 0x00014890, .hold = 0x00022840, .attach = 0x000260F0, .answer = 0x00013E90, .title_confirm = 0x00033000
};

static void menu_rows(void)
{
    game_menu_rows(&more_options);
}

static void text(void)
{
    game_menu_text(&more_options);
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
    HOOK_ENTER(0x000F8C80, controls_figure),
    HOOK_REPLACE(0x000A93A0, turret_angle),
    HOOK_ENTER(0x000F6BA0, controls_cannon),
    HOOK_REPLACE(0x0007DE20, cannon_angle),
    HOOK_REPLACE(0x00114AB0, sparx_flight),
    HOOK_ENTER(0x001AE640, menu_frame),
    HOOK_ENTER(0x001B5200, atlas_frame),
    HOOK_ENTER(0x001B0010, atlas_scroll),
    HOOK_REPLACE(0x00157550, menu_asks),
    HOOK_ENTER(0x001AECC0, menu_rows),
    HOOK_REPLACE(0x00033000, game_menu_title_confirm),
    HOOK_REPLACE(0x00013E90, game_menu_answer),
    HOOK_REPLACE(0x00017610, text),
};

const Disc disc_usa = {
    "usa", USA_TITLE, USA_XBE_SHA256, USA_ALSO_SHA256, USA_REFRESH,
    0, hooks, sizeof hooks / sizeof *hooks
};
