#include "launcher.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

#ifdef _WIN32
#include <windows.h>
#endif

#include "../controls.h"
#include "../links.h"
#include "../log.h"
#include "../menu_texts.h"
#include "../option_pages.h"
#include "../profiles.h"
#include "../settings.h"
#include "../version.h"
#include "discs.h"
#include "move.h"
#include "remaster.h"
#include "screens.h"
#include "update.h"
#include "work.h"

static Screen screen, screen_next = SCREENS;
/* The game follows the measuring by itself and gets these options, and this program ends with it (launcher_measure_and_play()). */
static struct { bool on, measured, played; const char *const *more; int count, code; } once;
static int main_focus;
/* The page a line of which led to this one, SCREENS for none, and which entry that was. */
static struct { Screen from; int focus; bool back; } visit = { .from = SCREENS };
static bool failed, quit;
/* What went wrong on a page; LAUNCHER_TEXT_COUNT when it was the work. */
static LauncherText fault_text = LAUNCHER_TEXT_COUNT;

/* Another page comes with the next frame, so that the one that is drawn stays whole. */
void screen_open(Screen next)
{
    screen_next = next;
    visit.from = SCREENS;
}

void screen_visit(Screen next)
{
    screen_next = next;
    visit.from = screen;
}

static void go_back(void)
{
    screen_next = visit.from == SCREENS ? SCREEN_MAIN : visit.from;
    visit.back = visit.from != SCREENS;
}

void show_fault(LauncherText text)
{
    fault_text = text;
    failed = true;
}

static void turn_page(void)
{
    int focus;

    if (screen_next == SCREENS)
        return;
    focus = visit.back ? visit.focus : screen_next == SCREEN_MAIN ? main_focus
          : screen_next == SCREEN_DISCS ? discs_page_show(work_is_preparing() ? work_progress()->disc : work_chosen()) : 0;
    focus = ui_new_page(focus);
    if (screen == SCREEN_MAIN)
        main_focus = focus;
    if (screen == visit.from)
        visit.focus = focus;
    if (visit.back)
        visit.from = SCREENS;
    visit.back = false;
    screen = screen_next;
    screen_next = SCREENS;
    boxes_pop();
    if (screen == SCREEN_SETTINGS)
        settings_page_open();
    else if (screen == SCREEN_SAVES)
        saves_page_open();
    else if (screen == SCREEN_TEXTURES)
        textures_page_open();
}

/* The dialog for files */

/* It may answer on a thread of its own. */
static SDL_Mutex *answer_lock;
static char answer[2048], script_answer[2048];
static bool answered;

static void SDLCALL take_answer(void *data, const char *const *files, int filter)
{
    (void)data;
    (void)filter;
    if (!files || !files[0])
        return;
    SDL_LockMutex(answer_lock);
    SDL_strlcpy(answer, files[0], sizeof answer);
    answered = true;
    SDL_UnlockMutex(answer_lock);
}

void ask_for_file(LauncherText name, const char *kinds)
{
    /* SDL reads them until the dialog answers. */
    static SDL_DialogFileFilter filters[2];
    const char *const given[] = { script_answer, NULL };

    if (script_answer[0]) {
        take_answer(NULL, given, 0);
        return;
    }
    filters[0] = (SDL_DialogFileFilter){ tr(name), kinds };
    filters[1] = (SDL_DialogFileFilter){ tr(L_ALL_FILES), "*" };
    SDL_ShowOpenFileDialog(take_answer, NULL, ui_window(), filters + !kinds, 1 + (kinds != NULL), NULL, false);
}

/* Whether the answer that is waited for is an image to prepare, or belongs to a page. */
static bool wants_image;

void ask_for_image(void)
{
    wants_image = true;
    ask_for_file(L_DISC_IMAGES, "iso;xiso");
}

bool file_answered(char *path, size_t size)
{
    bool now;

    SDL_LockMutex(answer_lock);
    now = answered;
    answered = false;
    if (now)
        SDL_strlcpy(path, answer, size);
    SDL_UnlockMutex(answer_lock);
    return now;
}

void show_page(const char *address)
{
    if (!SDL_OpenURL(address))
        log_line(LOG_WARN, "launcher", "cannot open %s: %s", address, SDL_GetError());
}

void show_path(const char *path)
{
    char address[1400];

    SDL_snprintf(address, sizeof address, "file://%s%s", path[0] == '/' ? "" : "/", path);
    for (char *c = address; *c; c++)
        if (*c == '\\')
            *c = '/';
    show_page(address);
}

/* The valley */

/* When the way into the gate began, 0 while nobody plays. */
static Uint64 diving;
enum { DIVE = 1150 };
/* The game goes on by itself once the valley is awake, because it was to be played before it had to be translated again. */
static bool plays_on;

static struct {
    float front, light, locked, heat, away, dive;
    SceneTint tint;
    bool known, was_awake;
} valley;

static void tint_towards(SceneTint *tint, const SceneTint *goal)
{
    float *now = (float *)tint;
    const float *to = (const float *)goal;

    for (size_t i = 0; i < sizeof *tint / sizeof *now; i++)
        now[i] = ui_towards(now[i], to[i], 4);
}

