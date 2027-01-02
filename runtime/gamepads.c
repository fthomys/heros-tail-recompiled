/* The controllers behind the emulated USB ports, from SDL3's gamepads. These
 * functions take the place of the toolkit's, which know XInput or SDL2. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <SDL3/SDL.h>

#include "gamepads.h"
#include "settings.h"
#include "switch2.h"
#include "xinput_xbox.h"

static SDL_Gamepad *pads[XBOX_MAX_CONTROLLERS];
static DWORD packets[XBOX_MAX_CONTROLLERS];
static Uint64 last_search;
static SDL_AtomicInt first_buttons, first_is_steams, in_menu;

static int is_open(SDL_JoystickID id)
{
    for (int port = 0; port < XBOX_MAX_CONTROLLERS; port++)
        if (pads[port] && SDL_GetGamepadID(pads[port]) == id)
            return 1;
    return 0;
}

/* New gamepads take the free ports in SDL's order. The list is read at most twice a second. */
static void search(void)
{
    SDL_JoystickID *ids;
    int count, port = 0;

    if (last_search && SDL_GetTicks() - last_search < 500)
        return;
    last_search = SDL_GetTicks();
    ids = SDL_GetGamepads(&count);
    for (int i = 0; ids && i < count; i++) {
        if (is_open(ids[i]))
            continue;
        while (port < XBOX_MAX_CONTROLLERS && pads[port])
            port++;
        if (port == XBOX_MAX_CONTROLLERS)
            break;
        pads[port] = SDL_OpenGamepad(ids[i]);
        if (pads[port])
            fprintf(stderr, "[PAD] %s on port %d\n", SDL_GetGamepadName(pads[port]), port + 1);
        if (pads[port])
            switch2_opened(pads[port]);
    }
    SDL_free(ids);
}

static SDL_Gamepad *pad(DWORD port)
{
    if (pads[port] && !SDL_GamepadConnected(pads[port])) {
        SDL_CloseGamepad(pads[port]);
        pads[port] = NULL;
    }
    if (!pads[port])
        search();
    return pads[port];
}

static SHORT axis_of(SDL_Gamepad *gamepad, SDL_GamepadAxis axis)
{
    return switch2_axis(gamepad, axis, SDL_GetGamepadAxis(gamepad, axis));
}

/* The Steam Controller and the Steam Deck have a touchpad for each thumb. A single one, as on a PlayStation's, stays a button. */
enum { TOUCHPAD_LEFT, TOUCHPAD_RIGHT, TOUCHPADS };

static bool is_steams(SDL_Gamepad *gamepad)
{
    return SDL_GetNumGamepadTouchpads(gamepad) == TOUCHPADS;
}

static TouchpadUse use_of(SDL_Gamepad *gamepad, int touchpad)
{
    if (!is_steams(gamepad))
        return TOUCHPAD_OFF;
    return (TouchpadUse)setting(touchpad == TOUCHPAD_LEFT ? SETTING_TOUCHPAD_LEFT : SETTING_TOUCHPAD_RIGHT);
}

static const SDL_GamepadButton clicks[TOUCHPADS] = { SDL_GAMEPAD_BUTTON_TOUCHPAD, SDL_GAMEPAD_BUTTON_MISC2 };

/* These touchpads click only when they are pressed hard, and say how hard all along. */
static bool is_hard(float pressure, bool before)
{
    /* A light tap is up to 0.07, the click comes at 0.27. Apart, so that a thumb that trembles does not press twice. */
    static const float pushed = 0.08f, let_go = 0.05f;

    return pressure > (before ? let_go : pushed);
}

static bool is_pushed(SDL_Gamepad *gamepad, int touchpad)
{
    static const char *const names[TOUCHPADS] = { "heros-tail.left-pushed", "heros-tail.right-pushed" };
    const SDL_PropertiesID properties = SDL_GetGamepadProperties(gamepad);
    const bool before = SDL_GetBooleanProperty(properties, names[touchpad], false);
    bool touched = false, now;
    float pressure = 0;

    SDL_GetGamepadTouchpadFinger(gamepad, touchpad, 0, &touched, NULL, NULL, &pressure);
    now = SDL_GetGamepadButton(gamepad, clicks[touchpad]) || (touched && is_hard(pressure, before));
    if (now != before)
        SDL_SetBooleanProperty(properties, names[touchpad], now);
    return now;
}

