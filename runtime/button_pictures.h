#ifndef HEROS_TAIL_BUTTON_PICTURES_H
#define HEROS_TAIL_BUTTON_PICTURES_H

#include <stdint.h>

/* The buttons in the game's texts look like those of the controller in use. The pictures of all three consoles
 * are on the disc (docs/game-notes/archives.md); `table` turns the letter of a button into one of them. Once a
 * frame, on the game's thread. */
void button_pictures_choose(uint32_t table);

#endif