/* The land lives while any disc is ready. Until then it follows how far the first one is translated. */
static void draw_valley(void)
{
    const WorkProgress *now = work_progress();
    const bool awake = work_chosen() >= 0, working = !awake && work_is_preparing();
    /* The last of it is far away: it has to be reached at the end and not before. */
    const float goal = awake ? SCENE_AWAKE : working ? 1.6f + 21 * powf(now->done, 1.35f) : 0;
    const SceneTint *tint = &disc_look(awake ? work_chosen() : now->disc)->tint;
    SceneState state;

    if (!valley.known) {
        valley.locked = awake ? 0.0f : 1.0f;
        valley.light = awake ? 1.0f : 0.0f;
        valley.front = goal;
        valley.tint = *tint;
    } else if (awake && !valley.was_awake) {
        valley.tint = *tint;
        scene_burst();
    }
    valley.known = true;
    valley.was_awake = awake;
    valley.locked = ui_towards(valley.locked, awake ? 0.0f : 1.0f, awake ? 4.0f : 2.0f);
    valley.light = ui_towards(valley.light, awake ? 1.0f : 0.0f, awake ? 2.2f : 3.0f);
    valley.heat = ui_towards(valley.heat, working ? 1.5f + 2.2f * now->done : 1.0f, 3);
    tint_towards(&valley.tint, tint);
    /* It withers fast when somebody gives up, and wakes up at the end in one long wave. */
    if (goal >= SCENE_AWAKE && valley.front < SCENE_AWAKE)
        valley.front = ui_step() > 0 ? SDL_min(SCENE_AWAKE, valley.front + ui_step() * (9 + valley.front * 0.5f)) : SCENE_AWAKE;
    else
        valley.front = ui_towards(valley.front, goal, goal < valley.front ? 1.4f : 2.2f);
    if (diving) {
        const float t = SDL_min(1.0f, (SDL_GetTicks() - diving) / (float)DIVE);

        valley.dive = t * t * (3 - 2 * t);
    } else {
        valley.dive = ui_towards(valley.dive, 0, 3.2f);
    }
    valley.away = ui_towards(valley.away, screen != SCREEN_MAIN || failed ? 1.0f : 0.0f, 7);
    state = (SceneState){
        .front = valley.front, .light = valley.light, .tint = valley.tint, .locked = valley.locked, .heat = valley.heat,
        .away = valley.away, .dive = valley.dive
    };
    ui_scene(&state);
}

static bool gate_hot;

/* On the board beside the gate: the disc that is behind it, and what the gate does while it is pointed at. */
static void draw_board(bool in_the_valley)
{
    static const float corners[8] = SCENE_BOARD;
    static float turned;
    const char *text;

    if (work_chosen() < 0 || (!in_the_valley && screen != SCREEN_MAIN))
        return;
    if (!diving)
        turned = ui_towards(turned, gate_hot ? 1.0f : 0.0f, 13);
    text = tr(turned > 0.5f ? L_PLAY : disc_look(work_chosen())->name);
    if (!in_the_valley)
        ui_push_between(corners, BOARD_W, BOARD_H);
    ui_push(BOARD_W / 2.0f, BOARD_H / 2.0f, SDL_min(1.0f, 226 / SDL_max(1.0f, ui_text_width(FONT_TITLE, text))), 0, (in_the_valley ? 1.0f : 0.92f) * fabsf(2 * turned - 1));
    ui_text(FONT_TITLE, 0, 0, ALIGN_MIDDLE, INK_BURNT, text);
    ui_pop();
    if (!in_the_valley)
        ui_pop();
}

/* Playing and preparing */

/* The way through the gate. Whatever page was open is closed, so that the launcher is at its front after the game. */
static void enter_game(bool started)
{
    plays_on = false;
    if (!started) {
        failed = true;
        return;
    }
    if (screen != SCREEN_MAIN)
        screen_open(SCREEN_MAIN);
    if (ui_moves())
        diving = SDL_GetTicks();
}

void play_disc(int disc_number)
{
    work_choose(disc_number);
#ifdef _WIN32
    /* Only the program somebody uses may bring a window to the front, and the game is another one. */
    AllowSetForegroundWindow(ASFW_ANY);
#endif
    enter_game(work_play(once.more, once.count));
}

void prepare_disc(const char *image, int disc_number)
{
    discs_page_show(image ? -1 : disc_number);
    if (!work_prepare(image, disc_number))
        failed = true;
    /* Nobody should miss how the valley wakes up. */
    else if (work_chosen() < 0 && screen != SCREEN_MAIN)
        screen_open(SCREEN_MAIN);
}

/* The window is gone while the game runs. */
static bool away;

/* The game's window is there by the time the way into the gate is over. */
static void hide_for_game(void)
{
    if (!work_is_playing() || away || (diving && SDL_GetTicks() - diving < DIVE))
        return;
    away = true;
    SDL_HideWindow(ui_window());
    ui_rest();
    sounds_rest(true);
}

static void come_back(void)
{
    diving = 0;
    if (!away)
        return;
    away = false;
    sounds_rest(false);
    ui_wake();
    if (SDL_getenv("HT_HIDE_WINDOW"))
        return;
    SDL_ShowWindow(ui_window());
    SDL_RaiseWindow(ui_window());
}

/* What test scripts have to ask for. */
static bool may_measure = true;

/* A new player's computer is measured as soon as there is a game to do it with and the valley is awake, and that of somebody who was never
 * asked for the style. */
static void measure_first(void)
{
    static bool tried;

    if (tried || once.on || !may_measure || failed || plays_on || update_box_is_open() || portable_box_is_open() || screen != SCREEN_MAIN || screen_next != SCREENS || work_chosen() < 0
        || work_is_preparing() || work_is_playing() || remaster_working() || (ui_moves() && valley.front < SCENE_AWAKE)
        || (setting(SETTING_STYLE_ASKED) && (profile_now() != PROFILE_AUTOMATIC || profile_is_measured())))
        return;
    tried = true;
    measure_box_open(false);
}

