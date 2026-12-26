#ifndef HEROS_TAIL_SAVE_CARD_H
#define HEROS_TAIL_SAVE_CARD_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* The image of a PlayStation 2's memory card, as PCSX2 keeps it in a .ps2 file (docs/game-notes/saved-games.md). */
bool save_card_is(const uint8_t *data, size_t size);

/* Gives `take` each file on the card that has this many bytes, until it returns true. The file is gone afterwards.
 * Returns whether one was taken. */
bool save_card_find(const uint8_t *data, size_t size, size_t length, bool (*take)(const uint8_t *file, void *user), void *user);

#endif
