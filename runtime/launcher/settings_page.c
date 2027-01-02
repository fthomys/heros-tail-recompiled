#include "screens.h"

#include <math.h>

#include "../discord.h"
#include "../gamepads.h"
#include "../menu_texts.h"
#include "../option_pages.h"
#include "../packs.h"
#include "../settings.h"
#include "remaster.h"
#include "update.h"
#include "work.h"

/* The pages of the options in the game (option_pages.c) with all their rows, so that both say the same, and what only the
 * launcher has. */
enum { TAB_CHEATS = FIRST_PAGES, TAB_SYSTEM, TABS };
static const KitPart icons[TABS] = {
    [PAGE_DISPLAY] = KIT_ICON_DISPLAY, [PAGE_GRAPHICS] = KIT_ICON_GRAPHICS, [PAGE_AWAKENED] = KIT_EGG_OPEN, [PAGE_SOUND] = KIT_ICON_SOUND,
    [PAGE_CONTROLS] = KIT_ICON_CONTROLS, [PAGE_COMFORT] = KIT_ICON_STAR,
    [TAB_CHEATS] = KIT_GEM_0, [TAB_SYSTEM] = KIT_ICON_SYSTEM
};
static int open_tab;

/* The pages somebody went into from the one of the tab, each with the entry that led there. They change between two frames. */
enum { DEEPEST = 2 };
static struct { MenuPage page; int from; } inside[DEEPEST];
static int depth;
static MenuPage page_next = PAGES;

/* The key or button somebody is asked for. */
static struct { bool on, pad; int act, which; } wanted;

void settings_page_open(void)
{
    depth = 0;
    packs_look(work_user_folder());
}

static void turn_page(void)
{
    if (page_next != PAGES && depth < DEEPEST) {
        inside[depth].page = page_next;
        /* Without a controller nothing on that page can be chosen but its last line. */
        inside[depth++].from = ui_new_page(page_next == PAGE_BUTTONS && !ui_pad_there() ? open_tab : TABS);
        box_list_top();
    } else if (depth && !wanted.on && ui_take_back()) {
        ui_new_page(inside[--depth].from);
        box_list_top();
    }
    page_next = PAGES;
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
    if (change.hot && text_about(row_act(page, row)) < LAUNCHER_TEXT_COUNT)
        box_about(tr(text_about(row_act(page, row))));
}

