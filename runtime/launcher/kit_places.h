#ifndef HEROS_TAIL_KIT_PLACES_H
#define HEROS_TAIL_KIT_PLACES_H

/* Written by tools/launcher_art.py: the parts of the menus and where each is in kit.jpg, in pixels of the
 * stage: left, top, width, height. */
typedef enum {
    KIT_EMBLEM,
    KIT_RING,
    KIT_PLATE,
    KIT_BUTTON,
    KIT_TOGGLE_ON,
    KIT_TOGGLE_OFF,
    KIT_ARROW,
    KIT_DOT_ON,
    KIT_DOT_OFF,
    KIT_CORNER,
    KIT_KEY,
    KIT_WIDE_KEY,
    KIT_ROUND,
    KIT_BUMPER,
    KIT_TRIGGER,
    KIT_BAR,
    KIT_NEST,
    KIT_EGG_WHOLE,
    KIT_EGG_CRACKED,
    KIT_EGG_OPEN,
    KIT_GEM_0,
    KIT_GEM_1,
    KIT_GEM_2,
    KIT_GEM_3,
    KIT_GEM_4,
    KIT_GEM_5,
    KIT_GEM_6,
    KIT_GEM_7,
    KIT_GEM_8,
    KIT_GEM_9,
    KIT_GEM_10,
    KIT_GEM_11,
    KIT_ICON_PLAY,
    KIT_ICON_DISCS,
    KIT_ICON_SAVES,
    KIT_ICON_SETTINGS,
    KIT_ICON_TEXTURES,
    KIT_ICON_TOOLS,
    KIT_ICON_QUIT,
    KIT_ICON_DISPLAY,
    KIT_ICON_GRAPHICS,
    KIT_ICON_SOUND,
    KIT_ICON_CONTROLS,
    KIT_ICON_KEYS,
    KIT_ICON_PAD,
    KIT_ICON_STAR,
    KIT_ICON_SYSTEM,
    KIT_ICON_FOLDER,
    KIT_ICON_LOG,
    KIT_ICON_PLUS,
    KIT_ICON_CROSS,
    KIT_ICON_BACK,
    KIT_STONE,
    KIT_STONE_LIGHT,
    KIT_SMALL_STONE,
    KIT_SMALL_STONE_LIGHT,
    KIT_PARTS
} KitPart;

#define KIT_W 1500
#define KIT_H 1290
#define KIT_PLACES { \
    { 0, 0, 860, 570 }, \
    { 870, 0, 200, 200 }, \
    { 870, 210, 420, 92 }, \
    { 870, 312, 420, 92 }, \
    { 1300, 210, 120, 60 }, \
    { 1300, 280, 120, 60 }, \
    { 1300, 350, 60, 60 }, \
    { 1370, 350, 30, 34 }, \
    { 1410, 350, 30, 34 }, \
    { 1080, 0, 130, 130 }, \
    { 1220, 0, 72, 72 }, \
    { 1300, 0, 180, 72 }, \
    { 1220, 82, 64, 64 }, \
    { 1300, 82, 100, 64 }, \
    { 1410, 82, 72, 72 }, \
    { 870, 414, 560, 48 }, \
    { 1080, 140, 130, 64 }, \
    { 870, 470, 100, 120 }, \
    { 980, 470, 100, 120 }, \
    { 1090, 470, 100, 120 }, \
    { 10, 580, 60, 72 }, \
    { 80, 580, 60, 72 }, \
    { 150, 580, 60, 72 }, \
    { 220, 580, 60, 72 }, \
    { 290, 580, 60, 72 }, \
    { 360, 580, 60, 72 }, \
    { 430, 580, 60, 72 }, \
    { 500, 580, 60, 72 }, \
    { 570, 580, 60, 72 }, \
    { 640, 580, 60, 72 }, \
    { 710, 580, 60, 72 }, \
    { 780, 580, 60, 72 }, \
    { 10, 670, 100, 100 }, \
    { 120, 670, 100, 100 }, \
    { 230, 670, 100, 100 }, \
    { 340, 670, 100, 100 }, \
    { 450, 670, 100, 100 }, \
    { 560, 670, 100, 100 }, \
    { 670, 670, 100, 100 }, \
    { 780, 670, 100, 100 }, \
    { 890, 670, 100, 100 }, \
    { 1000, 670, 100, 100 }, \
    { 10, 780, 100, 100 }, \
    { 120, 780, 100, 100 }, \
    { 230, 780, 100, 100 }, \
    { 340, 780, 100, 100 }, \
    { 450, 780, 100, 100 }, \
    { 560, 780, 100, 100 }, \
    { 670, 780, 100, 100 }, \
    { 780, 780, 100, 100 }, \
    { 890, 780, 100, 100 }, \
    { 1000, 780, 100, 100 }, \
    { 10, 890, 390, 390 }, \
    { 410, 890, 390, 390 }, \
    { 1200, 470, 200, 170 }, \
    { 1200, 650, 200, 170 }, \
}

#endif