/* The button of the directional pad that a touchpad is where the thumb is. */
static int direction_at(float x, float y)
{
    /* Whoever presses the middle has not chosen a direction. */
    static const float middle = 0.12f;

    x -= 0.5f;
    y -= 0.5f;
    if (SDL_max(SDL_fabsf(x), SDL_fabsf(y)) < middle)
        return SDL_GAMEPAD_BUTTON_INVALID;
    if (SDL_fabsf(x) > SDL_fabsf(y))
        return x < 0 ? SDL_GAMEPAD_BUTTON_DPAD_LEFT : SDL_GAMEPAD_BUTTON_DPAD_RIGHT;
    return y < 0 ? SDL_GAMEPAD_BUTTON_DPAD_UP : SDL_GAMEPAD_BUTTON_DPAD_DOWN;
}

static int direction_of(SDL_Gamepad *gamepad, int touchpad)
{
    float x, y;

    return SDL_GetGamepadTouchpadFinger(gamepad, touchpad, 0, NULL, &x, &y, NULL) ? direction_at(x, y) : SDL_GAMEPAD_BUTTON_INVALID;
}

/* All from the events themselves: whoever looks late would find a thumb that has let go again. */
int gamepads_pressed(const SDL_Event *event)
{
    static struct { bool hard, clicks; float x, y; } thumbs[TOUCHPADS];
    const bool down = event->type == SDL_EVENT_GAMEPAD_BUTTON_DOWN, button = down || event->type == SDL_EVENT_GAMEPAD_BUTTON_UP;
    const bool lifts = event->type == SDL_EVENT_GAMEPAD_TOUCHPAD_UP;
    const bool touch = lifts || event->type == SDL_EVENT_GAMEPAD_TOUCHPAD_DOWN || event->type == SDL_EVENT_GAMEPAD_TOUCHPAD_MOTION;
    SDL_Gamepad *gamepad = button ? SDL_GetGamepadFromID(event->gbutton.which) : touch ? SDL_GetGamepadFromID(event->gtouchpad.which) : NULL;

    for (int touchpad = 0; gamepad && touchpad < TOUCHPADS; touchpad++) {
        const bool before = thumbs[touchpad].hard || thumbs[touchpad].clicks;

        if (use_of(gamepad, touchpad) != TOUCHPAD_DPAD || (button ? event->gbutton.button != clicks[touchpad] : event->gtouchpad.touchpad != touchpad))
            continue;
        if (button) {
            thumbs[touchpad].clicks = down;
        } else {
            thumbs[touchpad].hard = !lifts && is_hard(event->gtouchpad.pressure, thumbs[touchpad].hard);
            thumbs[touchpad].x = event->gtouchpad.x;
            thumbs[touchpad].y = event->gtouchpad.y;
        }
        return !before && (thumbs[touchpad].hard || thumbs[touchpad].clicks) ? direction_at(thumbs[touchpad].x, thumbs[touchpad].y)
                                                                             : SDL_GAMEPAD_BUTTON_INVALID;
    }
    return down ? event->gbutton.button : SDL_GAMEPAD_BUTTON_INVALID;
}

/* In 1/65536 of a touchpad. */
static SDL_AtomicInt swiped_right, swiped_down, aimed_right, aimed_down;

void gamepads_swipe(float right, float down)
{
    SDL_AddAtomicInt(&swiped_right, (int)(right * 65536));
    SDL_AddAtomicInt(&swiped_down, (int)(down * 65536));
}

void gamepads_swiped(float *right, float *down)
{
    *right = (float)SDL_SetAtomicInt(&swiped_right, 0) / 65536;
    *down = (float)SDL_SetAtomicInt(&swiped_down, 0) / 65536;
}

void gamepads_aim(float right, float down)
{
    SDL_AddAtomicInt(&aimed_right, (int)(right * 65536));
    SDL_AddAtomicInt(&aimed_down, (int)(down * 65536));
}

void gamepads_aimed(float *right, float *down)
{
    *right = (float)SDL_SetAtomicInt(&aimed_right, 0) / 65536;
    *down = (float)SDL_SetAtomicInt(&aimed_down, 0) / 65536;
}

static bool is_touched(SDL_Gamepad *gamepad, int touchpad, float *x, float *y)
{
    bool down;

    return use_of(gamepad, touchpad) != TOUCHPAD_OFF && SDL_GetGamepadTouchpadFinger(gamepad, touchpad, 0, &down, x, y, NULL) && down;
}