static void measure_and_play(void)
{
    const bool again = setting(SETTING_MEASURE_NEXT);

    if (!once.on || once.played || failed || measure_box_is_open() || work_is_preparing() || work_is_playing() || work_chosen() < 0
        || (ui_moves() && valley.front < SCENE_AWAKE))
        return;
    if (!once.measured) {
        once.measured = true;
        setting_change(SETTING_MEASURE_NEXT, 0);
        if (measure_box_open(again))
            return;
    }
    once.played = true;
    play_disc(work_chosen());
}

/* After an update a disc is translated again before anybody has to ask, once: whoever cancels that begins it again by hand. */
static void renew_disc(void)
{
    static bool tried;
    const int disc_number = work_to_renew();

    if (disc_number < 0 || !work_too_old(disc_number) || tried || failed || work_is_preparing() || work_is_playing() || update_box_is_open() || portable_box_is_open() || remaster_working())
        return;
    tried = true;
    if (!work_prepare(NULL, disc_number))
        failed = true;
}

/* Once at every start, as the driver may be another one since, and again when other ones are needed. */
static void make_shaders(void)
{
    enum { SETTLED = 1500 /* ms, for whoever goes through the values of a setting */ };
    static int made, wanted;
    static Uint64 since;
    const int needed = 1 + work_chosen() + 100 * setting(SETTING_ANTI_ALIASING) + 1000 * setting(SETTING_AUTO_ANTI_ALIASING) + 10000 * setting(SETTING_AWAKENED_ANTI_ALIASING);

    if (needed != wanted) {
        wanted = needed;
        since = SDL_GetTicks();
    }
    if (made == needed || SDL_GetTicks() - since < SETTLED || once.on || !may_measure || failed || plays_on || diving || measure_box_is_open() || portable_box_is_open() || remaster_working())
        return;
    if (work_make_shaders())
        made = needed;
}

static void follow_work(void)
{
    const WorkEvent event = work_follow();

    if (event == WORK_MEASURED)
        measure_box_ended();
    if (event == WORK_NOTHING || event == WORK_MEASURED)
        return;
    if (once.played && (event == WORK_GAME_ENDED || (event == WORK_FAILED && work_progress()->fault == FAULT_GAME))) {
        once.code = event == WORK_FAILED ? work_progress()->code : 0;
        quit = true;
        return;
    }
    if (event == WORK_MAKES_AGAIN || event == WORK_GAME_ENDED || event == WORK_FAILED)
        come_back();
    if (event == WORK_MAKES_AGAIN)
        screen_open(SCREEN_MAIN);
    /* Somebody who went to another page meanwhile is not taken away from there. */
    plays_on = event == WORK_MADE_AGAIN && screen == SCREEN_MAIN && screen_next == SCREENS;
    failed = event == WORK_FAILED;
}

static void play_on(void)
{
    if (plays_on && (!ui_moves() || valley.front >= SCENE_AWAKE))
        enter_game(work_play_on());
}

/* The pages */

/* A line in a box of its own around x, y, or two with one above it. */
static void draw_notes(float x, float y, UiEdge edge, const char *above, const char *text)
{
    enum { MOST = 780 };
    const float next = above ? 1.5f * ui_font_size(FONT_TEXT) : 0;
    const float wide = SDL_max(ui_text_width(FONT_TEXT, text), above ? ui_text_width(FONT_TEXT, above) : 0), w = SDL_min((float)MOST, wide) + 72;

    ui_box(x - w / 2, y - 31 - next / 2, w, 62 + next, edge, 41);
    if (above)
        ui_text_in(FONT_TEXT, x, y - next / 2, MOST, ALIGN_MIDDLE, INK_WHITE, above);
    ui_text_in(FONT_TEXT, x, y + next / 2, MOST, ALIGN_MIDDLE, INK_WHITE, text);
}

static void draw_note(float x, float y, UiEdge edge, const char *text)
{
    draw_notes(x, y, edge, NULL, text);
}

/* The first line of the menu and the gate do the same. */
static LauncherText go_text(void)
{
    return work_chosen() >= 0 ? L_PLAY : work_is_preparing() ? L_PROGRESS : work_to_renew() >= 0 ? L_AGAIN : L_CHOOSE_IMAGE;
}

static void go(void)
{
    if (work_chosen() >= 0)
        play_disc(work_chosen());
    else if (work_is_preparing())
        screen_open(SCREEN_DISCS);
    else if (work_to_renew() >= 0)
        prepare_disc(NULL, work_to_renew());
    else
        ask_for_image();
}

static const float gate[4] = SCENE_GATE;
enum { STONES_Y = 842, NOTE_Y = 958 };

