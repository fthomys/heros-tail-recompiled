#include "option_pages.h"

#include <assert.h>
#include <stdlib.h>

#include <SDL3/SDL_scancode.h>
#include <SDL3/SDL_stdinc.h>

#include "frame_rate.h"
#include "gamepads.h"
#include "menu_texts.h"
#include "packs.h"
#include "profiles.h"
#include "rate_display.h"
#include "style.h"

typedef struct { int value, text; } Value;

typedef struct {
    RowKind kind;
    int text;
    int target;                 /* a SettingId or a MenuPage */
    const Value *values;
    int count;
    bool (*off)(void);
} Row;

#define KEY(act) { ROW_KEY, T_ACTS + KEY_##act, KEY_##act }
#define PAD(act, text) { ROW_PAD, text, PAD_##act }
#define PART(name, text) CHOICE(T_STYLE_##name, SETTING_STYLE_##name, strengths, NULL),
#define CHOICE(text, setting, values, ...) { ROW_CHOICE, text, setting, values, SDL_arraysize(values), __VA_ARGS__ }

static const Value on_off[] = { { 0, T_OFF }, { 1, T_ON } };
static const Value display_modes[] = { { DISPLAY_WINDOW, T_WINDOW }, { DISPLAY_BORDERLESS, T_BORDERLESS },
                                       { DISPLAY_FULLSCREEN, T_FULL_SCREEN } };
static const Value sizes[] = { { 1, T_SIZE_1 }, { 2, T_SIZE_2 }, { 3, T_SIZE_3 }, { 4, T_SIZE_4 }, { 5, T_SIZE_5 },
                               { 6, T_SIZE_6 }, { 7, T_SIZE_7 }, { 8, T_SIZE_8 } };
static const Value scales[] = { { 0, T_AS_WINDOW }, { 1, T_SIZE_1 }, { 2, T_SIZE_2 }, { 3, T_SIZE_3 }, { 4, T_SIZE_4 },
                                { 5, T_SIZE_5 }, { 6, T_SIZE_6 }, { 7, T_SIZE_7 }, { 8, T_SIZE_8 } };
static const Value samples[] = { { 1, T_OFF }, { 2, T_TIMES_2 }, { 4, T_TIMES_4 }, { 8, T_TIMES_8 } };
static const Value profiles[] = { { PROFILE_ORIGINAL, T_AS_ON_XBOX }, { PROFILE_AUTOMATIC, T_AUTOMATIC }, { PROFILE_LOW, T_LOW },
                                  { PROFILE_MEDIUM, T_MEDIUM }, { PROFILE_HIGH, T_HIGH }, { PROFILE_ULTRA, T_ULTRA },
                                  { PROFILE_EPIC, T_EPIC }, { PROFILE_CUSTOM, T_CUSTOM } };
static const Value rate_displays[] = { { RATE_HIDDEN, T_OFF }, { RATE_NUMBER, T_FPS }, { RATE_DETAILS, T_DETAILS } };
static const Value anisotropy[] = { { 1, T_OFF }, { 2, T_TIMES_2 }, { 4, T_TIMES_4 }, { 8, T_TIMES_8 },
                                    { 16, T_TIMES_16 } };
#ifdef _WIN32
static const Value renderers[] = { { 0, T_AUTOMATIC }, { 1, T_VULKAN }, { 2, T_DIRECT3D } };
#endif
static const Value speakers[] = { { SOUND_AUTOMATIC, T_AUTOMATIC }, { SOUND_STEREO, T_STEREO },
                                  { SOUND_SURROUND, T_SURROUND }, { SOUND_PRO_LOGIC, T_PRO_LOGIC }, { SOUND_MONO, T_MONO } };
static const Value speeds[] = { { 25, T_PERCENT_25 }, { 50, T_PERCENT_50 }, { 75, T_PERCENT_75 }, { 100, T_PERCENT_100 },
                                { 125, T_PERCENT_125 }, { 150, T_PERCENT_150 }, { 200, T_PERCENT_200 },
                                { 300, T_PERCENT_300 }, { 400, T_PERCENT_400 } };
static const Value cameras[] = { { 0, T_PASSIVE }, { 1, T_ACTIVE } };
static const Value directions[] = { { 0, T_NORMAL }, { 1, T_INVERTED } };
static const Value returns[] = { { 0, T_NEVER }, { 1, T_SECONDS_1 }, { 2, T_SECONDS_2 }, { 3, T_SECONDS_3 },
                                 { 5, T_SECONDS_5 }, { 10, T_SECONDS_10 } };
