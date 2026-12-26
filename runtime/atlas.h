#ifndef HEROS_TAIL_ATLAS_H
#define HEROS_TAIL_ATLAS_H

/* The mouse and the keyboard in the atlas: the map goes along with the hand that holds it, and the labels around it
 * can be clicked (docs/game-notes/menus.md). */

#include "menu_pointer.h"

/* On entry of the frame of the atlas, and of the function that moves its map. */
void atlas_page(const MenuAddresses *game);
void atlas_map(const MenuAddresses *game);

#endif
