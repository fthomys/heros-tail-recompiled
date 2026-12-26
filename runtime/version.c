#include "version.h"

#include <SDL3/SDL.h>

#include "disc.h"
#include "version_info.h"

#if defined(__x86_64__) || defined(_M_X64)
#define ARCH "x86_64"
#elif defined(__aarch64__) || defined(_M_ARM64)
#define ARCH "arm64"
#else
#define ARCH "unknown"
#endif

const char version_project[] = "Hero's Tail Recompiled";

void version_build_line(char *out, size_t size)
{
    SDL_snprintf(out, size, "%s %s - %s%sBuild: %s - %s UTC", SDL_GetPlatform(), ARCH, disc ? disc->title : "",
                 disc ? " - " : "", HT_SHOWN, HT_BUILT);
}

const char *version_revision(void)
{
    return HT_SHOWN;
}
