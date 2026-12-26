#include "screens.h"

#include <math.h>

#include "../controls.h"
#include "../gamepads.h"
#include "../menu_texts.h"
#include "../more_options.h"
#include "../packs.h"
#include "../settings.h"
#include "work.h"

/* The pages of the menu in the game (more_options.c) with all their rows, so that both say the same, and what only the
 * launcher has. */
typedef enum { TAB_DISPLAY, TAB_GRAPHICS, TAB_SOUND, TAB_CONTROLS, TAB_KEYS, TAB_PADS, TAB_ENHANCEMENTS, TAB_SYSTEM, TABS } Tab;
static const struct { KitPart icon; MenuPage page; } tabs[TABS] = {
    { KIT_ICON_DISPLAY, PAGE_DISPLAY }, { KIT_ICON_GRAPHICS, PAGE_GRAPHICS }, { KIT_ICON_SOUND, PAGE_SOUND }, { KIT_ICON_CONTROLS, PAGE_CONTROLS },
    { KIT_ICON_KEYS, PAGE_KEYS }, { KIT_ICON_PAD, PAGE_PADS }, { KIT_ICON_STAR, PAGE_ENHANCEMENTS }, { KIT_ICON_SYSTEM, PAGE_ROOT }
};
static int open_tab;

/* The key or button somebody is asked for. */
static struct { bool on, pad; int act, which; } wanted;

void settings_page_open(void)
{
    packs_look(work_user_folder());
}

static LauncherText about_setting(int setting_id)
{
    switch (setting_id) {
    case SETTING_FULLSCREEN:       return L_ABOUT_MODE;
    case SETTING_WINDOW_SIZE:      return L_ABOUT_WINDOW_SIZE;
    case SETTING_VSYNC:            return L_ABOUT_VSYNC;
    case SETTING_RENDER_SCALE:     return L_ABOUT_RESOLUTION;
    case SETTING_ANTI_ALIASING:    return L_ABOUT_EDGES;
    case SETTING_ANISOTROPY:       return L_ABOUT_SHARP;
    case SETTING_TEXTURE_PACKS:    return L_ABOUT_PACK;
    case SETTING_GRAPHICS:         return L_ABOUT_RENDERER;
    case SETTING_SOUND_MODE:       return L_ABOUT_SPEAKERS;
    case SETTING_MOUSE_CAMERA:     return L_ABOUT_MOUSE_CAMERA;
    case SETTING_MOUSE_SPEED:      return L_ABOUT_MOUSE_SPEED;
    case SETTING_MOUSE_INVERT:     return L_ABOUT_MOUSE_Y;
    case SETTING_CAMERA_RETURN:    return L_ABOUT_RETURN;
    case SETTING_SHOULDER_BUTTONS: return L_ABOUT_SHOULDERS;
    case SETTING_BUTTON_PICTURES:  return L_ABOUT_PICTURES;
    case SETTING_CHARGE_CAMERA:    return L_ABOUT_CHARGE;
    case SETTING_SKIP_INTRO:       return L_ABOUT_INTRO;
    case SETTING_FRAME_RATE:       return L_ABOUT_RATE;
    default:                       return LAUNCHER_TEXT_COUNT;
    }
}

static const char *text_of(int number)
{
    return options_text(number, setting_language());
}

/* The value after or before, and around at both ends. */
static int moved(int value, int step, int count)
{
    return (value + step + count) % count;
}

static void draw_choice(float y, MenuPage page, int row)
{
    const int count = row_values(page, row), now = row_value(page, row);
    const char *caption = text_of(row_text(page, row));
    const bool off = row_off(page, row), is_switch = count == 2 && row_value_text(page, row, 0) == T_OFF && row_value_text(page, row, 1) == T_ON;
    /* The text may be gone with the next one that is asked for. */
    char name[128];
    BoxChange change;

    SDL_strlcpy(name, caption, sizeof name);
    change = is_switch ? box_switch(y, name, text_of(row_value_text(page, row, now)), now == 1, off)
                       : box_value(y, name, text_of(row_value_text(page, row, now)), now, count, off);
    if (change.step)
        row_choose(page, row, moved(now, change.step, count));
    if (change.hot && about_setting(row_act(page, row)) < LAUNCHER_TEXT_COUNT)
        box_about(tr(about_setting(row_act(page, row))));
}

static void draw_defaults(float y, MenuPage page)
{
    const UiTouch touch = box_line(y, KIT_ICON_BACK, text_of(T_DEFAULTS), NULL, INK_WHITE, false);

    if (touch.hot)
        box_about(tr(L_ABOUT_DEFAULTS));
    if (touch.chosen)
        page_defaults(page);
}