static const Value rates[] = { { 0, T_ORIGINAL }, { 60, T_RATE_60 }, { 120, T_RATE_120 }, { 144, T_RATE_144 },
                               { 240, T_RATE_240 }, { FRAME_RATE_UNLIMITED, T_UNLIMITED } };
static const Value shoulders[] = { { 1, T_LB_RB }, { 0, T_LT_RT } };
static const Value touchpad_uses[] = { { TOUCHPAD_OFF, T_OFF }, { TOUCHPAD_CAMERA, T_CAMERA }, { TOUCHPAD_DPAD, T_DPAD } };
static const Value styles[] = { { 0, T_STYLE_CLEAR }, { 1, T_STYLE_ORIGINAL } };
static const Value looks[] = { { STYLE_ORIGINAL, T_ORIGINAL }, { STYLE_AWAKENED, T_AWAKENED }, { STYLE_CUSTOM, T_OWN_STYLE } };
static const Value strengths[] = { { PART_OFF, T_OFF }, { PART_LOW, T_LITTLE }, { PART_HIGH, T_MUCH } };
static const Value buttons[] = {
    { 0, T_AUTOMATIC }, { 1 + BUTTONS_KEYS, T_KEYBOARD }, { 1 + BUTTONS_XBOX_TODAY, T_XBOX_ONE },
    { 1 + BUTTONS_XBOX_360, T_XBOX_360 }, { 1 + BUTTONS_XBOX, T_XBOX }, { 1 + BUTTONS_PLAYSTATION_5, T_PLAYSTATION_5 },
    { 1 + BUTTONS_PLAYSTATION_4, T_PLAYSTATION_4 }, { 1 + BUTTONS_PLAYSTATION, T_PLAYSTATION_2 },
    { 1 + BUTTONS_SWITCH, T_SWITCH }, { 1 + BUTTONS_GAMECUBE, T_GAMECUBE }
};

static SettingId key_setting(int act, int which)
{
    return (SettingId)(SETTING_KEYS + 2 * act + which);
}

static bool covers_the_screen(void)
{
    return setting(SETTING_FULLSCREEN) != DISPLAY_WINDOW;
}

static bool no_packs(void)
{
    return packs_choices() == 1;
}

static bool not_automatic(void)
{
    return profile_now() != PROFILE_AUTOMATIC;
}

static bool mouse_is_free(void)
{
    return !setting(SETTING_MOUSE_CAMERA);
}

static bool no_touchpads(void)
{
    return !gamepads_have_touchpads();
}

static bool no_touchpad_aims(void)
{
    return setting(SETTING_TOUCHPAD_LEFT) == TOUCHPAD_OFF;
}

static bool no_touchpad_turns(void)
{
    return setting(SETTING_TOUCHPAD_LEFT) != TOUCHPAD_CAMERA && setting(SETTING_TOUCHPAD_RIGHT) != TOUCHPAD_CAMERA;
}

static bool not_wide(void)
{
    return !setting(SETTING_WIDESCREEN);
}

