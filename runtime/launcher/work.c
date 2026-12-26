#include "work.h"

#include <stdio.h>
#include <string.h>

#include <SDL3/SDL.h>

#include "../disc.h"
#include "../library_host.h"
#include "../log.h"
#include "../options.h"
#include "../settings.h"
#include "../version.h"

/* A program of ours that runs in the background, and the name its lines have in the log. */
typedef struct {
    SDL_Process *process;
    SDL_IOStream *output;
    const char *name;
    LogSource log;
    char line[2048];
    size_t length;
} Child;

/* A translator that is done but does not end is ended after this many milliseconds. */
enum { PATIENCE = 3000 };

static char home_dir[1024], user_dir[1024], translator[1100];
static bool ready[DISCS];
static int chosen = -1;
static Child preparing, game;
static WorkProgress progress;
static bool finished, cancelled;
/* What the game was given, for when it has to be started once more. */
static const char *given[PASSED_ON];
static int given_count;
static Uint64 finished_at;

static const char *path_in(const char *folder, const char *name)
{
    static char path[1200];

    SDL_snprintf(path, sizeof path, "%s/%s", folder, name);
    return path;
}

static bool exists(const char *path)
{
    return SDL_GetPathInfo(path, NULL);
}

const char *work_user_folder(void)
{
    return user_dir;
}

const char *work_home_folder(void)
{
    return home_dir;
}

const char *work_disc_folder(int disc_number)
{
    static char path[1200];

    SDL_snprintf(path, sizeof path, "%s/work/%s", home_dir, discs[disc_number]->name);
    return path;
}

static const char *library_of(int disc_number)
{
    static char path[1200];

    SDL_snprintf(path, sizeof path, "%s/gen/%s/game" LIBRARY_SUFFIX, home_dir, discs[disc_number]->name);
    return path;
}

static bool is_unpacked(int disc_number)
{
    return exists(path_in(work_disc_folder(disc_number), "default.xbe"));
}

void work_look(void)
{
    chosen = -1;
    for (int i = 0; i < DISCS; i++) {
        ready[i] = is_unpacked(i) && exists(library_of(i));
        if (ready[i] && (chosen < 0 || i == setting(SETTING_DISC) - 1))
            chosen = i;
    }
}

bool work_ready(int disc_number)
{
    return ready[disc_number];
}

int work_chosen(void)
{
    return chosen;
}

void work_choose(int disc_number)
{
    setting_change(SETTING_DISC, disc_number + 1);
    work_look();
}

int work_unpacked(void)
{
    int found = -1;

    for (int i = 0; i < DISCS; i++)
        if (is_unpacked(i) && (found < 0 || i == setting(SETTING_DISC) - 1))
            found = i;
    return found;
}

/* The package has the translator in a folder of its own, a checkout beside the program. */
static void find_translator(void)
{
    static const char *const places[] = { "translator/bin/", "../Resources/translator/bin/", "" };
#ifdef _WIN32
    const char *name = "recomp.exe";
#else
    const char *name = "recomp";
#endif
    const char *base = SDL_GetBasePath();

    translator[0] = 0;
    for (size_t i = 0; base && i < SDL_arraysize(places); i++) {
        char path[1100];

        SDL_snprintf(path, sizeof path, "%s%s%s", base, places[i], name);
        if (!exists(path)) {
            log_line(LOG_DEBUG, "launcher", "no translator at %s", path);
            continue;
        }
        SDL_strlcpy(translator, path, sizeof translator);
        log_line(LOG_INFO, "launcher", "translator %s", translator);
        return;
    }
    log_line(LOG_WARN, "launcher", "no translator beside the program in %s", base ? base : "an unknown folder");
}