static void ask(bool pad, int act, int which)
{
    wanted.on = true;
    wanted.pad = pad;
    wanted.act = act;
    wanted.which = which;
    ui_catch(true, pad);
}

/* The answer to it. Escape leaves everything as it was. */
static void take_answer(void)
{
    int code;

    if (!wanted.on)
        return;
    if (ui_take_back()) {
        wanted.on = false;
    } else if (ui_caught(&code)) {
        wanted.on = false;
        if (!wanted.pad)
            wanted.on = !act_take_key((KeyAct)wanted.act, wanted.which, code);
        else if (code != SDL_GAMEPAD_BUTTON_GUIDE + 1)
            gamepads_give((PadAct)wanted.act, code, gamepads_kind(ui_pad_type()));
        else
            wanted.on = true;
    }
    ui_catch(wanted.on, wanted.pad);
}

enum { SLOT_W = 236, SLOT_1 = LINES_X + LINES_W - 372, SLOT_2 = LINES_X + LINES_W - 122 };

/* A line of an act with both its keys. */
static void draw_key_line(float y, KeyAct act)
{
    static const float places[2] = { SLOT_1, SLOT_2 };
    UiTouch touch[2];
    bool hot = false;

    for (int k = 0; k < 2; k++) {
        const int code = setting((SettingId)(SETTING_KEYS + 2 * act + k));
        char label[96];

        SDL_snprintf(label, sizeof label, "%s %d", text_of(T_ACTS + act), k + 1);
        /* The end of a slot takes the key away. */
        touch[k] = ui_touch(places[k] - SLOT_W / 2.0f, y - LINE_H / 2.0f, SLOT_W - (code ? 40 : 0), LINE_H, label, false);
        box_follow(&touch[k]);
        hot |= touch[k].hot;
    }
    box_caption(y, text_of(T_ACTS + act), hot, false);
    for (int k = 0; k < 2; k++) {
        const int code = setting((SettingId)(SETTING_KEYS + 2 * act + k));
        const bool asked = wanted.on && !wanted.pad && wanted.act == (int)act && wanted.which == k;
        char name[64] = "-";

        if (asked) {
            ui_glow(places[k], y, SLOT_W, 46, 1);
            ui_text_in(FONT_TEXT, places[k], y, SLOT_W - 10, ALIGN_MIDDLE, INK_GOLD, text_of(T_PRESS_A_KEY));
            continue;
        }
        if (code)
            menu_key_text(code, setting_language(), name, sizeof name);
        if (touch[k].hot)
            ui_spot(places[k], y, SLOT_W * 1.3f, 110, (SDL_FColor){ 1, 0.80f, 0.35f, 0.7f }, true);
        ui_wide_part(KIT_WIDE_KEY, places[k], y, SLOT_W - 6, 0.72f, (SDL_FColor){ 1, 1, 1, code ? 1 : 0.38f });
        ui_text_in(FONT_SMALL, places[k] - (code && hot ? 12 : 0), y - 3, SLOT_W - 62, ALIGN_MIDDLE, INK_BURNT, name);
        if (code && hot) {
            bool clicked;
            const bool over = ui_pointed(places[k] + SLOT_W / 2.0f - 40, y - LINE_H / 2.0f, 40, LINE_H, &clicked);

            ui_part(KIT_ICON_CROSS, places[k] + SLOT_W / 2.0f - 25, y - 3, over ? 0.34f : 0.27f);
            if (clicked || (touch[k].hot && ui_key(SDLK_DELETE)))
                act_take_key(act, k, 0);
        }
        if (touch[k].hot && code)
            box_removes();
        if (touch[k].chosen)
            ask(false, act, k);
    }
    if (hot)
        box_about(tr(L_ABOUT_KEY));
}

/* Movement, actions, and the camera with the screens, one below the other. */
static void draw_keys(void)
{
    static const MenuPage groups[] = { PAGE_MOVING, PAGE_ACTING, PAGE_LOOKING };
    int count = 1, line = 0;

    for (size_t g = 0; g < SDL_arraysize(groups); g++)
        count += 1 + page_rows(groups[g]);
    box_list_open(count, 0);
    for (size_t g = 0; g < SDL_arraysize(groups); g++) {
        box_heading(box_list_line(line++), text_of(page_title(groups[g])));
        for (int row = 0; row < page_rows(groups[g]); row++)
            draw_key_line(box_list_line(line++), (KeyAct)row_act(groups[g], row));
    }
    draw_defaults(box_list_line(line), PAGE_KEYS);
    box_list_close();
}