/* Of the controller on port 1. */
static void follow_thumbs(SDL_Gamepad *gamepad)
{
    static struct { SDL_JoystickID on; float x, y; } last[TOUCHPADS];

    for (int touchpad = 0; touchpad < TOUCHPADS; touchpad++) {
        float x, y;

        if (!is_touched(gamepad, touchpad, &x, &y)) {
            last[touchpad].on = 0;
            continue;
        }
        if (last[touchpad].on == SDL_GetGamepadID(gamepad)) {
            if (use_of(gamepad, touchpad) == TOUCHPAD_CAMERA)
                gamepads_swipe(x - last[touchpad].x, y - last[touchpad].y);
            if (touchpad == TOUCHPAD_LEFT)
                gamepads_aim(x - last[touchpad].x, y - last[touchpad].y);
        }
        last[touchpad].on = SDL_GetGamepadID(gamepad);
        last[touchpad].x = x;
        last[touchpad].y = y;
    }
}

/* These controllers feel thumbs on the sticks and hands on the grips, and SDL calls that buttons, from MISC3 to MISC6. */
static bool is_pressed(SDL_Gamepad *gamepad)
{
    enum { PUSHED = 8000 };

    for (int button = 0; button < SDL_GAMEPAD_BUTTON_COUNT; button++)
        if ((button < SDL_GAMEPAD_BUTTON_MISC3 || button > SDL_GAMEPAD_BUTTON_MISC6) && SDL_GetGamepadButton(gamepad, (SDL_GamepadButton)button))
            return true;
    for (int axis = 0; axis < SDL_GAMEPAD_AXIS_COUNT; axis++)
        if (abs(SDL_GetGamepadAxis(gamepad, (SDL_GamepadAxis)axis)) > PUSHED)
            return true;
    return false;
}

/* What was done with one of these controllers last, by SDL's clock, 0 for never. */
static struct { Uint64 pressed, touched, on_cross; } used;

static void note_use(SDL_Gamepad *gamepad, Uint64 now)
{
    if (is_pressed(gamepad))
        used.pressed = now;
    if (SDL_GetGamepadButton(gamepad, SDL_GAMEPAD_BUTTON_MISC4))
        used.touched = now;
    for (int touchpad = 0; touchpad < TOUCHPADS; touchpad++) {
        if (!is_touched(gamepad, touchpad, NULL, NULL))
            continue;
        used.touched = now;
        if (use_of(gamepad, touchpad) == TOUCHPAD_DPAD)
            used.on_cross = now;
    }
}

static bool lately(Uint64 when, Uint64 now, Uint64 long_ago)
{
    return when && now - when < long_ago;
}

bool gamepads_made(const SDL_Event *event, bool may_point)
{
    /* Milliseconds. Steam is a little later than the button, and its mouse rolls on when the thumb lets go. */
    enum { LATER = 300, ROLLS_ON = 1000 };
    const bool moves = event->type == SDL_EVENT_MOUSE_MOTION || event->type == SDL_EVENT_MOUSE_WHEEL;
    const Uint64 now = SDL_GetTicks();
    SDL_JoystickID *ids;
    int count;

    if (!moves && event->type != SDL_EVENT_KEY_DOWN && event->type != SDL_EVENT_MOUSE_BUTTON_DOWN)
        return false;
    /* SDL has read the controllers after the keys, so a button is known before the key that Steam made of it is looked at. */
    SDL_LockJoysticks();
    ids = SDL_GetGamepads(&count);
    for (int i = 0; ids && i < count; i++) {
        SDL_Gamepad *gamepad = SDL_GetGamepadFromID(ids[i]);

        if (gamepad && is_steams(gamepad))
            note_use(gamepad, now);
    }
    SDL_UnlockJoysticks();
    SDL_free(ids);
    if (event->type == SDL_EVENT_KEY_DOWN)
        return lately(used.pressed, now, LATER);
    if (may_point)
        return lately(used.on_cross, now, LATER);
    return lately(used.touched, now, ROLLS_ON) || (!moves && lately(used.pressed, now, LATER));
}