void work_open(const char *home, const char *user)
{
    const int sdl = SDL_GetVersion();
    char build[160];

    SDL_strlcpy(home_dir, home, sizeof home_dir);
    SDL_strlcpy(user_dir, user, sizeof user_dir);
    settings_load(user_dir);
    SDL_CreateDirectory(home_dir);
    log_open(user_dir);
    version_build_line(build, sizeof build);
    log_line(LOG_ALWAYS, "launcher", "%s, %s", version_project, build);
    log_line(LOG_ALWAYS, "launcher", "%s, %d logical cores, %d MB memory, SDL %d.%d.%d", SDL_GetPlatform(),
             SDL_GetNumLogicalCPUCores(), SDL_GetSystemRAM(), SDL_VERSIONNUM_MAJOR(sdl), SDL_VERSIONNUM_MINOR(sdl),
             SDL_VERSIONNUM_MICRO(sdl));
    log_line(LOG_INFO, "launcher", "user folder %s", user_dir);
    if (strcmp(home_dir, user_dir))
        log_line(LOG_INFO, "launcher", "discs in %s", home_dir);
    find_translator();
    work_look();
    for (int i = 0; i < DISCS; i++)
        log_line(LOG_INFO, "launcher", "%s: %s, %s", discs[i]->name, is_unpacked(i) ? "unpacked" : "not unpacked",
                 exists(library_of(i)) ? "translated" : "not translated");
}

static bool start(Child *child, const char *const *arguments, const char *name, bool hidden)
{
    SDL_PropertiesID properties = SDL_CreateProperties();
    char command[2048] = "";

    for (int i = 0; arguments[i]; i++) {
        SDL_strlcat(command, i ? " \"" : "\"", sizeof command);
        SDL_strlcat(command, arguments[i], sizeof command);
        SDL_strlcat(command, "\"", sizeof command);
    }
    log_line(LOG_INFO, "launcher", "start %s", command);

#ifdef _WIN32
    /* The translator is a console program and would open a window. Its exit code is lost with this. */
    SDL_SetBooleanProperty(properties, SDL_PROP_PROCESS_CREATE_BACKGROUND_BOOLEAN, hidden);
#else
    (void)hidden;
#endif
    SDL_SetPointerProperty(properties, SDL_PROP_PROCESS_CREATE_ARGS_POINTER, (void *)arguments);
    SDL_SetNumberProperty(properties, SDL_PROP_PROCESS_CREATE_STDIN_NUMBER, SDL_PROCESS_STDIO_APP);
    SDL_SetNumberProperty(properties, SDL_PROP_PROCESS_CREATE_STDOUT_NUMBER, SDL_PROCESS_STDIO_APP);
    SDL_SetBooleanProperty(properties, SDL_PROP_PROCESS_CREATE_STDERR_TO_STDOUT_BOOLEAN, true);
    SDL_zerop(child);
    child->process = SDL_CreateProcessWithProperties(properties);
    SDL_DestroyProperties(properties);
    child->name = name;
    if (!child->process) {
        log_line(LOG_ERROR, "launcher", "cannot start %s: %s", arguments[0], SDL_GetError());
        return false;
    }
    child->output = SDL_GetProcessOutput(child->process);
    return true;
}

static void read_output(Child *child, void (*take)(const char *line))
{
    char part[4096];
    size_t size;

    while (child->output && (size = SDL_ReadIO(child->output, part, sizeof part)) > 0) {
        for (size_t i = 0; i < size; i++) {
            if (part[i] == '\n' || part[i] == '\r') {
                child->line[child->length] = 0;
                if (child->length && strncmp(child->line, "@progress ", 10))
                    log_printed(&child->log, child->name, child->line);
                if (child->length)
                    take(child->line);
                child->length = 0;
            } else if (child->length + 1 < sizeof child->line) {
                child->line[child->length++] = part[i];
            }
        }
    }
}

/* True once, when the program has ended. */
static bool ended(Child *child, void (*take)(const char *line), int *code)
{
    if (!child->process)
        return false;
    read_output(child, take);
    if (!SDL_WaitProcess(child->process, false, code))
        return false;
    read_output(child, take);
    log_line(*code ? LOG_WARN : LOG_INFO, "launcher", "%s ended with %d", child->name, *code);
    SDL_DestroyProcess(child->process);
    SDL_zerop(child);
    return true;
}