static const Row display[] = {
    CHOICE(T_MODE, SETTING_FULLSCREEN, display_modes, NULL),
    CHOICE(T_WINDOW_SIZE, SETTING_WINDOW_SIZE, sizes, covers_the_screen),
    CHOICE(T_WIDESCREEN, SETTING_WIDESCREEN, on_off, NULL),
    CHOICE(T_VSYNC, SETTING_VSYNC, on_off, NULL),
    CHOICE(T_RATE_DISPLAY, SETTING_RATE_DISPLAY, rate_displays, NULL),
    { ROW_DEFAULTS, T_DEFAULTS }
}, graphics[] = {
    CHOICE(T_PROFILE, SETTING_PROFILE, profiles, NULL),
    CHOICE(T_STEADY, SETTING_STEADY, on_off, not_automatic),
    CHOICE(T_RESOLUTION, SETTING_RENDER_SCALE, scales, NULL),
    CHOICE(T_FRAME_RATE, SETTING_FRAME_RATE, rates, NULL),
    CHOICE(T_SMOOTH_EDGES, SETTING_ANTI_ALIASING, samples, NULL),
    CHOICE(T_SHARP_TEXTURES, SETTING_ANISOTROPY, anisotropy, NULL),
    { ROW_CHOICE, T_TEXTURE_PACK, SETTING_TEXTURE_PACKS, NULL, 0, no_packs },
#ifdef _WIN32
    CHOICE(T_RENDERER, SETTING_GRAPHICS, renderers, NULL),
#endif
    { ROW_DEFAULTS, T_DEFAULTS }
}, awakened[] = {
    CHOICE(T_STYLE, SETTING_STYLE, looks, NULL),
    STYLE_PARTS(PART)
    { ROW_DEFAULTS, T_DEFAULTS }
}, sound[] = {
    { ROW_VOLUME, T_MUSIC_VOLUME, SETTING_MUSIC_VOLUME }, { ROW_VOLUME, T_EFFECTS_VOLUME, SETTING_EFFECTS_VOLUME },
    CHOICE(T_SPEAKERS, SETTING_SOUND_MODE, speakers, NULL),
    { ROW_DEFAULTS, T_DEFAULTS }
}, controls[] = {
    { ROW_PAGE, T_MOUSE, PAGE_MOUSE }, { ROW_PAGE, T_CAMERA_AND_FLYING, PAGE_CAMERA }, { ROW_PAGE, T_KEYS, PAGE_KEYS },
    { ROW_PAGE, T_PADS, PAGE_PADS },
    CHOICE(T_BUTTON_PICTURES, SETTING_BUTTON_PICTURES, buttons, NULL),
    CHOICE(T_BUTTON_STYLE, SETTING_BUTTON_STYLE, styles, NULL),
    { ROW_DEFAULTS, T_DEFAULTS }
}, comfort[] = {
    CHOICE(T_SKIP_SCENES, SETTING_SKIP_SCENES, on_off, NULL),
    CHOICE(T_SKIP_INTRO, SETTING_SKIP_INTRO, on_off, NULL),
    CHOICE(T_CONTINUOUS_BREATH, SETTING_CONTINUOUS_BREATH, on_off, NULL),
    CHOICE(T_WIDE_MENUS, SETTING_WIDE_MENUS, on_off, not_wide),
    { ROW_DEFAULTS, T_DEFAULTS }
}, mouse[] = {
    CHOICE(T_MOUSE_CAMERA, SETTING_MOUSE_CAMERA, on_off, NULL),
    CHOICE(T_MOUSE_SPEED, SETTING_MOUSE_SPEED, speeds, mouse_is_free),
    CHOICE(T_MOUSE_Y, SETTING_MOUSE_INVERT, directions, mouse_is_free),
    CHOICE(T_CAMERA_RETURN, SETTING_CAMERA_RETURN, returns, mouse_is_free),
    CHOICE(T_CHARGE_CAMERA, SETTING_CHARGE_CAMERA, on_off, mouse_is_free),
    CHOICE(T_OWN_POINTER, SETTING_OWN_POINTER, on_off, NULL),
    { ROW_DEFAULTS, T_DEFAULTS }
}, camera[] = {
    CHOICE(T_CAMERA, SETTING_ACTIVE_CAMERA, cameras, NULL),
    CHOICE(T_STICK_X, SETTING_STICK_INVERT, directions, NULL),
    CHOICE(T_FIRST_PERSON_Y, SETTING_FIRST_PERSON_INVERT, directions, NULL),
    CHOICE(T_BYRD_Y, SETTING_BYRD_INVERT, directions, NULL),
    CHOICE(T_SPARX_Y, SETTING_SPARX_INVERT, directions, NULL),
    { ROW_DEFAULTS, T_DEFAULTS }
}, all_keys[] = {
    { ROW_PAGE, T_MOVING, PAGE_MOVING }, { ROW_PAGE, T_ACTING, PAGE_ACTING }, { ROW_PAGE, T_LOOKING, PAGE_LOOKING },
    { ROW_DEFAULTS, T_DEFAULTS }
}, moving[] = {
    KEY(FORWARD), KEY(BACK), KEY(LEFT), KEY(RIGHT), KEY(WALK), KEY(JUMP), KEY(CHARGE), KEY(BRAKE)
}, acting[] = {
    KEY(ATTACK), KEY(AIM), KEY(SPECIAL), KEY(USE), KEY(BREATH_FIRE), KEY(BREATH_ELECTRIC), KEY(BREATH_WATER),
    KEY(BREATH_ICE), KEY(BREATH_NEXT), KEY(BREATH_BEFORE)
}, looking[] = {
    KEY(CAMERA_LEFT), KEY(CAMERA_RIGHT), KEY(CAMERA_UP), KEY(CAMERA_DOWN), KEY(CAMERA_BEHIND), KEY(COUNTS), KEY(ATLAS)
}, pads[] = {
    CHOICE(T_VIBRATION, SETTING_VIBRATION, on_off, NULL),
    CHOICE(T_SHOULDERS, SETTING_SHOULDER_BUTTONS, shoulders, NULL),
    { ROW_PAGE, T_TOUCHPADS, PAGE_TOUCHPADS, NULL, 0, no_touchpads },
    { ROW_PAGE, T_BUTTON_LAYOUT, PAGE_BUTTONS }, { ROW_DEFAULTS, T_DEFAULTS }
}, touchpads[] = {
    CHOICE(T_TOUCHPAD_LEFT, SETTING_TOUCHPAD_LEFT, touchpad_uses, NULL),
    CHOICE(T_TOUCHPAD_RIGHT, SETTING_TOUCHPAD_RIGHT, touchpad_uses, NULL),
    CHOICE(T_TOUCHPAD_SPEED, SETTING_TOUCHPAD_SPEED, speeds, no_touchpad_turns),
    CHOICE(T_TOUCHPAD_AIM_SPEED, SETTING_TOUCHPAD_AIM_SPEED, speeds, no_touchpad_aims),
    CHOICE(T_TOUCHPAD_X, SETTING_TOUCHPAD_INVERT_X, directions, no_touchpad_turns),
    CHOICE(T_TOUCHPAD_Y, SETTING_TOUCHPAD_INVERT_Y, directions, NULL),
    { ROW_DEFAULTS, T_DEFAULTS }
}, layout[] = {
    { ROW_PAGE, T_ACTING, PAGE_PAD_ACTING }, { ROW_PAGE, T_LOOKING, PAGE_PAD_LOOKING }, { ROW_DEFAULTS, T_DEFAULTS }
}, pad_acting[] = {
    PAD(JUMP, T_ACTS + KEY_JUMP), PAD(CHARGE, T_ACTS + KEY_CHARGE), PAD(BREATH, T_ACTS + KEY_ATTACK), PAD(USE, T_ACTS + KEY_USE),
    PAD(AIM, T_ACTS + KEY_AIM), PAD(SPECIAL, T_ACTS + KEY_SPECIAL),
    PAD(FIRE, T_ACTS + KEY_BREATH_FIRE), PAD(ELECTRIC, T_ACTS + KEY_BREATH_ELECTRIC), PAD(WATER, T_ACTS + KEY_BREATH_WATER),
    PAD(ICE, T_ACTS + KEY_BREATH_ICE)
}, pad_looking[] = {
    PAD(CAMERA, T_ACTS + KEY_CAMERA_BEHIND), PAD(COUNTS, T_ACTS + KEY_COUNTS), PAD(ATLAS, T_ACTS + KEY_ATLAS), PAD(PAUSE, T_PAUSE)
}, leaving[] = {
    { ROW_BACK, T_NO }, { ROW_EXIT, T_YES }
};

