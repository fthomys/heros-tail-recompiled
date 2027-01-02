#include "measure.h"

#include <limits.h>
#include <stdio.h>
#include <stdlib.h>

#include <SDL3/SDL.h>

#include "disc.h"
#include "frame_rate.h"
#include "gpu/gpu.h"
#include "gpu/timing.h"
#include "probe.h"
#include "profiles.h"
#include "settings.h"
#include "style.h"
#include "sun.h"

/* How much of a frame's time may be used on the mean, by the card or the processor, and by the slowest tenth. The card needs room for getting warm.
 * At 120 it may be close: no place in the game is dearer, and whoever does not keep it up goes on at 60 (measure_watch()). */
enum { USUAL, FAST };
static const struct { int rate; float card, processor, slowest; } limits[] = { [USUAL] = { 60, 0.55f, 0.85f, 0.95f }, [FAST] = { 120, 0.90f, 1.00f, 1.50f } };
/* Whoever is that much slower need not run to the end. */
static const float hopeless = 1.6f;

enum { SETTLE = 300, ENOUGH = 700, FILM = 8000, PATIENCE = 20000, GIVE_UP = 90000 /* ms */, SETTLE_FRAMES = 6, FEWEST = 10 };
/* Times the game's size, for the pictures that are compared. */
enum { LARGE = 4, WARM = 2 };
static const Step film_step = { 2, 2 };

typedef TimingTook Took;

/* What it waits for: the level, what a look needs, the picture to be drawn as wanted, the figure to arrive, that also for the film, the figure to
 * stand still, a picture to be written. */
typedef enum { LEVEL, LOOK, DRAWING, RUN, FILMING, POSE, PICTURE } Wait;

static struct {
    bool runs;
    const char *folder;
    int width, height, rate, style;
    int steps[32], count;       /* those of profile_steps[] that are of use on the screen */

    Wait wait;
    Uint64 since, began;
    uint32_t frames;            /* when it began to wait */

    MeasuredLook looks[LOOKS_MEASURED];
    int look_count, look;       /* in this order, and the one on trial */
    struct { bool known; int step, reach, rate; } found[LOOKS_MEASURED];     /* `reach` is the best step at 60, -1 when even the first was too slow */

    int warm;                   /* how often it has run for nothing, WARM times: then the land is loaded, and the camera comes from where it always will */
    enum { REACHES, FASTER, LAST } part;    /* how sharp at 60, how sharp at 120, and the chosen one once more */
    int limit;                  /* USUAL or FAST */
    int enough, reach;          /* the first step as sharp as the screen, if it shows 120, and the best one at 60 */
    int low, high, at;          /* the best step that was fast enough, the worst that was not, the one on trial */
    int tried, trials;
    bool again;                 /* it was too slow once, which can have been somebody else's work */
    Took took[32];

    int views;                  /* all is known, and this many of the two that are compared were begun */
    MeasuredLook view;
    char picture[1200];         /* the last one that was asked for */
    enum { NO_FILM, FILM_WANTED, FILM_RUNS } film;      /* of the look on trial, for the launcher */
} measure;

static Step step_of(int number)
{
    return profile_steps[measure.steps[SDL_max(number, 0)]];
}

/* What a frame of this step may take, in ms. Up to a twentieth of it spent waiting it is the processor that counts, from a third on the card. Below
 * the first step there is nothing to give the card more room. */
static float room_for(Took took, int step, int limit)
{
    const float card = step > 0 && took.mean > 0 ? SDL_clamp((took.waits / took.mean - 0.05f) / 0.28f, 0.0f, 1.0f) : 0;

    return (limits[limit].processor + (limits[limit].card - limits[limit].processor) * card) * 1000 / (float)limits[limit].rate;
}

static bool fast_enough(Took took, int step, int limit)
{
    return took.mean <= room_for(took, step, limit) && took.slowest <= limits[limit].slowest * 1000 / (float)limits[limit].rate;
}

