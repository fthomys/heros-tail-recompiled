#ifndef HEROS_TAIL_SETTINGS_H
#define HEROS_TAIL_SETTINGS_H

#include <stdbool.h>

#include "keys.h"
#include "pads.h"
#include "style_parts.h"

/* What the player can change, kept in settings.ini in the user folder. Each can
 * be read and changed at any time on any thread. */

typedef enum {
    SETTING_WINDOW_SIZE,        /* times 640x480 */
    SETTING_FULLSCREEN,         /* DisplayKind */
    SETTING_WIDESCREEN,         /* the picture fills a window wider than 4:3 and shows more of the world */
    SETTING_RENDER_SCALE,       /* times 640x480, 0: as large as the window */
    SETTING_ANTI_ALIASING,      /* samples a pixel */
    SETTING_ANISOTROPY,
    SETTING_TEXTURE_PACKS,      /* 0 none, 1 all, else the key of one, see packs.h */
    SETTING_STYLE,              /* Style in style.h, and behind it how strong each part is in the player's own */
#define PART(name, text) SETTING_STYLE_##name,
    STYLE_PARTS(PART)
#undef PART
    SETTING_STYLE_ASKED,        /* somebody has chosen the style, or was asked to */
    SETTING_WRITE_TEXTURES,     /* what the game draws as PNG files, to make packs from */
    SETTING_GRAPHICS,           /* 0: what suits the system, 1: Vulkan, 2: Direct3D 12 */
    SETTING_VSYNC,              /* 1 a picture waits for the screen, 0 it is shown at once and may tear */
    SETTING_SOUND_MODE,         /* SoundMode */
    SETTING_LAUNCHER_VOLUME,    /* percent, for the launcher alone */
    SETTING_LANGUAGE,           /* Language, of the launcher and the game */
    SETTING_DISC,               /* played last. 0: none yet, then as in discs[] */
    SETTING_UPDATES,            /* UpdateChannel in launcher/update.h */
    SETTING_DISCORD,            /* the game on the player's Discord profile */
    SETTING_LOG_LEVEL,          /* LogLevel in log.h: what the launcher's log keeps */
    SETTING_BUTTON_PICTURES,    /* 0: those of the controller in use, else a ButtonKind and 1 */
    SETTING_BUTTON_STYLE,       /* 0: Kenney's keys and buttons, 1: those of the disc and what is drawn to match them */
    SETTING_SHOULDER_BUTTONS,   /* the game's L and R are LB and RB, and not the triggers as on the Xbox */
    SETTING_MOUSE_CAMERA,       /* the mouse turns the camera */
    SETTING_MOUSE_SPEED,        /* percent */
    SETTING_MOUSE_INVERT,       /* mouse forwards looks down */
    SETTING_OWN_POINTER,        /* our mouse pointer, not the system's */
    SETTING_STICK_INVERT,       /* the right stick turns the camera the other way */
    SETTING_TOUCHPAD_LEFT,      /* TouchpadUse, of a controller with a touchpad for each thumb */
    SETTING_TOUCHPAD_RIGHT,
    SETTING_TOUCHPAD_SPEED,     /* percent, for the camera and for aiming */
    SETTING_TOUCHPAD_AIM_SPEED,
    SETTING_TOUCHPAD_INVERT_X,  /* a thumb turns the camera the other way than the right stick of the original */
    SETTING_TOUCHPAD_INVERT_Y,  /* a thumb that goes up looks down */
    SETTING_CAMERA_RETURN,      /* seconds without the mouse until the game turns the camera again, 0: never */
    SETTING_MUSIC_VOLUME,       /* percent, and from here on what the game's own options change (game_options.h) */
    SETTING_EFFECTS_VOLUME,
    SETTING_VIBRATION,
    SETTING_ACTIVE_CAMERA,      /* the camera goes behind the figure by itself */
    SETTING_FIRST_PERSON_INVERT,    /* up and down are changed over through a figure's eyes, */
    SETTING_BYRD_INVERT,        /* as Sgt. Byrd */
    SETTING_SPARX_INVERT,       /* and as Sparx */
    SETTING_CHARGE_CAMERA,      /* the mouse turns the camera during a charge too, which the game does not allow */
    SETTING_SMOOTH_MENUS,       /* small pictures and letters get smooth edges when they are drawn larger */
    SETTING_REPAIR_TEXTURES,    /* what the original draws scrambled is put right */
    SETTING_VOLUME_PERCENT,     /* a number beside the bars of the volumes in the game's options */
    SETTING_SKIP_SCENES,        /* holding B skips films and scenes */
    SETTING_CONTINUOUS_BREATH,  /* Spyro breathes on while the button is held */
    SETTING_WIDE_MENUS,         /* the game's pages use a wide picture, and its display goes to the edges */
    SETTING_COLLECT_GEMS,       /* a cheat: every gem there is flies to the figure */
    SETTING_SKIP_INTRO,         /* straight to the title, without logos and legal text */
    SETTING_PROFILE,            /* Profile in profiles.h */
    SETTING_RATE_DISPLAY,       /* RateDisplay in rate_display.h */
    SETTING_STEADY,             /* automatic graphics go down when the card does not keep up */
    SETTING_MEASURE_NEXT,       /* the computer is measured before the next game, for a program that starts games */
    SETTING_AUTO_SCALE,         /* what was measured for them, 0 before that */
    SETTING_AUTO_ANTI_ALIASING,
    SETTING_AUTO_FRAME_RATE,
    SETTING_AWAKENED_SCALE,     /* the same with a style of ours, in this order too */
    SETTING_AWAKENED_ANTI_ALIASING,
    SETTING_AWAKENED_FRAME_RATE,
    SETTING_FRAME_RATE,         /* frames a second, 0 for the disc's 50 or 60, FRAME_RATE_UNLIMITED for as many as there can be */
    SETTING_KEYS,               /* two for each KeyAct */
    SETTING_PADS = SETTING_KEYS + 2 * KEYS,     /* one for each PadAct */
    SETTINGS = SETTING_PADS + PADS
} SettingId;

