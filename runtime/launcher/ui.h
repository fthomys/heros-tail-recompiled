#ifndef HEROS_TAIL_LAUNCHER_UI_H
#define HEROS_TAIL_LAUNCHER_UI_H

#include <stdbool.h>

#include <SDL3/SDL.h>

#include "kit_places.h"
#include "scene.h"

/* The launcher's window and pen. Pages are drawn anew in each frame, and an entry says it was chosen as it is drawn.
 * Positions are pixels of a stage of 1920x1080, scaled to the window. */

typedef enum { FONT_SMALL, FONT_TEXT, FONT_ROW, FONT_TITLE, FONT_COUNT } UiFont;
typedef enum { INK_WHITE, INK_FADED, INK_GOLD, INK_VIOLET, INK_GREEN, INK_RED, INK_BURNT, INK_COUNT } UiInk;
typedef enum { ALIGN_LEFT, ALIGN_MIDDLE, ALIGN_RIGHT } UiAlign;
/* The ragged edge of a box. */
typedef enum { EDGE_WHITE, EDGE_VIOLET, EDGE_GREEN, EDGE_RED, EDGE_COUNT } UiEdge;

/* `driver` is SDL's name of a graphics interface, or NULL for the first that works. */
bool ui_open(const char *title, const char *driver);
void ui_close(void);
SDL_Window *ui_window(void);
/* Gives the graphics card's memory back while the window is hidden, and takes it again. */
void ui_rest(void);
void ui_wake(void);
/* Whether every frame is another picture. */
bool ui_moves(void);
/* While on, nothing takes time: boxes are there at once. On in tests and where the system asks for it. */
void ui_calm(bool on);

void ui_event(const SDL_Event *event);
void ui_begin(void);
/* The valley, first in a frame. The place of the pointer, what is pointed at and the hatchling's eyes are filled in here. */
void ui_scene(SceneState *state);
/* True when the next frame should follow at once. */
bool ui_end(void);
/* Seconds since the start, and since the last frame; 0 while calm. */
float ui_now(void);
float ui_step(void);
/* A part of the way towards the goal, the faster the higher `speed` is; all of it while calm. */
float ui_towards(float value, float goal, float speed);

/* Another page follows, and this entry of it is the chosen one. Returns that of the page before. */
int ui_new_page(int focus);
/* Escape, the right mouse button, or what goes back on a controller, since the last frame. */
bool ui_back(void);
/* The same, and nobody else gets to see it in this frame. */
bool ui_take_back(void);
/* The west button of a controller counts as Delete. */
bool ui_key(SDL_Keycode key);
float ui_wheel(void);
/* Whether a controller was used last, and which kind it is. */
bool ui_with_pad(void);
SDL_GamepadType ui_pad_type(void);
bool ui_pad_there(void);

/* While on, what is pressed goes to ui_caught() and nowhere else: SDL's number for the place on the keyboard or one of the
 * mouse's in keys.h, or with `pad` a button of a controller as in pads.h. */
void ui_catch(bool on, bool pad);
bool ui_caught(int *code);

/* For test scripts: the pointer or a click at a place, the entry with this label, the next frame saved as a BMP file. */
void ui_point(float x, float y);
void ui_click(float x, float y);
void ui_choose(const char *label);
bool ui_choosing(void);
void ui_shot(const char *path);

/* What follows is moved, scaled around x, y of the stage, turned, and shines through; ui_pop() ends it. */
void ui_push(float x, float y, float scale, float degrees, float alpha);
/* What follows is w x h and lies between these corners: top left, top right, bottom left, bottom right. */
void ui_push_between(const float corners[8], float w, float h);
void ui_pop(void);

float ui_text_width(UiFont font, const char *text);
/* `middle` is the height the line stands at. Returns its width. */
float ui_text(UiFont font, float x, float middle, UiAlign align, UiInk ink, const char *text);
/* The same, smaller when it is wider than w. */
float ui_text_in(UiFont font, float x, float middle, float w, UiAlign align, UiInk ink, const char *text);
/* Wrapped at width w, from its top on; returns the height. Without an ink it is only measured. */
float ui_paragraph(UiFont font, float x, float y, float w, UiInk ink, const char *text);

/* A part of the menus around x, y, and one whose middle is stretched to the width w. */
void ui_part(KitPart part, float x, float y, float scale);
void ui_part_as(KitPart part, float x, float y, float scale, float degrees, SDL_FColor tint);
void ui_wide_part(KitPart part, float x, float y, float w, float scale, SDL_FColor tint);
/* A crooked box of dark leather with a ragged edge; the same `seed` gives the same one. */
void ui_box(float x, float y, float w, float h, UiEdge edge, int seed);
/* The glow behind the chosen line. */
void ui_glow(float x, float y, float w, float h, float strength);
/* A soft spot of a colour around x, y, laid over what is there or added to it as light. */
void ui_spot(float x, float y, float w, float h, SDL_FColor colour, bool adds);
void ui_shadow(float x, float y, float w, float h, float strength, float soft);
/* Rounds of light, as far as `done` says. */
void ui_ring(float x, float y, float size, float done);
void ui_bar(float x, float y, float w, float done);
void ui_line(float x0, float y0, float x1, float y1, float width, UiInk ink);

/* A picture that is no part of the menus, such as a texture. The surface is gone afterwards. */
SDL_Texture *ui_picture(SDL_Surface *surface);
/* From u0 to u1 of its width, in that part of the area. */
void ui_picture_draw(SDL_Texture *picture, float x, float y, float w, float h, float u0, float u1);

typedef struct {
    bool hot;                   /* the one that is chosen, with whatever is in use */
    bool keyed;                 /* chosen with keys or a controller, not with the pointer */
    bool chosen;                /* pressed or clicked */
    int step;                   /* left -1, right 1, for an entry that takes them */
    float x, y;                 /* where it was clicked, from its top left; negative with keys */
} UiTouch;
/* An area that can be chosen. One that `sides` is true for takes left and right itself. */
UiTouch ui_touch(float x, float y, float w, float h, const char *label, bool sides);
/* The gate in the valley. */
UiTouch ui_thing(SceneThing thing, const char *label);
/* An area for the pointer only, which keys do not get to: whether it is there, and whether it was clicked. */
bool ui_pointed(float x, float y, float w, float h, bool *clicked);
/* The pointer reaches nothing above `top` and below `bottom` from now on, until both are the same. `moves` when what is
 * between them goes by under it. */
void ui_band(float top, float bottom, bool moves);
/* While on, entries are faded and do nothing. */
void ui_disabled(bool on);

#endif
