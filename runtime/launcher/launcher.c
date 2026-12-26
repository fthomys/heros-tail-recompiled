#include "launcher.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

#ifdef _WIN32
#include <windows.h>
#endif

#include "../controls.h"
#include "../log.h"
#include "../settings.h"
#include "../version.h"
#include "discs.h"
#include "remaster.h"
#include "screens.h"
#include "work.h"

#define GITHUB "https://github.com/fthomys/heros-tail-recompiled"

static Screen screen, screen_next = SCREENS;
static int main_focus;
static bool failed, quit;
/* What went wrong on a page; LAUNCHER_TEXT_COUNT when it was the work. */
static LauncherText fault_text = LAUNCHER_TEXT_COUNT;

/* Another page comes with the next frame, so that the one that is drawn stays whole. */
void screen_open(Screen next)
{
    screen_next = next;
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
    focus = screen_next == SCREEN_MAIN ? main_focus
          : screen_next == SCREEN_DISCS ? discs_page_show(work_is_preparing() ? work_progress()->disc : work_chosen()) : 0;
    focus = ui_new_page(focus);
    if (screen == SCREEN_MAIN)
        main_focus = focus;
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

/* ---- the dialog for files ---- */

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

/* ---- the valley ---- */

/* When the way into the gate began, 0 while nobody plays. */
static Uint64 diving;
enum { DIVE = 1150 };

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

/* On the board beside the gate: the disc that is behind it. */
static void draw_board(void)
{
    static const float corners[8] = SCENE_BOARD;
    const char *name;

    if (work_chosen() < 0)
        return;
    name = tr(disc_look(work_chosen())->name);
    ui_push_between(corners, 260, 74);
    ui_push(130, 37, SDL_min(1.0f, 226 / SDL_max(1.0f, ui_text_width(FONT_TITLE, name))), 0, 0.92f);
    ui_text(FONT_TITLE, 0, 0, ALIGN_MIDDLE, INK_BURNT, name);
    ui_pop();
    ui_pop();
}

/* ---- playing and preparing ---- */

void play_disc(int disc_number)
{
    work_choose(disc_number);
#ifdef _WIN32
    /* Only the program somebody uses may bring a window to the front, and the game is another one. */
    AllowSetForegroundWindow(ASFW_ANY);
#endif
    if (!work_play(NULL, 0)) {
        failed = true;
        return;
    }
    if (ui_moves())
        diving = SDL_GetTicks();
}

void prepare_disc(const char *image, int disc_number)
{
    discs_page_show(image ? -1 : disc_number);
    if (!work_prepare(image, disc_number))
        failed = true;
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
}

static void come_back(void)
{
    diving = 0;
    if (!away)
        return;
    away = false;
    ui_wake();
    if (SDL_getenv("HT_HIDE_WINDOW"))
        return;
    SDL_ShowWindow(ui_window());
    SDL_RaiseWindow(ui_window());
}

static void follow_work(void)
{
    const WorkEvent event = work_follow();

    if (event == WORK_NOTHING)
        return;
    if (event == WORK_MAKES_AGAIN || event == WORK_GAME_ENDED || event == WORK_FAILED)
        come_back();
    if (event == WORK_MAKES_AGAIN)
        screen_open(SCREEN_DISCS);
    failed = event == WORK_FAILED;
}

/* ---- the pages ---- */

/* A line in a box of its own around x, y. */
static void draw_note(float x, float y, UiEdge edge, const char *text)
{
    const float w = ui_text_width(FONT_TEXT, text) + 72;

    ui_box(x - w / 2, y - 31, w, 62, edge, 41);
    ui_text(FONT_TEXT, x, y, ALIGN_MIDDLE, INK_WHITE, text);
}

/* The first line of the menu and the gate do the same. */
static void go(void)
{
    if (work_chosen() >= 0)
        play_disc(work_chosen());
    else if (work_is_preparing())
        screen_open(SCREEN_DISCS);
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
        else
            work_choose(number);
    }
}

/* What the gate says when it is pointed at, and how far it is while the first disc is translated. */
static void draw_gate(void)
{
    const WorkProgress *now = work_progress();
    const bool ready = work_chosen() >= 0, working = work_is_preparing();
    const UiTouch touch = ui_thing(THING_GATE, tr(ready ? disc_look(work_chosen())->name : L_CHOOSE_IMAGE));
    char text[120];

    if (working && !ready) {
        SDL_snprintf(text, sizeof text, "%d%%", (int)(100 * now->done));
        ui_ring(gate[0], gate[1] + 14, 250, now->done);
        ui_text(FONT_TITLE, gate[0], gate[1] + 12, ALIGN_MIDDLE, INK_WHITE, text);
    }
    if (working) {
        disc_step_text(text, sizeof text);
        draw_note(gate[0], NOTE_Y, EDGE_GREEN, text);
    } else if (touch.hot) {
        draw_note(gate[0], ready ? gate[1] + 30 : NOTE_Y, EDGE_VIOLET, tr(ready ? L_PLAY : L_CHOOSE_IMAGE));
    }
    if (touch.chosen)
        go();
}