bool gamepads_have_touchpads(void)
{
    bool found = false;
    int count;
    SDL_JoystickID *ids;

    SDL_LockJoysticks();
    ids = SDL_GetGamepads(&count);
    for (int i = 0; ids && i < count && !found; i++)
        found = SDL_GetGamepadFromID(ids[i]) && is_steams(SDL_GetGamepadFromID(ids[i]));
    SDL_UnlockJoysticks();
    SDL_free(ids);
    return found;
}

bool gamepads_is_down(SDL_Gamepad *gamepad, int button)
{
    for (int touchpad = 0; touchpad < TOUCHPADS; touchpad++) {
        if (use_of(gamepad, touchpad) != TOUCHPAD_DPAD)
            continue;
        if (button == (int)clicks[touchpad])
            return false;
        if (button >= SDL_GAMEPAD_BUTTON_DPAD_UP && button <= SDL_GAMEPAD_BUTTON_DPAD_RIGHT && is_pushed(gamepad, touchpad)
            && direction_of(gamepad, touchpad) == button)
            return true;
    }
    return SDL_GetGamepadButton(gamepad, (SDL_GamepadButton)button);
}

/* How far a button is pressed, by its number in pads.h. */
static BYTE pressed(SDL_Gamepad *gamepad, int code)
{
    if (code == PAD_LEFT_TRIGGER || code == PAD_RIGHT_TRIGGER)
        return (BYTE)(SDL_GetGamepadAxis(gamepad, code == PAD_LEFT_TRIGGER ? SDL_GAMEPAD_AXIS_LEFT_TRIGGER
                                                                           : SDL_GAMEPAD_AXIS_RIGHT_TRIGGER) >> 7);
    if (code <= PAD_USUAL || code > SDL_GAMEPAD_BUTTON_COUNT)
        return 0;
    return gamepads_is_down(gamepad, code - 1) ? 255 : 0;
}

/* SDL's Y axes point down, the Xbox's up; -1 - v keeps -32768 in range. */
static SHORT upward(SDL_Gamepad *gamepad, SDL_GamepadAxis axis)
{
    return (SHORT)(-1 - axis_of(gamepad, axis));
}

ButtonKind gamepads_kind(SDL_GamepadType type)
{
    switch (type) {
    case SDL_GAMEPAD_TYPE_PS3:
        return BUTTONS_PLAYSTATION;
    case SDL_GAMEPAD_TYPE_PS4:
        return BUTTONS_PLAYSTATION_4;
    case SDL_GAMEPAD_TYPE_PS5:
        return BUTTONS_PLAYSTATION_5;
    case SDL_GAMEPAD_TYPE_GAMECUBE:
        return BUTTONS_GAMECUBE;
    case SDL_GAMEPAD_TYPE_XBOXONE:
        return BUTTONS_XBOX_TODAY;
    case SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_PRO:
    case SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_JOYCON_PAIR:
        return BUTTONS_SWITCH;
    default:
        return BUTTONS_XBOX_360;
    }
}

static ButtonKind buttons_of(SDL_Gamepad *gamepad)
{
    return gamepads_kind(SDL_GetGamepadType(gamepad));
}

/* The GameCube's has only one on the right. */
bool gamepads_shoulders(ButtonKind kind)
{
    return setting(SETTING_SHOULDER_BUTTONS) && kind != BUTTONS_XBOX && kind != BUTTONS_GAMECUBE;
}

static int usual_code(PadAct act, ButtonKind kind)
{
    static const SDL_GamepadButton usual[PADS] = {
        [PAD_JUMP] = SDL_GAMEPAD_BUTTON_SOUTH, [PAD_CHARGE] = SDL_GAMEPAD_BUTTON_EAST, [PAD_BREATH] = SDL_GAMEPAD_BUTTON_WEST,
        [PAD_USE] = SDL_GAMEPAD_BUTTON_NORTH, [PAD_AIM] = SDL_GAMEPAD_BUTTON_LEFT_SHOULDER,
        [PAD_SPECIAL] = SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER, [PAD_COUNTS] = SDL_GAMEPAD_BUTTON_LEFT_SHOULDER,
        [PAD_ATLAS] = SDL_GAMEPAD_BUTTON_BACK, [PAD_PAUSE] = SDL_GAMEPAD_BUTTON_START, [PAD_CAMERA] = SDL_GAMEPAD_BUTTON_RIGHT_STICK,
        [PAD_FIRE] = SDL_GAMEPAD_BUTTON_DPAD_LEFT, [PAD_ELECTRIC] = SDL_GAMEPAD_BUTTON_DPAD_UP,
        [PAD_WATER] = SDL_GAMEPAD_BUTTON_DPAD_RIGHT, [PAD_ICE] = SDL_GAMEPAD_BUTTON_DPAD_DOWN
    };
    const bool shoulders = gamepads_shoulders(kind);

    if (!shoulders && (act == PAD_AIM || act == PAD_SPECIAL))
        return act == PAD_AIM ? PAD_LEFT_TRIGGER : PAD_RIGHT_TRIGGER;
    if (shoulders && act == PAD_COUNTS)
        return PAD_LEFT_TRIGGER;
    /* The GameCube's has no BACK, which opens the atlas. Its Z would be white, which does nothing. */
    if (kind == BUTTONS_GAMECUBE && act == PAD_ATLAS)
        return SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER + 1;
    return usual[act] + 1;
}

