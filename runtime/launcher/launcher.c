#include "launcher.h"

#include <stdio.h>
#include <string.h>

#include <SDL3/SDL.h>

#ifdef _WIN32
#include <windows.h>
#endif

#include "../disc.h"
#include "../log.h"
#include "../version.h"
#include "work.h"

/* There only while a disc is ready: the build of ours that prepared it, and which disc. */
static const char *ready_file(void)
{
    static char path[1100];

    SDL_snprintf(path, sizeof path, "%s/prepared.txt", work_user_folder());
    return path;
}

static void ready_text(char *text, size_t room, int disc_number)
{
    SDL_snprintf(text, room, "%s %s\n", version_revision(), discs[disc_number]->name);
}

static bool is_ready(int disc_number)
{
    char wanted[160], *text = SDL_LoadFile(ready_file(), NULL);
    bool same;

    ready_text(wanted, sizeof wanted, disc_number);
    same = work_ready(disc_number) && text && !strcmp(text, wanted);
    SDL_free(text);
    return same;
}

static void say(const char *format, const char *a, const char *b)
{
    printf(format, a, b);
    fflush(stdout);
}

/* The last line a player reads. A fault of the chosen file asks for another one. */
static int refuse(const char *why, bool wrong_file, const char *detail)
{
    log_line(LOG_ERROR, "launcher", "%s %s", why, detail);
    say("%s%s\n", wrong_file ? "wrong-input game " : "", why);
    return 1;
}

static int refuse_fault(const WorkProgress *now)
{
    switch (now->fault) {
    case FAULT_NO_FILE:
        return refuse("The file cannot be opened.", true, now->detail);
    case FAULT_NOT_A_DISC:
        return refuse("This is no image of an Xbox disc.", true, now->detail);
    case FAULT_UNKNOWN_DISC:
        return refuse("This is another game, or a version of it nobody knows yet.", true, now->detail);
    case FAULT_NO_SPACE:
        return refuse("There is not enough free space.", false, now->detail);
    case FAULT_NO_TRANSLATOR:
        return refuse("A part of the program is missing.", false, now->detail);
    default:
        return refuse("The disc could not be prepared. The log says why.", false, now->detail);
    }
}

int launcher_prepare(const char *home, const char *user, const char *image)
{
    static const char *const steps[WORK_STEPS] = { "Reading the disc", "Unpacking the disc", "Taking the game apart",
                                                   "Translating the game", "Compiling it for this computer" };
    const WorkProgress *now = work_progress();
    WorkStep step = WORK_STEPS;
    WorkEvent event;
    float done = -1;
    char text[160];

    work_open(home, user);
    if (!image[0]) {
        const int there = work_unpacked();

        if (there < 0)
            return refuse("No disc is set up yet.", true, "");
        if (is_ready(there)) {
            say("progress 1.000 %s%s\n", "Already prepared", "");
            return 0;
        }
        SDL_RemovePath(ready_file());
        if (!work_prepare(NULL, there))
            return refuse_fault(now);
    } else {
        SDL_RemovePath(ready_file());
        if (!work_prepare(image, -1))
            return refuse_fault(now);
    }
    while ((event = work_follow()) == WORK_NOTHING) {
        if (now->step != step || now->done >= done + 0.005f) {
            step = now->step;
            done = now->done;
            SDL_snprintf(text, sizeof text, "%.3f", done);
            say("progress %s %s\n", text, steps[step]);
        }
        SDL_Delay(50);
    }
    if (event != WORK_PREPARED)
        return refuse_fault(now);
    ready_text(text, sizeof text, now->disc);
    if (!SDL_SaveFile(ready_file(), text, strlen(text)))
        return refuse("The disc could not be prepared. The log says why.", false, SDL_GetError());
    say("progress 1.000 %s%s\n", "Ready to play", "");
    return 0;
}

int launcher_play(const char *home, const char *user, const char *const *more, int count)
{
    WorkEvent event;

    work_open(home, user);
    if (work_chosen() < 0) {
        log_line(LOG_ERROR, "launcher", "no disc is prepared in %s", home);
        return EXIT_NO_DISC;
    }
#ifdef _WIN32
    /* Only a program somebody just started may come to the front, and that is this one. */
    AllowSetForegroundWindow(ASFW_ANY);
#endif
    if (!work_play(more, count))
        return 1;
    while ((event = work_follow()) == WORK_NOTHING)
        SDL_Delay(20);
    return event == WORK_GAME_ENDED ? 0 : work_progress()->fault == FAULT_GAME ? work_progress()->code : 1;
}
