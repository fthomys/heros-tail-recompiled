#ifndef HEROS_TAIL_CONTROLS_H
#define HEROS_TAIL_CONTROLS_H

/* The keyboard and the mouse in the game. No controller is imitated: a key stands for something Spyro and the
 * others can do, and what that is called inside the game depends on who is played
 * (docs/game-notes/controls.md). The mouse changes the cameras' own angles. The window's thread hands over
 * what is pressed, the game's thread takes it once a frame. */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "button_pictures.h"

union SDL_Event;
struct SDL_Window;

typedef struct {
    uint32_t read_pads;         /* the function that reads all controllers, once a frame */
    uint32_t follow, follow_ball;   /* the functions that ask how far to turn the cameras behind a figure */
    uint32_t port;              /* which controller plays */
    uint32_t breath, breaths;   /* which breath Spyro has, and which he may have */
    ButtonPictureAddresses pictures;
} ControlAddresses;

/* In place of read_pads, follow and follow_ball. */
void controls_read(const ControlAddresses *game);
void controls_follow(uint32_t original);
/* On entry of the function that brings a value closer to another one. */
void controls_ease(void);
/* On entry of the frame of the camera in a figure's eyes. */
void controls_eyes(void);
/* On entry of the function that takes a figure's direction: it can be moved now. */
void controls_figure(void);
/* On entry of the frame of the title, which waits for START. */
void controls_title(void);

/* Whether the keyboard or the mouse was used last. */
bool controls_by_keys(void);
/* The key that does now what a button does, by its letter in the game's texts. 0 when there is none. */
int controls_key_for(char letter);

/* What stands on a key with the player's keyboard layout. SDL may only be asked for that on the window's thread, so
 * these are copies; the number grows when they change. On any thread. */
void controls_key_name(int code, char *name, size_t size);
int controls_key_names(void);

/* The window's thread. Reads the names of the keys: once before the game starts, then with every new layout. */
void controls_learn_keys(void);
void controls_event(const union SDL_Event *event);
void controls_window(struct SDL_Window *window);

#endif
