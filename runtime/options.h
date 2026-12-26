#ifndef HEROS_TAIL_OPTIONS_H
#define HEROS_TAIL_OPTIONS_H

enum { PASSED_ON = 64 };

typedef struct {
    char game_dir[1024];
    char library[1024];
    char test_library[1024];
    char user_dir[1024];
    char home_dir[1024];        /* the launcher's discs and translated code */
    char gpu[16];
    int software;
    char shots_dir[1024];
    int headless;
    int mute;
    int dump_threads;
    int save_textures;
    int prepare, play;          /* the launcher's work without its window */
    const char *passed_on[PASSED_ON]; /* with --play: what the game gets */
    int passed_on_count;
} Options;

/* Settings named on the command line count for this run.
 * Returns -1 to go on, or the exit code of the process. */
int options_parse(Options *o, int argc, char **argv);
/* What depends on the disc, once it is known. */
void options_use_disc(Options *o);
/* Sets up the toolkit's own renderer and window. Call before the game starts. */
void options_use_software(void);

#endif
