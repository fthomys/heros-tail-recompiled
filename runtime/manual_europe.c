#include "atlas.h"
#include "console.h"
#include "controls.h"
#include "d3d.h"
#include "disc.h"
#include "disc_constants.h"
#include "frame_rate.h"
#include "game_menu.h"
#include "imports.h"
#include "menu_pointer.h"
#include "recomp_types.h"
#include "saves.h"
#include "start_map.h"
#include "startup.h"

/* Direct3D calls this with its device right after it made the GPU semaphore. */
static void device_made(void)
{
    d3d_semaphore_created(g_ecx);
}

static void new_game(void)
{
    static const MapList list = { .maps = 0x00446FD8, .count = 0x00446FD0, .start = 0x00449A80,
                                  .kinds = 0x004474A4, .kind_count = 0x004474A8 };
    start_map_print_kinds(&list);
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
    .pads = 0x00470F68, .frame_time = 0x0034FBE4, .sparx_invert = 0x00348538, .played = 0x0043DCD8,
    .pictures = { .table = 0x00348E78, .archives = 0x0034FC2C }
};

static const SaveAddresses saves = {
    .maps = 0x00446FD8, .map_count = 0x00446FD0, .map_title = 0x00023010, .text = 0x00017860, .texts = 0x0042BDA0
};

static const FrameRateAddresses frame_rate = { .device = 0x004713C0, .rates = 0x0034FBC8, .run_up = 0x0031CD04 };

static void frame_length(void)
{
    frame_rate_length(&frame_rate, 0x001C1C30);
}

static void field_status(void)
{
    frame_rate_field_status(0x00287C30);
}

static void read_pads(void)
{
    frame_rate_frame(&frame_rate);
    saves_from_console(&saves);
    controls_read(&controls);
}

static void follow(void)
{
    controls_follow(controls.follow);
}

