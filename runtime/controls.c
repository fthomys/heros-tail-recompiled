#include "controls.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <SDL3/SDL.h>

#include "engine.h"
#include "frame_rate.h"
#include "gamepads.h"
#include "gpu/grass.h"
#include "gpu/water.h"
#include "imports.h"
#include "keys.h"
#include "library_host.h"
#include "menu_pointer.h"
#include "pointer.h"
#include "probe.h"
#include "recomp_types.h"
#include "seek.h"
#include "settings.h"
#include "skip.h"
#include "start_word.h"
#include "stick_history.h"

/* docs/game-notes/controls.md */
enum {
    PAD_HELD = 0x04, PAD_PRESSED = 0x44, PAD_RELEASED = 0x64,    /* a word for each controller */
    PAD_AXES = 0x84, PAD_AXES_SIZE = 0x40, LEFT_X = 0x0, LEFT_Y = 0x4,

    UP = 1 << 0, DOWN = 1 << 1, LEFT = 1 << 2, RIGHT = 1 << 3,
    STICK_UP = 1 << 4, STICK_DOWN = 1 << 5, STICK_LEFT = 1 << 6, STICK_RIGHT = 1 << 7,
    Y = 1 << 12, A = 1 << 13, X = 1 << 14, B = 1 << 15,
    STICK_CLICK = 1 << 17, START = 1 << 18, BACK = 1 << 19, L = 1 << 20, R = 1 << 22, BLACK = 1 << 23,

    FIGURE_FLAGS = 0x54C, FIGURE_HELD_STILL = 0x90, FIGURE_BUTTONS = 0x77C, FIGURE_USED_UP = 0x7A4,

    FOLLOW_PITCH = 0x238, FOLLOW_FLAGS = 0x388, FOLLOW_IDLE = 0x38C, FOLLOW_STAYS = 0x3E8, FOLLOW_GOES_BEHIND = 0x43,
    FOLLOW_CHARGE = 0x100, FOLLOW_PULLED_BEHIND = 0x300,
    EYES_PITCH = 0x3E8, EYES_YAW = 0x3F0,

    IDLE_TIME = 0x8C,

    ANGLE_PITCH = 0x0, ANGLE_YAW = 0x4, OF_YAW = 0, OF_PITCH = 1, CANNON_PITCH = 0x6D8
};

/* What the window's thread writes: whether a key is down, and how often it went down since the last frame, so
 * that a short press is never lost. The mouse's way is in 1/256 of its counts. */
static SDL_AtomicInt down[KEY_CODES], presses[KEY_CODES], mouse_x, mouse_y;
static SDL_AtomicInt by_keys = { 1 }, playing_now;
/* Only for that thread. */
enum { POINTER_RESTS = 3000 };
static Uint64 mouse_moved;

enum { KEY_NAME = 16 };
static struct {
    SDL_SpinLock lock;
    char names[SDL_SCANCODE_COUNT][KEY_NAME];
    SDL_AtomicInt version;
} layout;

/* The game's thread. */
static bool keys[KEY_CODES], again[KEY_CODES], in_menu, touched;
static uint32_t controller, new_buttons;
/* Of the mouse, in counts, until a camera takes it. Then of thumbs that turn the camera behind a figure, and of the one that aims. */
static float turn_x, turn_y, swipe_x, swipe_y, aim_x, aim_y;
static uint32_t aim_frame;
static uint32_t frame_number, figure_frame, title_frame, turn_frame;

static void press(int code, bool is_down)
{
    /* A key that goes up without having been down is one that gamepads_made() kept away. */
    if (code <= 0 || code >= KEY_CODES || (!is_down && !SDL_GetAtomicInt(&down[code])))
        return;
    if (is_down && !SDL_GetAtomicInt(&down[code]))
        SDL_AddAtomicInt(&presses[code], 1);
    SDL_SetAtomicInt(&down[code], is_down);
    SDL_SetAtomicInt(&by_keys, 1);
}

void controls_learn_keys(void)
{
    for (int code = 1; code < SDL_SCANCODE_COUNT; code++) {
        const char *name = SDL_GetKeyName(SDL_GetKeyFromScancode((SDL_Scancode)code, SDL_KMOD_NONE, false));

        SDL_LockSpinlock(&layout.lock);
        SDL_utf8strlcpy(layout.names[code], name, KEY_NAME);
        SDL_UnlockSpinlock(&layout.lock);
    }
    SDL_AddAtomicInt(&layout.version, 1);
}

int controls_key_names(void)
{
    return SDL_GetAtomicInt(&layout.version);
}

void controls_key_name(int code, char *name, size_t size)
{
    *name = 0;
    if (code <= 0 || code >= SDL_SCANCODE_COUNT)
        return;
    SDL_LockSpinlock(&layout.lock);
    SDL_utf8strlcpy(name, layout.names[code], size);
    SDL_UnlockSpinlock(&layout.lock);
    /* That of an American keyboard, for keys the layout has no name for. */
    if (!*name)
        SDL_utf8strlcpy(name, SDL_GetScancodeName((SDL_Scancode)code), size);
}

void controls_event(const SDL_Event *event)
{
    static const int buttons[] = { 0, MOUSE_LEFT, MOUSE_MIDDLE, MOUSE_RIGHT, MOUSE_BACK, MOUSE_FORWARD };

    switch (event->type) {
    case SDL_EVENT_KEY_DOWN:
    case SDL_EVENT_KEY_UP:
        if (!event->key.repeat)
            press((int)event->key.scancode, event->key.down);
        break;
    case SDL_EVENT_MOUSE_BUTTON_DOWN:
    case SDL_EVENT_MOUSE_BUTTON_UP:
        mouse_moved = SDL_GetTicks();
        if (event->button.button < SDL_arraysize(buttons))
            press(buttons[event->button.button], event->button.down);
        break;
    case SDL_EVENT_MOUSE_WHEEL:
        /* Every notch is a press of its own, but a fast turn does not go on for long. */
        if (event->wheel.y != 0) {
            const int code = event->wheel.y > 0 ? MOUSE_WHEEL_UP : MOUSE_WHEEL_DOWN;

            if (SDL_GetAtomicInt(&presses[code]) < 3)
                SDL_AddAtomicInt(&presses[code], 1);
            SDL_SetAtomicInt(&by_keys, 1);
        }
        break;
    case SDL_EVENT_MOUSE_MOTION:
        mouse_moved = SDL_GetTicks();
        if (SDL_GetAtomicInt(&playing_now)) {
            SDL_AddAtomicInt(&mouse_x, (int)(event->motion.xrel * 256));
            SDL_AddAtomicInt(&mouse_y, (int)(event->motion.yrel * 256));
        }
        /* A table that is bumped into is no reason to take the mouse. */
        if (fabsf(event->motion.xrel) + fabsf(event->motion.yrel) > 3)
            SDL_SetAtomicInt(&by_keys, 1);
        break;
    case SDL_EVENT_KEYMAP_CHANGED:
        controls_learn_keys();
        break;
    case SDL_EVENT_WINDOW_FOCUS_LOST:
        for (int i = 0; i < KEY_CODES; i++)
            SDL_SetAtomicInt(&down[i], 0);
        break;
    default:
        break;
    }
}