/* Sharp enough to rather have 120 than more of it: a little less than a line for each of the screen. Behind the last one without such a screen. */
static int sharp_enough(void)
{
    const float lines = 0.8f * (float)measure.height;
    int step = 0;

    while (step < measure.count && (measure.rate < limits[FAST].rate - 1 || 480.0f * (float)profile_steps[measure.steps[step]].scale < lines))
        step++;
    return step;
}

bool measure_begin(const char *screen, const char *folder)
{
    if (SDL_sscanf(screen, "%dx%d@%d", &measure.width, &measure.height, &measure.rate) != 3 || measure.width < 1 || measure.height < 1)
        return false;
    measure.runs = true;
    measure.folder = folder;
    measure.style = setting(SETTING_STYLE);
    measure.look_count = LOOK_LITTLE;
    /* The style that is wanted comes first. */
    for (int i = 0; i < measure.look_count; i++)
        measure.looks[i] = (MeasuredLook)((i + (measure.style != STYLE_ORIGINAL)) % measure.look_count);
    for (int i = 0; i < profile_step_count; i++)
        if (profile_step_fits(i, measure.width, measure.height))
            measure.steps[measure.count++] = i;
    measure.enough = sharp_enough();
    setting_override(SETTING_FRAME_RATE, FRAME_RATE_UNLIMITED);
    setting_override(SETTING_WIDESCREEN, 1);
    setting_override(SETTING_ANISOTROPY, 16);
    setting_override(SETTING_SKIP_INTRO, 1);
    setting_override(SETTING_PAUSE_AWAY, 0);
    setting_override(SETTING_RENDER_SCALE, 1);
    setting_override(SETTING_ANTI_ALIASING, 1);
    measure.began = SDL_GetTicks();
    return true;
}

bool measure_runs(void)
{
    return measure.runs;
}

static void wait_for(Wait wait)
{
    measure.wait = wait;
    measure.since = SDL_GetTicks();
    measure.frames = gpu_frames();
}

static void draw_as(Step step, int largest)
{
    setting_override(SETTING_RENDER_SCALE, SDL_min(step.scale, largest));
    setting_override(SETTING_ANTI_ALIASING, step.samples);
}

/* Trials */

static void try_step(int number, bool again)
{
    measure.again = again;
    measure.at = number;
    draw_as(step_of(number), INT_MAX);
    if (measure.warm == WARM)
        fprintf(stderr, "[MEASURE] try %d %d\n", step_of(number).scale, step_of(number).samples);
    wait_for(DRAWING);
}

static void begin_film(void)
{
    measure.film = FILM_WANTED;
    draw_as(film_step, INT_MAX);
    wait_for(DRAWING);
}

/* A file in the launcher's folder. */
static void name_file(const char *name, int number, const char *end, char *path, size_t room)
{
    char folder[1100];

    SDL_snprintf(folder, sizeof folder, "%s/" MEASURE_FOLDER, measure.folder);
    SDL_CreateDirectory(folder);
    SDL_snprintf(path, room, "%s/%s-%d.%s", folder, name, number, end);
}

static void begin_look(int number)
{
    const MeasuredLook look = measure.looks[number];

    measure.look = number;
    measure.tried = 0;
    measure.trials = 1;
    measure.part = REACHES;
    measure.limit = USUAL;
    SDL_zeroa(measure.took);
    measure.low = -1;
    measure.high = measure.count;
    /* More light never makes it faster. */
    if (look != LOOK_PLAIN && measure.found[LOOK_PLAIN].known)
        measure.high = SDL_min(measure.found[LOOK_PLAIN].reach + 1, measure.count);
    if (look == LOOK_PLAIN && measure.found[LOOK_AWAKENED].known)
        measure.low = measure.found[LOOK_AWAKENED].reach;
    for (int span = measure.high - measure.low; span > 1; span = (span + 1) / 2)
        measure.trials++;
    measure.trials += measure.enough < measure.high;
    profile_wear(look);
    fprintf(stderr, "[MEASURE] look %d\n", look);
    wait_for(LOOK);
}

