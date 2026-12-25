#ifndef HEROS_TAIL_BUTTON_PICTURES_H
#define HEROS_TAIL_BUTTON_PICTURES_H

#include <stdint.h>

typedef struct {
    uint32_t table;             /* turns the letter of a button in a text into a picture */
    uint32_t archives;          /* the list of loaded archives, and its length before it */
} ButtonPictureAddresses;

/* The buttons in the game's texts look like those of the controller in use, whose pictures are on the disc
 * (docs/game-notes/archives.md), or are the keys that do the same. Once a frame, on the game's thread. */
void button_pictures_choose(const ButtonPictureAddresses *game);

#endif