/* While somebody can be moved the mouse belongs to the game. In menus and films it is free. */
void controls_window(SDL_Window *window)
{
    const bool focus = SDL_GetWindowFlags(window) & SDL_WINDOW_INPUT_FOCUS;
    const bool take = focus && SDL_GetAtomicInt(&playing_now) && SDL_GetAtomicInt(&by_keys)
                      && setting(SETTING_MOUSE_CAMERA);
    /* Steam's mouse would go to the next screen, and click there. */
    const bool keep = focus && !SDL_GetAtomicInt(&by_keys) && gamepads_moves_mouse();

    if (SDL_GetWindowRelativeMouseMode(window) != take && !SDL_SetWindowRelativeMouseMode(window, take))
        fprintf(stderr, "[KEYS] %s\n", SDL_GetError());
    if (SDL_GetWindowMouseGrab(window) != keep && !SDL_SetWindowMouseGrab(window, keep))
        fprintf(stderr, "[KEYS] %s\n", SDL_GetError());
    /* A pointer nobody moves is in the way of films. */
    if (SDL_GetTicks() - mouse_moved > POINTER_RESTS || !SDL_GetAtomicInt(&by_keys))
        SDL_HideCursor();
    else
        SDL_ShowCursor();
    if (!take)
        pointer_show(SDL_GetMouseState(NULL, NULL) & SDL_BUTTON_LMASK ? POINTER_DOWN : menu_pointer_is_over() ? POINTER_OVER : POINTER_PLAIN);
}

/* HT_KEYS=60000:W+Space:1500,62000:mouse:200:-50 holds keys, by SDL's names with _ for a space, and moves the mouse at that many
 * milliseconds; point:320:240 puts it there in the game's 640x480. It goes the whole way through the window's thread.
 * touch:100:-50 is a thumb on a touchpad that goes so many thousandths of it, touch-aim on one that only aims. */
static void run_test(void)
{
    static const char *const names[] = { "mouse-left", "mouse-middle", "mouse-right", "mouse-back", "mouse-forward",
                                         "wheel-up", "wheel-down" };
    static const Uint8 buttons[] = { SDL_BUTTON_LEFT, SDL_BUTTON_MIDDLE, SDL_BUTTON_RIGHT, SDL_BUTTON_X1, SDL_BUTTON_X2 };
    static const char *next;
    static bool started;
    static Uint64 until[KEY_CODES];
    const Uint64 now = SDL_GetTicks();
    unsigned at;
    char what[96], *rest = what, *name;
    int first, second = 0, length;

    if (!started) {
        started = true;
        next = getenv("HT_KEYS");
    }
    for (int code = 1; code < KEY_CODES; code++)
        if (until[code] && now >= until[code]) {
            until[code] = 0;
            press(code, false);
        }
    while (next && *next && SDL_sscanf(next, "%u:%95[^:]:%d%n", &at, what, &first, &length) == 3 && now >= at) {
        next += length;
        if (*next == ':') {
            second = SDL_strtol(next + 1, NULL, 10);
            next += strcspn(next, ",");
        }
        next += *next == ',';
        if (!strcmp(what, "mouse")) {
            SDL_Event event = { .type = SDL_EVENT_MOUSE_MOTION };

            event.motion.xrel = (float)first;
            event.motion.yrel = (float)second;
            SDL_PushEvent(&event);
            continue;
        }
        if (!strcmp(what, "touch") || !strcmp(what, "touch-aim")) {
            (what[5] ? gamepads_aim : gamepads_swipe)((float)first / 1000, (float)second / 1000);
            continue;
        }
        if (!strcmp(what, "point")) {
            SDL_Event event = { .type = SDL_EVENT_MOUSE_MOTION };

            event.motion.x = (float)first;
            event.motion.y = (float)second;
            event.motion.xrel = 4;
            SDL_PushEvent(&event);
            continue;
        }
        while ((name = SDL_strtok_r(rest, "+", &rest))) {
            int code = 0;

            for (int i = 0; i < (int)SDL_arraysize(names); i++)
                if (!strcmp(name, names[i]))
                    code = MOUSE_LEFT + i;
            for (char *c = name; *c; c++)
                if (*c == '_')
                    *c = ' ';
            if (!code)
                code = (int)SDL_GetScancodeFromName(name);
            fprintf(stderr, "[KEYS] %u ms: %s for %d ms\n", at, code ? name : "no such key", first);
            if (code == MOUSE_WHEEL_UP || code == MOUSE_WHEEL_DOWN) {
                SDL_Event event = { .type = SDL_EVENT_MOUSE_WHEEL };

                event.wheel.y = code == MOUSE_WHEEL_UP ? 1.0f : -1.0f;
                SDL_PushEvent(&event);
            } else if (code) {
                SDL_Event event = { .type = SDL_EVENT_KEY_DOWN };

                if (code >= MOUSE_LEFT) {
                    event.type = SDL_EVENT_MOUSE_BUTTON_DOWN;
                    event.button.button = buttons[code - MOUSE_LEFT];
                    event.button.down = true;
                } else {
                    event.key.scancode = (SDL_Scancode)code;
                    event.key.key = SDL_SCANCODE_TO_KEYCODE(code);
                    event.key.down = true;
                }
                SDL_PushEvent(&event);
                until[code] = now + (Uint64)first;
            }
        }
        rest = what;
    }
}

static bool lately(uint32_t frame)
{
    return frame && frame_number - frame <= 2;
}


