#ifndef HEROS_TAIL_CONSOLE_H
#define HEROS_TAIL_CONSOLE_H

#include <stdint.h>

#include "settings.h"

/* The player picked a language in the game's menu. The game itself starts in the console's again next time. */
void console_language_chosen(uint32_t game_language);
/* The language the game speaks now, from its own number. */
Language console_language_of(uint32_t game_language);

#endif