static WorkStep step_named(const char *name)
{
    if (!strcmp(name, "read"))
        return STEP_READ;
    if (!strcmp(name, "unpack"))
        return STEP_UNPACK;
    if (!strcmp(name, "recomp") || !strcmp(name, "arrange"))
        return STEP_TRANSLATE;
    return strcmp(name, "compile") ? STEP_ANALYSE : STEP_COMPILE;
}

static WorkFault fault_named(const char *name)
{
    static const struct { const char *name; WorkFault fault; } faults[] = {
        { "no-file", FAULT_NO_FILE }, { "not-a-disc", FAULT_NOT_A_DISC }, { "unknown-disc", FAULT_OTHER_GAME },
        { "new-version", FAULT_NEW_VERSION }, { "no-space", FAULT_NO_SPACE }
    };

    for (size_t i = 0; i < SDL_arraysize(faults); i++)
        if (!strcmp(faults[i].name, name))
            return faults[i].fault;
    return FAULT_PREPARE;
}

/* A line of recomp prepare. */
static void take_progress(const char *line)
{
    char word[32];
    float done;
    int seconds;

    if (sscanf(line, "@progress %f %d", &done, &seconds) == 2) {
        progress.done = SDL_max(progress.done, done);
        progress.seconds = seconds;
    } else if (sscanf(line, "@step %31s", word) == 1) {
        progress.step = step_named(word);
    } else if (sscanf(line, "@disc %31s", word) == 1) {
        for (int i = 0; i < DISCS; i++)
            if (!strcmp(discs[i]->name, word))
                progress.disc = i;
    } else if (sscanf(line, "@error %31s", word) == 1) {
        progress.fault = fault_named(word);
        line += SDL_min(strlen(line), 7 + strlen(word) + 1);
        SDL_strlcpy(progress.detail, line, sizeof progress.detail);
    } else if (!strncmp(line, "@done ", 6)) {
        finished = true;
        finished_at = SDL_GetTicks();
    }
}

/* The menu in the game changes the same settings. */
static void take_game(const char *line)
{
    if (strstr(line, "[SETTINGS] log-level = "))
        settings_load(user_dir);
}

bool work_prepare(const char *image, int disc_number)
{
    const char *arguments[12] = { translator, "prepare" };
    int count = 2;

    SDL_zero(progress);
    finished = cancelled = false;
    progress.disc = image ? -1 : disc_number;
    progress.seconds = -1;
    progress.step = image ? STEP_READ : STEP_ANALYSE;
    if (!image)
        arguments[count++] = "--again";
    arguments[count++] = image ? image : discs[disc_number]->name;
    arguments[count++] = "--home";
    arguments[count++] = home_dir;
    arguments[count++] = "--watch";
    if (translator[0] && start(&preparing, arguments, "prepare", true))
        return true;
    progress.fault = FAULT_NO_TRANSLATOR;
    SDL_strlcpy(progress.detail, translator[0] ? translator : "translator/bin/recomp", sizeof progress.detail);
    return false;
}

/* The translator ends with everything it started once its input closes. */
void work_cancel(void)
{
    if (!preparing.process || cancelled)
        return;
    cancelled = true;
    log_line(LOG_INFO, "launcher", "cancelled");
    SDL_CloseIO(SDL_GetProcessInput(preparing.process));
}

bool work_is_preparing(void)
{
    return preparing.process != NULL;
}

const WorkProgress *work_progress(void)
{
    return &progress;
}

LauncherText work_step_text(WorkStep step)
{
    static const LauncherText texts[WORK_STEPS] = { L_READ, L_UNPACK, L_ANALYSE, L_TRANSLATE, L_COMPILE };

    return texts[step];
}

