#ifndef HEROS_TAIL_LAUNCHER_DISCS_H
#define HEROS_TAIL_LAUNCHER_DISCS_H

#include <stdbool.h>

#include "../disc.h"
#include "scene.h"
#include "texts.h"

/* The discs as the launcher shows them. It never expects a certain one: only those somebody has are there, and a new
 * version of the game is one more row in discs.c. Discs are numbers into discs[], as in work.h. */

typedef struct {
    LauncherText name, about;
    SceneTint tint;             /* of the gate; its `shine` is also that of the disc's stone */
} DiscLook;
/* -1 is a disc nobody has recognised yet. */
const DiscLook *disc_look(int disc);

/* Those that are ready, and the one that is being translated, -1 until it is recognised. Returns how many. */
enum { MOST_OWNED = DISCS + 1 };
int discs_owned(int owned[MOST_OWNED]);

/* A disc of stone around x, y. The swirl in it shines as far as `light` says, 0 to 1. */
void disc_stone(int disc, float x, float y, float scale, bool large, float light);
/* What is being done with the disc that is translated, and how long it takes. */
void disc_step_text(char *text, size_t size);

/* The page of the discs, and which one it shows: -1 for adding one. Returns the number of its tab. */
int discs_page_show(int disc);
void draw_discs(void);

#endif
