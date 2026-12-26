#ifndef HEROS_TAIL_SAVES_H
#define HEROS_TAIL_SAVES_H

#include <stdbool.h>

/* Both discs save under the same name, and the game overwrites what the other one saved without asking. Call this before
 * the game starts, with the folder of the console's hard disk: it puts the other disc's saved games aside and brings
 * back those of this one. False when they could not be moved, and then the game must not start. */
bool saves_keep_apart(const char *console);

#endif
