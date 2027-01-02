#ifndef HEROS_TAIL_OPTION_PAGES_H
#define HEROS_TAIL_OPTION_PAGES_H

/* The pages of the options and the questions before the program ends: which rows they have and what those change. The game
 * draws them for game_menu.c, and the launcher shows the same ones. */

#include <stdbool.h>

#include "settings.h"

/* The first ones are those the options themselves lead to. */
typedef enum { PAGE_DISPLAY, PAGE_GRAPHICS, PAGE_AWAKENED, PAGE_SOUND, PAGE_CONTROLS, PAGE_COMFORT, FIRST_PAGES,
               PAGE_MOUSE = FIRST_PAGES, PAGE_CAMERA, PAGE_KEYS, PAGE_MOVING, PAGE_ACTING, PAGE_LOOKING, PAGE_PADS, PAGE_TOUCHPADS, PAGE_BUTTONS,
               PAGE_PAD_ACTING, PAGE_PAD_LOOKING, PAGE_EXIT, PAGE_EXIT_PLAYING, PAGES } MenuPage;
/* With more rows the box of a page goes beyond the picture. */
enum { PAGE_ROWS = 12, ROW_VALUES = 16 };

/* A ROW_VOLUME is a setting in percent. */
typedef enum { ROW_PAGE, ROW_CHOICE, ROW_VOLUME, ROW_KEY, ROW_PAD, ROW_DEFAULTS, ROW_BACK, ROW_EXIT } RowKind;

/* A text by its number: a MenuText, a texture pack's name, the keys of an act, or the button of one. */
enum { TEXT_PACKS = 0x100, TEXT_KEYS = 0x140, TEXT_PADS = 0x160, TEXT_NUMBERS = 0x170 };

int page_title(MenuPage page);
int page_rows(MenuPage page);
RowKind row_kind(MenuPage page, int row);
int row_text(MenuPage page, int row);
/* It can only be looked at. */
bool row_off(MenuPage page, int row);
/* It is about something that is not there, and not shown. */
bool row_hidden(MenuPage page, int row);
/* Where a ROW_PAGE leads. */
MenuPage row_page(MenuPage page, int row);

/* A ROW_CHOICE, and a ROW_KEY or ROW_PAD, which have one value. */
int row_values(MenuPage page, int row);
int row_value_text(MenuPage page, int row, int value);
int row_value(MenuPage page, int row);
void row_choose(MenuPage page, int row, int value);

/* Shows that a ROW_KEY waits for a key or a ROW_PAD for a button, then gives it one: with the act that had it before, the
 * two change places. False for one that cannot be had. */
void row_wait(MenuPage page, int row, bool waits);
bool row_take_key(MenuPage page, int row, int code);
/* The same for one of an act's two keys; 0 leaves it without. */
bool act_take_key(KeyAct act, int which, int code);
/* What a row is about: a SettingId, a KeyAct or a PadAct. */
int row_act(MenuPage page, int row);

/* Whether other pages are behind it. */
bool page_leads_on(MenuPage page);
/* Also of the pages it leads to. */
void page_defaults(MenuPage page);
/* UTF-8, "" for a number without a text. */
const char *options_text(int number, Language language);

#endif
