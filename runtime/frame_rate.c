#include "frame_rate.h"

#include <stdio.h>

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

static float part_of_the_way(float part)
{
    return part >= 1 || frame_share.length == 1 ? part : 1 - SDL_powf(1 - part, frame_share.length);
}

/* For tools/frame_steps.py: whether what is at `at` goes on in every frame from where it was in the one before. */
enum { WATCHED = 1 << 16 };
static struct { uint32_t at, who, frame; float after; } *watched;
static struct { uint32_t at, on, off, twice; double size; } sites[4096];
static uint32_t frame_number;

static void watch(uint32_t at, uint32_t who, float before, float change)
{
    uint32_t place = (at * 2654435761u ^ who * 40503u) % WATCHED, site = at * 2654435761u % SDL_arraysize(sites);

    if (!watched)
        watched = SDL_calloc(WATCHED, sizeof *watched);
    while (sites[site].at && sites[site].at != at)
        site = (site + 1) % SDL_arraysize(sites);
    sites[site].at = at;
    sites[site].size += SDL_fabsf(change);
    if (watched[place].at != at || watched[place].who != who || frame_number - watched[place].frame > 1)
        sites[site].off++;
    else if (watched[place].frame == frame_number)
        sites[site].twice++;
    else if (SDL_fabsf(before - watched[place].after) <= SDL_fabsf(change) * 0.01f)
        sites[site].on++;
    else
        sites[site].off++;
    watched[place].at = at;
    watched[place].who = who;
    watched[place].frame = frame_number;
    watched[place].after = before + change;
}

static void print_watched(void)
{
    if (!watched || frame_number % 600)
        return;
    for (size_t i = 0; i < SDL_arraysize(sites); i++)
        if (sites[i].at)
            fprintf(stderr, "[WATCH] %08X goes on %u, not %u, twice %u, by %.6g\n", sites[i].at, sites[i].on, sites[i].off,
                    sites[i].twice, sites[i].size / (sites[i].on + sites[i].off + sites[i].twice));
}

FrameShare frame_share = { 1, 1, part_of_the_way, watch };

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
    static float part;
    const Uint64 now = SDL_GetTicksNS();
    const int rate = SDL_GetAtomicInt(&pace);
    float took = last && now > last ? (float)(now - last) / (float)SDL_NS_PER_SECOND : 0, scale;

    library_original(original);
    last = now;
    frame_number++;
    print_watched();
    if (!rate || took <= 0) {
        frame_share.length = 1;
        frame_share.count = 1;
        return;
    }
    /* The game measures in whole frames a second and lags behind. A paced frame takes a whole number of blanks. */
    if (rate < FRAME_RATE_UNLIMITED)
        took = SDL_max(SDL_roundf(took * (float)rate), 1) / (float)rate;
    took = SDL_min(took, longest);
    frame_share.length = 60 * took;
    part += frame_share.length;
    frame_share.count = part >= 1;
    part = SDL_min(part - (float)frame_share.count, 1);
    scale = MEMF(game->rates + SCALE);
    MEMF(game->rates + MEASURED) = 1 / took;
    MEMF(game->rates + SECONDS) = took;
    MEMF(game->rates + LENGTH) = MEMF(game->rates + LENGTH_TOO) = 60 * took;
    MEMF(game->rates + OF_60) = MEMF(game->rates + OF_60_TOO) = 1 / (60 * took);
    MEMF(game->rates + LENGTH_SCALED) = MEMF(game->rates + LENGTH_SCALED_TOO) = scale * 60 * took;
    MEMF(game->rates + OF_60_SCALED) = MEMF(game->rates + OF_60_SCALED_TOO) = 1 / (scale * 60 * took);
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
