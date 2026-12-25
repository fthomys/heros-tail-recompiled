#ifndef HEROS_TAIL_CONTROLS_H
#define HEROS_TAIL_CONTROLS_H

/* The keyboard and the mouse in the game. No controller is imitated: a key stands for something Spyro and the
 * others can do, and what that is called inside the game depends on who is played
 * (docs/game-notes/controls.md). The mouse changes the cameras' own angles. The window's thread hands over
 * what is pressed, the game's thread takes it once a frame. */

#include <stdbool.h>
#include <stdint.h>

union SDL_Event;
struct SDL_Window;

typedef struct {
    uint32_t read_pads;         /* the function that reads all controllers, once a frame */
    uint32_t follow, follow_ball;   /* the functions that ask how far to turn the cameras behind a figure */
    uint32_t port;              /* which controller plays */
    uint32_t breath, breaths;   /* which breath Spyro has, and which he may have */
    uint32_t button_pictures;   /* the table of the letters in texts */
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

/* The window's thread. */
void controls_event(const union SDL_Event *event);
void controls_window(struct SDL_Window *window);

#endif
