#ifndef HEROS_TAIL_SAVES_H
#define HEROS_TAIL_SAVES_H

#include <stdbool.h>
#include <stdint.h>

#include <SDL3/SDL_time.h>

/* A file for each of the game's three places, shared by both discs (docs/architecture/saved-games.md). The game still
 * reads and writes its own file on the console's hard disk. */

typedef struct SaveAddresses {
    uint32_t maps, map_count;           /* the list of maps */
    uint32_t map_title, text, texts;    /* the number of a map's title, and what finds a text */
} SaveAddresses;

/* Before the game starts: makes its file from ours, for the disc that is played. */
void saves_to_console(const char *user_dir, const char *console);
/* Once a frame on the game's thread, and at the end without addresses: takes over what the game wrote. */
void saves_from_console(const SaveAddresses *game);

/* For the launcher, while no game runs. */
enum { SAVE_PLACES = 3, SAVE_TITLE = 96, SAVE_NAME = 256 };
typedef struct {
    char title[SAVE_TITLE];     /* of the level, "" while nobody went on with an imported game */
    char file[SAVE_NAME];       /* its name in the folder of saved games, or in that of the backups */
    int seconds;                /* played */
    SDL_Time saved, replaced;   /* `replaced` only for backups */
    int year, month, day;       /* when it was begun */
} SavedGame;

void saves_open(const char *user_dir);
const char *saves_folder(void);
/* The game in a place, from 0 on. False for an empty one. */
bool saves_look(int place, SavedGame *game);
/* What was saved over in it, the newest first. Returns how many. */
int saves_backups(int place, SavedGame *games, int most);
/* Brings one of them back. What is in the place now goes to the backups. */
bool saves_restore(int place, const SavedGame *backup);
/* The games in a file of ours, of an Xbox or of a PlayStation 2. `numbers` are for saves_take(). Returns how many. */
int saves_in_file(const char *path, SavedGame games[SAVE_PLACES], int numbers[SAVE_PLACES]);
bool saves_take(const char *path, int number, int place);

#endif
