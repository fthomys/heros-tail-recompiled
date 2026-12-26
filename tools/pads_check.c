/* Which button of a controller does what in the game: a controller that only SDL knows is pressed button by button, and
 * what the game would see is compared. Built with everything else, run by ctest and by hand:
 *
 *     build/release/bin/pads-check
 */
#include <stdio.h>
#include <string.h>

#include <SDL3/SDL.h>

#include "gamepads.h"
#include "settings.h"
#include "xinput_xbox.h"

static SDL_Joystick *joystick;
static int faults;

static void need(bool good, const char *what)
{
    if (!good) {
        printf("wrong: %s\n", what);
        faults++;
    }
}

static void press(int code, bool down)
{
    if (code >= PAD_LEFT_TRIGGER)
        SDL_SetJoystickVirtualAxis(joystick, code == PAD_LEFT_TRIGGER ? SDL_GAMEPAD_AXIS_LEFT_TRIGGER : SDL_GAMEPAD_AXIS_RIGHT_TRIGGER, down ? 32767 : -32768);
    else
        SDL_SetJoystickVirtualButton(joystick, code - 1, down);
}

/* What the game sees while this button alone is pressed: bits, then the buttons that feel pressure behind them. */
static Uint32 seen(int code)
{
    XBOX_INPUT_STATE state;
    Uint32 found;

    press(code, true);
    xbox_InputGetState(0, &state);
    found = state.Gamepad.wButtons;
    for (int i = 0; i < 8; i++)
        if (state.Gamepad.bAnalogButtons[i] > 100)
            found |= 0x10000u << i;
    press(code, false);
    xbox_InputGetState(0, &state);
    return found;
}

#define ANALOG(button) (0x10000u << (button))

static void check_usual(int shoulders)
{
    const struct { int code; Uint32 is; } buttons[] = {
        { SDL_GAMEPAD_BUTTON_SOUTH + 1, ANALOG(XBOX_BUTTON_A) }, { SDL_GAMEPAD_BUTTON_EAST + 1, ANALOG(XBOX_BUTTON_B) },
        { SDL_GAMEPAD_BUTTON_WEST + 1, ANALOG(XBOX_BUTTON_X) }, { SDL_GAMEPAD_BUTTON_NORTH + 1, ANALOG(XBOX_BUTTON_Y) },
        { SDL_GAMEPAD_BUTTON_BACK + 1, XBOX_GAMEPAD_BACK }, { SDL_GAMEPAD_BUTTON_START + 1, XBOX_GAMEPAD_START },
        { SDL_GAMEPAD_BUTTON_LEFT_STICK + 1, XBOX_GAMEPAD_LEFT_THUMB }, { SDL_GAMEPAD_BUTTON_RIGHT_STICK + 1, XBOX_GAMEPAD_RIGHT_THUMB },
        { SDL_GAMEPAD_BUTTON_DPAD_UP + 1, XBOX_GAMEPAD_DPAD_UP }, { SDL_GAMEPAD_BUTTON_DPAD_DOWN + 1, XBOX_GAMEPAD_DPAD_DOWN },
        { SDL_GAMEPAD_BUTTON_DPAD_LEFT + 1, XBOX_GAMEPAD_DPAD_LEFT }, { SDL_GAMEPAD_BUTTON_DPAD_RIGHT + 1, XBOX_GAMEPAD_DPAD_RIGHT },
        { SDL_GAMEPAD_BUTTON_LEFT_SHOULDER + 1, ANALOG(shoulders ? XBOX_BUTTON_LTRIGGER : XBOX_BUTTON_BLACK) },
        { SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER + 1, ANALOG(shoulders ? XBOX_BUTTON_RTRIGGER : XBOX_BUTTON_WHITE) },
        { PAD_LEFT_TRIGGER, ANALOG(shoulders ? XBOX_BUTTON_BLACK : XBOX_BUTTON_LTRIGGER) },
        { PAD_RIGHT_TRIGGER, ANALOG(shoulders ? XBOX_BUTTON_WHITE : XBOX_BUTTON_RTRIGGER) }
    };
    char what[80];

    setting_override(SETTING_SHOULDER_BUTTONS, shoulders);
    for (size_t i = 0; i < SDL_arraysize(buttons); i++) {
        const Uint32 found = seen(buttons[i].code);

        SDL_snprintf(what, sizeof what, "button %d is %08X, not %08X, with shoulder-buttons %d", buttons[i].code, found, buttons[i].is, shoulders);
        need(found == buttons[i].is, what);
    }
    setting_override(SETTING_SHOULDER_BUTTONS, 1);
}

