/* The console's language, TV standard, picture and sound setting. The toolkit always reports an American console,
 * on which the European disc does not start. */

#include "console.h"

#include <stdbool.h>

#include "disc.h"
#include "imports.h"
#include "settings.h"
#include "sound_mix.h"

enum {
    CONSOLE_LANGUAGE = 7,
    SETTING_VIDEO = 8,
    VIDEO_60HZ = 0x00400000,
    SETTING_AUDIO = 9,
    SETTING_AV_REGION = 0x103,
    OPTION_AV_PACK = 6,
    PACK_HDTV = 0x04,
    NTSC_M_60HZ = 0x00400100,
    PAL_I_50HZ = 0x00800300,
    BOTH_RATES = 60,
    AUDIO_STEREO = 0, AUDIO_MONO = 1, AUDIO_SURROUND = 2,
};

int console_refresh(void)
{
    static int refresh;

    if (!refresh)
        refresh = disc->refresh == 50 && setting(SETTING_REFRESH) < BOTH_RATES ? 50 : 60;
    return refresh;
}

static uint32_t video_standard(void)
{
    return disc->refresh == 50 ? PAL_I_50HZ : NTSC_M_60HZ;
}

/* A European console on which the player allowed 60 Hz as well. */
static bool allows_60hz(void)
{
    return disc->refresh == 50 && console_refresh() == 60;
}

/* DirectSound asks once, when it starts. */
static uint32_t audio_setting(void)
{
    switch (sound_mix_layout()) {
    case LAYOUT_SURROUND:
    case LAYOUT_PRO_LOGIC:
        return AUDIO_SURROUND;
    case LAYOUT_MONO:
        return AUDIO_MONO;
    default:
        return AUDIO_STEREO;
    }
}

/* The game's own numbers. */
static const uint32_t game_language[LANGUAGES] = {
    [LANGUAGE_ENGLISH] = 0, [LANGUAGE_GERMAN] = 3, [LANGUAGE_FRENCH] = 2, [LANGUAGE_SPANISH] = 5,
    [LANGUAGE_ITALIAN] = 4, [LANGUAGE_DUTCH] = 10
};

void console_language_chosen(uint32_t language)
{
    for (int i = LANGUAGE_ENGLISH; i < LANGUAGES; i++)
        if (game_language[i] == language && setting_language() != (Language)i)
            setting_change(SETTING_LANGUAGE, i);
}

Language console_language_of(uint32_t language)
{
    for (int i = LANGUAGE_ENGLISH; i < LANGUAGES; i++)
        if (disc->languages && game_language[i] == language)
            return (Language)i;
    return LANGUAGE_ENGLISH;
}

/* The game asks for it once at the start. */
static uint32_t language(void)
{
    enum { ENGLISH = 1 };
    static const uint32_t console[LANGUAGES] = {
        [LANGUAGE_ENGLISH] = ENGLISH, [LANGUAGE_GERMAN] = 3, [LANGUAGE_FRENCH] = 4, [LANGUAGE_SPANISH] = 5,
        [LANGUAGE_ITALIAN] = 6
    };
    const Language wanted = disc->languages ? setting_language() : LANGUAGE_ENGLISH;

    if (wanted != LANGUAGE_DUTCH)
        return console[wanted];
    /* No console speaks Dutch, only the game does: its first row, English, leads there now. */
    MEM32(disc->languages + 4) = game_language[LANGUAGE_DUTCH];
    return ENGLISH;
}

void on_av_send_tv_encoder_option(void)
{
    uint32_t option = ARGUMENT(1);
    uint32_t result = ARGUMENT(3);

    if (option != OPTION_AV_PACK || !result) {
        recomp_lookup_kernel(IMPORT_AV_SEND_TV_ENCODER_OPTION)();
        return;
    }
    MEM32(result) = video_standard() | PACK_HDTV | (allows_60hz() ? VIDEO_60HZ : 0);
    g_esp += 4 + 4 * 4;
}

void on_ex_query_non_volatile_setting(void)
{
    uint32_t setting = ARGUMENT(0);
    uint32_t type = ARGUMENT(1);
    uint32_t value = ARGUMENT(2);
    uint32_t length = ARGUMENT(3);
    uint32_t written = ARGUMENT(4);

    if ((setting != SETTING_AV_REGION && setting != SETTING_AUDIO && setting != CONSOLE_LANGUAGE)
        || !value || length < 4) {
        recomp_lookup_kernel(IMPORT_EX_QUERY_NON_VOLATILE_SETTING)();
        /* Both answers have to fit together, or the game finds no mode and stops. */
        if (setting == SETTING_VIDEO && value && length >= 4 && disc->refresh == 50)
            MEM32(value) = (MEM32(value) & ~(uint32_t)VIDEO_60HZ) | (allows_60hz() ? VIDEO_60HZ : 0);
        return;
    }
    MEM32(value) = setting == SETTING_AUDIO ? audio_setting()
                 : setting == CONSOLE_LANGUAGE ? language() : video_standard();
    if (type)
        MEM32(type) = 4;
    if (written)
        MEM32(written) = 4;
    g_eax = 0;
    g_esp += 4 + 5 * 4;
}
