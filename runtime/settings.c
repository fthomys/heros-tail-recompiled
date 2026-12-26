#include "settings.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <SDL3/SDL_atomic.h>
#include <SDL3/SDL_filesystem.h>
#include <SDL3/SDL_locale.h>
#include <SDL3/SDL_mutex.h>
#include <SDL3/SDL_stdinc.h>

#include "disc.h"
#include "frame_rate.h"
#include "gamepads.h"

typedef struct {
    const char *name;
    int low, high;
    int saved;
    SDL_AtomicInt value;
    int overridden;
    int standard;               /* what `saved` was before the file was read */
} Setting;

#define KEY_ROWS(name, text, first, second) \
    [SETTING_KEYS + 2 * KEY_##name] = { "key-" text, 0, KEY_CODES - 1, first, { first } }, \
    [SETTING_KEYS + 2 * KEY_##name + 1] = { "key-" text "-2", 0, KEY_CODES - 1, second, { second } },
#define PAD_ROW(name, text, letter) [SETTING_PADS + PAD_##name] = { "pad-" text, 0, PAD_CODES - 1, PAD_USUAL, { PAD_USUAL } },

/* As on the Xbox: whatever changes the picture is for the player to turn on. */
static Setting settings[SETTINGS] = {
    [SETTING_WINDOW_SIZE] = { "window-size", 1, 8, 2, { 2 } },
    [SETTING_FULLSCREEN] = { "fullscreen", 0, 2, 0, { 0 } },
    [SETTING_RENDER_SCALE] = { "render-scale", 0, 8, 1, { 1 } },
    [SETTING_ANTI_ALIASING] = { "anti-aliasing", 1, 8, 1, { 1 } },
    [SETTING_ANISOTROPY] = { "anisotropy", 1, 16, 1, { 1 } },
    [SETTING_TEXTURE_PACKS] = { "texture-packs", 0, 0x7FFFFFFF, 0, { 0 } },
    [SETTING_WRITE_TEXTURES] = { "write-textures", 0, 1, 0, { 0 } },
    [SETTING_GRAPHICS] = { "graphics", 0, 2, 0, { 0 } },
    [SETTING_VSYNC] = { "vsync", 0, 1, 1, { 1 } },
    [SETTING_SOUND_MODE] = { "sound-mode", 0, 4, 0, { 0 } },
    [SETTING_LANGUAGE] = { "language", 0, LANGUAGES - 1, 0, { 0 } },
    [SETTING_DISC] = { "disc", 0, DISCS, 0, { 0 } },
    [SETTING_LOG_LEVEL] = { "log-level", 1, 5, 3, { 3 } },
    [SETTING_BUTTON_PICTURES] = { "button-pictures", 0, BUTTON_KINDS, 0, { 0 } },
    [SETTING_SHOULDER_BUTTONS] = { "shoulder-buttons", 0, 1, 1, { 1 } },
    [SETTING_MOUSE_CAMERA] = { "mouse-camera", 0, 1, 1, { 1 } },
    [SETTING_MOUSE_SPEED] = { "mouse-speed", 10, 400, 100, { 100 } },
    [SETTING_MOUSE_INVERT] = { "mouse-invert", 0, 1, 0, { 0 } },
    [SETTING_CAMERA_RETURN] = { "camera-return", 0, 10, 3, { 3 } },
    [SETTING_CHARGE_CAMERA] = { "charge-camera", 0, 1, 1, { 1 } },
    [SETTING_SKIP_INTRO] = { "skip-intro", 0, 1, 0, { 0 } },
    [SETTING_FRAME_RATE] = { "frame-rate", 0, FRAME_RATE_UNLIMITED, 0, { 0 } },
    KEY_ACTS(KEY_ROWS)
    PAD_ACTS(PAD_ROW)
};

static char path[1200];
static SDL_Mutex *lock;
static SDL_AtomicInt revision;

int settings_find(const char *name)
{
    for (int i = 0; i < SETTINGS; i++)
        if (!strcmp(settings[i].name, name))
            return i;
    return -1;
}

int setting_allows(SettingId id, int value)
{
    /* The game was not made for fewer frames than the disc's own. */
    if (id == SETTING_FRAME_RATE && value > 0 && value < 60)
        return 0;
    return value >= settings[id].low && value <= settings[id].high;
}

int setting_default(SettingId id)
{
    return settings[id].standard;
}

int setting(SettingId id)
{
    return SDL_GetAtomicInt(&settings[id].value);
}

Language setting_language(void)
{
    static const char codes[LANGUAGES][3] = { "", "en", "de", "fr", "es", "it", "nl" };
    Language found = (Language)setting(SETTING_LANGUAGE);
    int count = 0;
    SDL_Locale **locales;

    if (found != LANGUAGE_AUTOMATIC)
        return found;
    locales = SDL_GetPreferredLocales(&count);
    for (int i = 0; i < count && !found; i++)
        for (int language = 1; language < LANGUAGES; language++)
            if (!strcmp(locales[i]->language, codes[language]))
                found = (Language)language;
    SDL_free(locales);
    return found ? found : LANGUAGE_ENGLISH;
}

void settings_print(void)
{
    char line[512];
    int used = snprintf(line, sizeof line, "[BOOT] settings:");

    for (int i = 0; i < SETTING_KEYS && used < (int)sizeof line; i++)
        used += snprintf(line + used, sizeof line - (size_t)used, " %s %d", settings[i].name, setting(i));
    fprintf(stderr, "%s\n", line);
}

int settings_revision(void)
{
    return SDL_GetAtomicInt(&revision);
}

void setting_override(SettingId id, int value)
{
    settings[id].overridden = 1;
    SDL_SetAtomicInt(&settings[id].value, value);
    SDL_AddAtomicInt(&revision, 1);
}

/* Written next to the old file first, so that a crash cannot leave half of one. */
static void save(void)
{
    char draft[sizeof path + 4];
    FILE *file;

    snprintf(draft, sizeof draft, "%s.new", path);
    file = fopen(draft, "w");
    if (!file) {
        fprintf(stderr, "[SETTINGS] cannot write %s\n", draft);
        return;
    }
    for (int i = 0; i < SETTINGS; i++)
        fprintf(file, "%s = %d\n", settings[i].name, settings[i].saved);
    if (fclose(file) || !SDL_RenamePath(draft, path))
        fprintf(stderr, "[SETTINGS] cannot write %s\n", path);
}

void setting_change(SettingId id, int value)
{
    if (!setting_allows(id, value))
        return;
    SDL_LockMutex(lock);
    settings[id].saved = value;
    SDL_SetAtomicInt(&settings[id].value, value);
    SDL_AddAtomicInt(&revision, 1);
    if (path[0])
        save();
    SDL_UnlockMutex(lock);
    /* The launcher keeps the log and learns of a change in the game from this line. */
    if (id == SETTING_LOG_LEVEL)
        fprintf(stderr, "[SETTINGS] %s = %d\n", settings[id].name, value);
}

void settings_load(const char *folder)
{
    char line[256], name[64];
    int value;
    FILE *file;

    /* The launcher reads the file again after each game. */
    if (!lock) {
        lock = SDL_CreateMutex();
        for (int i = 0; i < SETTINGS; i++)
            settings[i].standard = settings[i].saved;
    }
    SDL_CreateDirectory(folder);
    snprintf(path, sizeof path, "%s/settings.ini", folder);
    file = fopen(path, "r");
    if (!file)
        return;
    while (fgets(line, sizeof line, file)) {
        int id;

        if (sscanf(line, " %63[^ =] = %d", name, &value) != 2)
            continue;
        id = settings_find(name);
        if (id < 0 || !setting_allows(id, value)) {
            fprintf(stderr, "[SETTINGS] ignored in %s: %s", path, line);
            continue;
        }
        settings[id].saved = value;
        if (!settings[id].overridden)
            SDL_SetAtomicInt(&settings[id].value, value);
    }
    fclose(file);
}

const char *setting_graphics(void)
{
    static const char *const drivers[] = { NULL, "vulkan", "direct3d12" };

    return drivers[setting(SETTING_GRAPHICS)];
}
