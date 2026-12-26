#ifndef HEROS_TAIL_LAUNCHER_SCREENS_H
#define HEROS_TAIL_LAUNCHER_SCREENS_H

#include <stdbool.h>

#include "boxes.h"
#include "texts.h"

/* The pages of the launcher. launcher.c shows one at a time, over the valley. */
typedef enum { SCREEN_MAIN, SCREEN_DISCS, SCREEN_SAVES, SCREEN_SETTINGS, SCREEN_TEXTURES, SCREEN_TOOLS, SCREENS } Screen;

void screen_open(Screen screen);

/* Both show what went wrong when they fail. Without an image the disc is translated again. */
void play_disc(int disc);
void prepare_disc(const char *image, int disc);
/* Asks for a disc image, which is then prepared. */
void ask_for_image(void);

/* The box that says what went wrong, with this text. */
void show_fault(LauncherText text);

/* The file dialog, whose answer comes later: false until then. `kinds` are endings as SDL takes them, NULL for any. */
void ask_for_file(LauncherText name, const char *kinds);
bool file_answered(char *path, size_t size);
/* With whatever the system has for a folder, a file or an address. */
void show_path(const char *path);
void show_page(const char *address);

/* The pages in files of their own; what is to be done when one of them comes. */
void settings_page_open(void);
void draw_settings(void);
void saves_page_open(void);
void draw_saves(void);
void textures_page_open(void);
void draw_textures(void);
/* Percent of the remaster, -1 while there is none. */
int textures_progress(void);
/* Before the program ends. */
void textures_page_close(void);

#endif