static bool draw_defaults(float y, MenuPage page)
{
    const UiTouch touch = box_line(y, KIT_ICON_BACK, text_of(T_DEFAULTS), NULL, INK_WHITE, false);

    if (touch.hot)
        box_about(tr(page_leads_on(page) && page != PAGE_KEYS && page != PAGE_BUTTONS ? L_ABOUT_DEFAULTS_BELOW : L_ABOUT_DEFAULTS));
    if (touch.chosen)
        page_defaults(page);
    return touch.chosen;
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

/* A line of an act with its button. Without a controller there is nothing to press. */
static void draw_button_line(float y, MenuPage page, int row)
{
    const bool there = ui_pad_there();
    const SDL_GamepadType type = there ? ui_pad_type() : SDL_GAMEPAD_TYPE_XBOXONE;
    const PadAct act = (PadAct)row_act(page, row);
    const char *caption = text_of(row_text(page, row));
    const UiTouch touch = there ? ui_touch(LINES_X - 24, y - LINE_H / 2.0f, LINES_W + 48, LINE_H, caption, false) : (UiTouch){ 0 };

    box_follow(&touch);
    box_caption(y, caption, touch.hot, !there);
    if (wanted.on && wanted.act == (int)act)
        ui_text_in(FONT_ROW, SLOT_1 + 120, y, 460, ALIGN_MIDDLE, INK_GOLD, text_of(T_PRESS_A_BUTTON));
    else
        box_pad_button(SLOT_1 + 120, y, gamepads_code(act, gamepads_kind(type)), type);
    if (touch.hot)
        box_about(tr(L_ABOUT_PAD));
    if (touch.chosen)
        ask(true, act, 0);
}

/* The pages behind one of keys or buttons, one below the other. */
static void draw_groups(MenuPage page)
{
    const bool pads = page == PAGE_BUTTONS, alone = pads && !ui_pad_there();
    int count = 1 + alone, line = 0;

    if (alone && wanted.on)
        ui_catch(wanted.on = false, false);
    for (int group = 0; group < page_rows(page); group++)
        if (row_kind(page, group) == ROW_PAGE)
            count += 1 + page_rows(row_page(page, group));
    box_list_open(count, 0);
    if (alone)
        ui_text_in(FONT_TEXT, LINES_X + 14, box_list_line(line++), LINES_W - 20, ALIGN_LEFT, INK_VIOLET, tr(L_NO_PAD));
    for (int group = 0; group < page_rows(page); group++) {
        const MenuPage acts = row_kind(page, group) == ROW_PAGE ? row_page(page, group) : PAGES;

        if (acts == PAGES)
            continue;
        box_heading(box_list_line(line++), text_of(page_title(acts)));
        for (int row = 0; row < page_rows(acts); row++) {
            const float y = box_list_line(line++);

            if (pads)
                draw_button_line(y, acts, row);
            else
                draw_key_line(y, (KeyAct)row_act(acts, row));
        }
    }
    draw_defaults(box_list_line(line), page);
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

static void draw_switch(float y, LauncherText caption, LauncherText help, SettingId id)
{
    const bool on = setting(id);
    const BoxChange change = box_switch(y, tr(caption), text_of(on ? T_ON : T_OFF), on, false);

    if (change.step)
        setting_change(id, !on);
    if (change.hot)
        box_about(tr(help));
}

/* Only a package can be replaced by a newer one. */
static void draw_updates(float y)
{
    const char *const names[] = { text_of(T_OFF), tr(L_STABLE), tr(L_NIGHTLY) };
    const int now = update_channel() - UPDATES_OFF;
    const BoxChange change = box_value(y, tr(L_UPDATES), names[now], now, SDL_arraysize(names), false);

    if (change.step) {
        setting_change(SETTING_UPDATES, UPDATES_OFF + moved(now, change.step, SDL_arraysize(names)));
        update_look(work_user_folder());
    }
    if (change.hot)
        box_about(tr(L_ABOUT_UPDATES));
}

static void draw_portable(float y)
{
    const bool on = portable_is_on();
    const BoxChange change = box_switch(y, tr(L_PORTABLE), text_of(on ? T_ON : T_OFF), on, portable_is_busy());

    if (change.step)
        portable_box_open();
    if (change.hot)
        box_about(tr(L_ABOUT_PORTABLE));
}

/* Not in the game, whose own options stay without them. */
static void draw_cheats(void)
{
    box_list_open(1, 0);
    draw_switch(box_list_line(0), L_COLLECT_GEMS, L_ABOUT_COLLECT_GEMS, SETTING_COLLECT_GEMS);
    box_list_close();
}

static void draw_system(void)
{
    /* Each in its own words, for somebody who ended up in the wrong one. */
    const char *const languages[LANGUAGES] = { text_of(T_AUTOMATIC), "English", "Deutsch", "Français", "Español", "Italiano", "Nederlands" };
    static const int language_values[LANGUAGES] = { 0, 1, 2, 3, 4, 5, 6 }, log_values[] = { 5, 4, 3, 2, 1 };
    const char *const logs[] = { tr(L_LOG_ERRORS), tr(L_LOG_WARNINGS), text_of(T_NORMAL), tr(L_LOG_DETAILED), tr(L_LOG_ALL) };
    UiTouch touch;
    int line = 0;

    box_list_open(3 + update_packaged() + portable_is_possible() + discord_is_ready(), 0);
    draw_own(box_list_line(line++), L_LANGUAGE, L_ABOUT_LANGUAGE, SETTING_LANGUAGE, language_values, languages, LANGUAGES);
    if (update_packaged())
        draw_updates(box_list_line(line++));
    if (portable_is_possible())
        draw_portable(box_list_line(line++));
    if (discord_is_ready())
        draw_switch(box_list_line(line++), L_DISCORD, L_ABOUT_DISCORD, SETTING_DISCORD);
    draw_own(box_list_line(line++), L_LOG, L_ABOUT_LOG_LEVEL, SETTING_LOG_LEVEL, log_values, logs, SDL_arraysize(logs));
    touch = box_line(box_list_line(line), KIT_ICON_BACK, text_of(T_DEFAULTS), NULL, INK_WHITE, false);
    if (touch.hot)
        box_about(tr(L_ABOUT_DEFAULTS_SYSTEM));
    if (touch.chosen) {
        static const SettingId ours[] = { SETTING_LANGUAGE, SETTING_UPDATES, SETTING_DISCORD, SETTING_LOG_LEVEL };

        for (size_t i = 0; i < SDL_arraysize(ours); i++)
            setting_change(ours[i], setting_default(ours[i]));
        if (update_packaged())
            update_look(work_user_folder());
    }
    box_list_close();
}

static void draw_volume(float y, const char *caption, SettingId id, LauncherText help)
{
    enum { STEPS = 100 / VOLUME_STEP + 1 };
    const int volume = setting(id);
    char text[16];
    BoxChange change;

    SDL_snprintf(text, sizeof text, "%d%%", volume);
    change = box_value(y, caption, text, volume / VOLUME_STEP, STEPS, false);
    /* The game's bars know every number between two steps. */
    if (change.step)
        setting_change(id, SDL_clamp((change.step > 0 ? volume / VOLUME_STEP + 1 : (volume - 1) / VOLUME_STEP) * VOLUME_STEP, 0, 100));
    if (change.hot)
        box_about(tr(help));
}

/* The packs are chosen on a page of their own. */
static void draw_packs_door(float y)
{
    const int now = packs_choice();
    const UiTouch touch = box_door(y, text_of(T_TEXTURE_PACK), packs_name(now) ? packs_name(now) : text_of(now ? T_ALL : T_OFF));

    if (touch.hot)
        box_about(tr(L_ABOUT_PACK));
    if (touch.chosen)
        screen_visit(SCREEN_TEXTURES);
}

static void draw_measure(float y)
{
    /* It needs a game, and the graphics card for itself. */
    const bool off = work_chosen() < 0 || work_is_preparing() || remaster_working();
    const UiTouch touch = box_line(y, KIT_ICON_GRAPHICS, tr(L_GRAPHICS_TEST), NULL, INK_WHITE, off);

    if (touch.hot)
        box_about(tr(L_ABOUT_MEASURE));
    if (touch.chosen && !off)
        measure_box_open(true);
}

/* What only the launcher has of a page stands before its last line. */
static bool has_more(MenuPage page)
{
    return page == PAGE_GRAPHICS || page == PAGE_SOUND;
}

static void draw_more(float y, MenuPage page)
{
    if (page == PAGE_GRAPHICS)
        draw_measure(y);
    else
        draw_volume(y, tr(L_SOUNDS), SETTING_LAUNCHER_VOLUME, L_ABOUT_SOUNDS);
}

static void draw_rows(MenuPage page)
{
    int line = 0, hidden = 0;

    for (int row = 0; row < page_rows(page); row++)
        hidden += row_hidden(page, row);
    box_list_open(page_rows(page) + has_more(page) - hidden, 0);
    for (int row = 0; row < page_rows(page); row++) {
        const RowKind kind = row_kind(page, row);

        if (row_hidden(page, row))
            continue;
        if (kind == ROW_DEFAULTS && has_more(page))
            draw_more(box_list_line(line++), page);
        if (kind == ROW_DEFAULTS) {
            if (draw_defaults(box_list_line(line++), page) && page == PAGE_SOUND)
                setting_change(SETTING_LAUNCHER_VOLUME, setting_default(SETTING_LAUNCHER_VOLUME));
        } else if (kind == ROW_PAGE) {
            if (box_door(box_list_line(line++), text_of(row_text(page, row)), NULL).chosen)
                page_next = row_page(page, row);
        } else if (kind == ROW_VOLUME) {
            draw_volume(box_list_line(line++), text_of(row_text(page, row)), (SettingId)row_act(page, row), text_about(row_act(page, row)));
        } else if (row_act(page, row) == SETTING_TEXTURE_PACKS) {
            draw_packs_door(box_list_line(line++));
        } else {
            draw_choice(box_list_line(line++), page, row);
        }
    }
    box_list_close();
}

void draw_settings(void)
{
    BoxTab shown[TABS];
    char names[TABS][64], heading[64];
    int tab;

    take_answer();
    turn_page();
    for (int i = 0; i < TABS; i++) {
        SDL_strlcpy(names[i], i == TAB_SYSTEM ? tr(L_SYSTEM) : i == TAB_CHEATS ? tr(L_CHEATS) : text_of(page_title((MenuPage)i)), sizeof names[i]);
        shown[i] = (BoxTab){ icons[i], names[i], false, NULL };
    }
    SDL_strlcpy(heading, depth ? text_of(page_title(inside[depth - 1].page)) : names[open_tab], sizeof heading);
    tab = boxes_open(KIT_ICON_SETTINGS, tr(L_SETTINGS), shown, TABS, open_tab, heading);
    if (tab != open_tab || boxes_tab_chosen())
        depth = 0;
    open_tab = tab;
    if (wanted.on)
        box_waits(wanted.pad);
    if (open_tab == TAB_SYSTEM)
        draw_system();
    else if (open_tab == TAB_CHEATS)
        draw_cheats();
    else if (!depth)
        draw_rows((MenuPage)open_tab);
    else if (inside[depth - 1].page == PAGE_KEYS || inside[depth - 1].page == PAGE_BUTTONS)
        draw_groups(inside[depth - 1].page);
    else
        draw_rows(inside[depth - 1].page);
    boxes_close();
}