static void follow_frame(void)
{
    controls_follow_frame(&controls, 0x00145240);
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
    .choose = 0x001AF470, .place = 0x001ABE90, .sound = 0x00154C40, .bar_frame = 0x00015980, .choice_frame = 0x00014D60,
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

/* Functions that look at the controller themselves: figures, then menus, pages and films. */
#define READS(address) static void reads_##address(void) { controls_reads(0x##address); }
READS(000C5200) READS(000C53B0) READS(000C75A0) READS(000C7ED0) READS(000C8A50) READS(000E0A10) READS(000EEE20)
READS(000F37E0) READS(000FC4B0) READS(001058A0) READS(00107190) READS(001131D0) READS(00113DE0) READS(00131900)
READS(0011B420) READS(0011C580) READS(0011F690) READS(0011F950) READS(00120490) READS(001425A0) READS(0014BB80)
READS(0014C320) READS(0008F930) READS(00098DA0) READS(00099320) READS(00158060) READS(00158030) READS(00014B70)
READS(00016980) READS(0019E780) READS(001A3D90) READS(001A3E50) READS(001A54C0) READS(001A7AB0) READS(001A9620)
READS(001B2430) READS(001B6FC0) READS(001C9410) READS(001F3390)
READS(000C5A80) READS(00014D60) READS(00015980)
#undef READS

static void direction(void)
{
    controls_direction_taken(0x000C5240);
}

static void action_held(void)
{
    controls_action_held(0x000C51C0);
}

static void action_begun(void)
{
    controls_action_begun(0x000C81D0);
}

static void game_loop(void)
{
    controls_loop(0x00021010);
}

static void title(void)
{
    controls_title(0x00033550);
}

static const DiscHook hooks[] = {
    HOOK_REPLACE(0x001C1C30, frame_length),
    HOOK_REPLACE(0x00287C30, field_status),
    HOOK_ENTER(0x00283EC0, device_made),
    HOOK_ENTER(0x00022080, new_game),
    HOOK_ENTER(0x00013130, startup_sequence),
    HOOK_ENTER(0x00013050, startup_notice),
    HOOK_REPLACE(0x001D2FA0, read_pads),
    HOOK_REPLACE(0x001444E0, follow),
    HOOK_REPLACE(0x00145240, follow_frame),
    HOOK_REPLACE(0x0013A0F0, follow_ball),
    HOOK_ENTER(0x0013EDA0, controls_eyes),
    HOOK_REPLACE(0x000C5240, direction),
    HOOK_REPLACE(0x000C51C0, action_held),
    HOOK_REPLACE(0x000C81D0, action_begun),
    HOOK_REPLACE(0x00021010, game_loop),
    HOOK_ENTER(0x00012450, controls_idle),
    HOOK_ENTER(0x0007E1D0, controls_ease),
    HOOK_REPLACE(0x00033550, title),
    HOOK_ENTER(0x000F9570, controls_figure),
    HOOK_REPLACE(0x000A9AE0, turret_angle),
    HOOK_ENTER(0x000F7490, controls_cannon),
    HOOK_REPLACE(0x0007E500, cannon_angle),
    HOOK_REPLACE(0x00115160, sparx_flight),
    HOOK_ENTER(0x000179C0, language_chosen),
    HOOK_ENTER(0x001AF330, menu_frame),
    HOOK_ENTER(0x001B6060, atlas_frame),
    HOOK_ENTER(0x001B0CC0, atlas_scroll),
    HOOK_ENTER(0x001AF9B0, menu_rows),
    HOOK_REPLACE(0x000333C0, game_menu_title_confirm),
    HOOK_REPLACE(0x00015280, game_menu_answer),
    HOOK_REPLACE(0x00017860, text),
    HOOK_REPLACE(0x000C5200, reads_000C5200),
    HOOK_REPLACE(0x000C53B0, reads_000C53B0),
    HOOK_REPLACE(0x000C75A0, reads_000C75A0),
    HOOK_REPLACE(0x000C7ED0, reads_000C7ED0),
    HOOK_REPLACE(0x000C8A50, reads_000C8A50),
    HOOK_REPLACE(0x000E0A10, reads_000E0A10),
    HOOK_REPLACE(0x000EEE20, reads_000EEE20),
    HOOK_REPLACE(0x000F37E0, reads_000F37E0),
    HOOK_REPLACE(0x000FC4B0, reads_000FC4B0),
    HOOK_REPLACE(0x001058A0, reads_001058A0),
    HOOK_REPLACE(0x00107190, reads_00107190),
    HOOK_REPLACE(0x001131D0, reads_001131D0),
    HOOK_REPLACE(0x00113DE0, reads_00113DE0),
    HOOK_REPLACE(0x00131900, reads_00131900),
    HOOK_REPLACE(0x0011B420, reads_0011B420),
    HOOK_REPLACE(0x0011C580, reads_0011C580),
    HOOK_REPLACE(0x0011F690, reads_0011F690),
    HOOK_REPLACE(0x0011F950, reads_0011F950),
    HOOK_REPLACE(0x00120490, reads_00120490),
    HOOK_REPLACE(0x001425A0, reads_001425A0),
    HOOK_REPLACE(0x0014BB80, reads_0014BB80),
    HOOK_REPLACE(0x0014C320, reads_0014C320),
    HOOK_REPLACE(0x0008F930, reads_0008F930),
    HOOK_REPLACE(0x00098DA0, reads_00098DA0),
    HOOK_REPLACE(0x00099320, reads_00099320),
    HOOK_REPLACE(0x00158060, reads_00158060),
    HOOK_REPLACE(0x00158030, reads_00158030),
    HOOK_REPLACE(0x00014B70, reads_00014B70),
    HOOK_REPLACE(0x00016980, reads_00016980),
    HOOK_REPLACE(0x0019E780, reads_0019E780),
    HOOK_REPLACE(0x001A3D90, reads_001A3D90),
    HOOK_REPLACE(0x001A3E50, reads_001A3E50),
    HOOK_REPLACE(0x001A54C0, reads_001A54C0),
    HOOK_REPLACE(0x001A7AB0, reads_001A7AB0),
    HOOK_REPLACE(0x001A9620, reads_001A9620),
    HOOK_REPLACE(0x001B2430, reads_001B2430),
    HOOK_REPLACE(0x001B6FC0, reads_001B6FC0),
    HOOK_REPLACE(0x001C9410, reads_001C9410),
    HOOK_REPLACE(0x001F3390, reads_001F3390),
    HOOK_REPLACE(0x000C5A80, reads_000C5A80),
    HOOK_REPLACE(0x00014D60, reads_00014D60),
    HOOK_REPLACE(0x00015980, reads_00015980),
};

const Disc disc_europe = {
    "europe", EUROPE_TITLE, EUROPE_XBE_SHA256, EUROPE_ALSO_SHA256, EUROPE_REFRESH,
    EUROPE_BUILT_DAY, EUROPE_BUILT_TIME, EUROPE_SAVE_MAPS,
    0x0034FD60, hooks, sizeof hooks / sizeof *hooks
};