/* With more than one disc there is a stone for each in front of the gate, which takes the colours of the chosen one. */
static void draw_stones(void)
{
    enum { WIDE = 158, ROOM = 640 };
    int owned[MOST_OWNED];
    const int count = discs_owned(owned);
    const float step = SDL_min((float)WIDE, (float)ROOM / SDL_max(count, 1)), size = 0.80f * step / WIDE;

    for (int i = 0; i < count && count > 1; i++) {
        const int number = owned[i];
        const bool working = work_is_preparing() && work_progress()->disc == number, mine = number == work_chosen();
        const char *name = tr(disc_look(number)->name);
        const float x = gate[0] + (i - (count - 1) / 2.0f) * step, y = STONES_Y - (mine ? 16 + 3 * sinf(ui_now() * 1.5f) : 0);
        const UiTouch touch = ui_touch(x - step / 2, STONES_Y - 80 * size, step, 150 * size, name, false);

        ui_spot(x, STONES_Y + 58 * size, 250 * size, 84 * size, (SDL_FColor){ 0.02f, 0.01f, 0.05f, 0.95f }, false);
        if (touch.hot || mine)
            ui_glow(x, y, 236 * size, 200 * size, touch.hot ? 1 : 0.55f);
        disc_stone(number, x, y, size * (touch.hot ? 1.06f : 1), false, working ? 0.15f + 0.6f * work_progress()->done : mine ? 1 : 0.62f);
        if (working)
            ui_ring(x, y, 92 * size, work_progress()->done);
        if (touch.hot && !work_is_preparing())
            draw_note(x, NOTE_Y, EDGE_VIOLET, name);
        if (!touch.chosen)
            continue;
        if (working)
            screen_open(SCREEN_DISCS);
        else if (mine)
            play_disc(number);
        else if (work_unready(number)) {
            if (!work_is_preparing())
                prepare_disc(NULL, number);
        } else
            work_choose(number);
    }
}

/* When it takes more than a moment. Nobody has to wait for it: the game goes on with them itself. */
static void draw_shaders(void)
{
    enum { AFTER = 1500 };
    static Uint64 since;
    char text[120];

    if (work_shaders_made() < 0 || work_is_preparing()) {
        since = 0;
        return;
    }
    if (!since)
        since = SDL_GetTicks();
    if (SDL_GetTicks() - since < AFTER)
        return;
    SDL_snprintf(text, sizeof text, "%s  %d%%", options_text(T_COMPILING, setting_language()), (int)(100 * work_shaders_made()));
    draw_note(gate[0], NOTE_Y, EDGE_VIOLET, text);
}

/* What the gate says when it is pointed at, and how far it is while the first disc is translated. */
static void draw_gate(void)
{
    const WorkProgress *now = work_progress();
    const bool ready = work_chosen() >= 0, working = work_is_preparing();
    const UiTouch touch = ui_thing(THING_GATE, tr(ready ? disc_look(work_chosen())->name : go_text()));
    char text[120];

    gate_hot = touch.hot;
    if (working && !ready) {
        SDL_snprintf(text, sizeof text, "%d%%", (int)(100 * now->done));
        ui_ring(gate[0], gate[1] + 14, 250, now->done);
        ui_text(FONT_TITLE, gate[0], gate[1] + 12, ALIGN_MIDDLE, INK_WHITE, text);
    }
    if (working) {
        disc_step_text(text, sizeof text);
        draw_notes(gate[0], NOTE_Y, EDGE_GREEN, work_is_renewing() ? tr(L_TOO_OLD) : NULL, text);
    } else if (touch.hot && !ready) {
        draw_note(gate[0], NOTE_Y, EDGE_VIOLET, tr(go_text()));
    }
    draw_shaders();
    if (touch.chosen)
        go();
}

static void draw_discord(void)
{
    enum { SIDE = 104, W = 220, X = STAGE_W - 26 - W / 2, Y = 946, TEXT_Y = Y + 70 };
    static const char name[] = "Project Discord";
    const UiTouch touch = ui_touch(X - W / 2, Y - SIDE / 2, W, TEXT_Y + 18 - (Y - SIDE / 2), name, false);

    if (touch.hot)
        ui_glow(X, Y, 2.1f * SIDE, 1.6f * SIDE, 1);
    ui_discord(X, Y, SIDE * (touch.hot ? 1.06f : 1));
    ui_text(FONT_SMALL, X, TEXT_Y, ALIGN_MIDDLE, touch.hot ? INK_GOLD : INK_WHITE, name);
    if (touch.chosen)
        show_page(LINK_DISCORD_ADDRESS);
}