static bool act(KeyAct act)
{
    return keys[setting((SettingId)(SETTING_KEYS + 2 * (int)act))]
           || keys[setting((SettingId)(SETTING_KEYS + 2 * (int)act + 1))];
}

static bool act_again(KeyAct act)
{
    return again[setting((SettingId)(SETTING_KEYS + 2 * (int)act))]
           || again[setting((SettingId)(SETTING_KEYS + 2 * (int)act + 1))];
}

static bool moves(int code)
{
    for (int act = KEY_FORWARD; act <= KEY_WALK; act++)
        if (setting((SettingId)(SETTING_KEYS + 2 * act)) == code || setting((SettingId)(SETTING_KEYS + 2 * act + 1)) == code)
            return true;
    return false;
}

/* A key that went down in a menu does nothing to the figure until it is let go, and the other way round. Only walking
 * goes on. */
static void keep_apart(bool playing)
{
    static bool began_playing[KEY_CODES];

    for (int code = 1; code < KEY_CODES; code++) {
        if (again[code])
            began_playing[code] = playing;
        if (began_playing[code] != playing && !(playing && moves(code)))
            keys[code] = false;
    }
}

/* The next breath he has already learned, in the order of the keys. */
static uint32_t breath_beside(const ControlAddresses *game, int step)
{
    static const struct { uint32_t number, learned, bit; } breath[4] = {
        { 1, 0, LEFT }, { 8, 0x40, UP }, { 2, 0x80, RIGHT }, { 4, 0x20, DOWN }
    };
    int at = 0;

    for (int i = 0; i < 4; i++)
        if (MEM32(game->breath) == breath[i].number)
            at = i;
    for (int i = 1; i < 4; i++) {
        const int other = (at + step * i + 4) % 4;

        if (!breath[other].learned || MEM32(game->breaths) & breath[other].learned)
            return breath[other].bit;
    }
    return 0;
}

/* The nine actions a figure asks for by number, and the button each has on the controller. */
enum { ACTIONS = 9 };
static const uint32_t button_of[ACTIONS] = { A, B, A, Y, X, B, B, L, R };
enum {
    ON_A = 1 << 0 | 1 << 2, ON_B = 1 << 1 | 1 << 5 | 1 << 6, ON_Y = 1 << 3, ON_X = 1 << 4, ON_L = 1 << 7, ON_R = 1 << 8
};

typedef struct { KeyAct act; uint32_t actions; } Meaning;

/* The hints in the levels say the same, and show the first act here for an action. */
static const Meaning on_foot[] = {
    { KEY_JUMP, ON_A }, { KEY_ATTACK, ON_X }, { KEY_AIM, ON_L }, { KEY_CHARGE, ON_B }, { KEY_SPECIAL, ON_R },
    { KEY_USE, ON_Y }, { KEY_BRAKE, 0 }
}, in_the_ball[] = {
    { KEY_JUMP, ON_A }, { KEY_CHARGE, ON_B | ON_R }, { KEY_BRAKE, ON_X | ON_L }, { KEY_USE, ON_Y }, { KEY_ATTACK, ON_B },
    { KEY_AIM, ON_X }, { KEY_SPECIAL, ON_B }
}, flying_byrd[] = {
    { KEY_JUMP, ON_A }, { KEY_ATTACK, ON_R }, { KEY_AIM, ON_L }, { KEY_CHARGE, ON_X }, { KEY_USE, ON_Y },
    { KEY_SPECIAL, ON_L }, { KEY_BRAKE, 0 }
}, flying_sparx[] = {
    { KEY_ATTACK, ON_A }, { KEY_AIM, ON_X }, { KEY_CHARGE, ON_R }, { KEY_SPECIAL, ON_Y }, { KEY_BRAKE, ON_L },
    { KEY_JUMP, ON_A }, { KEY_USE, ON_Y }
};

/* What has no number, and is only known by its button. */
static const struct { KeyAct act; uint32_t bits; } everywhere[] = {
    { KEY_BREATH_FIRE, LEFT }, { KEY_BREATH_ELECTRIC, UP }, { KEY_BREATH_WATER, RIGHT }, { KEY_BREATH_ICE, DOWN },
    { KEY_CAMERA_BEHIND, STICK_CLICK }, { KEY_COUNTS, BLACK }, { KEY_ATLAS, BACK }
};

static uint32_t buttons_of(uint32_t actions)
{
    uint32_t bits = 0;

    for (int i = 0; i < ACTIONS; i++)
        if (actions >> i & 1)
            bits |= button_of[i];
    return bits;
}

/* What the keys ask for in this frame, by the numbers of the actions and in the words of the controller. */
static struct { uint32_t held, begun; } actions;
static struct { uint32_t held, pressed, released; } wish;
static float walk_x, walk_y;
/* Whether the figure went where the keys said last, and not the controller's stick. */
static bool walks_by_keys;
static const ControlAddresses *known;
/* Who is played, only for the log. */
static uint32_t played;
static float stands[3];             /* and where, for the grass, also while somebody else moves the figure */
static uint32_t alive_frame;

/* What the figure is gets asked here, while the game uses it: a level that ends takes it away at any time. */
static const Meaning *meaning = on_foot;
static bool has_breaths;

void controls_figure(void)
{
    enum { ITEM = 0x4, PLACE = 0xC8 };
    const uint32_t figure = g_ecx, item = MEM32(figure + ITEM);

    for (uint32_t i = 0; item && i < 3; i++)
        stands[i] = MEMF(item + PLACE + 4 * i);
    alive_frame = frame_number;
    if (MEM32(figure + FIGURE_FLAGS) & FIGURE_HELD_STILL)
        return;
    figure_frame = frame_number;
    played = figure;
    has_breaths = engine_is(figure, "XSEItemHandler_Spyro");
    meaning = engine_is(figure, "XSEItemHandler_BallGadget") ? in_the_ball : engine_is(figure, "XSEItemHandler_SgtBird") ? flying_byrd
            : engine_is(figure, "XSEItemHandler_Player_Sparx") ? flying_sparx : on_foot;
}

/* Escape is START. Where it leaves the atlas or the shop it is only B until it is let go, or the pause would follow. */
static bool escape_is_start(void)
{
    static bool leaves;

    if (!keys[SDL_SCANCODE_ESCAPE])
        leaves = false;
    else if (again[SDL_SCANCODE_ESCAPE])
        leaves = menu_pointer_on_page();
    return keys[SDL_SCANCODE_ESCAPE] && !leaves;
}

