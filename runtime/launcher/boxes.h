#ifndef HEROS_TAIL_LAUNCHER_BOXES_H
#define HEROS_TAIL_LAUNCHER_BOXES_H

#include <stdbool.h>

#include "ui.h"

/* What the launcher's pages are made of: two crooked boxes, tabs in the left one and lines in the right one, and
 * the hints below them. */

/* Where lines can be written in the right box. */
enum { LINES_X = 600, LINES_W = 1170, LINES_Y = 292, LINE_H = 62, LINES_END = 806 };

/* A page comes: the boxes pop up again. */
void boxes_pop(void);

typedef struct {
    KitPart icon;
    const char *text;
    bool off;
    const SDL_FColor *shine;    /* of a stone, NULL for an icon */
} BoxTab;
/* Both boxes with the page's name and its tabs. Returns the tab that is open now. The tabs are the first entries of the
 * page. */
int boxes_open(KitPart icon, const char *title, const BoxTab *tabs, int count, int open, const char *heading);
void boxes_close(void);
/* A box in the middle, in front of everything. Positions in it are from its top left. Whoever draws it says when it is
 * over, and then the page has the choice back that it had before. */
void box_alone_open(float w, float h, UiEdge edge, KitPart icon, const char *title);
void box_alone_close(void);
void box_alone_over(void);
/* Before anything else in a frame. */
void boxes_begin(void);

/* Lines of which there may be more than fit: the wheel moves them, and so does what is chosen with keys. They begin
 * `below` pixels under the usual place. */
void box_list_open(int count, float below);
/* What follows is the line with this number. Returns the height it stands at. */
float box_list_line(int number);
void box_list_close(void);

typedef struct {
    bool hot;
    int step;                   /* -1 or 1 for the value before and the next one */
} BoxChange;
/* A line that something can be chosen for. `at` of `count` is shown as gems below it, unless there are too many. */
BoxChange box_value(float y, const char *caption, const char *value, int at, int count, bool off);
/* The same for on and off. */
BoxChange box_switch(float y, const char *caption, const char *value, bool on, bool off);
/* A line that can be chosen, with something at its end. KIT_DOT_ON and KIT_DOT_OFF as an icon show which one of several is
 * the chosen one. */
UiTouch box_line(float y, KitPart icon, const char *caption, const char *value, UiInk ink, bool off);
/* A name over the lines that belong together. */
void box_heading(float y, const char *text);
/* The two halves of a line that a page draws the end of by itself: its name and the light behind it. */
void box_caption(float y, const char *caption, bool hot, bool off);
/* An entry of a page that is no line keeps the list where it can be seen. */
void box_follow(const UiTouch *touch);
/* A wooden button around x, y. */
bool box_button(float x, float y, float w, const char *text);
/* What a line is about, at the lower edge of the right box. */
void box_about(const char *text);

/* The gem that points at what is chosen. */
void box_gem(float x, float y, float scale);

/* The button of a controller of this kind, by its number in pads.h, around x, y. Returns how wide it is. */
float box_pad_button(float x, float y, int code, SDL_GamepadType type);

/* The keys or buttons that do something here, from x on to the left or the right. */
typedef enum { DOES_SELECT, DOES_BACK, DOES_CHANGE, DOES_REMOVE } BoxKey;
typedef struct { BoxKey key; const char *text; } BoxHint;
void box_hints(float x, float y, UiAlign align, const BoxHint *hints, int count);
/* Delete does something in this frame too, or nothing works but Escape. boxes_close() says so below the boxes. */
void box_removes(void);
void box_waits(void);

#endif
