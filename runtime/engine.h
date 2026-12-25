#ifndef HEROS_TAIL_ENGINE_H
#define HEROS_TAIL_ENGINE_H

/* What our own code needs of the game's engine: names of classes and calls of its functions. */

#include <stdbool.h>
#include <stdint.h>

/* Every class starts with a function that only returns its record (docs/game-notes/levels.md#classes). */
bool engine_is(uint32_t object, const char *name);
/* "" for what is no object. */
void engine_name(uint32_t object, char *name, int size);

/* Calls a function of the game with `object` as its this, and changes nothing that the caller sees. */
uint32_t engine_call(uint32_t address, uint32_t object, int count, const uint32_t *arguments);
/* The same for a function of the object's own table, by its place there in bytes. */
uint32_t engine_call_own(uint32_t place, uint32_t object, int count, const uint32_t *arguments);

#endif
