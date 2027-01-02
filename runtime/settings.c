#include "settings.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <SDL3/SDL_atomic.h>
#include <SDL3/SDL_filesystem.h>
#include <SDL3/SDL_locale.h>
#include <SDL3/SDL_mutex.h>
#include <SDL3/SDL_stdinc.h>
#include <SDL3/SDL_video.h>

#include "disc.h"
#include "frame_rate.h"
#include "gamepads.h"
#include "profiles.h"
#include "rate_display.h"
#include "style.h"

typedef struct {
    const char *name;
    int low, high;
    int saved;
    SDL_AtomicInt value;
    int overridden;
    int standard;               /* what `saved` was before the file was read */
    bool known;                 /* the file has it */
} Setting;

#define KEY_ROWS(name, text, first, second) \
    [SETTING_KEYS + 2 * KEY_##name] = { "key-" text, 0, KEY_CODES - 1, first, { first } }, \
    [SETTING_KEYS + 2 * KEY_##name + 1] = { "key-" text "-2", 0, KEY_CODES - 1, second, { second } },
#define PART_ROW(name, text) [SETTING_STYLE_##name] = { "style-" text, PART_OFF, PART_HIGH, PART_HIGH, { PART_HIGH } },
#define PAD_ROW(name, text, letter) [SETTING_PADS + PAD_##name] = { "pad-" text, 0, PAD_CODES - 1, PAD_USUAL, { PAD_USUAL } },

/* As on the Xbox until the computer was measured for the profile (profiles.h). */
static Setting settings[SETTINGS] = {
    [SETTING_WINDOW_SIZE] = { "window-size", 1, 8, 2, { 2 } },
    [SETTING_FULLSCREEN] = { "fullscreen", 0, 2, DISPLAY_BORDERLESS, { DISPLAY_BORDERLESS } },
    [SETTING_WIDESCREEN] = { "widescreen", 0, 1, 0, { 0 } },
    [SETTING_RENDER_SCALE] = { "render-scale", 0, 8, 1, { 1 } },
    [SETTING_ANTI_ALIASING] = { "anti-aliasing", 1, 8, 1, { 1 } },
    [SETTING_ANISOTROPY] = { "anisotropy", 1, 16, 1, { 1 } },
    [SETTING_TEXTURE_PACKS] = { "texture-packs", 0, 0x7FFFFFFF, 0, { 0 } },
    [SETTING_STYLE] = { "style", 0, STYLES - 1, STYLE_ORIGINAL, { STYLE_ORIGINAL } },
    STYLE_PARTS(PART_ROW)
    [SETTING_STYLE_ASKED] = { "style-asked", 0, 1, 0, { 0 } },
    [SETTING_WRITE_TEXTURES] = { "write-textures", 0, 1, 0, { 0 } },
    [SETTING_GRAPHICS] = { "graphics", 0, 2, 0, { 0 } },
    [SETTING_VSYNC] = { "vsync", 0, 1, 1, { 1 } },
    [SETTING_SOUND_MODE] = { "sound-mode", 0, 4, 0, { 0 } },
    [SETTING_LAUNCHER_VOLUME] = { "launcher-volume", 0, 100, 20, { 20 } },
    [SETTING_LANGUAGE] = { "language", 0, LANGUAGES - 1, 0, { 0 } },
    [SETTING_DISC] = { "disc", 0, DISCS, 0, { 0 } },
    [SETTING_UPDATES] = { "updates", 0, 3, 0, { 0 } },
    [SETTING_DISCORD] = { "discord", 0, 1, 1, { 1 } },
    [SETTING_LOG_LEVEL] = { "log-level", 1, 5, 3, { 3 } },
    [SETTING_BUTTON_PICTURES] = { "button-pictures", 0, BUTTON_KINDS, 0, { 0 } },
    [SETTING_BUTTON_STYLE] = { "button-style", 0, 1, 0, { 0 } },
    [SETTING_SHOULDER_BUTTONS] = { "shoulder-buttons", 0, 1, 1, { 1 } },
    [SETTING_MOUSE_CAMERA] = { "mouse-camera", 0, 1, 1, { 1 } },
    [SETTING_MOUSE_SPEED] = { "mouse-speed", 10, 400, 100, { 100 } },
    [SETTING_MOUSE_INVERT] = { "mouse-invert", 0, 1, 0, { 0 } },
    [SETTING_STICK_INVERT] = { "stick-invert", 0, 1, 0, { 0 } },
    [SETTING_TOUCHPAD_LEFT] = { "touchpad-left", 0, 2, 2, { 2 } },
    [SETTING_TOUCHPAD_RIGHT] = { "touchpad-right", 0, 2, 1, { 1 } },
    [SETTING_TOUCHPAD_SPEED] = { "touchpad-speed", 10, 400, 100, { 100 } },
    [SETTING_TOUCHPAD_AIM_SPEED] = { "touchpad-aim-speed", 10, 400, 100, { 100 } },
    [SETTING_TOUCHPAD_INVERT_X] = { "touchpad-invert-x", 0, 1, 0, { 0 } },
    [SETTING_TOUCHPAD_INVERT_Y] = { "touchpad-invert-y", 0, 1, 0, { 0 } },
    [SETTING_OWN_POINTER] = { "own-pointer", 0, 1, 1, { 1 } },
    [SETTING_CAMERA_RETURN] = { "camera-return", 0, 10, 3, { 3 } },
    [SETTING_MUSIC_VOLUME] = { "music-volume", 0, 100, 50, { 50 } },
    [SETTING_EFFECTS_VOLUME] = { "effects-volume", 0, 100, 90, { 90 } },
    [SETTING_VIBRATION] = { "vibration", 0, 1, 1, { 1 } },
    [SETTING_ACTIVE_CAMERA] = { "active-camera", 0, 1, 0, { 0 } },
    [SETTING_FIRST_PERSON_INVERT] = { "first-person-invert", 0, 1, 0, { 0 } },
    [SETTING_BYRD_INVERT] = { "byrd-invert", 0, 1, 0, { 0 } },
    [SETTING_SPARX_INVERT] = { "sparx-invert", 0, 1, 0, { 0 } },
    [SETTING_CHARGE_CAMERA] = { "charge-camera", 0, 1, 1, { 1 } },
    [SETTING_SMOOTH_MENUS] = { "smooth-menus", 0, 1, 1, { 1 } },
    [SETTING_REPAIR_TEXTURES] = { "repair-textures", 0, 1, 1, { 1 } },
    [SETTING_VOLUME_PERCENT] = { "volume-percent", 0, 1, 1, { 1 } },
    [SETTING_SKIP_SCENES] = { "skip-scenes", 0, 1, 1, { 1 } },
    [SETTING_CONTINUOUS_BREATH] = { "continuous-breath", 0, 1, 1, { 1 } },
    [SETTING_WIDE_MENUS] = { "wide-menus", 0, 1, 0, { 0 } },
    [SETTING_COLLECT_GEMS] = { "collect-gems", 0, 1, 0, { 0 } },
    [SETTING_SKIP_INTRO] = { "skip-intro", 0, 1, 0, { 0 } },
    [SETTING_PROFILE] = { "profile", 0, PROFILES - 1, PROFILE_AUTOMATIC, { PROFILE_AUTOMATIC } },
    [SETTING_RATE_DISPLAY] = { "rate-display", 0, RATE_DISPLAYS - 1, RATE_HIDDEN, { RATE_HIDDEN } },
    [SETTING_STEADY] = { "steady", 0, 1, 1, { 1 } },
    [SETTING_MEASURE_NEXT] = { "measure-next", 0, 1, 0, { 0 } },
    [SETTING_AUTO_SCALE] = { "auto-scale", 0, 8, 0, { 0 } },
    [SETTING_AUTO_ANTI_ALIASING] = { "auto-anti-aliasing", 1, 8, 1, { 1 } },
    [SETTING_AUTO_FRAME_RATE] = { "auto-frame-rate", 0, FRAME_RATE_UNLIMITED, 60, { 60 } },
    [SETTING_AWAKENED_SCALE] = { "awakened-scale", 0, 8, 0, { 0 } },
    [SETTING_AWAKENED_ANTI_ALIASING] = { "awakened-anti-aliasing", 1, 8, 1, { 1 } },
    [SETTING_AWAKENED_FRAME_RATE] = { "awakened-frame-rate", 0, FRAME_RATE_UNLIMITED, 60, { 60 } },
    [SETTING_FRAME_RATE] = { "frame-rate", 0, FRAME_RATE_UNLIMITED, 0, { 0 } },
    KEY_ACTS(KEY_ROWS)
    PAD_ACTS(PAD_ROW)
};

static char path[1200];
static SDL_Mutex *lock;
static SDL_AtomicInt revision;
static bool has_profile, was_asked;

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
    char line[1400];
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
    if (fclose(file) || !SDL_RenamePath(draft, path)) {
        fprintf(stderr, "[SETTINGS] cannot write %s\n", path);
        return;
    }
    for (int i = 0; i < SETTINGS; i++)
        settings[i].known = true;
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

bool setting_is_known(SettingId id)
{
    return settings[id].known;
}

void setting_adopt(SettingId id, int value)
{
    if (!setting_allows(id, value))
        return;
    SDL_LockMutex(lock);
    settings[id].saved = value;
    if (!settings[id].overridden)
        SDL_SetAtomicInt(&settings[id].value, value);
    SDL_AddAtomicInt(&revision, 1);
    SDL_UnlockMutex(lock);
}

void settings_use_screen(void)
{
    const SDL_DisplayMode *screen = SDL_GetDesktopDisplayMode(SDL_GetPrimaryDisplay());
    Setting *wide = &settings[SETTING_WIDESCREEN];

    if (!screen)
        return;
    wide->standard = screen->w * 3 > screen->h * 4;
    if (!wide->known && setting(SETTING_PROFILE) != PROFILE_ORIGINAL)
        setting_adopt(SETTING_WIDESCREEN, wide->standard);
}

/* A file from before there were profiles keeps the picture it has. */
static void find_profile(void)
{
    if (has_profile)
        return;
    has_profile = true;
    settings[SETTING_PROFILE].saved = PROFILE_ORIGINAL;
    SDL_SetAtomicInt(&settings[SETTING_PROFILE].value, PROFILE_ORIGINAL);
}

/* Files from before anybody was asked name Awakened, though releases never showed it. */
static void find_style(void)
{
    if (was_asked)
        return;
    was_asked = true;
    settings[SETTING_STYLE].saved = STYLE_ORIGINAL;
    if (!settings[SETTING_STYLE].overridden)
        SDL_SetAtomicInt(&settings[SETTING_STYLE].value, STYLE_ORIGINAL);
}

void settings_load(const char *folder)
{
    char line[256], name[64];
    int value;
    FILE *file;
    const bool first = !lock;

    /* The launcher reads the file again after each game. */
    if (!lock) {
        lock = SDL_CreateMutex();
        for (int i = 0; i < SETTINGS; i++)
            settings[i].standard = settings[i].saved;
    }
    SDL_CreateDirectory(folder);
    snprintf(path, sizeof path, "%s/settings.ini", folder);
    file = fopen(path, "r");
    if (!file) {
        has_profile |= first;
        was_asked |= first;
        return;
    }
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
        settings[id].known = true;
        has_profile |= id == SETTING_PROFILE;
        was_asked |= id == SETTING_STYLE_ASKED;
        if (!settings[id].overridden)
            SDL_SetAtomicInt(&settings[id].value, value);
    }
    fclose(file);
    find_profile();
    find_style();
}

const char *setting_graphics(void)
{
    static const char *const drivers[] = { NULL, "vulkan", "direct3d12" };

    return drivers[setting(SETTING_GRAPHICS)];
}