static uint32_t playing_bits(uint32_t *pressed)
{
    uint32_t bits = escape_is_start() ? START : 0;

    for (size_t i = 0; i < SDL_arraysize(on_foot); i++) {
        if (act(meaning[i].act))
            actions.held |= meaning[i].actions;
        if (act_again(meaning[i].act))
            actions.begun |= meaning[i].actions;
    }
    for (size_t i = 0; i < SDL_arraysize(everywhere); i++) {
        if (act(everywhere[i].act))
            bits |= everywhere[i].bits;
        if (act_again(everywhere[i].act))
            *pressed |= everywhere[i].bits;
    }
    if (has_breaths && act(KEY_BREATH_NEXT) != act(KEY_BREATH_BEFORE))
        bits |= breath_beside(known, act(KEY_BREATH_NEXT) ? 1 : -1);
    *pressed |= buttons_of(actions.begun);
    return bits | buttons_of(actions.held);
}

static const struct { int code; uint32_t bits; } menu[] = {
    { SDL_SCANCODE_UP, UP }, { SDL_SCANCODE_DOWN, DOWN }, { SDL_SCANCODE_LEFT, LEFT }, { SDL_SCANCODE_RIGHT, RIGHT },
    { SDL_SCANCODE_W, UP }, { SDL_SCANCODE_S, DOWN }, { SDL_SCANCODE_A, LEFT }, { SDL_SCANCODE_D, RIGHT },
    { SDL_SCANCODE_RETURN, A }, { SDL_SCANCODE_KP_ENTER, A }, { SDL_SCANCODE_SPACE, A }, { MOUSE_LEFT, A },
    { SDL_SCANCODE_ESCAPE, B }, { SDL_SCANCODE_BACKSPACE, B }, { MOUSE_RIGHT, B },
    { SDL_SCANCODE_E, Y }, { SDL_SCANCODE_F, X }, { SDL_SCANCODE_M, BACK }, { SDL_SCANCODE_TAB, BLACK },
    { SDL_SCANCODE_PAGEUP, L }, { SDL_SCANCODE_PAGEDOWN, R }, { MOUSE_WHEEL_UP, UP }, { MOUSE_WHEEL_DOWN, DOWN }
};

bool controls_by_keys(void)
{
    return SDL_GetAtomicInt(&by_keys);
}

bool controls_skip_held(void)
{
    return controller & B || keys[SDL_SCANCODE_ESCAPE] || keys[SDL_SCANCODE_BACKSPACE] || keys[MOUSE_RIGHT];
}

bool controls_a_held(void)
{
    return controller & A;
}

bool controls_line_key_held(void)
{
    return keys[SDL_SCANCODE_SPACE] || keys[SDL_SCANCODE_RETURN] || act(KEY_JUMP) || act(KEY_USE);
}

bool controls_line_next(void)
{
    return new_buttons & A || again[SDL_SCANCODE_SPACE] || again[SDL_SCANCODE_RETURN] || again[SDL_SCANCODE_KP_ENTER] || again[MOUSE_LEFT]
           || act_again(KEY_JUMP) || act_again(KEY_USE);
}

bool controls_take_line_next(void)
{
    if (!controls_line_next() || (new_buttons | wish.pressed) & A)
        return false;
    /* Or the key for talking would begin the same talk anew. */
    wish.pressed = actions.begun = 0;
    return true;
}

/* The key that somebody goes on with in what is said, shown there. */
static int line_key = SDL_SCANCODE_SPACE;

static void learn_line_key(void)
{
    const bool line = skip_offered() || dialog_waits();
    const int all[] = {
        setting((SettingId)(SETTING_KEYS + 2 * KEY_USE)), setting((SettingId)(SETTING_KEYS + 2 * KEY_USE + 1)),
        setting((SettingId)(SETTING_KEYS + 2 * KEY_JUMP)), setting((SettingId)(SETTING_KEYS + 2 * KEY_JUMP + 1)),
        SDL_SCANCODE_SPACE, SDL_SCANCODE_RETURN, line ? MOUSE_LEFT : 0
    };

    for (size_t i = 0; i < SDL_arraysize(all); i++)
        if (again[all[i]])
            line_key = all[i];
}

bool controls_line_skipped(void)
{
    return new_buttons & B || again[SDL_SCANCODE_ESCAPE] || again[SDL_SCANCODE_BACKSPACE] || again[MOUSE_RIGHT];
}

bool controls_touched(void)
{
    return touched;
}

bool controls_playing(void)
{
    return SDL_GetAtomicInt(&playing_now);
}

bool controls_in_menu(void)
{
    return in_menu;
}

static uint32_t bit_of(char letter)
{
    static const struct { char letter; uint32_t bit; } buttons[] = {
        { 'A', A }, { 'B', B }, { 'E', B }, { 'X', X }, { 'Y', Y }, { 'L', L }, { 'R', R }, { 'K', BLACK }, { 'S', BACK }
    };

    for (size_t i = 0; i < SDL_arraysize(buttons); i++)
        if (buttons[i].letter == letter)
            return buttons[i].bit;
    return 0;
}

int controls_key_in_menu(char letter)
{
    const uint32_t bit = bit_of(letter);

    for (size_t i = 0; i < SDL_arraysize(menu); i++)
        if (menu[i].bits & bit)
            return menu[i].code;
    return 0;
}

int controls_key_for(char letter)
{
    const uint32_t bit = bit_of(letter);

    if (letter == 'A' && (skip_offered() || dialog_waits()))
        return line_key;
    /* What is held to skip. A click only goes on. */
    if (letter == 'B' && skip_offered())
        return line_key == MOUSE_LEFT ? SDL_SCANCODE_SPACE : line_key;
    /* START: the title takes what confirms, everything else Escape. */
    if (letter == 'T')
        return controls_at_title() ? SDL_SCANCODE_RETURN : SDL_SCANCODE_ESCAPE;
    if (!SDL_GetAtomicInt(&playing_now))
        return controls_key_in_menu(letter);
    for (size_t i = 0; i < SDL_arraysize(on_foot) + SDL_arraysize(everywhere); i++) {
        const bool numbered = i < SDL_arraysize(on_foot);
        const size_t k = numbered ? i : i - SDL_arraysize(on_foot);
        const int id = SETTING_KEYS + 2 * (int)(numbered ? meaning[k].act : everywhere[k].act);

        if ((numbered ? buttons_of(meaning[k].actions) : everywhere[k].bits) & bit)
            return setting((SettingId)id) ? setting((SettingId)id) : setting((SettingId)(id + 1));
    }
    return 0;
}