#define PAGE_OF(title, rows) { title, rows, SDL_arraysize(rows) }
static const struct { int title; const Row *rows; int count; } pages[PAGES] = {
    [PAGE_DISPLAY] = PAGE_OF(T_DISPLAY, display), [PAGE_GRAPHICS] = PAGE_OF(T_GRAPHICS, graphics),
    [PAGE_AWAKENED] = PAGE_OF(T_AWAKENED, awakened), [PAGE_SOUND] = PAGE_OF(T_SOUND, sound),
    [PAGE_CONTROLS] = PAGE_OF(T_CONTROLS, controls), [PAGE_COMFORT] = PAGE_OF(T_COMFORT, comfort),
    [PAGE_MOUSE] = PAGE_OF(T_MOUSE, mouse), [PAGE_CAMERA] = PAGE_OF(T_CAMERA_AND_FLYING, camera),
    [PAGE_KEYS] = PAGE_OF(T_KEYS, all_keys), [PAGE_MOVING] = PAGE_OF(T_MOVING, moving),
    [PAGE_ACTING] = PAGE_OF(T_ACTING, acting), [PAGE_LOOKING] = PAGE_OF(T_LOOKING, looking),
    [PAGE_PADS] = PAGE_OF(T_PADS, pads), [PAGE_TOUCHPADS] = PAGE_OF(T_TOUCHPADS, touchpads), [PAGE_BUTTONS] = PAGE_OF(T_BUTTON_LAYOUT, layout),
    [PAGE_PAD_ACTING] = PAGE_OF(T_ACTING, pad_acting), [PAGE_PAD_LOOKING] = PAGE_OF(T_LOOKING, pad_looking),
    [PAGE_EXIT] = PAGE_OF(T_EXIT_QUESTION, leaving), [PAGE_EXIT_PLAYING] = PAGE_OF(T_DESKTOP_QUESTION, leaving)
};

