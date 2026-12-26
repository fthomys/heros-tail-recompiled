#ifndef HEROS_TAIL_SETTINGS_H
#define HEROS_TAIL_SETTINGS_H

#include "keys.h"
#include "pads.h"

/* What the player can change, kept in settings.ini in the user folder. Each can
 * be read and changed at any time on any thread. */

typedef enum {
    SETTING_WINDOW_SIZE,        /* times 640x480 */
    SETTING_FULLSCREEN,         /* DisplayKind */
    SETTING_RENDER_SCALE,       /* times 640x480, 0: as large as the window */
    SETTING_ANTI_ALIASING,      /* samples a pixel */
    SETTING_ANISOTROPY,
    SETTING_TEXTURE_PACKS,      /* 0 none, 1 all, else the key of one, see packs.h */
    SETTING_WRITE_TEXTURES,     /* what the game draws as PNG files, to make packs from */
    SETTING_GRAPHICS,           /* 0: what suits the system, 1: Vulkan, 2: Direct3D 12 */
    SETTING_VSYNC,              /* 1 a picture waits for the screen, 0 it is shown at once and may tear */
    SETTING_SOUND_MODE,         /* SoundMode */
    SETTING_LANGUAGE,           /* Language, of the launcher and the game */
    SETTING_DISC,               /* played last. 0: none yet, then as in discs[] */
    SETTING_LOG_LEVEL,          /* LogLevel in log.h: what the launcher's log keeps */
    SETTING_BUTTON_PICTURES,    /* 0: those of the controller in use, else a ButtonKind and 1 */
    SETTING_SHOULDER_BUTTONS,   /* the game's L and R are LB and RB, and not the triggers as on the Xbox */
    SETTING_MOUSE_CAMERA,       /* the mouse turns the camera */
    SETTING_MOUSE_SPEED,        /* percent */
    SETTING_MOUSE_INVERT,       /* mouse forwards looks down */
    SETTING_CAMERA_RETURN,      /* seconds without the mouse until the game turns the camera again, 0: never */
    SETTING_CHARGE_CAMERA,      /* the mouse turns the camera during a charge too, which the game does not allow */
    SETTING_SKIP_INTRO,         /* straight to the title, without logos and legal text */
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

/* Borderless is a window as large as the screen, full screen has the screen for itself. */
typedef enum { DISPLAY_WINDOW, DISPLAY_BORDERLESS, DISPLAY_FULLSCREEN } DisplayKind;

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
