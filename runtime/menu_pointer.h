#ifndef HEROS_TAIL_MENU_POINTER_H
#define HEROS_TAIL_MENU_POINTER_H

/* The mouse in the game's menus: it chooses the row it is on, a click is the button that confirms, and bars follow it
 * (docs/game-notes/menus.md). */

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    uint32_t choose;            /* chooses a row by its number */
    uint32_t place;             /* where something is on the screen */
    uint32_t sound;             /* plays a sound */
    uint32_t bar_frame, choice_frame;   /* the frames of rows with a bar and of those with one of several values */
    /* Where the rows are buttons: pairs of a button and the number of its row, for questions and for saving. The
     * European disc has a table for saving more, in the order of the rows. */
    uint32_t question, saving, saving_in_order;
    uint32_t abilities;         /* the texts of what the atlas shows of them, 24 bytes each */
    /* The places a teleport pass leads to: their list, the function that finds the one with a number, which of them count,
     * the level the map shows, and the function that goes to the next. */
    struct { uint32_t list, find, counts, level, next; } places;
} MenuAddresses;

/* The window's thread, in the 640x480 of the game's screen. */
void menu_pointer_moved(float x, float y);

/* The window's thread: whether the pointer is on something that can be clicked. */
bool menu_pointer_is_over(void);

/* Once a frame, before any menu, with the left button. Whether the click belongs to a menu. */
bool menu_pointer_next_frame(bool down, bool pressed);
/* Whether a page that is no menu is there: the atlas, the shop, the extras. */
bool menu_pointer_on_page(void);
/* On entry of the frame of a menu. */
void menu_pointer_menu(const MenuAddresses *game);
/* Whether a menu is there with another row to choose, upwards or downwards. */
bool menu_pointer_has_more(bool up);

/* For pages of the game that are no menus, on its thread. */
typedef struct { int32_t x, y, w, h; } MenuBox;

/* Where something of the game's menus is. */
MenuBox menu_pointer_box(const MenuAddresses *game, uint32_t object);
/* The page is there: a click beside its parts does nothing. */
void menu_pointer_claim(void);
/* Whether the button went down on that place in this frame. A click is only for the first one that asks. */
bool menu_pointer_clicks(MenuBox box);
/* Whether it came onto that place in this frame, or moved on it. */
bool menu_pointer_comes(MenuBox box);
/* Whether the button is still down where it went down on that place. */
bool menu_pointer_holds(MenuBox box);
/* Where the pointer is, and whether the button is down. */
bool menu_pointer_at(float *x, float *y);

#endif