int gamepads_code(PadAct act, ButtonKind kind)
{
    const int chosen = setting((SettingId)(SETTING_PADS + act));

    return chosen != PAD_USUAL ? chosen : usual_code(act, kind);
}

void gamepads_give(PadAct act, int code, ButtonKind kind)
{
    const int before = gamepads_code(act, kind);

    if (code <= PAD_USUAL || code >= PAD_CODES || code == before)
        return;
    for (int other = 0; other < PADS; other++)
        if (other != (int)act && gamepads_code((PadAct)other, kind) == code)
            setting_change((SettingId)(SETTING_PADS + other), before == usual_code((PadAct)other, kind) ? PAD_USUAL : before);
    setting_change((SettingId)(SETTING_PADS + act), code == usual_code(act, kind) ? PAD_USUAL : code);
}

void gamepads_usual(void)
{
    for (int act = 0; act < PADS; act++)
        if (setting((SettingId)(SETTING_PADS + act)) != PAD_USUAL)
            setting_change((SettingId)(SETTING_PADS + act), PAD_USUAL);
}

/* Somebody is asked for a button. */
static SDL_AtomicInt catching, caught;
enum { CATCH_OFF, CATCH_AFTER_THIS, CATCH_NEXT, CATCH_NOTHING };

void gamepads_catch(bool on)
{
    SDL_SetAtomicInt(&caught, 0);
    /* The press that asked is no answer, and the answer is no press for the game. */
    SDL_SetAtomicInt(&catching, on ? CATCH_AFTER_THIS : SDL_GetAtomicInt(&catching) ? CATCH_NOTHING : CATCH_OFF);
}

int gamepads_caught(void)
{
    return SDL_GetAtomicInt(&caught);
}

static void catch_button(SDL_Gamepad *gamepad)
{
    int found = 0;

    for (int code = 1; code < PAD_CODES; code++)
        if (code != SDL_GAMEPAD_BUTTON_GUIDE + 1 && pressed(gamepad, code) > 100)
            found = code;
    if (!found)
        SDL_SetAtomicInt(&catching, SDL_GetAtomicInt(&catching) == CATCH_NOTHING ? CATCH_OFF : CATCH_NEXT);
    else if (SDL_GetAtomicInt(&catching) == CATCH_NEXT && !SDL_GetAtomicInt(&caught))
        SDL_SetAtomicInt(&caught, found);
}

static bool is_free(int code, ButtonKind kind)
{
    for (int act = 0; act < PADS; act++)
        if (gamepads_code((PadAct)act, kind) == code)
            return false;
    return true;
}