static void end_look(void)
{
    const MeasuredLook look = measure.looks[measure.look];
    const Took took = measure.took[SDL_max(measure.low, 0)];
    const Step step = step_of(measure.low);

    measure.found[look].known = true;
    measure.found[look].step = measure.low;
    measure.found[look].reach = SDL_max(measure.reach, measure.low);
    measure.found[look].rate = limits[measure.limit].rate;
    fprintf(stderr, "[MEASURE] found %d %d %d %d %.0f %d\n", look, step.scale, step.samples, measure.found[look].rate,
            took.mean > 0 ? (double)(1000 / took.mean) : 0.0, measure.low >= 0);
    /* Where all of the light is too much, a little of it may do, unless there is no room for any. */
    if (measure.look == LOOK_LITTLE - 1 && step_of(measure.found[LOOK_AWAKENED].reach).scale < 2 && step_of(measure.found[LOOK_PLAIN].reach).scale > 1)
        measure.looks[measure.look_count++] = LOOK_LITTLE;
    if (measure.look + 1 < measure.look_count) {
        begin_look(measure.look + 1);
        return;
    }
    probe_pose();
    wait_for(POSE);
}

/* Half of what is left falls away with each step tried. For 120 much is known already. False when nothing is left. */
static bool try_between(void)
{
    for (int step = measure.low + 1; step < measure.high; step++) {
        if (measure.took[step].mean <= 0)
            continue;
        if (fast_enough(measure.took[step], step, measure.limit))
            measure.low = step;
        else
            measure.high = step;
    }
    if (measure.high - measure.low <= 1)
        return false;
    /* Without the first one that is sharp enough there is no use in the others. */
    try_step(measure.part == FASTER && measure.low < measure.enough ? measure.enough : (measure.low + measure.high) / 2, false);
    return true;
}

static void use_usual_rate(void)
{
    measure.limit = USUAL;
    measure.low = measure.reach;
}

static void next_step(void)
{
    if (measure.part != LAST && try_between())
        return;
    if (measure.part == REACHES) {
        measure.reach = measure.low;
        measure.part = LAST;
        if (measure.enough <= measure.reach) {
            measure.part = FASTER;
            measure.limit = FAST;
            measure.low = measure.enough - 1;
            measure.high = measure.reach + 1;
            if (try_between())
                return;
        }
    }
    if (measure.part == FASTER && measure.low < measure.enough)
        use_usual_rate();
    measure.part = LAST;
    if (measure.low < 0)
        end_look();
    else
        try_step(measure.low, false);
}

static void learn_from_trial(bool good)
{
    if (measure.part == LAST && good) {
        end_look();
        return;
    }
    if (measure.part != LAST && good)
        measure.low = measure.at;
    else if (measure.part != LAST)
        measure.high = measure.at;
    else if (measure.limit == FAST && measure.at <= measure.enough)
        use_usual_rate();
    else
        measure.low = measure.at - 1;
    next_step();
}

/* For tests: HT_SLOWER=4 takes this computer for one that is four times slower, HT_SLOWER=2:7 for one whose processor needs 7 ms besides. */
static void slow_down(Took *took)
{
    static float times, processor;

    if (!times && (!getenv("HT_SLOWER") || SDL_sscanf(getenv("HT_SLOWER"), "%f:%f", &times, &processor) < 1 || times <= 0))
        times = 1;
    took->mean *= times;
    took->slowest *= times;
    took->waits *= times;
    if (processor <= 0)
        return;
    took->waits = SDL_max(took->mean - processor, 0);
    took->slowest += SDL_max(processor - took->mean, 0);
    took->mean = SDL_max(took->mean, processor);
}

/* False while it is not known yet. */
static bool step_took(Took *took)
{
    const float too_long = hopeless * limits[measure.limit].processor * 1000 / (float)limits[measure.limit].rate;
    const Uint64 spent = SDL_GetTicks() - measure.since;
    bool over;
    const uint64_t since = probe_since(&over);
    uint32_t frames;

    /* A slow computer already shows that before the figure sets off. */
    if (!since) {
        *took = (Took){ .mean = (float)spent / (float)SDL_max(gpu_frames() - measure.frames, 1u) };
        took->slowest = took->mean;
        slow_down(took);
        return spent > 2 * ENOUGH && took->mean > too_long;
    }
    frames = timing_since(since, took);
    slow_down(took);
    return over || spent > PATIENCE || (frames >= FEWEST && SDL_GetTicksNS() - since > SDL_MS_TO_NS(ENOUGH) && took->mean > too_long);
}

