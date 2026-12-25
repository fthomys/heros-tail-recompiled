#ifndef HEROS_TAIL_GAMEPADS_H
#define HEROS_TAIL_GAMEPADS_H

typedef enum { BUTTONS_XBOX, BUTTONS_PLAYSTATION, BUTTONS_GAMECUBE, BUTTONS_KINDS } ButtonKind;

/* How the buttons of the controller on port 1 look. On any thread. */
ButtonKind gamepads_buttons(void);

#endif
