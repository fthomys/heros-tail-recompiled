#ifndef HEROS_TAIL_GAMEPADS_H
#define HEROS_TAIL_GAMEPADS_H

#include <stdbool.h>

#include <SDL3/SDL_events.h>

#include "pads.h"

/* The first three are on the disc. What the others have beyond that is drawn. */
typedef enum {
    BUTTONS_XBOX, BUTTONS_PLAYSTATION, BUTTONS_GAMECUBE, BUTTONS_KEYS, BUTTONS_XBOX_TODAY, BUTTONS_XBOX_360, BUTTONS_SWITCH,
    BUTTONS_PLAYSTATION_4, BUTTONS_PLAYSTATION_5, BUTTON_KINDS
} ButtonKind;

/* Whether the shoulder buttons are the game's L and R, with black and white on the triggers. */
bool gamepads_shoulders(ButtonKind kind);
/* How the buttons of the controller on port 1 look. On any thread. */
ButtonKind gamepads_buttons(void);
ButtonKind gamepads_kind(SDL_GamepadType type);
/* The button that goes down with this event, or SDL_GAMEPAD_BUTTON_INVALID. Where a touchpad is a directional pad that is one of its
 * buttons, by the place of the thumb. On one thread. */
int gamepads_pressed(const SDL_Event *event);
/* Whether such a button is down. */
bool gamepads_is_down(SDL_Gamepad *gamepad, int button);
/* Whether nobody is moved now. Pressing a touchpad that turns the camera is A then. On any thread. */
void gamepads_in_menu(bool is_in_menu);
/* Whether the controller on port 1 is one that Steam makes a mouse of while it runs. On any thread. */
bool gamepads_moves_mouse(void);
/* How far thumbs went on touchpads that turn the camera since the last call, in widths of them. Down is towards the player. On any
 * thread. */
void gamepads_swiped(float *right, float *down);
/* The same for the left touchpad alone, whatever else it does: it aims where the left stick does. */
void gamepads_aimed(float *right, float *down);
/* As if they had, for tests. */
void gamepads_swipe(float right, float down);
void gamepads_aim(float right, float down);
/* Whether Steam made this key or this move of the mouse. While it runs, it makes them of everything that is done with its controller,
 * which would count twice. Where its mouse may point, only a thumb on a directional pad keeps that away. On the thread that gets the
 * events. */
bool gamepads_made(const SDL_Event *event, bool may_point);
/* Whether any controller that is open has a touchpad for each thumb. */
bool gamepads_have_touchpads(void);

/* The button that does something: the player's choice, or the usual one on such a controller. */
int gamepads_code(PadAct act, ButtonKind kind);
/* Gives an act another button. What had it before gets the one that is free now. */
void gamepads_give(PadAct act, int code, ButtonKind kind);
void gamepads_usual(void);
/* While on, the game sees no button, and gamepads_caught() has the next one that is pressed, 0 until then. */
void gamepads_catch(bool on);
int gamepads_caught(void);

#endif