/* The figure on its way, for the launcher. However long the frames take now, they are a sixtieth of a second each in the film. False while it runs. */
static bool film_ends(void)
{
    const MeasuredLook look = measure.looks[measure.look];
    char path[1200];
    bool over;

    name_file("film", (int)look, "rgb", path, sizeof path);
    if (measure.film == FILM_WANTED && probe_has_view()) {
        gpu_film(path);
        measure.film = FILM_RUNS;
    }
    probe_since(&over);
    if (!over && SDL_GetTicks() - measure.since < FILM)
        return false;
    if (measure.film == FILM_RUNS)
        fprintf(stderr, "[MEASURE] film %d %s\n", gpu_film_ends(), path);
    measure.film = NO_FILM;
    return true;
}

static void judge(void)
{
    Took *const known = &measure.took[measure.at], took;
    bool good;

    if (measure.warm < WARM) {
        if (!probe_has_view())
            return;
        if (++measure.warm < WARM)
            probe_run();
        else
            begin_film();
        return;
    }
    if (!step_took(&took))
        return;
    if (measure.again && took.mean > known->mean)
        took = *known;
    else if (measure.part == LAST && !measure.again && known->mean > 0)
        took = (Took){ (took.mean + known->mean) / 2, (took.slowest + known->slowest) / 2, (took.waits + known->waits) / 2 };
    *known = took;
    good = fast_enough(took, measure.at, measure.limit);
    if (!good && !measure.again && took.mean <= hopeless * room_for(took, measure.at, measure.limit)) {
        try_step(measure.at, true);
        return;
    }
    measure.tried++;
    fprintf(stderr, "[MEASURE] step %d %d %d %d %.2f %d, the slowest tenth %.2f, %.2f waiting for the card\n", measure.tried,
            SDL_max(measure.trials, measure.tried), step_of(measure.at).scale, step_of(measure.at).samples, (double)took.mean,
            measure.rate >= limits[FAST].rate - 1 && fast_enough(took, measure.at, FAST) ? limits[FAST].rate : fast_enough(took, measure.at, USUAL) ? limits[USUAL].rate : 0,
            (double)took.slowest, (double)took.waits);
    learn_from_trial(good);
}

/* The comparison */

/* Everything stands still, so that the two pictures differ in nothing but the look. The one that is worn anyway comes first. */
static void draw_view(MeasuredLook look)
{
    measure.views++;
    measure.view = look;
    profile_wear(look);
    draw_as(step_of(measure.found[look].step), LARGE);
    wait_for(LOOK);
}

static void write_down(void)
{
    setting_override(SETTING_STYLE, measure.style);
    /* Somebody may have changed something in the launcher meanwhile. */
    settings_load(measure.folder);
    for (int i = 0; i < LOOK_LITTLE; i++)
        profile_measured((MeasuredLook)i, step_of(measure.found[i].step), measure.found[i].rate);
    fprintf(stderr, "[MEASURE] done after %.1f s\n", (double)(SDL_GetTicks() - measure.began) / 1000);
}

/* All of it */

static bool is_over(Uint64 spent)
{
    const MeasuredLook look = measure.views ? measure.view : measure.looks[measure.look];
    uint32_t all;

    switch (measure.wait) {
    case LEVEL:
        return probe_is_there();
    case LOOK:
        return spent >= SETTLE && (look == LOOK_PLAIN || sun_is_ready()) && !gpu_shaders_left(&all);
    case DRAWING:
        return gpu_draws_as(setting(SETTING_RENDER_SCALE), setting(SETTING_ANTI_ALIASING)) && !gpu_shaders_left(&all)
               && gpu_frames() - measure.frames >= SETTLE_FRAMES;
    case POSE:
        return probe_poses();
    case PICTURE:
        return !gpu_screenshot_waits();
    case RUN:
    case FILMING:
        break;
    }
    return true;
}

