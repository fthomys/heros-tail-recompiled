#ifndef HEROS_TAIL_MORE_OPTIONS_H
#define HEROS_TAIL_MORE_OPTIONS_H

/* The pages behind "More Options" and the question behind "Exit Game": which rows they have and what those change.
 * game_menu.c lets the game draw them. */

#include <stdbool.h>

#include "settings.h"

typedef enum { PAGE_ROOT, PAGE_DISPLAY, PAGE_GRAPHICS, PAGE_SOUND, PAGE_CONTROLS, PAGE_KEYS, PAGE_ENHANCEMENTS,
               PAGE_MOVING, PAGE_ACTING, PAGE_LOOKING, PAGE_EXIT, PAGES } MenuPage;
enum { PAGE_ROWS = 12, ROW_VALUES = 16 };

typedef enum { ROW_PAGE, ROW_CHOICE, ROW_KEY, ROW_DEFAULTS, ROW_BACK, ROW_EXIT } RowKind;

/* A text by its number: a MenuText, a texture pack's name, or the keys of an act. */
enum { TEXT_PACKS = 0x100, TEXT_KEYS = 0x140, TEXT_NUMBERS = 0x160 };

int page_title(MenuPage page);
int page_rows(MenuPage page);
RowKind row_kind(MenuPage page, int row);
int row_text(MenuPage page, int row);
/* It can only be looked at. */
bool row_off(MenuPage page, int row);
/* Where a ROW_PAGE leads. */
MenuPage row_page(MenuPage page, int row);

/* A ROW_CHOICE, and a ROW_KEY, which has one value. */
int row_values(MenuPage page, int row);
int row_value_text(MenuPage page, int row, int value);
int row_value(MenuPage page, int row);
void row_choose(MenuPage page, int row, int value);

/* Shows that a ROW_KEY waits for a key, then gives it one: with the one that had it before, the two change places. False
 * for a key that cannot be had. */
void row_wait(MenuPage page, int row, bool waits);
bool row_take_key(MenuPage page, int row, int code);

/* Also of the pages it leads to. */
void page_defaults(MenuPage page);
/* UTF-8, "" for a number without a text. */
const char *options_text(int number, Language language);

#endif
