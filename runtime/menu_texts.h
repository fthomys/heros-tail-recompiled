#ifndef HEROS_TAIL_MENU_TEXTS_H
#define HEROS_TAIL_MENU_TEXTS_H

/* What our pages in the game's options say, in the game's six languages. */

#include <stddef.h>

#include "gamepads.h"
#include "settings.h"

typedef enum {
    T_EXIT_GAME, T_EXIT_QUESTION, T_SELECT_CANCEL, T_YES, T_NO,
    T_MORE_OPTIONS, T_DISPLAY, T_GRAPHICS, T_SOUND, T_CONTROLS, T_ENHANCEMENTS, T_DEFAULTS,
    T_ON, T_OFF, T_AUTOMATIC, T_NEVER, T_NORMAL, T_REVERSED, T_ALL,
    T_MODE, T_WINDOW, T_BORDERLESS, T_FULL_SCREEN, T_WINDOW_SIZE, T_VSYNC,
    T_RESOLUTION, T_AS_WINDOW, T_SMOOTH_EDGES, T_SHARP_TEXTURES, T_TEXTURE_PACK, T_RENDERER,
    T_SPEAKERS,
    T_KEYS, T_MOVING, T_ACTING, T_LOOKING, T_PRESS_A_KEY,
    /* In the order of KeyAct. */
    T_ACTS, T_ACTS_END = T_ACTS + KEYS - 1,
    /* Keys whose names the system only has in English. */
    T_KEY_SPACE, T_KEY_ENTER, T_KEY_BACKSPACE, T_KEY_LEFT_SHIFT, T_KEY_RIGHT_SHIFT, T_KEY_LEFT_CTRL, T_KEY_RIGHT_CTRL,
    T_KEY_LEFT_ALT, T_KEY_RIGHT_ALT, T_KEY_UP, T_KEY_DOWN, T_KEY_LEFT, T_KEY_RIGHT, T_MOUSE_LEFT, T_MOUSE_MIDDLE,
    T_MOUSE_RIGHT, T_MOUSE_BACK, T_MOUSE_FORWARD, T_WHEEL_UP, T_WHEEL_DOWN,
    T_MOUSE_CAMERA, T_MOUSE_SPEED, T_MOUSE_Y, T_CAMERA_RETURN, T_SHOULDERS, T_BUTTON_PICTURES, T_KEYBOARD,
    T_CHARGE_CAMERA, T_SKIP_INTRO, T_FRAME_RATE, T_ORIGINAL, T_UNLIMITED,
    T_PADS, T_PRESS_A_BUTTON, T_PAUSE, T_PAD_UP, T_PAD_DOWN, T_PAD_LEFT, T_PAD_RIGHT, T_LEFT_STICK, T_RIGHT_STICK, T_BUTTON,
    /* On a PlayStation's controller. */
    T_CROSS, T_CIRCLE, T_SQUARE, T_TRIANGLE,
    /* The same in every language. */
    T_SAME, T_SIZE_1 = T_SAME, T_SIZE_2, T_SIZE_3, T_SIZE_4, T_SIZE_5, T_SIZE_6, T_SIZE_7, T_SIZE_8,
    T_TIMES_2, T_TIMES_4, T_TIMES_8, T_TIMES_16,
    T_VULKAN, T_DIRECT3D, T_STEREO, T_SURROUND, T_PRO_LOGIC, T_MONO,
    T_PERCENT_25, T_PERCENT_50, T_PERCENT_75, T_PERCENT_100, T_PERCENT_125, T_PERCENT_150, T_PERCENT_200, T_PERCENT_300,
    T_PERCENT_400,
    T_SECONDS_1, T_SECONDS_2, T_SECONDS_3, T_SECONDS_5, T_SECONDS_10,
    T_LB_RB, T_LT_RT, T_RATE_60, T_RATE_120, T_RATE_144, T_RATE_240,
    T_XBOX, T_PLAYSTATION_2, T_GAMECUBE, T_XBOX_ONE, T_XBOX_360, T_SWITCH, T_PLAYSTATION_4, T_PLAYSTATION_5,
    MENU_TEXTS
} MenuText;

/* What a key is called, as it stands on it where that is a letter. */
void menu_key_text(int code, Language language, char *text, size_t size);
/* What a button of pads.h is called on such a controller. */
void menu_pad_text(int code, ButtonKind kind, Language language, char *text, size_t size);
/* UTF-8. */
const char *menu_text(MenuText text, Language language);

#endif
