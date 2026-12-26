#include "texts.h"

#include <SDL3/SDL_stdinc.h>

#include "../settings.h"

static const struct { const char *name, *in[LANGUAGES - 1]; } texts[LAUNCHER_TEXT_COUNT] = {
#define ROW(id, ...) { #id, { __VA_ARGS__ } },
    LAUNCHER_TEXTS(ROW)
#undef ROW
};

const char *tr(LauncherText text)
{
    const char *translated = texts[text].in[setting_language() - 1];

    return translated ? translated : texts[text].in[0];
}

const char *tr_english(LauncherText text)
{
    return texts[text].in[0];
}

LauncherText text_named(const char *name)
{
    int i = 0;

    while (i < LAUNCHER_TEXT_COUNT && SDL_strcmp(texts[i].name, name))
        i++;
    return (LauncherText)i;
}
