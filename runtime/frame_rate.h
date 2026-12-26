#ifndef HEROS_TAIL_FRAME_RATE_H
#define HEROS_TAIL_FRAME_RATE_H

#include <stdbool.h>
#include <stdint.h>

/* The game at the rate `frame-rate` names in place of the disc's 50 or 60, from one frame to the next
 * (docs/game-notes/program.md#the-length-of-a-frame). */

typedef struct FrameRateAddresses {
    uint32_t device;    /* points to the engine's device */
    uint32_t rates;     /* the rate, half of it, the one wanted, and what follows from the one measured */
    uint32_t run_up;    /* a constant that is added in every frame, however short, while Spyro gathers speed for a jump */
} FrameRateAddresses;

enum { FRAME_RATE_UNLIMITED = 1000 };

/* Once a frame on the game's thread. */
void frame_rate_frame(const FrameRateAddresses *game);
/* In place of the function that works out the length of a frame. */
void frame_rate_length(const FrameRateAddresses *game, uint32_t original);
/* For what the game counts in frames: whether one of the disc's own rate begins with this one. `part` is the caller's. */
bool frame_rate_counts(float *part);
/* In place of Direct3D's GetDisplayFieldStatus. Only the film decoder asks for it: the count of blanks is its clock. */
void frame_rate_field_status(uint32_t original);

#endif