static void draw_main(void)
{
    enum { X = 92, W = 520, ROW = 62, TOP = 448 };
    /* The last one is only there with a newer version. The others stay where they are, also when it comes later. */
    const struct { LauncherText text; Screen leads; } rows[] = {
        { go_text(), SCREEN_MAIN }, { L_DISCS, SCREEN_DISCS }, { L_SAVES, SCREEN_SAVES },
        { L_SETTINGS, SCREEN_SETTINGS }, { L_TEXTURES, SCREEN_TEXTURES }, { L_TOOLS, SCREEN_TOOLS }, { L_QUIT, SCREENS },
        { L_UPDATE, SCREENS }
    };
    const size_t count = SDL_arraysize(rows) - !update_box_offers();
    const float h = 122 + ROW * count;
    const BoxHint hint = { DOES_SELECT, tr(L_SELECT) };
    char build[160], line[200];

    ui_box(X, TOP, W, h, EDGE_WHITE, 3);
    for (size_t i = 0; i < count; i++) {
        const float y = TOP + 58 + i * ROW, x = X + W / 2;
        const UiTouch touch = ui_touch(X + 20, y - ROW / 2.0f, W - 40, ROW, tr(rows[i].text), false);

        if (touch.hot) {
            ui_glow(x, y, W - 70, 56, 1);
            box_gem(x - SDL_min(W - 180.0f, ui_text_width(FONT_ROW, tr(rows[i].text))) * 0.53f - 46, y, 0.92f);
        }
        ui_push(x, y, touch.hot ? 1.06f : 1, 0, 1);
        ui_text_in(FONT_ROW, 0, 0, W - 180, ALIGN_MIDDLE,
                   i == 0 ? INK_GOLD : rows[i].text == L_UPDATE ? INK_GREEN : INK_WHITE, tr(rows[i].text));
        ui_pop();
        if (rows[i].leads == SCREEN_TEXTURES && textures_progress() >= 0) {
            SDL_snprintf(line, sizeof line, "%d%%", textures_progress());
            ui_text(FONT_SMALL, X + W - 44, y, ALIGN_RIGHT, INK_GREEN, line);
        }
        if (!touch.chosen)
            continue;
        if (rows[i].text == L_UPDATE)
            update_box_open();
        else if (rows[i].leads == SCREENS)
            quit = true;
        else if (rows[i].leads != SCREEN_MAIN)
            screen_open(rows[i].leads);
        else
            go();
    }
    box_hints(X + W / 2, TOP + h - 48, ALIGN_MIDDLE, &hint, 1);
    draw_gate();
    draw_stones();
    draw_discord();
    ui_push(X + W / 2 + 10, TOP - 206 + 5 * sinf(ui_now() * 0.9f), 0.76f, 0.9f * sinf(ui_now() * 0.6f), 1);
    ui_logo(0, 0);
    ui_pop();
    version_build_line(build, sizeof build);
    SDL_snprintf(line, sizeof line, "%s, %s", version_project, build);
    ui_push(0, 0, 1, 0, 0.62f);
    ui_text(FONT_SMALL, STAGE_W - 26, STAGE_H - 26, ALIGN_RIGHT, INK_WHITE, line);
    ui_pop();
}

static void draw_tools(void)
{
    static const struct { KitPart icon; LauncherText text, about; } rows[] = {
        { KIT_ICON_LOG, L_OPEN_LOG, L_ABOUT_LOG }, { KIT_ICON_FOLDER, L_USER_FOLDER, L_ABOUT_FOLDER }, { KIT_ICON_STAR, L_PROJECT_PAGE, L_ABOUT_PROJECT },
        /* A name and an address, the same in every language */
        { (KitPart)BOX_DISCORD, LAUNCHER_TEXT_COUNT, LAUNCHER_TEXT_COUNT }
    };
    const BoxTab tab = { KIT_ICON_TOOLS, tr(L_TOOLS), false };

    boxes_open(KIT_ICON_TOOLS, tr(L_TOOLS), &tab, 1, 0, tr(L_TOOLS));
    for (size_t i = 0; i < SDL_arraysize(rows); i++) {
        const bool discord = rows[i].text == LAUNCHER_TEXT_COUNT;
        const UiTouch touch = box_line(LINES_Y + 30 + i * 84, rows[i].icon, discord ? "Discord" : tr(rows[i].text), NULL, INK_WHITE, false);

        if (touch.hot)
            box_about(discord ? LINK_DISCORD_NAME : tr(rows[i].about));
        if (!touch.chosen)
            continue;
        if (i == 0)
            show_path(log_path());
        else if (i == 1)
            show_path(work_user_folder());
        else
            show_page(discord ? LINK_DISCORD_ADDRESS : LINK_GITHUB_ADDRESS);
    }
    boxes_close();
}

/* An address of the project's page with a report that is written already. Nothing is sent before somebody does it there. */
static void report_version(const char *build)
{
    char address[900] = LINK_GITHUB_ADDRESS "/issues/new?title=Another+version+of+the+disc&body=";
    size_t length = strlen(address);

    for (const char *c = build; *c && length + 4 < sizeof address; c++)
        length += (size_t)SDL_snprintf(address + length, sizeof address - length, SDL_isalnum((unsigned char)*c) ? "%c" : "%%%02X", (unsigned char)*c);
    show_page(address);
}

static void draw_fault(void)
{
    const WorkProgress *now = work_progress();
    const bool own = fault_text < LAUNCHER_TEXT_COUNT, report = !own && now->fault == FAULT_NEW_VERSION;
    char text[200];
    float buttons;

    if (own)
        SDL_strlcpy(text, tr(fault_text), sizeof text);
    else
        SDL_snprintf(text, sizeof text, tr(work_fault_text(now->fault)), now->code);
    buttons = box_message_open(EDGE_RED, KIT_ICON_CROSS, tr(L_FAULT), &(BoxMessage){ .text = text, .detail = !own && now->detail[0] ? now->detail : NULL });
    if (box_message_back(buttons, 0, tr(L_CLOSE))) {
        failed = false;
        fault_text = LAUNCHER_TEXT_COUNT;
        box_alone_over();
    }
    if (box_message_button(buttons, 1, tr(report ? L_REPORT : L_OPEN_LOG))) {
        if (report)
            report_version(now->detail);
        else
            show_path(log_path());
    }
    box_alone_close();
}

/* How loud the launcher is, at the top right of every page. For the pointer alone: keys would come across it on their way
 * through each page, and have a line in the settings. */