static void draw_main(void)
{
    enum { X = 92, W = 520, ROW = 62, END = 1004 };
    const int chosen = work_chosen();
    const struct { LauncherText text; Screen leads; } rows[] = {
        { chosen >= 0 ? L_PLAY : L_CHOOSE_IMAGE, SCREEN_MAIN }, { L_DISCS, SCREEN_DISCS }, { L_SAVES, SCREEN_SAVES },
        { L_SETTINGS, SCREEN_SETTINGS }, { L_TEXTURES, SCREEN_TEXTURES }, { L_TOOLS, SCREEN_TOOLS }, { L_QUIT, SCREENS }
    };
    const float h = 122 + ROW * SDL_arraysize(rows), top = END - h;
    const BoxHint hint = { DOES_SELECT, tr(L_SELECT) };
    char build[160], line[200];

    ui_box(X, top, W, h, EDGE_WHITE, 3);
    for (size_t i = 0; i < SDL_arraysize(rows); i++) {
        const float y = top + 58 + i * ROW, x = X + W / 2;
        const UiTouch touch = ui_touch(X + 20, y - ROW / 2.0f, W - 40, ROW, tr(rows[i].text), false);

        if (touch.hot) {
            ui_glow(x, y, W - 70, 56, 1);
            box_gem(x - W / 2.0f + 44, y, 0.74f);
        }
        ui_push(x, y, touch.hot ? 1.06f : 1, 0, 1);
        ui_text_in(FONT_ROW, 0, 0, W - 180, ALIGN_MIDDLE, i == 0 ? INK_GOLD : INK_WHITE, tr(rows[i].text));
        ui_pop();
        if (rows[i].leads == SCREEN_TEXTURES && textures_progress() >= 0) {
            SDL_snprintf(line, sizeof line, "%d%%", textures_progress());
            ui_text(FONT_SMALL, X + W - 44, y, ALIGN_RIGHT, INK_GREEN, line);
        }
        if (!touch.chosen)
            continue;
        if (rows[i].leads == SCREENS)
            quit = true;
        else if (rows[i].leads != SCREEN_MAIN)
            screen_open(rows[i].leads);
        else
            go();
    }
    box_hints(X + W / 2, END - 48, ALIGN_MIDDLE, &hint, 1);
    draw_gate();
    draw_stones();
    ui_push(X + W / 2 + 10, top - 206 + 5 * sinf(ui_now() * 0.9f), 0.76f, 0.9f * sinf(ui_now() * 0.6f), 1);
    ui_part(KIT_EMBLEM, 0, 0, 1);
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
        { KIT_ICON_LOG, L_OPEN_LOG, L_ABOUT_LOG }, { KIT_ICON_FOLDER, L_USER_FOLDER, L_ABOUT_FOLDER }, { KIT_ICON_STAR, L_PROJECT_PAGE, L_ABOUT_PROJECT }
    };
    const BoxTab tab = { KIT_ICON_TOOLS, tr(L_TOOLS), false };

    boxes_open(KIT_ICON_TOOLS, tr(L_TOOLS), &tab, 1, 0, tr(L_TOOLS));
    for (size_t i = 0; i < SDL_arraysize(rows); i++) {
        const UiTouch touch = box_line(LINES_Y + 30 + i * 84, rows[i].icon, tr(rows[i].text), NULL, INK_WHITE, false);

        if (touch.hot)
            box_about(tr(rows[i].about));
        if (!touch.chosen)
            continue;
        if (i == 0)
            show_path(log_path());
        else if (i == 1)
            show_path(work_user_folder());
        else
            show_page(GITHUB);
    }
    boxes_close();
}

/* An address of the project's page with a report that is written already. Nothing is sent before somebody does it there. */
static void report_version(const char *build)
{
    char address[900] = GITHUB "/issues/new?title=Another+version+of+the+disc&body=";
    size_t length = strlen(address);

    for (const char *c = build; *c && length + 4 < sizeof address; c++)
        length += (size_t)SDL_snprintf(address + length, sizeof address - length, SDL_isalnum((unsigned char)*c) ? "%c" : "%%%02X", (unsigned char)*c);
    show_page(address);
}

static void draw_fault(void)
{
    enum { W = 980, H = 470 };
    const WorkProgress *now = work_progress();
    const bool own = fault_text < LAUNCHER_TEXT_COUNT, report = !own && now->fault == FAULT_NEW_VERSION;
    char text[200];
    float used;

    if (own)
        SDL_strlcpy(text, tr(fault_text), sizeof text);
    else
        SDL_snprintf(text, sizeof text, tr(work_fault_text(now->fault)), now->code);
    box_alone_open(W, H, EDGE_RED, KIT_ICON_CROSS, tr(L_FAULT));
    used = ui_paragraph(FONT_ROW, 70, 96, W - 140, INK_WHITE, text);
    if (!own && now->detail[0])
        ui_paragraph(FONT_SMALL, 70, 110 + used, W - 140, INK_FADED, now->detail);
    if (box_button(W / 2 - 225, H - 84, 400, tr(L_CLOSE)) || ui_take_back()) {
        failed = false;
        fault_text = LAUNCHER_TEXT_COUNT;
        box_alone_over();
    }
    if (box_button(W / 2 + 225, H - 84, 400, tr(report ? L_REPORT : L_OPEN_LOG))) {
        if (report)
            report_version(now->detail);
        else
            show_path(log_path());
    }
    box_alone_close();
}