/* One of the two pictures is there. True once it was the second. */
static bool go_on(void)
{
    if (!gpu_screenshot_waits())
        fprintf(stderr, "[MEASURE] view %d %s\n", measure.view, measure.picture);
    if (measure.views == 1) {
        draw_view(measure.view == LOOK_PLAIN ? LOOK_AWAKENED : LOOK_PLAIN);
        return false;
    }
    write_down();
    return true;
}

bool measure_step(void)
{
    const Uint64 spent = SDL_GetTicks() - measure.since;

    if (!is_over(spent) && spent < (measure.wait == LEVEL ? GIVE_UP : PATIENCE))
        return false;
    switch (measure.wait) {
    case LEVEL:
        if (!probe_is_there()) {
            fprintf(stderr, "[MEASURE] the level did not come\n");
            return true;
        }
        begin_look(0);
        break;
    case LOOK:
        if (measure.views)
            wait_for(DRAWING);
        else if (measure.warm == WARM)
            begin_film();
        else
            try_step(0, false);
        break;
    case DRAWING:
        if (measure.views) {
            name_file("view", (int)measure.view, "bmp", measure.picture, sizeof measure.picture);
            gpu_screenshot_larger(measure.picture, LARGE);
            wait_for(PICTURE);
        } else {
            probe_run();
            wait_for(measure.film ? FILMING : RUN);
        }
        break;
    case FILMING:
        if (film_ends())
            next_step();
        break;
    case RUN:
        judge();
        break;
    case POSE:
        draw_view(measure.looks[measure.look]);
        break;
    case PICTURE:
        return go_on();
    }
    return false;
}

/* While somebody plays */

/* The rate that can be seen: the screen holds the game back with vsync. */
int measure_rate_wanted(SDL_Window *window)
{
    const SDL_DisplayMode *mode = window && setting(SETTING_VSYNC) ? SDL_GetCurrentDisplayMode(SDL_GetDisplayForWindow(window)) : NULL;
    const int wanted = setting(SETTING_FRAME_RATE) ? setting(SETTING_FRAME_RATE) : disc->refresh;

    return mode && mode->refresh_rate > 1 ? SDL_min(wanted, (int)mode->refresh_rate) : wanted;
}

void measure_watch(SDL_Window *window)
{
    enum { SECOND = 1000, LATE = 4, REST = 6 };
    static Uint64 since;
    static uint32_t frames, waited;
    static int late, rest;
    const Uint64 now = SDL_GetTicks();
    int wanted;
    const uint32_t frames_now = gpu_frames(), waited_now = gpu_waited();
    float rate, waits;

    if (since && now - since < SECOND)
        return;
    rate = (float)(frames_now - frames) * SECOND / (float)SDL_max(now - since, 1u);
    waits = (float)(waited_now - waited) / (float)SDL_max(now - since, 1u);
    frames = frames_now;
    waited = waited_now;
    if (!since || rest > 0) {
        rest -= since != 0;
        since = now;
        late = 0;
        return;
    }
    since = now;
    if (!setting(SETTING_STEADY) || profile_now() != PROFILE_AUTOMATIC || !profile_is_measured()
        || setting(SETTING_FRAME_RATE) == FRAME_RATE_UNLIMITED)
        return;
    wanted = measure_rate_wanted(window);
    /* Loading and a slow processor make pictures late as well, but then the card has nothing to be waited for. */
    late = rate > 1 && rate < 0.93f * (float)wanted && waits > 0.10f ? late + 1 : 0;
    if (late < LATE)
        return;
    late = 0;
    rest = REST;
    if (profile_step_down())
        fprintf(stderr, "[GRAPHICS] %.0f of %d pictures a second for %d s: down to %d times the size, %d samples, %d a second\n", (double)rate, wanted,
                LATE, setting(SETTING_RENDER_SCALE), setting(SETTING_ANTI_ALIASING), setting(SETTING_FRAME_RATE));
}