static void check_given(void)
{
    XBOX_INPUT_STATE state;

    gamepads_give(PAD_JUMP, SDL_GAMEPAD_BUTTON_WEST + 1, BUTTONS_XBOX_360);
    need(seen(SDL_GAMEPAD_BUTTON_WEST + 1) == ANALOG(XBOX_BUTTON_A), "X does not jump after it was given that");
    need(seen(SDL_GAMEPAD_BUTTON_SOUTH + 1) == ANALOG(XBOX_BUTTON_X), "A did not get what X had");
    gamepads_give(PAD_JUMP, PAD_RIGHT_TRIGGER, BUTTONS_XBOX_360);
    need(seen(PAD_RIGHT_TRIGGER) == ANALOG(XBOX_BUTTON_A), "the right trigger does not jump");
    need(seen(SDL_GAMEPAD_BUTTON_WEST + 1) == 0, "X still does something");
    gamepads_give(PAD_BREATH, SDL_GAMEPAD_BUTTON_WEST + 1, BUTTONS_XBOX_360);
    need(setting((SettingId)(SETTING_PADS + PAD_BREATH)) == PAD_USUAL, "the usual button is not kept as such");
    gamepads_give(PAD_ATLAS, SDL_GAMEPAD_BUTTON_DPAD_UP + 1, BUTTONS_XBOX_360);
    need(seen(SDL_GAMEPAD_BUTTON_DPAD_UP + 1) == XBOX_GAMEPAD_BACK && seen(SDL_GAMEPAD_BUTTON_BACK + 1) == XBOX_GAMEPAD_DPAD_UP, "atlas and breath did not change places");
    gamepads_usual();
    need(seen(SDL_GAMEPAD_BUTTON_SOUTH + 1) == ANALOG(XBOX_BUTTON_A), "A does not jump after going back to the usual buttons");

    /* The press that asks is no answer, the next one is, and the game sees neither. */
    press(SDL_GAMEPAD_BUTTON_SOUTH + 1, true);
    gamepads_catch(true);
    xbox_InputGetState(0, &state);
    need(!gamepads_caught(), "the press that asked was taken as the answer");
    press(SDL_GAMEPAD_BUTTON_SOUTH + 1, false);
    xbox_InputGetState(0, &state);
    need(seen(SDL_GAMEPAD_BUTTON_NORTH + 1) == 0, "the game saw the answer");
    need(gamepads_caught() == SDL_GAMEPAD_BUTTON_NORTH + 1, "the answer was not caught");
    gamepads_catch(false);
    xbox_InputGetState(0, &state);
    need(seen(SDL_GAMEPAD_BUTTON_NORTH + 1) == ANALOG(XBOX_BUTTON_Y), "the game sees nothing after the answer");
}

int main(void)
{
    SDL_VirtualJoystickDesc about;
    SDL_JoystickID id;
    XBOX_INPUT_STATE state;

    if (!SDL_Init(SDL_INIT_GAMEPAD)) {
        printf("no controllers: %s\n", SDL_GetError());
        return 1;
    }
    SDL_INIT_INTERFACE(&about);
    about.type = SDL_JOYSTICK_TYPE_GAMEPAD;
    about.naxes = SDL_GAMEPAD_AXIS_COUNT;
    about.nbuttons = SDL_GAMEPAD_BUTTON_COUNT;
    about.vendor_id = 0x045E;
    about.product_id = 0x028E;
    about.name = "Controller of pads-check";
    id = SDL_AttachVirtualJoystick(&about);
    joystick = id ? SDL_OpenJoystick(id) : NULL;
    if (!joystick) {
        printf("no controller of our own: %s\n", SDL_GetError());
        return 1;
    }
    press(PAD_LEFT_TRIGGER, false);
    press(PAD_RIGHT_TRIGGER, false);
    /* Of several controllers the one that is used goes to port 1. */
    press(SDL_GAMEPAD_BUTTON_SOUTH + 1, true);
    for (int i = 0; i < 40; i++) {
        xbox_InputGetState(0, &state);
        SDL_Delay(20);
    }
    press(SDL_GAMEPAD_BUTTON_SOUTH + 1, false);
    xbox_InputGetState(0, &state);
    check_usual(1);
    check_usual(0);
    check_given();
    printf(faults ? "%d faults\n" : "every button does what it should\n", faults);
    SDL_CloseJoystick(joystick);
    SDL_Quit();
    return faults != 0;
}
