#include "frame_rate.h"

#include <SDL3/SDL_atomic.h>
#include <SDL3/SDL_stdinc.h>
#include <SDL3/SDL_timer.h>

#include "disc.h"
#include "imports.h"
#include "kernel.h"
#include "library_host.h"
#include "recomp_types.h"
#include "settings.h"

enum {
    DEVICE_REFRESH = 0x84, DEVICE_KNOWN = 0x980,
    RATE = 0x0, HALF = 0x4, WANTED = 0x8, MEASURED = 0x10, SECONDS = 0x14, OF_60 = 0x18, LENGTH = 0x1C, OF_60_TOO = 0x20,
    LENGTH_TOO = 0x24, SCALE = 0x28, OF_60_SCALED = 0x2C, LENGTH_SCALED = 0x30, OF_60_SCALED_TOO = 0x34, LENGTH_SCALED_TOO = 0x38
};

/* 0 while the game runs at the disc's own rate. */
static SDL_AtomicInt pace;
/* Seconds the last frame took, 0 at the disc's own rate. */
static float last_took;

void frame_rate_frame(const FrameRateAddresses *game)
{
    const int wanted = setting(SETTING_FRAME_RATE), rate = wanted ? wanted : disc->refresh;
    const uint32_t device = MEM32(game->device);

    if (wanted == SDL_GetAtomicInt(&pace) || !device)
        return;
    xbox_SetVblankRate((unsigned)wanted);
    /* The game would make its pictures anew for a rate it does not know, and in a level there is no memory for that. */
    MEM32(device + DEVICE_REFRESH) = MEM32(device + DEVICE_KNOWN) = (uint32_t)rate;
    MEM32(game->rates + RATE) = MEM32(game->rates + WANTED) = (uint32_t)rate;
    MEM32(game->rates + HALF) = (uint32_t)rate / 2;
    SDL_SetAtomicInt(&pace, wanted);
}

void frame_rate_length(const FrameRateAddresses *game, uint32_t original)
{
    /* The engine was made for 15 frames a second and more. */
    static const float longest = 1.0f / 15;
    static Uint64 last;
    static float run_up;
    const Uint64 now = SDL_GetTicksNS();
    const int rate = SDL_GetAtomicInt(&pace);
    float took = last && now > last ? (float)(now - last) / (float)SDL_NS_PER_SECOND : 0, scale;

    library_original(original);
    last = now;
    if (!run_up)
        run_up = MEMF(game->run_up);
    if (!rate || took <= 0) {
        MEMF(game->run_up) = run_up;
        last_took = 0;
        return;
    }
    /* The game measures in whole frames a second and lags behind. A paced frame takes a whole number of blanks. */
    if (rate < FRAME_RATE_UNLIMITED)
        took = SDL_max(SDL_roundf(took * (float)rate), 1) / (float)rate;
    took = SDL_min(took, longest);
    last_took = took;
    scale = MEMF(game->rates + SCALE);
    MEMF(game->run_up) = run_up * 60 * took;
    MEMF(game->rates + MEASURED) = 1 / took;
    MEMF(game->rates + SECONDS) = took;
    MEMF(game->rates + LENGTH) = MEMF(game->rates + LENGTH_TOO) = 60 * took;
    MEMF(game->rates + OF_60) = MEMF(game->rates + OF_60_TOO) = 1 / (60 * took);
    MEMF(game->rates + LENGTH_SCALED) = MEMF(game->rates + LENGTH_SCALED_TOO) = scale * 60 * took;
    MEMF(game->rates + OF_60_SCALED) = MEMF(game->rates + OF_60_SCALED_TOO) = 1 / (scale * 60 * took);
}

bool frame_rate_counts(float *part)
{
    if (!last_took)
        return true;
    *part += last_took * (float)disc->refresh;
    if (*part < 1)
        return false;
    *part = SDL_min(*part - 1, 1);
    return true;
}

void frame_rate_field_status(uint32_t original)
{
    enum { COUNT = 4 };
    static int rate;
    static uint32_t told, from, since;
    const uint32_t status = ARGUMENT(0);
    const int now = SDL_GetAtomicInt(&pace);
    uint32_t counted;

    library_original(original);
    counted = MEM32(status + COUNT);
    /* The rate can change during a film, whose clock must not jump. */
    if (now != rate) {
        from = told;
        since = counted;
        rate = now;
    }
    told = from + (rate ? (uint32_t)((uint64_t)(counted - since) * (unsigned)disc->refresh / (unsigned)rate)
                        : counted - since);
    MEM32(status + COUNT) = told;
}