static void read_pad(SDL_Gamepad *gamepad, XBOX_GAMEPAD *out)
{
    /* Where the game looks for each act: a bit, or a button that feels pressure. */
    static const struct { WORD bit; int analog; } places[PADS] = {
        [PAD_JUMP] = { 0, XBOX_BUTTON_A }, [PAD_CHARGE] = { 0, XBOX_BUTTON_B }, [PAD_BREATH] = { 0, XBOX_BUTTON_X },
        [PAD_USE] = { 0, XBOX_BUTTON_Y }, [PAD_AIM] = { 0, XBOX_BUTTON_LTRIGGER }, [PAD_SPECIAL] = { 0, XBOX_BUTTON_RTRIGGER },
        [PAD_COUNTS] = { 0, XBOX_BUTTON_BLACK }, [PAD_ATLAS] = { XBOX_GAMEPAD_BACK }, [PAD_PAUSE] = { XBOX_GAMEPAD_START },
        [PAD_CAMERA] = { XBOX_GAMEPAD_RIGHT_THUMB }, [PAD_FIRE] = { XBOX_GAMEPAD_DPAD_LEFT },
        [PAD_ELECTRIC] = { XBOX_GAMEPAD_DPAD_UP }, [PAD_WATER] = { XBOX_GAMEPAD_DPAD_RIGHT }, [PAD_ICE] = { XBOX_GAMEPAD_DPAD_DOWN }
    };
    const ButtonKind kind = buttons_of(gamepad);
    const int white = gamepads_shoulders(kind) ? PAD_RIGHT_TRIGGER : SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER + 1;

    for (int act = 0; act < PADS; act++) {
        const BYTE force = pressed(gamepad, gamepads_code((PadAct)act, kind));

        if (!places[act].bit)
            out->bAnalogButtons[places[act].analog] = force;
        else if (force > 100)
            out->wButtons |= places[act].bit;
    }
    /* Two the game has no use for stay where they were, unless they do something else now. */
    if (is_free(SDL_GAMEPAD_BUTTON_LEFT_STICK + 1, kind) && pressed(gamepad, SDL_GAMEPAD_BUTTON_LEFT_STICK + 1))
        out->wButtons |= XBOX_GAMEPAD_LEFT_THUMB;
    if (is_free(white, kind))
        out->bAnalogButtons[XBOX_BUTTON_WHITE] = pressed(gamepad, white);
    out->sThumbLX = axis_of(gamepad, SDL_GAMEPAD_AXIS_LEFTX);
    out->sThumbLY = upward(gamepad, SDL_GAMEPAD_AXIS_LEFTY);
    out->sThumbRX = axis_of(gamepad, SDL_GAMEPAD_AXIS_RIGHTX);
    /* To the left and right this stick only ever turns cameras. */
    if (setting(SETTING_STICK_INVERT))
        out->sThumbRX = (SHORT)SDL_min(-out->sThumbRX, 32767);
    out->sThumbRY = upward(gamepad, SDL_GAMEPAD_AXIS_RIGHTY);
}

/* A touchpad that turns the camera has nothing to turn in a menu. One that was given to an act does that there too. */
static void confirm(SDL_Gamepad *gamepad, XBOX_GAMEPAD *out)
{
    const ButtonKind kind = buttons_of(gamepad);

    for (int touchpad = 0; touchpad < TOUCHPADS; touchpad++)
        if (use_of(gamepad, touchpad) == TOUCHPAD_CAMERA && is_free(clicks[touchpad] + 1, kind) && is_pushed(gamepad, touchpad))
            out->bAnalogButtons[XBOX_BUTTON_A] = 255;
}

/* Worn sticks do not rest quite in the middle. */
static int is_used(const XBOX_GAMEPAD *pad)
{
    enum { REST = 12000 };
    int used = pad->wButtons != 0 || abs(pad->sThumbLX) > REST || abs(pad->sThumbLY) > REST
               || abs(pad->sThumbRX) > REST || abs(pad->sThumbRY) > REST;

    for (int i = 0; i < 8; i++)
        used |= pad->bAnalogButtons[i] > 100;
    return used;
}

static int in_hand(SDL_Gamepad *gamepad)
{
    XBOX_GAMEPAD now;

    memset(&now, 0, sizeof now);
    read_pad(gamepad, &now);
    for (int touchpad = 0; touchpad < TOUCHPADS; touchpad++)
        if (use_of(gamepad, touchpad) == TOUCHPAD_CAMERA && is_touched(gamepad, touchpad, NULL, NULL))
            return true;
    return is_used(&now);
}

ButtonKind gamepads_buttons(void)
{
    return (ButtonKind)SDL_GetAtomicInt(&first_buttons);
}

void gamepads_in_menu(bool is_in_menu)
{
    SDL_SetAtomicInt(&in_menu, is_in_menu);
}

bool gamepads_moves_mouse(void)
{
    return SDL_GetAtomicInt(&first_is_steams);
}