void controls_menu_press(uint32_t buttons)
{
    wish.held |= buttons;
    wish.pressed |= buttons;
}

void controls_menu_act(MenuAct act)
{
    static const uint32_t question[] = {
        [MENU_CONFIRM] = A, [MENU_BACK] = B, [MENU_STATUS] = Y, [MENU_TASKS] = X, [MENU_PAGE_BEFORE] = L, [MENU_PAGE_NEXT] = R
    };

    controls_menu_press(question[act]);
}

float controls_wheel(void)
{
    return (float)keys[MOUSE_WHEEL_UP] - (float)keys[MOUSE_WHEEL_DOWN];
}

void controls_direction(float *right, float *forward)
{
    *right = (float)(act(KEY_RIGHT) || keys[SDL_SCANCODE_RIGHT]) - (float)(act(KEY_LEFT) || keys[SDL_SCANCODE_LEFT]);
    *forward = (float)(act(KEY_FORWARD) || keys[SDL_SCANCODE_UP]) - (float)(act(KEY_BACK) || keys[SDL_SCANCODE_DOWN]);
}

/* A click on a row of a menu is for menu_pointer.c, everywhere else it goes on like Return. */
static uint32_t menu_bits(uint32_t *pressed)
{
    uint32_t bits = 0;

    for (size_t i = 0; i < SDL_arraysize(menu); i++) {
        if (in_menu && menu[i].code == MOUSE_LEFT)
            continue;
        if (keys[menu[i].code])
            bits |= menu[i].bits;
        if (again[menu[i].code])
            *pressed |= menu[i].bits;
    }
    /* Whoever talks with a key answers with it too. */
    if (dialog_answers()) {
        bits |= act(KEY_USE) ? A : 0;
        *pressed |= act_again(KEY_USE) ? A : 0;
    }
    /* The title asks for START and nothing else, and the first page of the pause goes away with it. */
    if (lately(title_frame) ? bits & A : escape_is_start())
        bits |= START;
    return bits;
}

static uint32_t walk(void)
{
    float x = (float)act(KEY_RIGHT) - (float)act(KEY_LEFT), y = (float)act(KEY_FORWARD) - (float)act(KEY_BACK), length;
    const float wanted = act(KEY_WALK) ? 0.4f : 1.0f;

    probe_walks(&x, &y);
    length = sqrtf(x * x + y * y);
    if (length == 0)
        return 0;
    walk_x = x * wanted / length;
    walk_y = -y * wanted / length;
    return (walk_y < -0.4f ? STICK_UP : 0u) | (walk_y > 0.4f ? STICK_DOWN : 0u) | (walk_x < -0.4f ? STICK_LEFT : 0u)
           | (walk_x > 0.4f ? STICK_RIGHT : 0u);
}

/* HT_ACTIONS=1 writes down each action a figure asked for and got, by a key or by the controller. */
static void note(uint32_t figure, uint32_t action, bool begun)
{
    static int wanted = -1;
    static uint32_t told[2], frame[2];
    char name[64];

    if (wanted < 0)
        wanted = getenv("HT_ACTIONS") != NULL;
    if (!wanted)
        return;
    if (frame_number - frame[begun] > 1)
        told[begun] = 0;
    frame[begun] = frame_number;
    if (told[begun] >> action & 1)
        return;
    told[begun] |= 1u << action;
    engine_name(figure, name, sizeof name);
    fprintf(stderr, "[ACT] %s: action %u %s\n", name, action, begun ? "begun" : "held");
}

/* Runs a function that looks at the controller itself. For that long the keys stand there too, and nobody else sees
 * them. */
static void look(uint32_t original, uint32_t mask, bool walks)
{
    const uint32_t words = known ? MEM32(known->pads) + 4 * MEM8(known->port) : 0;
    const uint32_t axes = known ? MEM32(known->pads) + PAD_AXES + PAD_AXES_SIZE * MEM8(known->port) : 0;
    uint32_t held, pressed, released, before, gone;
    float x, y;

    if (!known) {
        library_original(original);
        return;
    }
    walks = walks && (walk_x != 0 || walk_y != 0);
    held = wish.held & mask & ~MEM32(words + PAD_HELD);
    pressed = wish.pressed & mask & ~MEM32(words + PAD_PRESSED);
    released = wish.released & mask & ~MEM32(words + PAD_RELEASED);
    x = MEMF(axes + LEFT_X);
    y = MEMF(axes + LEFT_Y);
    MEM32(words + PAD_HELD) |= held;
    MEM32(words + PAD_PRESSED) |= pressed;
    MEM32(words + PAD_RELEASED) |= released;
    if (walks) {
        MEMF(axes + LEFT_X) = walk_x;
        MEMF(axes + LEFT_Y) = walk_y;
    }
    before = MEM32(words + PAD_PRESSED);
    library_original(original);
    /* The game takes a press away from everything that would see it later in the frame, such as the one that talks. */
    gone = before & ~MEM32(words + PAD_PRESSED) & wish.pressed;
    wish.pressed &= ~gone;
    for (int i = 0; gone && i < ACTIONS; i++)
        if (button_of[i] & gone)
            actions.begun &= ~(1u << i);
    MEM32(words + PAD_HELD) &= ~held;
    MEM32(words + PAD_PRESSED) &= ~pressed;
    MEM32(words + PAD_RELEASED) &= ~released;
    if (walks) {
        MEMF(axes + LEFT_X) = x;
        MEMF(axes + LEFT_Y) = y;
    }
}

void controls_title(uint32_t original)
{
    title_frame = frame_number;
    look(original, START, false);
}

bool controls_at_title(void)
{
    return title_frame && lately(title_frame);
}

void controls_reads(uint32_t original)
{
    look(original, ~0u, true);
}

void controls_loop(uint32_t original)
{
    look(original, BLACK, false);
}

void controls_idle(void)
{
    if (wish.held)
        MEMF(g_ecx + IDLE_TIME) = 0;
}

