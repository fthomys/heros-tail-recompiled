#ifndef HEROS_TAIL_MORE_OPTIONS_H
#define HEROS_TAIL_MORE_OPTIONS_H

/* The pages behind "More Options": which rows they have and what those change. game_menu.c lets the game draw them. */

#include <stdbool.h>

#include "settings.h"

typedef enum { PAGE_ROOT, PAGE_DISPLAY, PAGE_GRAPHICS, PAGE_SOUND, PAGE_CONTROLS, PAGES } MenuPage;
enum { PAGE_ROWS = 12, ROW_VALUES = 16 };

typedef enum { ROW_PAGE, ROW_CHOICE, ROW_DEFAULTS } RowKind;

/* A text by its number: a MenuText, or a texture pack's name. */
enum { TEXT_PACKS = 0x100, TEXT_NUMBERS = 0x140 };

int page_title(MenuPage page);
int page_rows(MenuPage page);
RowKind row_kind(MenuPage page, int row);
int row_text(MenuPage page, int row);
/* It can only be looked at. */
bool row_off(MenuPage page, int row);
/* Where a ROW_PAGE leads. */
MenuPage row_page(MenuPage page, int row);

/* A ROW_CHOICE. */
int row_values(MenuPage page, int row);
int row_value_text(MenuPage page, int row, int value);
int row_value(MenuPage page, int row);
void row_choose(MenuPage page, int row, int value);

void page_defaults(MenuPage page);
/* UTF-8, "" for a number without a text. */
const char *options_text(int number, Language language);

#endif
