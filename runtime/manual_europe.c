#include "atlas.h"
#include "console.h"
#include "controls.h"
#include "d3d.h"
#include "disc.h"
#include "disc_constants.h"
#include "game_menu.h"
#include "imports.h"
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
    static const MapList list = { .maps = 0x00446FD8, .count = 0x00446FD0, .start = 0x00449A80 };
    start_map_choose(&list);
}

static void language_chosen(void)
{
    console_language_chosen(ARGUMENT(0));
}

static const ControlAddresses controls = {
    .read_pads = 0x001D2FA0, .follow = 0x001444E0, .follow_ball = 0x0013A0F0, .port = 0x0044DC60,
    .breath = 0x0043DCE0, .breaths = 0x0043DD08,
    .turret_angle = 0x000A9AE0, .cannon_angle = 0x0007E500, .sparx_flight = 0x00115160,
    .pads = 0x00470F68, .frame_time = 0x0034FBE4, .sparx_invert = 0x00348538,
    .pictures = { .table = 0x00348E78, .archives = 0x0034FC2C }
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
    .pads = 0x00470F68, .port = 0x0044DC60, .choose = 0x001AF470, .place = 0x001ABE90, .sound = 0x00154C40, .bar_frame = 0x00015980, .choice_frame = 0x00014D60,
    .question = 0x0034F648, .saving = 0x00349500, .saving_in_order = 0x003494E0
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
    controls_menu_asks(0x00158060);
}

static const GameMenuAddresses more_options = {
    .text = 0x00017860, .language = 0x0042BDA4, .row_table = 0x002F009C, .row_class = 0x00337144,
    .row_frame = 0x001AEF30, .lay_out = 0x001ABFD0,
    .choice_table = 0x002F0448, .choice_make = 0x00015330, .menu_table = 0x002F0398,
    .menu_init = 0x00012680, .menu_setup = 0x00014280, .menu_frame = 0x001AF330, .menu_rows = 0x001AF9B0,
    .title_make = 0x000148D0, .hold = 0x00022BC0, .attach = 0x00014DD0, .answer = 0x00015280, .title_confirm = 0x000333C0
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
    HOOK_ENTER(0x00283EC0, device_made),
    HOOK_ENTER(0x00022080, new_game),
    HOOK_REPLACE(0x001D2FA0, read_pads),
    HOOK_REPLACE(0x001444E0, follow),
    HOOK_REPLACE(0x0013A0F0, follow_ball),
    HOOK_ENTER(0x0013EDA0, controls_eyes),
    HOOK_ENTER(0x000C5240, controls_figure),
    HOOK_ENTER(0x0007E1D0, controls_ease),
    HOOK_ENTER(0x00033550, controls_title),
    HOOK_ENTER(0x000F9570, controls_figure),
    HOOK_REPLACE(0x000A9AE0, turret_angle),
    HOOK_ENTER(0x000F7490, controls_cannon),
    HOOK_REPLACE(0x0007E500, cannon_angle),
    HOOK_REPLACE(0x00115160, sparx_flight),
    HOOK_ENTER(0x000179C0, language_chosen),
    HOOK_ENTER(0x001AF330, menu_frame),
    HOOK_ENTER(0x001B6060, atlas_frame),
    HOOK_ENTER(0x001B0CC0, atlas_scroll),
    HOOK_REPLACE(0x00158060, menu_asks),
    HOOK_ENTER(0x001AF9B0, menu_rows),
    HOOK_REPLACE(0x000333C0, game_menu_title_confirm),
    HOOK_REPLACE(0x00015280, game_menu_answer),
    HOOK_REPLACE(0x00017860, text),
};

const Disc disc_europe = {
    "europe", EUROPE_TITLE, EUROPE_XBE_SHA256, EUROPE_ALSO_SHA256, EUROPE_REFRESH,
    0x0034FD60, hooks, sizeof hooks / sizeof *hooks
};
