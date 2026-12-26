#ifndef HEROS_TAIL_PADS_H
#define HEROS_TAIL_PADS_H

/* What the buttons of a controller do in the game, and which of them. Kept in settings.ini as pad-<name>. */

#include <SDL3/SDL_gamepad.h>

/* A button is SDL's number for its place on the controller and 1. The triggers are far behind them, as SDL may get to know
 * more buttons. 0 is the usual one, which follows from the controller and from `shoulder-buttons`. */
enum { PAD_USUAL, PAD_LEFT_TRIGGER = 101, PAD_RIGHT_TRIGGER, PAD_CODES };

/* X(name, name in settings.ini, letter of the button in the game's texts, 0 for none) */
#define PAD_ACTS(X) \
    X(JUMP, "jump", 'A') \
    X(CHARGE, "charge", 'B') \
    X(BREATH, "breath", 'X') \
    X(USE, "use", 'Y') \
    X(AIM, "aim", 'L') \
    X(SPECIAL, "special", 'R') \
    X(COUNTS, "counts", 'K') \
    X(ATLAS, "atlas", 'S') \
    X(PAUSE, "pause", 0) \
    X(CAMERA, "camera", 0) \
    X(FIRE, "fire", 0) \
    X(ELECTRIC, "electric", 0) \
    X(WATER, "water", 0) \
    X(ICE, "ice", 0)

#define PAD_ID(name, text, letter) PAD_##name,
typedef enum { PAD_ACTS(PAD_ID) PADS } PadAct;
#undef PAD_ID

#endif