LauncherText work_fault_text(WorkFault fault)
{
    static const LauncherText texts[] = {
        [FAULT_NONE] = L_PREPARE_FAILED, [FAULT_NO_FILE] = L_NO_FILE, [FAULT_NOT_A_DISC] = L_NOT_A_DISC, [FAULT_OTHER_GAME] = L_OTHER_GAME,
        [FAULT_NEW_VERSION] = L_NEW_VERSION,        [FAULT_NO_SPACE] = L_NO_SPACE, [FAULT_NO_TRANSLATOR] = L_NO_TRANSLATOR, [FAULT_PREPARE] = L_PREPARE_FAILED, [FAULT_GAME] = L_GAME_FAILED
    };

    return texts[fault];
}

/* The game is this program once more. In a Mac app the folder SDL names is Resources. */
static const char *own_program(void)
{
#ifdef _WIN32
    const char *name = "heros-tail-recompiled.exe";
#else
    const char *name = "heros-tail-recompiled";
#endif
    static char path[1200];

    SDL_snprintf(path, sizeof path, "%s%s", SDL_GetBasePath(), name);
    if (!exists(path))
        SDL_snprintf(path, sizeof path, "%s../MacOS/%s", SDL_GetBasePath(), name);
    return path;
}

static bool start_game(void)
{
    char folder[1200], library[1200];
    const char *arguments[8 + PASSED_ON] = { own_program(), "--game", folder, "--library", library, "--user-dir", user_dir };

    SDL_strlcpy(folder, work_disc_folder(chosen), sizeof folder);
    SDL_strlcpy(library, library_of(chosen), sizeof library);
    for (int i = 0; i < given_count; i++)
        arguments[7 + i] = given[i];
    setting_change(SETTING_DISC, chosen + 1);
    if (start(&game, arguments, "game", false))
        return true;
    progress.fault = FAULT_GAME;
    progress.code = -1;
    SDL_strlcpy(progress.detail, arguments[0], sizeof progress.detail);
    return false;
}

bool work_play(const char *const *more, int count)
{
    given_count = SDL_min(count, PASSED_ON);
    for (int i = 0; i < given_count; i++)
        given[i] = more[i];
    return start_game();
}

bool work_is_playing(void)
{
    return game.process != NULL;
}

static bool preparing_ended(void)
{
    int code;

    if (ended(&preparing, take_progress, &code))
        return true;
    if (preparing.process && finished && !cancelled && SDL_GetTicks() - finished_at > PATIENCE) {
        log_line(LOG_WARN, "launcher", "prepare is done and does not end, ending it");
        finished_at = SDL_GetTicks();
        SDL_CloseIO(SDL_GetProcessInput(preparing.process));
    }
    return false;
}

WorkEvent work_follow(void)
{
    /* Set while the game runs with a library that was just made again: a second time would be a circle. */
    static bool made_again;
    int code;

    if (preparing_ended()) {
        work_look();
        if (finished) {
            work_choose(progress.disc);
            /* Playing was asked for before the library turned out to be too old. */
            if (made_again)
                return start_game() ? WORK_NOTHING : WORK_FAILED;
            return WORK_PREPARED;
        }
        made_again = false;
        if (cancelled)
            return WORK_CANCELLED;
        if (!progress.fault)
            progress.fault = FAULT_PREPARE;
        return WORK_FAILED;
    }
    if (ended(&game, take_game, &code)) {
        const bool again_already = made_again;

        settings_load(user_dir);
        made_again = false;
        if (!code)
            return WORK_GAME_ENDED;
        if (code == EXIT_LIBRARY && !again_already) {
            made_again = true;
            return work_prepare(NULL, chosen) ? WORK_MAKES_AGAIN : WORK_FAILED;
        }
        SDL_zero(progress);
        progress.fault = FAULT_GAME;
        progress.code = code;
        return WORK_FAILED;
    }
    return WORK_NOTHING;
}

void work_close(void)
{
    int code;

    work_cancel();
    for (int i = 0; i < 100 && preparing.process; i++) {
        ended(&preparing, take_progress, &code);
        SDL_Delay(50);
    }
}
