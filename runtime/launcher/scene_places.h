#ifndef HEROS_TAIL_SCENE_PLACES_H
#define HEROS_TAIL_SCENE_PLACES_H

/* Written by tools/launcher_art.py: where everything in the launcher's valley is, in a picture of
 * 1920x1080. The things are in the order of their numbers in assets/launcher/things.png. */
typedef enum { THING_NONE, THING_GATE, THING_NEST, THING_COUNT } SceneThing;

/* The brightest number in each picture of light. */
#define SUN_SCALE "1.60"
#define GATE_SCALE "1.00"
#define GLOW_SCALE "1.00"
#define MOON_SCALE "0.16"
#define CRYSTAL_SCALE "3.00"

/* The gate: the middle and how far it reaches to the side and up; left, top, right and bottom of the part in
 * locked.jpg. */
#define SCENE_GATE { 1275.1, 492.3, 199.1, 287.4 }
#define SCENE_BOX { 894, 0, 1855, 830 }

/* The hatchling's eyes: the middle, and how far each reaches to the side and up. */
#define SCENE_EYES { { 1688.1, 782.9, 19.56, 26.32 }, { 1745.9, 785, 19.36, 26.7 } }

/* The corners of the board that is written on: top left, top right, bottom left, bottom right. */
#define SCENE_BOARD { 762.9, 626.7, 976.6, 628.2, 762.9, 687.5, 976.6, 690 }

#endif
