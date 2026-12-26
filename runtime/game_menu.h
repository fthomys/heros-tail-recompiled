#ifndef HEROS_TAIL_GAME_MENU_H
#define HEROS_TAIL_GAME_MENU_H

/* Puts the pages of more_options.h into the game: as menus and rows of its own classes, which it draws, moves and
 * closes like the rest of its options (docs/game-notes/menus.md#how-a-menu-is-made). */

#include <stdint.h>

#include "recomp_types.h"

typedef struct {
    uint32_t text;              /* finds a text by its number */
    uint32_t language;          /* the game's number of the one it speaks */
    uint32_t row_table, row_class;      /* of a description, and the class it makes */
    uint32_t row_frame;         /* a frame of a row that is only confirmed */
    uint32_t choice_table, choice_make; /* MenuItem_OneOf */
    uint32_t menu_table;        /* LanguageMenu, which opens over the options */
    uint32_t menu_init, menu_setup;     /* what makes one in memory */
    uint32_t menu_frame, menu_rows;     /* a frame of any menu, and making its rows */
    uint32_t lay_out;           /* measures a menu and gives its rows their places */
    uint32_t title_make;        /* a description of a title or a last line */
    uint32_t hold, attach;      /* lets a menu wait, lays another one over it */
    uint32_t answer, title_confirm;     /* what the options and the title's menu do with a row that was confirmed */
} GameMenuAddresses;

/* On entry of `menu_rows`: "More Options" in the options, "Exit Game" in the title's menu. */
void game_menu_rows(const GameMenuAddresses *game);
/* In place of `answer`, `title_confirm` and `text`. */
void game_menu_answer(void);
void game_menu_title_confirm(void);
void game_menu_text(const GameMenuAddresses *game);

/* The functions the game finds in the tables of our menus and rows, by their address there. NULL for any other. */
recomp_func_t game_menu_lookup(uint32_t va);

#endif