static void draw(void)
{
    char image[2048];

    boxes_begin();
    turn_page();
    ui_begin();
    draw_valley();
    if (diving) {
        ui_end();
        return;
    }
    if (wants_image && file_answered(image, sizeof image)) {
        wants_image = false;
        prepare_disc(image, -1);
    }
    if (screen == SCREEN_MAIN)
        draw_board();
    ui_disabled(failed);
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
    if (ui_back() && screen != SCREEN_MAIN)
        screen_open(SCREEN_MAIN);
}

/* ---- test scripts (docs/launcher/testing.md) ---- */

static struct {
    char *text, *next;
    Uint64 wait_until;
} script;

/* A controller that only SDL knows. The first press connects it. */
static void press_pad(const char *button)
{
    static SDL_Joystick *pad;
    const SDL_GamepadButton number = SDL_GetGamepadButtonFromString(button);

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
    if (number == SDL_GAMEPAD_BUTTON_INVALID)
        return;
    SDL_SetJoystickVirtualButton(pad, number, true);
    SDL_UpdateJoysticks();
    SDL_SetJoystickVirtualButton(pad, number, false);
    SDL_UpdateJoysticks();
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
    if (!SDL_strcmp(what, "rested"))
        return !remaster_working();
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
    else if (!SDL_strcmp(word, "motion"))
        ui_calm(false);
    else if (!SDL_strcmp(word, "choose"))
        ui_choose(text_named(rest) < LAUNCHER_TEXT_COUNT ? tr(text_named(rest)) : rest);
    else if (!SDL_strcmp(word, "point") && sscanf(rest, "%f %f", &x, &y) == 2)
        ui_point(x, y);
    else if (!SDL_strcmp(word, "click") && sscanf(rest, "%f %f", &x, &y) == 2)
        ui_click(x, y);
    else if (!SDL_strcmp(word, "key"))
        press_key(rest);
    else if (!SDL_strcmp(word, "pad"))
        press_pad(rest);
    else if (!SDL_strcmp(word, "answer"))
        SDL_strlcpy(script_answer, rest, sizeof script_answer);
    else if (!SDL_strcmp(word, "shot"))
        ui_shot(rest);
    else if (!SDL_strcmp(word, "quit"))
        quit = true;
    else if (word[0] && word[0] != '#' && SDL_strcmp(word, "until"))
        log_line(LOG_ERROR, "launcher", "script: what is %s?", line);
    return true;
}

/* ---- */

/* How long to wait for something to happen before the next picture, in milliseconds. With a picture that moves, the
 * screen's own pace is the pause. */
static int pause_after(bool again, bool busy)
{
    const SDL_WindowFlags flags = SDL_GetWindowFlags(ui_window());

    if (away)
        return 60;
    if (flags & SDL_WINDOW_HIDDEN)
        return again ? 5 : 15;
    if (flags & (SDL_WINDOW_MINIMIZED | SDL_WINDOW_OCCLUDED))
        return 200;
    if (ui_moves())
        return flags & SDL_WINDOW_INPUT_FOCUS ? 0 : 33;
    return again ? 0 : busy ? 60 : 500;
}

int launcher_run(const char *home, const char *user)
{
    bool again = true;
    const char *driver;

    work_open(home, user);
    answer_lock = SDL_CreateMutex();
    driver = setting(SETTING_GRAPHICS) == 1 ? "vulkan" : setting(SETTING_GRAPHICS) == 2 ? "direct3d12" : NULL;
    if (!ui_open(version_project, driver)) {
        log_line(LOG_ERROR, "launcher", "cannot open the window: %s", SDL_GetError());
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, version_project, SDL_GetError(), NULL);
        return 1;
    }
    controls_learn_keys();
    load_script();
    while (!quit) {
        SDL_Event event;

        if (SDL_WaitEventTimeout(&event, pause_after(again, work_is_preparing() || work_is_playing() || script.next))) {
            do {
                if ((event.type == SDL_EVENT_QUIT || event.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED) && !work_is_playing())
                    quit = true;
                if (event.type == SDL_EVENT_KEYMAP_CHANGED)
                    controls_learn_keys();
                ui_event(&event);
            } while (SDL_PollEvent(&event));
        }
        follow_work();
        again = run_script();
        hide_for_game();
        if (away)
            continue;
        draw();
        again |= ui_end();
    }
    work_close();
    textures_page_close();
    ui_close();
    SDL_free(script.text);
    return 0;
}
