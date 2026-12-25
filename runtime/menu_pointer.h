#ifndef HEROS_TAIL_MENU_POINTER_H
#define HEROS_TAIL_MENU_POINTER_H

/* The mouse in the game's menus: it chooses the row it is on, a click is the button that confirms, and bars follow it
 * (docs/game-notes/menus.md). */

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    uint32_t pads, port;        /* the object with the controllers, and which one plays */
    uint32_t choose;            /* chooses a row by its number */
    uint32_t place;             /* where something is on the screen */
    uint32_t sound;             /* plays a sound */
    uint32_t bar_frame, choice_frame;   /* the frames of rows with a bar and of those with one of several values */
    /* Where the rows are buttons: pairs of a button and the number of its row, for questions and for saving. The
     * European disc has a table for saving more, in the order of the rows. */
    uint32_t question, saving, saving_in_order;
} MenuAddresses;

/* The window's thread, in the 640x480 of the game's screen. */
void menu_pointer_moved(float x, float y);

/* Once a frame, before any menu, with the left button. Whether the click belongs to a menu. */
bool menu_pointer_next_frame(bool down, bool pressed);
/* On entry of the frame of a menu. */
void menu_pointer_menu(const MenuAddresses *game);

#endif
