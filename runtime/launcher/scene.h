#ifndef HEROS_TAIL_LAUNCHER_SCENE_H
#define HEROS_TAIL_LAUNCHER_SCENE_H

#include <stdbool.h>

#include <SDL3/SDL.h>

#include "scene_places.h"

/* The valley behind the menus. The enemy's dark crystals stand in its gate and the land around it is withered; it
 * comes back to life as far as a disc is translated. The gate then has the colours of the disc that is chosen, of
 * which there can be any number. The pictures hold the light of one group of lamps each, and the graphics card adds
 * them up in every frame. Without one it is a still picture. */
#define STAGE_W 1920
#define STAGE_H 1080
/* How far the life has come when all of the valley has it. */
#define SCENE_AWAKE 40.0f

/* Red, green and blue: what turns in the gate, from its depths to its brightest, and its light on the land. */
typedef struct { float deep[3], middle[3], high[3], shine[3]; } SceneTint;

typedef struct {
    float time;             /* in seconds */
    float front;            /* how far the life has come from the gate, 0 to SCENE_AWAKE */
    float light;            /* what shines out of the gate, 0 to 1 */
    SceneTint tint;
    float locked;           /* 1 with the crystals in it, 0 without */
    float heat;             /* how much they glow: 1 as always, more while something breaks them */
    float away;             /* a page hangs in front: the valley is dark and out of focus */
    float dive;             /* the way into the gate, 0 to 1 */
    float x, y;             /* the pointer, on the stage */
    float sway;             /* how much the valley shifts with it, 0 to 1 */
    SceneThing thing;       /* the one that is pointed at */
    float glow;             /* how much it is lit up */
    float gaze_x, gaze_y;   /* where the hatchling looks, -1 to 1 */
    float lids;             /* 0 open, 1 closed */
} SceneState;

/* `device` is the renderer's, or NULL for a renderer without a graphics card. When a card does not take the shaders,
 * scene_moves() is false afterwards. */
bool scene_open(SDL_Renderer *renderer, SDL_GPUDevice *device);
void scene_close(void);
/* Whether it moves by itself, so that every frame is another picture. */
bool scene_moves(void);

/* `stage` is where it goes, in pixels of the window. `step` are the seconds since the frame before. */
void scene_draw(const SceneState *state, const SDL_FRect *stage, float step);
/* The crystals in the gate burst. */
void scene_burst(void);
/* How far what is at x, y of the picture is from there on the stage, because all of it shifts with the pointer:
 * what is near more than what is far. */
SDL_FPoint scene_shift(const SceneState *state, float x, float y);
SceneThing scene_thing_at(const SceneState *state, float x, float y);

#endif