/* The act whose key is being asked for, and the one whose button is; -1 for none. */
static int waiting = -1, waiting_pad = -1;

static const Row *row_of(MenuPage page, int row)
{
    return &pages[page].rows[row];
}

int page_title(MenuPage page)
{
    return pages[page].title;
}

int page_rows(MenuPage page)
{
    return pages[page].count;
}

RowKind row_kind(MenuPage page, int row)
{
    return row_of(page, row)->kind;
}

int row_text(MenuPage page, int row)
{
    return row_of(page, row)->text;
}

bool row_off(MenuPage page, int row)
{
    return row_of(page, row)->off && row_of(page, row)->off();
}

bool row_hidden(MenuPage page, int row)
{
    return row_kind(page, row) == ROW_PAGE && row_off(page, row);
}

MenuPage row_page(MenuPage page, int row)
{
    return (MenuPage)row_of(page, row)->target;
}

int row_values(MenuPage page, int row)
{
    const Row *found = row_of(page, row);

    if (found->kind == ROW_KEY || found->kind == ROW_PAD)
        return 1;
    return found->target == SETTING_TEXTURE_PACKS ? SDL_min(packs_choices(), ROW_VALUES) : found->count;
}

int row_value_text(MenuPage page, int row, int value)
{
    const Row *found = row_of(page, row);

    if (found->kind == ROW_KEY)
        return found->target == waiting ? T_PRESS_A_KEY : TEXT_KEYS + found->target;
    if (found->kind == ROW_PAD)
        return found->target == waiting_pad ? T_PRESS_A_BUTTON : TEXT_PADS + found->target;
    if (found->target == SETTING_WINDOW_SIZE && setting(SETTING_WIDESCREEN))
        return T_WIDE_1 + value;
    if (found->target != SETTING_TEXTURE_PACKS)
        return found->values[value].text;
    return packs_name(value) ? TEXT_PACKS + value : value ? T_ALL : T_OFF;
}

/* The nearest one for a number somebody wrote into settings.ini. */
int row_value(MenuPage page, int row)
{
    const Row *found = row_of(page, row);
    int now, nearest = 0;

    if (found->kind == ROW_KEY || found->kind == ROW_PAD)
        return 0;
    now = found->target == SETTING_PROFILE ? (int)profile_now()
        : style_is_part(found->target) ? (int)style_part((SettingId)found->target) : setting((SettingId)found->target);
    if (found->target == SETTING_TEXTURE_PACKS)
        return packs_choice();
    for (int i = 1; i < found->count; i++)
        if (abs(found->values[i].value - now) < abs(found->values[nearest].value - now))
            nearest = i;
    return nearest;
}

void row_choose(MenuPage page, int row, int value)
{
    const Row *found = row_of(page, row);

    if (found->kind == ROW_KEY || found->kind == ROW_PAD)
        return;
    /* This one is about the same buttons. */
    if (found->target == SETTING_SHOULDER_BUTTONS && value != row_value(page, row))
        for (int act = PAD_AIM; act <= PAD_COUNTS; act++)
            setting_change((SettingId)(SETTING_PADS + act), PAD_USUAL);
    if (found->target == SETTING_PROFILE)
        profile_choose((Profile)found->values[value].value);
    else if (style_is_part(found->target))
        style_change_part((SettingId)found->target, (PartStrength)found->values[value].value);
    else if (found->target == SETTING_STYLE)
        profile_choose_style(found->values[value].value);
    else if (found->target == SETTING_TEXTURE_PACKS)
        packs_choose(value);
    else
        setting_change((SettingId)found->target, found->values[value].value);
}

