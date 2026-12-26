#ifndef HEROS_TAIL_SAVE_CONVERT_H
#define HEROS_TAIL_SAVE_CONVERT_H

#include <stdbool.h>
#include <stdint.h>

/* A game's state as it is in a place of the file, docs/game-notes/saved-games.md. */
enum { SAVE_STATE = 0xB248, SAVE_MAP = 0x8, SAVE_STARTED = 0x2018, SAVE_PLAYED = 0x2020 };

/* The checksum a disc knows its own games by, for "europe" and "usa". */
uint32_t save_maps_of(const char *disc);

/* Makes the state fit the disc with this name. False, and nothing changed, when it is of neither disc or damaged. */
bool save_convert(uint8_t state[SAVE_STATE], const char *disc);

/* The state of a place without a game. The disc looks at these too before it takes a file. */
void save_empty(uint8_t state[SAVE_STATE], const char *disc);

#endif
