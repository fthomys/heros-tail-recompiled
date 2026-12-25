#ifndef HEROS_TAIL_KEYS_H
#define HEROS_TAIL_KEYS_H

/* What the player does with the keyboard and the mouse, and with which keys. Every act has two of them,
 * kept in settings.ini as key-<name> and key-<name>-2. */

#include <SDL3/SDL_scancode.h>

/* A key is SDL's scancode, which names a place on the keyboard: W, A, S and D stay together on a French one.
 * The mouse comes behind. 0 is no key. */
enum {
    MOUSE_LEFT = SDL_SCANCODE_COUNT + 1, MOUSE_MIDDLE, MOUSE_RIGHT, MOUSE_BACK, MOUSE_FORWARD,
    MOUSE_WHEEL_UP, MOUSE_WHEEL_DOWN, KEY_CODES
};

/* X(name, name in settings.ini, key, another key) */
#define KEY_ACTS(X) \
    X(FORWARD, "forward", SDL_SCANCODE_W, 0) \
    X(BACK, "back", SDL_SCANCODE_S, 0) \
    X(LEFT, "left", SDL_SCANCODE_A, 0) \
    X(RIGHT, "right", SDL_SCANCODE_D, 0) \
    X(WALK, "walk", SDL_SCANCODE_LALT, 0) \
    X(JUMP, "jump", SDL_SCANCODE_SPACE, 0) \
    X(ATTACK, "attack", MOUSE_LEFT, 0) \
    X(AIM, "aim", MOUSE_RIGHT, 0) \
    X(CHARGE, "charge", SDL_SCANCODE_LSHIFT, 0) \
    X(SPECIAL, "special", SDL_SCANCODE_F, MOUSE_MIDDLE) \
    X(USE, "use", SDL_SCANCODE_E, 0) \
    X(BRAKE, "brake", SDL_SCANCODE_LCTRL, 0) \
    X(BREATH_FIRE, "breath-fire", SDL_SCANCODE_1, 0) \
    X(BREATH_ELECTRIC, "breath-electric", SDL_SCANCODE_2, 0) \
    X(BREATH_WATER, "breath-water", SDL_SCANCODE_3, 0) \
    X(BREATH_ICE, "breath-ice", SDL_SCANCODE_4, 0) \
    X(BREATH_NEXT, "breath-next", MOUSE_WHEEL_DOWN, 0) \
    X(BREATH_BEFORE, "breath-before", MOUSE_WHEEL_UP, 0) \
    X(CAMERA_LEFT, "camera-left", SDL_SCANCODE_LEFT, 0) \
    X(CAMERA_RIGHT, "camera-right", SDL_SCANCODE_RIGHT, 0) \
    X(CAMERA_UP, "camera-up", SDL_SCANCODE_UP, 0) \
    X(CAMERA_DOWN, "camera-down", SDL_SCANCODE_DOWN, 0) \
    X(CAMERA_BEHIND, "camera-behind", SDL_SCANCODE_C, 0) \
    X(COUNTS, "counts", SDL_SCANCODE_TAB, 0) \
    X(ATLAS, "atlas", SDL_SCANCODE_M, 0)

#define KEY_ID(name, text, first, second) KEY_##name,
typedef enum { KEY_ACTS(KEY_ID) KEYS } KeyAct;
#undef KEY_ID

#endif
