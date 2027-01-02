#include "texts.h"

#include <SDL3/SDL_stdinc.h>

static const struct { const char *name, *in[LANGUAGES - 1]; } texts[LAUNCHER_TEXT_COUNT] = {
#define ROW(id, ...) { #id, { __VA_ARGS__ } },
    LAUNCHER_TEXTS(ROW)
#undef ROW
};

const char *tr_in(LauncherText text, Language language)
{
    const char *translated = texts[text].in[language - 1];

    return translated ? translated : texts[text].in[0];
}

const char *tr(LauncherText text)
{
    return tr_in(text, setting_language());
}

LauncherText text_about(int setting_id)
{
    switch (setting_id) {
    case SETTING_FULLSCREEN:       return L_ABOUT_MODE;
    case SETTING_WINDOW_SIZE:      return L_ABOUT_WINDOW_SIZE;
    case SETTING_WIDESCREEN:       return L_ABOUT_WIDESCREEN;
    case SETTING_VSYNC:            return L_ABOUT_VSYNC;
    case SETTING_PROFILE:          return L_ABOUT_PROFILE;
    case SETTING_STEADY:           return L_ABOUT_STEADY;
    case SETTING_RATE_DISPLAY:     return L_ABOUT_RATE_DISPLAY;
    case SETTING_RENDER_SCALE:     return L_ABOUT_RESOLUTION;
    case SETTING_ANTI_ALIASING:    return L_ABOUT_EDGES;
    case SETTING_ANISOTROPY:       return L_ABOUT_SHARP;
    case SETTING_TEXTURE_PACKS:    return L_ABOUT_PACK;
    case SETTING_GRAPHICS:         return L_ABOUT_RENDERER;
    case SETTING_SOUND_MODE:       return L_ABOUT_SPEAKERS;
    case SETTING_MOUSE_CAMERA:     return L_ABOUT_MOUSE_CAMERA;
    case SETTING_MOUSE_SPEED:      return L_ABOUT_MOUSE_SPEED;
    case SETTING_MOUSE_INVERT:     return L_ABOUT_MOUSE_Y;
    case SETTING_STICK_INVERT:     return L_ABOUT_STICK_X;
    case SETTING_CAMERA_RETURN:    return L_ABOUT_RETURN;
    case SETTING_OWN_POINTER:      return L_ABOUT_POINTER;
    case SETTING_SHOULDER_BUTTONS: return L_ABOUT_SHOULDERS;
    case SETTING_TOUCHPAD_LEFT:
    case SETTING_TOUCHPAD_RIGHT:   return L_ABOUT_TOUCHPAD;
    case SETTING_TOUCHPAD_SPEED:   return L_ABOUT_TOUCHPAD_SPEED;
    case SETTING_TOUCHPAD_AIM_SPEED: return L_ABOUT_TOUCHPAD_AIM;
    case SETTING_TOUCHPAD_INVERT_X: return L_ABOUT_TOUCHPAD_X;
    case SETTING_TOUCHPAD_INVERT_Y: return L_ABOUT_TOUCHPAD_Y;
    case SETTING_BUTTON_PICTURES:  return L_ABOUT_PICTURES;
    case SETTING_BUTTON_STYLE:     return L_ABOUT_STYLE;
    case SETTING_CHARGE_CAMERA:    return L_ABOUT_CHARGE;
    case SETTING_MUSIC_VOLUME:     return L_ABOUT_MUSIC;
    case SETTING_EFFECTS_VOLUME:   return L_ABOUT_EFFECTS;
    case SETTING_VIBRATION:        return L_ABOUT_VIBRATION;
    case SETTING_ACTIVE_CAMERA:    return L_ABOUT_CAMERA;
    case SETTING_FIRST_PERSON_INVERT: return L_ABOUT_FIRST_PERSON_Y;
    case SETTING_BYRD_INVERT:      return L_ABOUT_BYRD_Y;
    case SETTING_SPARX_INVERT:     return L_ABOUT_SPARX_Y;
    case SETTING_SKIP_SCENES:      return L_ABOUT_SCENES;
#define PART(name, text) case SETTING_STYLE_##name: return L_ABOUT_STYLE_##name;
    STYLE_PARTS(PART)
    case SETTING_STYLE:            return L_ABOUT_AWAKENED;
    case SETTING_WIDE_MENUS:       return L_ABOUT_WIDE_MENUS;
    case SETTING_SKIP_INTRO:       return L_ABOUT_INTRO;
    case SETTING_CONTINUOUS_BREATH: return L_ABOUT_BREATH;
    case SETTING_FRAME_RATE:       return L_ABOUT_RATE;
    default:                       return LAUNCHER_TEXT_COUNT;
    }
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