void controls_direction_taken(uint32_t original)
{
    const uint32_t figure = g_ecx;

    controls_figure();
    stick_history_before(figure);
    controls_reads(original);
    stick_history_after(figure);
}

/* A figure that turns while the stick is rolled round goes on that way, even if it is the long one. Keys jump from one
 * direction to the next, which looks the same to the game, and sent him round in a full circle. */
void controls_turns(void)
{
    enum { FLAGS = 0x54C, SHORT_WAY = 0x40 };

    if (walks_by_keys)
        MEM32(g_ecx + FLAGS) |= SHORT_WAY;
}

/* The second question asks the first one about presses that came a little early. */
static bool asks_again;

/* Whether a figure may be told about an action it asks for. */
static bool answers(uint32_t figure, uint32_t action, uint32_t which)
{
    return action < ACTIONS && which >> action & 1 && !(MEM32(figure + FIGURE_FLAGS) & FIGURE_HELD_STILL);
}

void controls_action_held(uint32_t original)
{
    const uint32_t figure = g_ecx, action = ARGUMENT(0);

    library_original(original);
    /* What was done with an action once does not go on until it is asked for anew. */
    if (answers(figure, action, actions.held)
        && !(MEM32(figure + FIGURE_USED_UP) & MEM32(figure + FIGURE_BUTTONS + 4 * action)))
        g_eax |= 1;
    if (g_eax & 0xFF && !asks_again)
        note(figure, action, false);
}

void controls_action_begun(uint32_t original)
{
    const uint32_t figure = g_ecx, action = ARGUMENT(0);

    asks_again = true;
    library_original(original);
    asks_again = false;
    if (answers(figure, action, actions.begun))
        g_eax |= 1;
    if (g_eax & 0xFF)
        note(figure, action, true);
}

/* The game's thread: a key that is to be caught, was caught, and is still down since. */
static bool catching;
static int caught, silent;
/* The buttons of the controller and the keys that do nothing until they are let go. */
static uint32_t mute;
static bool mute_keys[KEY_CODES];

void controls_mute(void)
{
    mute = controller;
    for (int code = 1; code < KEY_CODES; code++)
        mute_keys[code] = keys[code];
}

void controls_catch(void)
{
    catching = true;
    caught = 0;
}

int controls_caught(void)
{
    return caught;
}

void controls_let_go(void)
{
    catching = false;
}

/* Whether what is pressed belongs to controls_catch(). */
static bool catches(void)
{
    for (int code = 1; catching && code < KEY_CODES; code++)
        if (again[code]) {
            catching = false;
            caught = silent = code;
        }
    if (catching && new_buttons) {
        catching = false;
        caught = -1;
        return true;
    }
    if (silent && !keys[silent] && !again[silent])
        silent = 0;
    return catching || silent;
}

/* A thumb turns as the mouse does, whatever that one's own speed and direction are. */
static void take_swipe(void)
{
    /* The whole touchpad, in counts of a mouse at 100 percent: 143 degrees, and for aiming 72. */
    static const float across = 1000, across_aiming = 500;
    const float mouse = (float)SDL_max(setting(SETTING_MOUSE_SPEED), 1);
    const float speed = across * (float)setting(SETTING_TOUCHPAD_SPEED) / mouse, aims = across_aiming * (float)setting(SETTING_TOUCHPAD_AIM_SPEED) / mouse;
    const float up_or_down = setting(SETTING_TOUCHPAD_INVERT_Y) == setting(SETTING_MOUSE_INVERT) ? 1.0f : -1.0f;
    float right, down, aim_right, aim_down;

    gamepads_swiped(&right, &down);
    gamepads_aimed(&aim_right, &aim_down);
    if (frame_number - aim_frame > 4)
        aim_x = aim_y = 0;
    if (right == 0 && down == 0 && aim_right == 0 && aim_down == 0)
        return;
    SDL_SetAtomicInt(&by_keys, 0);
    swipe_x += speed * right;
    swipe_y += speed * up_or_down * down;
    aim_x += aims * aim_right;
    aim_y += aims * up_or_down * aim_down;
}

void controls_read(const ControlAddresses *game)
{
    static uint32_t before;
    uint32_t bits, pressed = 0;
    const uint32_t pads = g_ecx, port = MEM8(game->port);
    const uint32_t words = pads + 4 * port, axes = pads + PAD_AXES + PAD_AXES_SIZE * port;
    float stick;
    bool playing;
    int counts_x, counts_y;

    known = game;
    /* All of what the controller said, so that the game finds the changes since then. */
    MEM32(words + PAD_HELD) = controller;
    library_original(game->read_pads);
    stick = fabsf(MEMF(axes)) + fabsf(MEMF(axes + 4)) + fabsf(MEMF(axes + 8)) + fabsf(MEMF(axes + 12));
    new_buttons = MEM32(words + PAD_HELD) & ~controller;
    if (new_buttons || stick > 0.5f)
        SDL_SetAtomicInt(&by_keys, 0);
    controller = MEM32(words + PAD_HELD);

    frame_number++;
    run_test();
    seek_frame(played, game->frame_time, game->breaths);
    probe_frame(lately(figure_frame) ? played : 0);
    grass_frame(lately(alive_frame) ? stands : NULL, controls_in_menu() ? 0 : MEMF(game->frame_time) / 60);
    water_frame(lately(alive_frame) ? stands : NULL, controls_in_menu() ? 0 : MEMF(game->frame_time) / 60);
    for (int code = 1; code < KEY_CODES; code++) {
        const bool wheel = code >= MOUSE_WHEEL_UP, rests = wheel && keys[code];
        const int count = rests ? 0 : SDL_SetAtomicInt(&presses[code], 0);

        again[code] = count > 0;
        keys[code] = count > 0 || SDL_GetAtomicInt(&down[code]);
        mute_keys[code] &= keys[code] && !again[code];
        keys[code] &= !mute_keys[code];
        /* One notch of the wheel at a time and a frame without after it, or two would be one long press. */
        if (wheel && count > 1)
            SDL_AddAtomicInt(&presses[code], count - 1);
    }
    keys[0] = again[0] = false;
    learn_line_key();
    touched = new_buttons || memchr(again, true, sizeof again);
    /* A camera does not run in every frame. One that is not there does not get the way of a whole second later. */
    if (frame_number - turn_frame > 4)
        turn_x = turn_y = swipe_x = swipe_y = 0;
    counts_x = SDL_SetAtomicInt(&mouse_x, 0);
    counts_y = SDL_SetAtomicInt(&mouse_y, 0);
    if (setting(SETTING_MOUSE_CAMERA)) {
        turn_x += (float)counts_x / 256;
        turn_y += (float)counts_y / 256;
    }
    take_swipe();

    playing = lately(figure_frame);
    SDL_SetAtomicInt(&playing_now, playing);
    gamepads_in_menu(!playing);

    if (catches()) {
        memset(keys, 0, sizeof keys);
        memset(again, 0, sizeof again);
        mute = controller;
    }
    mute &= controller;
    MEM32(words + PAD_HELD) &= ~mute;
    MEM32(words + PAD_PRESSED) &= ~mute;

    keep_apart(playing);
    in_menu = menu_pointer_next_frame(keys[MOUSE_LEFT] && !playing, again[MOUSE_LEFT] && !playing);
    actions.held = actions.begun = 0;
    walk_x = walk_y = 0;
    bits = playing ? playing_bits(&pressed) | walk() : menu_bits(&pressed);
    if (walk_x != 0 || walk_y != 0)
        walks_by_keys = true;
    else if (fabsf(MEMF(axes + LEFT_X)) + fabsf(MEMF(axes + LEFT_Y)) > 0.1f)
        walks_by_keys = false;
    wish.held = bits;
    wish.pressed = (bits & ~before) | pressed;
    wish.released = before & ~bits;
    before = bits;
    if (playing && setting(SETTING_MOUSE_CAMERA)) {
        const float speed = 900.0f / (float)SDL_max(setting(SETTING_MOUSE_SPEED), 1);

        /* As fast as a hand that moves the mouse on without a stop. */
        turn_x += speed * ((float)act(KEY_CAMERA_RIGHT) - (float)act(KEY_CAMERA_LEFT));
        turn_y += speed * ((float)act(KEY_CAMERA_DOWN) - (float)act(KEY_CAMERA_UP));
    }
    button_pictures_choose(&game->pictures);
    start_word_choose(button_pictures_have_start());
}