/* All that the buttons do; the menu in the game has no room for the four breaths. */
static void draw_pads(void)
{
    static const PadAct acts[PADS] = {
        PAD_JUMP, PAD_CHARGE, PAD_BREATH, PAD_USE, PAD_AIM, PAD_SPECIAL, PAD_CAMERA, PAD_COUNTS, PAD_ATLAS, PAD_PAUSE, PAD_FIRE, PAD_ELECTRIC,
        PAD_WATER, PAD_ICE
    };
    const bool there = ui_pad_there();
    const SDL_GamepadType type = there ? ui_pad_type() : SDL_GAMEPAD_TYPE_XBOXONE;

    if (!there && wanted.on)
        ui_catch(wanted.on = false, false);
    box_list_open(PADS + 1 + !there, 0);
    if (!there)
        ui_text_in(FONT_TEXT, LINES_X + 14, box_list_line(0), LINES_W - 20, ALIGN_LEFT, INK_VIOLET, tr(L_NO_PAD));
    for (int i = 0; i < PADS; i++) {
        const float y = box_list_line(i + !there);
        const char *caption = text_of(pad_act_text(acts[i]));
        const UiTouch touch = there ? ui_touch(LINES_X - 24, y - LINE_H / 2.0f, LINES_W + 48, LINE_H, caption, false) : (UiTouch){ 0 };

        box_follow(&touch);
        box_caption(y, caption, touch.hot, !there);
        if (wanted.on && wanted.act == (int)acts[i])
            ui_text_in(FONT_ROW, SLOT_1 + 120, y, 460, ALIGN_MIDDLE, INK_GOLD, text_of(T_PRESS_A_BUTTON));
        else
            box_pad_button(SLOT_1 + 120, y, gamepads_code(acts[i], gamepads_kind(type)), type);
        if (touch.hot)
            box_about(tr(L_ABOUT_PAD));
        if (touch.chosen)
            ask(true, acts[i], 0);
    }
    draw_defaults(box_list_line(PADS + !there), PAGE_PADS);
    box_list_close();
}

/* A setting the game's menu does not have. */
static void draw_own(float y, LauncherText caption, LauncherText help, SettingId id, const int *values, const char *const *names, int count)
{
    int now = 0;
    BoxChange change;

    while (now + 1 < count && values[now] != setting(id))
        now++;
    change = box_value(y, tr(caption), names[now], now, count, false);
    if (change.step)
        setting_change(id, values[moved(now, change.step, count)]);
    if (change.hot)
        box_about(tr(help));
}

static void draw_system(void)
{
    /* Each in its own words, for somebody who ended up in the wrong one. */
    const char *const languages[LANGUAGES] = { text_of(T_AUTOMATIC), "English", "Deutsch", "Français", "Español", "Italiano", "Nederlands" };
    static const int language_values[LANGUAGES] = { 0, 1, 2, 3, 4, 5, 6 }, log_values[] = { 5, 4, 3, 2, 1 };
    const char *const logs[] = { tr(L_LOG_ERRORS), tr(L_LOG_WARNINGS), text_of(T_NORMAL), tr(L_LOG_DETAILED), tr(L_LOG_ALL) };

    box_list_open(2, 0);
    draw_own(box_list_line(0), L_LANGUAGE, L_ABOUT_LANGUAGE, SETTING_LANGUAGE, language_values, languages, LANGUAGES);
    draw_own(box_list_line(1), L_LOG, L_ABOUT_LOG_LEVEL, SETTING_LOG_LEVEL, log_values, logs, SDL_arraysize(logs));
    box_list_close();
}

static void draw_rows(MenuPage page)
{
    box_list_open(page_rows(page), 0);
    for (int row = 0; row < page_rows(page); row++) {
        const float y = box_list_line(row);

        if (row_kind(page, row) == ROW_CHOICE)
            draw_choice(y, page, row);
        else
            draw_defaults(y, page);
    }
    box_list_close();
}

void draw_settings(void)
{
    BoxTab shown[TABS];
    char names[TABS][64];

    take_answer();
    for (int i = 0; i < TABS; i++) {
        SDL_strlcpy(names[i], i == TAB_SYSTEM ? tr(L_SYSTEM) : text_of(page_title(tabs[i].page)), sizeof names[i]);
        shown[i] = (BoxTab){ tabs[i].icon, names[i], false, NULL };
    }
    open_tab = boxes_open(KIT_ICON_SETTINGS, tr(L_SETTINGS), shown, TABS, open_tab, names[open_tab]);
    if (wanted.on)
        box_waits();
    if (open_tab == TAB_KEYS)
        draw_keys();
    else if (open_tab == TAB_PADS)
        draw_pads();
    else if (open_tab == TAB_SYSTEM)
        draw_system();
    else
        draw_rows(tabs[open_tab].page);
    boxes_close();
}