bool page_leads_on(MenuPage page)
{
    return pages[page].rows[0].kind == ROW_PAGE || page == PAGE_PADS;
}

void page_defaults(MenuPage page)
{
    for (int i = 0; i < pages[page].count; i++) {
        const Row *row = &pages[page].rows[i];

        if (row->kind == ROW_PAGE)
            page_defaults((MenuPage)row->target);
        else if (row->kind == ROW_CHOICE && row->target == SETTING_STYLE)
            profile_choose_style(setting_default(SETTING_STYLE));
        else if (row->kind == ROW_CHOICE || row->kind == ROW_VOLUME)
            setting_change((SettingId)row->target, setting_default((SettingId)row->target));
        else if (row->kind == ROW_PAD)
            gamepads_usual();
        for (int k = 0; row->kind == ROW_KEY && k < 2; k++)
            setting_change(key_setting(row->target, k), setting_default(key_setting(row->target, k)));
    }
    /* It has its own idea of the others. */
    if (page == PAGE_GRAPHICS)
        profile_choose((Profile)setting_default(SETTING_PROFILE));
}

void row_wait(MenuPage page, int row, bool waits)
{
    waiting = waits && row_of(page, row)->kind == ROW_KEY ? row_of(page, row)->target : -1;
    waiting_pad = waits && row_of(page, row)->kind == ROW_PAD ? row_of(page, row)->target : -1;
}

/* The program and the pause have these for themselves. */
static bool can_be_had(int code)
{
    return code > 0 && code != SDL_SCANCODE_ESCAPE && code != SDL_SCANCODE_F3 && code != SDL_SCANCODE_F9
           && code != SDL_SCANCODE_F10 && code != SDL_SCANCODE_F11 && code != SDL_SCANCODE_PRINTSCREEN;
}

int row_act(MenuPage page, int row)
{
    return row_of(page, row)->target;
}

bool row_take_key(MenuPage page, int row, int code)
{
    if (row_of(page, row)->kind == ROW_PAD) {
        gamepads_give((PadAct)row_of(page, row)->target, code, gamepads_buttons());
        return true;
    }
    return act_take_key((KeyAct)row_of(page, row)->target, 0, code);
}

bool act_take_key(KeyAct taker, int which, int code)
{
    const SettingId mine = key_setting(taker, which);
    const int before = setting(mine);

    if (!code) {
        setting_change(mine, 0);
        return true;
    }
    if (!can_be_had(code))
        return false;
    for (int act = 0; act < KEYS; act++)
        for (int k = 0; k < 2; k++)
            if (key_setting(act, k) != mine && setting(key_setting(act, k)) == code)
                setting_change(key_setting(act, k), before);
    setting_change(mine, code);
    return true;
}

static_assert((int)MENU_TEXTS <= (int)TEXT_PACKS && (int)KEYS <= TEXT_PADS - TEXT_KEYS && (int)PADS <= TEXT_NUMBERS - TEXT_PADS,
              "the numbers of texts overlap");

/* Both keys of an act. */
static const char *keys_text(int act, Language language)
{
    static char text[96];
    char name[2][40] = { "", "" };

    for (int k = 0; k < 2; k++)
        if (setting(key_setting(act, k)))
            menu_key_text(setting(key_setting(act, k)), language, name[k], sizeof name[k]);
    SDL_snprintf(text, sizeof text, "%s%s%s", name[0], *name[0] && *name[1] ? ", " : "", name[1]);
    return *text ? text : "-";
}

/* Its name and not its picture: with the keyboard in use the game would show a key there. */
static const char *pad_text(PadAct act, Language language)
{
    static char text[48];
    const ButtonKind kind = gamepads_buttons();

    menu_pad_text(gamepads_code(act, kind), kind, language, text, sizeof text);
    return text;
}

const char *options_text(int number, Language language)
{
    if (number >= TEXT_PADS)
        return number - TEXT_PADS < PADS ? pad_text((PadAct)(number - TEXT_PADS), language) : "";
    if (number >= TEXT_KEYS)
        return number - TEXT_KEYS < KEYS ? keys_text(number - TEXT_KEYS, language) : "";
    if (number >= TEXT_PACKS)
        return packs_name(number - TEXT_PACKS) ? packs_name(number - TEXT_PACKS) : "";
    return number >= 0 && number < MENU_TEXTS ? menu_text((MenuText)number, language) : "";
}