static float radians(void)
{
    return 0.0025f * (float)setting(SETTING_MOUSE_SPEED) / 100;
}

/* Moving the mouse away looks up. */
static float look_up(float counts)
{
    return (setting(SETTING_MOUSE_INVERT) ? counts : -counts) * radians();
}

/* A thumb does not go as evenly as a hand with a mouse, and a stick is smoothed by the game. */
static float some_of(float *aim)
{
    const float now = *aim * frame_share.part(0.2f);

    *aim -= now;
    aim_frame = frame_number;
    return now;
}

/* How far to look to the right and up, for whoever aims by it now. */
static float aim_right(void)
{
    const float right = (turn_x + some_of(&aim_x)) * radians();

    turn_x = swipe_x = 0;
    return right;
}

static float aim_up(void)
{
    const float up = look_up(turn_y + some_of(&aim_y));

    turn_y = swipe_y = 0;
    return up;
}

/* The pitch a camera is on its way to because of the mouse, 0 for none. */
static float pitch_wanted;

/* Where the option "Camera" is while a camera's frame has it at passive because of the mouse, else 0. */
static uint32_t active_again;

static void give_active_back(void)
{
    if (active_again)
        MEM32(active_again) = 1;
    active_again = 0;
}

/* The game lets the pitch follow slowly, but a turn at once. By hand both have to be the same. */
void controls_ease(void)
{
    enum { WANTED = 1, DIVISOR = 2, FARTHEST = 3 };
    /* The bits 0x3C80ADFD, which reach the function by the length of the frame (config/<version>.frames.json). */
    static const float step_of_pitch = 0x1.015bfap-6f;
    const float step = step_of_pitch * frame_share.length;

    /* The camera's frame comes here after it has looked at the turn, and before it asks for the option once more. */
    give_active_back();
    if (pitch_wanted && MEMF(g_esp + 4 + 4 * FARTHEST) == step && MEMF(g_esp + 4 + 4 * WANTED) == pitch_wanted) {
        MEMF(g_esp + 4 + 4 * DIVISOR) = 1;
        MEMF(g_esp + 4 + 4 * FARTHEST) = 1;
    }
}

/* The camera whose frame runs, and what was taken from it for this frame: bits, and the pitch it wants. */
static uint32_t follow_camera;
static uint32_t let_go;
static float pitch_kept;
/* How far the mouse turned it in this frame, in radians. */
static float turned;

/* The function answers with a zoom and with how far to turn in this frame. */
void controls_follow(uint32_t original)
{
    /* Counted from straight above: not over his head, and not into the ground. */
    static const float highest = 0.5f, lowest = 1.7f;
    static uint32_t last;
    static float own, offset;
    /* A slow hand leaves frames without a count, and between two it is still turning. */
    static const Uint64 still_turns = 250;
    /* Only the mouse brings the camera nearer than the game does, and then it has to find its way back. */
    static bool makes_room;
    static Uint64 moved;
    const uint32_t camera = g_ecx, turn = ARGUMENT(1);
    const int back = setting(SETTING_CAMERA_RETURN);

    controls_reads(original);
    /* In a charge the function leaves this as it was, because nobody looks at it. */
    if (MEM32(camera + FOLLOW_FLAGS) & FOLLOW_CHARGE)
        MEMF(turn) = 0;
    if (camera != last || MEMF(camera + FOLLOW_PITCH) != own + offset)
        own = MEMF(camera + FOLLOW_PITCH);
    if (camera != last)
        offset = 0;
    last = camera;
    turn_frame = frame_number;
    if (turn_x != 0 || turn_y != 0 || swipe_x != 0 || swipe_y != 0) {
        moved = SDL_GetTicks();
        /* A thumb turns as the right stick does, which to the right looks to the left unless somebody changed that. */
        turned = -(turn_x + (setting(SETTING_TOUCHPAD_INVERT_X) != setting(SETTING_STICK_INVERT) ? swipe_x : -swipe_x)) * radians();
        MEMF(turn) += turned;
        offset = SDL_clamp(own + offset + look_up(turn_y + swipe_y), highest, lowest) - own;
        turn_x = turn_y = swipe_x = swipe_y = 0;
        /* An active camera leaves out every turn of up to 0.025 radian, and a slow hand asks for less. */
        if (camera == follow_camera && MEM32(known->active) == 1) {
            active_again = known->active;
            MEM32(active_again) = 0;
        }
    }
    if (moved && (!back || SDL_GetTicks() - moved < (Uint64)back * 1000)) {
        MEM32(camera + FOLLOW_FLAGS) &= ~(uint32_t)FOLLOW_GOES_BEHIND;
        MEM32(camera + FOLLOW_IDLE) = 0;
        /* What the game sets after a turn with the stick, in sixtieths of a second. The ball's camera has something else there. */
        if (camera == follow_camera)
            MEMF(camera + FOLLOW_STAYS) = 60;
        if (camera == follow_camera && setting(SETTING_CHARGE_CAMERA)
            && MEM32(camera + FOLLOW_FLAGS) & FOLLOW_PULLED_BEHIND) {
            let_go = MEM32(camera + FOLLOW_FLAGS) & FOLLOW_PULLED_BEHIND;
            MEM32(camera + FOLLOW_FLAGS) &= ~let_go;
        }
        pitch_wanted = own + offset;
    } else {
        offset -= offset * frame_share.part(0.05f);
        pitch_wanted = 0;
    }
    MEMF(camera + FOLLOW_PITCH) = own + offset;
    makes_room = known->room.ray && camera == follow_camera
                 && ((moved && SDL_GetTicks() - moved < still_turns) || (makes_room && camera_room_is_narrow(camera)));
    if (makes_room) {
        const float pitch = camera_room_make(&known->room, camera, MEMF(turn), own + offset, highest);

        if (pitch) {
            pitch_kept = own + offset;
            pitch_wanted = MEMF(camera + FOLLOW_PITCH) = pitch;
        }
    }
}

