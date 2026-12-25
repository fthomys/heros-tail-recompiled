#ifndef HEROS_TAIL_GAMEPADS_H
#define HEROS_TAIL_GAMEPADS_H

#include <stdbool.h>

/* The first three are on the disc. What the others have beyond that is drawn. */
typedef enum {
    BUTTONS_XBOX, BUTTONS_PLAYSTATION, BUTTONS_GAMECUBE, BUTTONS_KEYS, BUTTONS_XBOX_TODAY, BUTTONS_XBOX_360, BUTTONS_SWITCH,
    BUTTONS_PLAYSTATION_4, BUTTONS_PLAYSTATION_5, BUTTON_KINDS
} ButtonKind;

/* Whether the shoulder buttons are the game's L and R, with black and white on the triggers. */
bool gamepads_shoulders(ButtonKind kind);
/* How the buttons of the controller on port 1 look. On any thread. */
ButtonKind gamepads_buttons(void);

#endif