static void draw_volume(void)
{
    enum { X = 1396, Y = 26, W = 498, H = 66, MIDDLE = Y + H / 2, TRACK = X + 240, TRACK_W = 136 };
    static int before;          /* what comes back after silence */
    static bool pulling;
    const int volume = setting(SETTING_LAUNCHER_VOLUME);
    int wanted = volume;
    float at, x;
    bool over, silence, pulled;
    char text[16];

    if (!sounds_there())
        return;
    if (volume)
        before = volume;
    ui_box(X, Y, W, H, EDGE_VIOLET, 47);
    over = ui_pointed(X + 12, Y, 58, H, &silence);
    if (silence)
        wanted = volume ? 0 : before ? before : setting_default(SETTING_LAUNCHER_VOLUME);
    pulled = ui_pulled(TRACK - 10, Y, TRACK_W + 20, H, &at);
    if (pulled)
        wanted = VOLUME_STEP * (int)lroundf(SDL_clamp((at * (TRACK_W + 20) - 10) / TRACK_W, 0.0f, 1.0f) * 100 / VOLUME_STEP);
    if (wanted != volume)
        setting_change(SETTING_LAUNCHER_VOLUME, wanted);
    /* Once it is let go, so that the new volume can be heard. */
    if (silence || (pulling && !pulled))
        ui_says(SOUND_SELECT);
    pulling = pulled;
    x = TRACK + TRACK_W * wanted / 100.0f;
    ui_part_as(KIT_ICON_SOUND, X + 42, MIDDLE, over ? 0.74f : 0.66f, 0, (SDL_FColor){ 1, 1, 1, wanted ? 1 : 0.45f });
    if (!wanted)
        ui_line(X + 24, MIDDLE + 17, X + 60, MIDDLE - 17, 5, INK_RED);
    /* The game has a volume of its own. The word is the same in every language. */
    ui_text(FONT_SMALL, X + 92, MIDDLE, ALIGN_LEFT, INK_WHITE, "Launcher");
    ui_line(TRACK, MIDDLE, TRACK + TRACK_W, MIDDLE, 6, INK_FADED);
    if (wanted)
        ui_line(TRACK, MIDDLE, x, MIDDLE, 6, INK_GOLD);
    ui_part(KIT_DOT_ON, x, MIDDLE, 1.15f);
    SDL_snprintf(text, sizeof text, "%d%%", wanted);
    ui_text(FONT_SMALL, X + W - 24, MIDDLE, ALIGN_RIGHT, INK_WHITE, text);
}

/* For the pictures of tools/package_art.py: only the valley, with the life this far from the gate; negative for never. */
static float valley_alone = -1, valley_dark;

static void draw_valley_alone(void)
{
    const bool awake = valley_alone >= SCENE_AWAKE;
    SceneState state = {
        .front = valley_alone, .light = awake ? 1.0f : 0.0f, .tint = disc_look(0)->tint, .locked = awake ? 0.0f : 1.0f,
        .heat = awake || valley_alone <= 0 ? 1.0f : 2.6f, .away = valley_dark
    };

    ui_scene(&state);
}

static void draw(void)
{
    char image[2048];

    boxes_begin();
    turn_page();
    ui_begin();
    if (valley_alone >= 0) {
        draw_valley_alone();
        return;
    }
    if (ui_board_open()) {
        draw_board(true);
        ui_board_close();
        draw_valley();
    } else {
        draw_valley();
        if (!diving)
            draw_board(false);
    }
    if (diving) {
        ui_end();
        return;
    }
    if (wants_image && file_answered(image, sizeof image)) {
        wants_image = false;
        prepare_disc(image, -1);
    }
    ui_disabled(failed || measure_box_is_open() || update_box_is_open() || portable_box_is_open());
    switch (screen) {
    case SCREEN_DISCS:
        draw_discs();
        break;
    case SCREEN_SAVES:
        draw_saves();
        break;
    case SCREEN_SETTINGS:
        draw_settings();
        break;
    case SCREEN_TEXTURES:
        draw_textures();
        break;
    case SCREEN_TOOLS:
        draw_tools();
        break;
    default:
        draw_main();
    }
    ui_disabled(false);
    if (failed)
        draw_fault();
    else if (measure_box_is_open())
        draw_measure_box();
    else if (update_box_is_open())
        draw_update_box();
    else if (portable_box_is_open())
        draw_portable_box();
    draw_volume();
    if (screen != SCREEN_MAIN && ui_take_back())
        go_back();
}

/* Test scripts (docs/launcher/testing.md) */

static struct {
    char *text, *next;
    Uint64 wait_until;
    bool wants_shot;
} script;

/* A controller that only SDL knows. Whoever asks for it first connects it. */
static SDL_Joystick *script_pad(void)
{
    static SDL_Joystick *pad;

    if (!pad) {
        SDL_VirtualJoystickDesc about;

        SDL_INIT_INTERFACE(&about);
        about.type = SDL_JOYSTICK_TYPE_GAMEPAD;
        about.naxes = SDL_GAMEPAD_AXIS_COUNT;
        about.nbuttons = SDL_GAMEPAD_BUTTON_COUNT;
        about.vendor_id = 0x045E;
        about.product_id = 0x02EA;
        pad = SDL_OpenJoystick(SDL_AttachVirtualJoystick(&about));
        SDL_SetJoystickVirtualAxis(pad, SDL_GAMEPAD_AXIS_LEFT_TRIGGER, SDL_JOYSTICK_AXIS_MIN);
        SDL_SetJoystickVirtualAxis(pad, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER, SDL_JOYSTICK_AXIS_MIN);
    }
    return pad;
}

/* It stays down until `pad` presses it again. */
static void hold_pad(const char *button)
{
    const SDL_GamepadButton number = SDL_GetGamepadButtonFromString(button);

    if (number != SDL_GAMEPAD_BUTTON_INVALID)
        SDL_SetJoystickVirtualButton(script_pad(), number, true);
}

