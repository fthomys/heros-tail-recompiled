#ifndef HEROS_TAIL_LAUNCHER_H
#define HEROS_TAIL_LAUNCHER_H

/* The launcher's two steps without a window, for scripts and other programs that start games. `home` holds
 * the prepared discs, `user` the settings, saved games and the log.
 *
 * `image` is a disc image or an unpacked disc, or empty for the disc that is there. Prints
 * "progress 0.412 Compiling" lines, and the reason last when it fails. */
int launcher_prepare(const char *home, const char *user, const char *image);

/* `more` goes to the game as it is. Returns the game's exit code, or EXIT_NO_DISC. */
#define EXIT_NO_DISC 4
int launcher_play(const char *home, const char *user, const char *const *more, int count);

#endif
