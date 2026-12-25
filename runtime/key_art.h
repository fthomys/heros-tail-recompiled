#ifndef HEROS_TAIL_KEY_ART_H
#define HEROS_TAIL_KEY_ART_H

/* Pictures of keys and of the mouse for the game's texts, made while the game runs from what is on the player's
 * disc: the plate of stone its buttons are made of, and its font. */

#include <stdbool.h>
#include <stdint.h>

/* The disc's pictures are this wide. Ours are that many times larger. */
enum { KEY_ART_UNITS = 32 };

typedef struct {
    const uint32_t *plate;              /* 32 x 32, 0xAARRGGBB */
    const uint32_t *font;
    uint32_t font_width, font_height;
    /* Where a character is in the font, from 0 to 1, and its size in pixels of the screen. */
    bool (*glyph)(uint32_t character, float place[4], float *width, float *height);
    bool german;
} KeyArtSource;

/* `pixels` has KEY_ART_UNITS * times pixels in each direction. Says how much of the middle is filled, in units. */
void key_art_make(uint32_t *pixels, int times, int code, const KeyArtSource *source, int *width, int *height);

#endif