static void press_pad(const char *button)
{
    SDL_Joystick *pad = script_pad();
    const SDL_GamepadButton number = SDL_GetGamepadButtonFromString(button);

    if (number == SDL_GAMEPAD_BUTTON_INVALID)
        return;
    SDL_SetJoystickVirtualButton(pad, number, true);
    SDL_UpdateJoysticks();
    SDL_SetJoystickVirtualButton(pad, number, false);
    SDL_UpdateJoysticks();
}

static void tilt_stick(float x, float y)
{
    SDL_Joystick *pad = script_pad();

    SDL_SetJoystickVirtualAxis(pad, SDL_GAMEPAD_AXIS_LEFTX, (Sint16)(x * SDL_JOYSTICK_AXIS_MAX));
    SDL_SetJoystickVirtualAxis(pad, SDL_GAMEPAD_AXIS_LEFTY, (Sint16)(y * SDL_JOYSTICK_AXIS_MAX));
}

static void press_key(const char *name)
{
    SDL_Event event = { .key = { .type = SDL_EVENT_KEY_DOWN, .key = SDL_GetKeyFromName(name), .down = true } };

    event.key.scancode = SDL_GetScancodeFromKey(event.key.key, NULL);
    ui_event(&event);
}

static void load_script(void)
{
    const char *path = SDL_getenv("HT_LAUNCHER_SCRIPT");

    script.text = path ? SDL_LoadFile(path, NULL) : NULL;
    script.next = script.text;
    if (path && !script.text)
        log_line(LOG_ERROR, "launcher", "no script: %s", SDL_GetError());
    if (!script.text)
        return;
    ui_calm(true);
    may_measure = false;
    /* The window is hidden then, and SDL would keep the controller for itself. */
    SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "1");
}

static bool until(const char *what)
{
    static const char *const names[SCREENS] = { "main", "discs", "saves", "settings", "textures", "tools" };

    if (!SDL_strcmp(what, "fault"))
        return failed;
    if (!SDL_strcmp(what, "ready"))
        return !work_is_preparing() && work_chosen() >= 0;
    if (!SDL_strcmp(what, "game"))
        return work_is_playing();
    if (!SDL_strcmp(what, "measured"))
        return !work_is_measuring();
    if (!SDL_strcmp(what, "measuring"))
        return work_is_measuring();
    if (!SDL_strcmp(what, "rested"))
        return !remaster_working();
    if (!SDL_strcmp(what, "looked"))
        return update_state() != UPDATE_LOOKING;
    if (!SDL_strcmp(what, "update"))
        return update_box_is_open();
    if (!SDL_strcmp(what, "portable"))
        return portable_box_is_open();
    if (!SDL_strcmp(what, "stopped"))
        return update_state() == UPDATE_FAILED;
    return screen < SCREENS && !failed && !SDL_strcmp(names[screen], what);
}

/* One step for each frame. True while there is more. */
static bool run_script(void)
{
    char line[2200], word[32], rest[2100];
    float x, y;
    size_t length;

    if (!script.next || !*script.next || SDL_GetTicks() < script.wait_until || ui_choosing())
        return script.next && *script.next;
    length = strcspn(script.next, "\r\n");
    SDL_strlcpy(line, script.next, SDL_min(length + 1, sizeof line));
    word[0] = rest[0] = 0;
    sscanf(line, "%31s %2099[^\n]", word, rest);
    if (!SDL_strcmp(word, "until") && !until(rest))
        return true;
    script.next += length + strspn(script.next + length, "\r\n");
    if (!SDL_strcmp(word, "wait"))
        script.wait_until = SDL_GetTicks() + (Uint64)SDL_atoi(rest);
    else if (!SDL_strcmp(word, "measures"))
        may_measure = true;
    else if (!SDL_strcmp(word, "motion"))
        ui_calm(false);
    else if (!SDL_strcmp(word, "choose"))
        ui_choose(text_named(rest) < LAUNCHER_TEXT_COUNT ? tr(text_named(rest)) : rest);
    else if (!SDL_strcmp(word, "point") && sscanf(rest, "%f %f", &x, &y) == 2)
        ui_point(x, y);
    else if (!SDL_strcmp(word, "click") && sscanf(rest, "%f %f", &x, &y) == 2)
        ui_click(x, y);
    else if (!SDL_strcmp(word, "hold") && sscanf(rest, "%f %f", &x, &y) == 2)
        ui_hold(x, y);
    else if (!SDL_strcmp(word, "key"))
        press_key(rest);
    else if (!SDL_strcmp(word, "pad"))
        press_pad(rest);
    else if (!SDL_strcmp(word, "hold-pad"))
        hold_pad(rest);
    else if (!SDL_strcmp(word, "stick") && sscanf(rest, "%f %f", &x, &y) == 2)
        tilt_stick(x, y);
    else if (!SDL_strcmp(word, "answer"))
        SDL_strlcpy(script_answer, rest, sizeof script_answer);
    else if (!SDL_strcmp(word, "valley") && sscanf(rest, "%f %f", &valley_alone, &valley_dark) >= 1)
        ;
    else if (!SDL_strcmp(word, "shot")) {
        ui_shot(rest);
        script.wants_shot = true;
    } else if (!SDL_strcmp(word, "quit"))
        quit = true;
    else if (word[0] && word[0] != '#' && SDL_strcmp(word, "until"))
        log_line(LOG_ERROR, "launcher", "script: what is %s?", line);
    return true;
}