/* HT_MOVES=1 writes down where the figure and the camera are in every frame, for tools/pace.py. */
static void print_moves(const ControlAddresses *game, uint32_t camera)
{
    enum { CAMERA_PLACE = 0x2A4, CAMERA_FIGURE = 0x384, PLACE = 0xC8, FACING = 0xDC, MOVEMENT = 0x178 };
    enum { SPEED = 0x6B0, STATE = 0x7EC };
    static int wanted = -1;
    const uint32_t figure = MEM32(camera + CAMERA_FIGURE);

    if (wanted < 0)
        wanted = getenv("HT_MOVES") != NULL;
    if (wanted)
        fprintf(stderr, "[MOVE] %.3f figure %.3f %.3f %.3f camera %.3f %.3f %.3f played %.3f length %.4f "
                "state %X speed %.3f stick %.3f movement %08X facing %.3f turned %.4f\n",
                (double)SDL_GetTicksNS() / SDL_NS_PER_MS, MEMF(figure + PLACE), MEMF(figure + PLACE + 4), MEMF(figure + PLACE + 8),
                MEMF(camera + CAMERA_PLACE), MEMF(camera + CAMERA_PLACE + 4), MEMF(camera + CAMERA_PLACE + 8),
                MEMF(game->played), MEMF(game->frame_time), played ? MEM32(played + STATE) : 0, played ? MEMF(played + SPEED) : 0,
                played ? MEMF(played + STICKS + MEM32(played + STICK_NEWEST) % STICK_PLACES * STICK_SIZE + STICK_FAR_OUT) : 0, MEM32(figure + MOVEMENT),
                MEMF(figure + FACING), turned);
}

/* The figure sets these bits once and clears them when the charge ends, so they have to be back before its next frame. */
void controls_follow_frame(const ControlAddresses *game, uint32_t original)
{
    const uint32_t camera = g_ecx;

    follow_camera = camera;
    let_go = 0;
    pitch_kept = 0;
    turned = 0;
    library_original(original);
    follow_camera = 0;
    give_active_back();
    camera_room_give_back(camera);
    if (pitch_kept)
        MEMF(camera + FOLLOW_PITCH) = pitch_kept;
    if (let_go)
        MEM32(camera + FOLLOW_FLAGS) |= let_go;
    print_moves(game, camera);
}

void controls_eyes(void)
{
    const uint32_t camera = g_ecx;

    turn_frame = frame_number;
    MEMF(camera + EYES_YAW) += aim_right();
    MEMF(camera + EYES_PITCH) += aim_up();
}

/* A gun has one part that turns and one that tilts. The game adds the stick's speed to what it reads here and keeps its
 * limits afterwards. */
void controls_turret_angle(uint32_t original)
{
    const uint32_t angle = ARGUMENT(0), part = ARGUMENT(1);

    library_original(original);
    turn_frame = frame_number;
    if (part == OF_YAW) {
        MEMF(angle + ANGLE_YAW) += aim_right();
    } else if (part == OF_PITCH) {
        MEMF(angle + ANGLE_PITCH) += aim_up();
    }
}

void controls_cannon_angle(uint32_t original)
{
    const uint32_t angle = ARGUMENT(0), part = ARGUMENT(1);

    library_original(original);
    turn_frame = frame_number;
    if (part == OF_YAW)
        MEMF(angle + ANGLE_YAW) += aim_right();
}

/* The height goes in steps with the stick, from a number the figure keeps. */
void controls_cannon(void)
{
    controls_figure();
    MEMF(g_ecx + CANNON_PITCH) += aim_up();
}

/* The flight turns by the stick times these two and the time of a frame, without a limit: the mouse asks for the
 * stick that gives its angle. */
void controls_sparx_flight(const ControlAddresses *game)
{
    const float yaw = 0.025f, pitch = 0.0225f, time = MEMF(game->frame_time);
    const uint32_t axes = MEM32(game->pads) + PAD_AXES + PAD_AXES_SIZE * MEM8(game->port);
    const float x = MEMF(axes + LEFT_X), y = MEMF(axes + LEFT_Y);

    turn_frame = frame_number;
    if (walk_x != 0 || walk_y != 0) {
        MEMF(axes + LEFT_X) = walk_x;
        MEMF(axes + LEFT_Y) = walk_y;
    }
    if (time > 0) {
        const float up = aim_up();

        MEMF(axes + LEFT_X) += aim_right() / (yaw * time);
        MEMF(axes + LEFT_Y) += (MEM32(game->sparx_invert) ? up : -up) / (pitch * time);
    }
    library_original(game->sparx_flight);
    MEMF(axes + LEFT_X) = x;
    MEMF(axes + LEFT_Y) = y;
}