/* The game may listen to port 1 alone, so the controller someone plays with goes there. */
static void choose_first(void)
{
    search();
    SDL_SetAtomicInt(&first_buttons, pads[0] ? buttons_of(pads[0]) : BUTTONS_XBOX);
    SDL_SetAtomicInt(&first_is_steams, pads[0] && is_steams(pads[0]));
    if (pads[0] && in_hand(pads[0]))
        return;
    for (int port = 1; port < XBOX_MAX_CONTROLLERS; port++) {
        SDL_Gamepad *other = pad(port);

        if (!other || (pads[0] && !in_hand(other)))
            continue;
        pads[port] = pads[0];
        pads[0] = other;
        fprintf(stderr, "[PAD] %s is on port 1 now\n", SDL_GetGamepadName(other));
        return;
    }
}

/* HT_STICK=31000:0:1,32500:0:1,32540:0:0 for tests: where the left stick is at these milliseconds since the game asked first, on a straight way
 * in between as a real one. Right and up are 1. HT_STICK_RIGHT=1 makes it the right one. */
static bool scripted_stick(XBOX_GAMEPAD *out)
{
    static struct { float at, x, y; } places[256];
    static int count = -1;
    static bool right;
    static Uint64 first;
    const Uint64 now = SDL_GetTicksNS();
    float at;
    int i = 0;

    if (count < 0) {
        const char *script = getenv("HT_STICK");

        count = 0;
        right = getenv("HT_STICK_RIGHT") != NULL;
        first = now;
        while (script && count < (int)SDL_arraysize(places)
               && sscanf(script, "%f:%f:%f", &places[count].at, &places[count].x, &places[count].y) == 3) {
            count++;
            script = strchr(script, ',');
            script = script ? script + 1 : NULL;
        }
    }
    if (!count)
        return false;
    at = (float)((double)(now - first) / SDL_NS_PER_MS);
    while (i < count && places[i].at <= at)
        i++;
    if (i > 0 && i < count) {
        const float t = (at - places[i - 1].at) / (places[i].at - places[i - 1].at);

        *(right ? &out->sThumbRX : &out->sThumbLX) = (SHORT)(32767 * (places[i - 1].x + t * (places[i].x - places[i - 1].x)));
        *(right ? &out->sThumbRY : &out->sThumbLY) = (SHORT)(32767 * (places[i - 1].y + t * (places[i].y - places[i - 1].y)));
    }
    return true;
}

DWORD xbox_InputGetState(DWORD port, XBOX_INPUT_STATE *state)
{
    SDL_Gamepad *gamepad;

    if (port >= XBOX_MAX_CONTROLLERS || !state)
        return ERROR_DEVICE_NOT_CONNECTED;
    if (port == 0) {
        XBOX_GAMEPAD stick = { 0 };

        if (scripted_stick(&stick)) {
            memset(state, 0, sizeof *state);
            state->dwPacketNumber = ++packets[port];
            state->Gamepad = stick;
            return ERROR_SUCCESS;
        }
    }
    /* The window's thread can be a picture behind, waiting for the screen. */
    if (port == 0)
        SDL_UpdateGamepads();
    SDL_LockJoysticks();
    gamepad = pad(port);
    if (port == 0) {
        choose_first();
        gamepad = pads[0];
        if (gamepad)
            follow_thumbs(gamepad);
    }
    if (gamepad) {
        memset(state, 0, sizeof *state);
        state->dwPacketNumber = ++packets[port];
        if (SDL_GetAtomicInt(&catching))
            catch_button(gamepad);
        else
            read_pad(gamepad, &state->Gamepad);
        if (SDL_GetAtomicInt(&in_menu) && !SDL_GetAtomicInt(&catching))
            confirm(gamepad, &state->Gamepad);
    }
    SDL_UnlockJoysticks();
    return gamepad ? ERROR_SUCCESS : ERROR_DEVICE_NOT_CONNECTED;
}

/* A game sends the motors again and again, so each lasts a second. */
DWORD xbox_InputSetState(DWORD port, const XBOX_VIBRATION *vibration)
{
    SDL_Gamepad *gamepad;

    if (port >= XBOX_MAX_CONTROLLERS || !vibration)
        return ERROR_DEVICE_NOT_CONNECTED;
    SDL_LockJoysticks();
    gamepad = pad(port);
    if (gamepad)
        SDL_RumbleGamepad(gamepad, vibration->wLeftMotorSpeed, vibration->wRightMotorSpeed, 1000);
    SDL_UnlockJoysticks();
    return gamepad ? ERROR_SUCCESS : ERROR_DEVICE_NOT_CONNECTED;
}
