#ifndef HEROS_TAIL_LAUNCHER_WORK_H
#define HEROS_TAIL_LAUNCHER_WORK_H

#include <stdbool.h>

#include "texts.h"

/* What the launcher does, without how it looks: which discs are ready, preparing one with `recomp prepare`,
 * and playing. Discs are numbers into discs[]. */

/* `home` holds the discs, `user` the settings, the saved games and the log. */
void work_open(const char *home, const char *user);
const char *work_user_folder(void);
const char *work_home_folder(void);

/* Looks again which discs are there. */
void work_look(void);
bool work_ready(int disc);
/* The one to play: the last one played while it is ready, else any that is, else -1. */
int work_chosen(void);
void work_choose(int disc);
/* An unpacked disc, ready or not: the last one played, or any. -1 without one. */
int work_unpacked(void);
/* The folder with its default.xbe. Holds until the next call. */
const char *work_disc_folder(int disc);

typedef enum { STEP_READ, STEP_UNPACK, STEP_ANALYSE, STEP_TRANSLATE, STEP_COMPILE, WORK_STEPS } WorkStep;
typedef enum {
    FAULT_NONE, FAULT_NO_FILE, FAULT_NOT_A_DISC, FAULT_OTHER_GAME, FAULT_NO_SPACE,
    FAULT_NEW_VERSION,          /* the game, but not in discs[]. `detail` says which build */
    FAULT_NO_TRANSLATOR,        /* `detail` is where it should be */
    FAULT_PREPARE,              /* `detail` is what the translator said */
    FAULT_GAME                  /* `code` is what the game ended with */
} WorkFault;

typedef struct {
    WorkStep step;
    float done;                 /* 0 to 1, never backwards */
    int seconds;                /* left, -1 while nobody knows */
    int disc;                   /* -1 until the image is recognised */
    WorkFault fault;
    int code;
    char detail[400];
} WorkProgress;

typedef enum {
    WORK_NOTHING, WORK_PREPARED, WORK_CANCELLED, WORK_FAILED, WORK_GAME_ENDED,
    WORK_MAKES_AGAIN            /* the library did not fit the program any more. The game starts again after that */
} WorkEvent;

/* From a disc image or a folder with a disc, or `disc` once more when `image` is NULL. */
bool work_prepare(const char *image, int disc);
void work_cancel(void);
bool work_is_preparing(void);
/* `more` goes to the game as it is and has to stay until the game ends. */
bool work_play(const char *const *more, int count);
bool work_is_playing(void);
/* Of the preparing that runs or ran last, and what went wrong after WORK_FAILED. */
const WorkProgress *work_progress(void);
LauncherText work_step_text(WorkStep step);
/* That of FAULT_GAME takes the code. */
LauncherText work_fault_text(WorkFault fault);

/* To be called often. Each end is told once. */
WorkEvent work_follow(void);
/* Ends what runs, except the game. */
void work_close(void);

#endif
