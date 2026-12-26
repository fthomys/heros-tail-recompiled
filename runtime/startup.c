#include "startup.h"

#include "engine.h"
#include "recomp_types.h"
#include "settings.h"

enum { SEQUENCE_PART = 0x7C, SEQUENCE_PARTS = 0x8C, NOTICE_FRAMES = 0x2D8 };

/* The last part has to come: the game goes on when that one ends. */
void startup_sequence(void)
{
    if (setting(SETTING_SKIP_INTRO) && engine_is(g_ecx, "BootupTitleSequence"))
        MEM32(g_ecx + SEQUENCE_PART) = MEM32(g_ecx + SEQUENCE_PARTS) - 1;
}

void startup_notice(void)
{
    if (setting(SETTING_SKIP_INTRO) && MEM32(g_ecx + NOTICE_FRAMES) > 1)
        MEM32(g_ecx + NOTICE_FRAMES) = 1;
}