/* While the computer is measured the graphics card is needed elsewhere: a picture only comes when there is something new to see, or
 * for whoever moves the pointer. In milliseconds. */
enum { STILL = 250, STILLER = 4000 };

static bool nothing_new(Uint64 drawn, bool touched)
{
    static int seen;
    static bool waits;
    const WorkMeasure *now = work_measured();
    const int news = 1000 * now->looks_done + 100 * now->films + now->count + 10 * now->tries.scale * now->tries.samples;
    const Uint64 since = SDL_GetTicks() - drawn;
    const bool is_new = news != seen;

    waits |= touched;
    if (!is_new && !(waits && since > STILL) && since < STILLER)
        return true;
    waits = false;
    seen = news;
    return false;
}

/* Sticks report every tremble, and there is nothing for them to move meanwhile. */
static bool is_touch(const SDL_Event *event)
{
    return event->type < SDL_EVENT_JOYSTICK_AXIS_MOTION || event->type == SDL_EVENT_GAMEPAD_BUTTON_DOWN;
}

/* How long to wait for something to happen before the next picture, in milliseconds. With a picture that moves, the
 * screen's own pace is the pause. */
static int pause_after(bool again, bool busy)
{
    const SDL_WindowFlags flags = SDL_GetWindowFlags(ui_window());

    if (away)
        return 60;
    /* The graphics card is needed elsewhere. */
    if (work_is_measuring()) {
        const int next = measure_box_film();

        return next < 0 ? 100 : next;
    }
    if (flags & SDL_WINDOW_HIDDEN)
        return again ? 5 : 15;
    if (flags & (SDL_WINDOW_MINIMIZED | SDL_WINDOW_OCCLUDED))
        return 200;
    if (ui_moves())
        return flags & SDL_WINDOW_INPUT_FOCUS ? 0 : 33;
    return again ? 0 : busy ? 60 : 500;
}

static bool open_window(void)
{
    const char *driver = setting(SETTING_GRAPHICS) == 1 ? "vulkan" : setting(SETTING_GRAPHICS) == 2 ? "direct3d12" : NULL;

    answer_lock = SDL_CreateMutex();
    if (!ui_open(version_project, driver)) {
        log_line(LOG_ERROR, "launcher", "cannot open the window: %s", SDL_GetError());
        return false;
    }
    settings_use_screen();
    return true;
}

/* Somebody is there. A stick that trembles and a pointer that a new window finds below it are nobody. */
static bool is_press(const SDL_Event *event)
{
    enum { PUSHED = 18000, MOVED = 4 };

    switch (event->type) {
    case SDL_EVENT_KEY_DOWN: case SDL_EVENT_MOUSE_BUTTON_DOWN: case SDL_EVENT_MOUSE_WHEEL: case SDL_EVENT_GAMEPAD_BUTTON_DOWN:
        return true;
    case SDL_EVENT_MOUSE_MOTION:
        return fabsf(event->motion.xrel) + fabsf(event->motion.yrel) > MOVED;
    case SDL_EVENT_GAMEPAD_AXIS_MOTION:
        return SDL_abs(event->gaxis.value) > PUSHED;
    default:
        return false;
    }
}

static void run(void)
{
    bool again = true;
    Uint64 drawn = 0;

    controls_learn_keys();
    sounds_open();
    load_script();
    update_tidy(work_user_folder());
    update_look(work_user_folder());
    while (!quit) {
        const UpdateState update = update_state();
        const bool busy = work_is_preparing() || work_is_playing() || work_shaders_made() >= 0 || script.next || update == UPDATE_LOOKING || update_box_is_open()
                          || portable_box_is_open();
        SDL_Event event;
        bool touched = false;

        if (SDL_WaitEventTimeout(&event, pause_after(again, busy))) {
            do {
                if ((event.type == SDL_EVENT_QUIT || event.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED) && !work_is_playing())
                    quit = true;
                if (event.type == SDL_EVENT_KEYMAP_CHANGED)
                    controls_learn_keys();
                ui_event(&event);
                if (is_press(&event))
                    measure_box_touched();
                touched |= is_touch(&event);
            } while (SDL_PollEvent(&event));
        }
        follow_work();
        play_on();
        renew_disc();
        measure_first();
        measure_and_play();
        make_shaders();
        /* Make room for the new version, or for the one that has its files elsewhere. */
        quit |= update == UPDATE_RESTART || portable_box_moved();
        again = run_script();
        hide_for_game();
        if (away || (work_is_measuring() && !ui_choosing() && !script.wants_shot && nothing_new(drawn, touched)))
            continue;
        drawn = SDL_GetTicks();
        script.wants_shot = false;
        draw();
        again |= ui_end();
    }
    move_close();
    update_close();
    work_close();
    textures_page_close();
    sounds_close();
    ui_close();
    SDL_free(script.text);
}

int launcher_run(const char *home, const char *user)
{
    work_open(home, user);
    if (!open_window()) {
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, version_project, SDL_GetError(), NULL);
        return 1;
    }
    run();
    return 0;
}

bool launcher_measure_and_play(const char *const *more, int count, int *code)
{
    if (!open_window()) {
        ui_close();
        return false;
    }
    once.on = true;
    once.more = more;
    once.count = count;
    measure_box_goes_on();
    run();
    *code = once.code;
    return true;
}
