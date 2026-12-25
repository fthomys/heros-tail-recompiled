#include "button_pictures.h"

#include "gamepads.h"
#include "recomp_types.h"
#include "settings.h"

enum { ROWS = 10, ROW = 20, LETTER = 0, PICTURE = 4, WIDTH = 12, HEIGHT = 16 };
enum { PANEL_PICTURE = 0x06000000 };

typedef struct { char letter; uint8_t picture[BUTTONS_KINDS]; } Row;

/* By where a button is on the controller. Black and white are the shoulder buttons of today's. What a console has
 * no picture for stays as on the Xbox. */
static const Row rows[] = {
    { 'A', { [BUTTONS_XBOX] = 0x64, [BUTTONS_PLAYSTATION] = 0x5D, [BUTTONS_GAMECUBE] = 0x75 } },
    { 'B', { [BUTTONS_XBOX] = 0x65, [BUTTONS_PLAYSTATION] = 0x5C, [BUTTONS_GAMECUBE] = 0x79 } },
    { 'E', { [BUTTONS_XBOX] = 0x65, [BUTTONS_PLAYSTATION] = 0x5C, [BUTTONS_GAMECUBE] = 0x79 } },
    { 'X', { [BUTTONS_XBOX] = 0x68, [BUTTONS_PLAYSTATION] = 0x62, [BUTTONS_GAMECUBE] = 0x76 } },
    { 'Y', { [BUTTONS_XBOX] = 0x69, [BUTTONS_PLAYSTATION] = 0x63, [BUTTONS_GAMECUBE] = 0x7A } },
    { 'L', { [BUTTONS_XBOX] = 0x66, [BUTTONS_PLAYSTATION] = 0x5F, [BUTTONS_GAMECUBE] = 0x77 } },
    { 'R', { [BUTTONS_XBOX] = 0x67, [BUTTONS_PLAYSTATION] = 0x61, [BUTTONS_GAMECUBE] = 0x78 } },
    { 'K', { [BUTTONS_XBOX] = 0x7E, [BUTTONS_PLAYSTATION] = 0x5E, [BUTTONS_GAMECUBE] = 0x7E } },
    { 'W', { [BUTTONS_XBOX] = 0x7F, [BUTTONS_PLAYSTATION] = 0x60, [BUTTONS_GAMECUBE] = 0x7B } },
};

static ButtonKind kind_now(void)
{
    const int chosen = setting(SETTING_BUTTON_PICTURES);

    return chosen ? (ButtonKind)(chosen - 1) : gamepads_buttons();
}

void button_pictures_choose(uint32_t table)
{
    static int shown = BUTTONS_XBOX;
    const ButtonKind kind = kind_now();

    if ((int)kind == shown)
        return;
    shown = kind;
    for (uint32_t at = table; at < table + ROWS * ROW; at += ROW)
        for (size_t i = 0; i < sizeof rows / sizeof *rows; i++)
            if (MEM32(at + LETTER) == (uint32_t)rows[i].letter)
                MEM32(at + PICTURE) = PANEL_PICTURE | rows[i].picture[kind];
}