/* -1 when there is none with this name. */
int settings_find(const char *name);
int setting_allows(SettingId id, int value);
int setting(SettingId id);
/* What it is without the player's choice. */
int setting_default(SettingId id);

/* Reads the file. What setting_override() has set stays. */
void settings_load(const char *folder);
/* For this run only. */
void setting_override(SettingId id, int value);
/* For good. Values that are not allowed are ignored. */
void setting_change(SettingId id, int value);
/* Whether the file has it. One from before there was such a setting does not. */
bool setting_is_known(SettingId id);
/* The player's choice from somewhere else, for one that is not known yet. It goes into the file with the next change. */
void setting_adopt(SettingId id, int value);
/* Widescreen is on by default where the screen is wider than the Xbox's picture. On the main thread, once SDL has the screens. */
void settings_use_screen(void);

/* Borderless is a window as large as the screen, full screen has the screen for itself. */
typedef enum { DISPLAY_WINDOW, DISPLAY_BORDERLESS, DISPLAY_FULLSCREEN } DisplayKind;

typedef enum { TOUCHPAD_OFF, TOUCHPAD_CAMERA, TOUCHPAD_DPAD, TOUCHPAD_USES } TouchpadUse;

/* Automatic gives surround to a device with six channels or more, stereo to the rest. */
typedef enum { SOUND_AUTOMATIC, SOUND_STEREO, SOUND_SURROUND, SOUND_PRO_LOGIC, SOUND_MONO } SoundMode;

/* Automatic is the language of the computer, or English when the disc does not have it. */
typedef enum {
    LANGUAGE_AUTOMATIC, LANGUAGE_ENGLISH, LANGUAGE_GERMAN, LANGUAGE_FRENCH, LANGUAGE_SPANISH, LANGUAGE_ITALIAN,
    LANGUAGE_DUTCH, LANGUAGES
} Language;
Language setting_language(void);

/* SDL's name of the chosen graphics interface, or NULL to let the program choose. */
const char *setting_graphics(void);

/* All of them in one line of the log. */
void settings_print(void);

/* Grows with every change. */
int settings_revision(void);

#endif
