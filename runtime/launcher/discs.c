#include "discs.h"

#include <assert.h>

#include "screens.h"
#include "work.h"

static const DiscLook looks[] = {
    { L_EUROPE, L_ABOUT_EUROPE, { { 0.002f, 0.045f, 0.10f }, { 0.012f, 0.36f, 0.46f }, { 0.34f, 1.20f, 1.12f }, { 0.30f, 1, 0.85f } } },
    { L_USA, L_ABOUT_USA, { { 0.13f, 0.012f, 0.035f }, { 0.62f, 0.15f, 0.03f }, { 1.45f, 0.72f, 0.17f }, { 1, 0.62f, 0.18f } } }
};
static_assert(SDL_arraysize(looks) == DISCS, "every disc needs a name and its colours");

static const DiscLook unknown = {
    L_NEW_DISC, L_READ, { { 0.05f, 0.02f, 0.10f }, { 0.30f, 0.16f, 0.50f }, { 1.0f, 0.75f, 1.35f }, { 0.80f, 0.66f, 1 } }
};

/* The disc whose page is open, -1 for adding one. */
static int shown = -1;

const DiscLook *disc_look(int disc_number)
{
    return disc_number < 0 ? &unknown : &looks[disc_number];
}

static bool in_work(int disc_number)
{
    return work_is_preparing() && work_progress()->disc == disc_number;
}

int discs_owned(int owned[MOST_OWNED])
{
    int count = 0;

    for (int i = 0; i < DISCS; i++)
        if (work_ready(i) || in_work(i))
            owned[count++] = i;
    if (in_work(-1))
        owned[count++] = -1;
    return count;
}

void disc_stone(int disc_number, float x, float y, float scale, bool large, float light)
{
    const float *shine = disc_look(disc_number)->tint.shine;
    /* Without light the cuts in the stone stay dark. */
    SDL_FColor colour = { shine[0], shine[1], shine[2], light };

    ui_part(large ? KIT_STONE : KIT_SMALL_STONE, x, y, scale);
    if (light <= 0)
        return;
    ui_part_as(large ? KIT_STONE_LIGHT : KIT_SMALL_STONE_LIGHT, x, y, scale, 0, colour);
    colour.a *= 0.42f;
    ui_spot(x, y, (large ? 440 : 230) * scale, (large ? 430 : 190) * scale, colour, true);
    colour.a *= 0.8f;
    ui_spot(x, y, (large ? 210 : 104) * scale, (large ? 200 : 86) * scale, colour, true);
}

static void time_left(char *text, size_t size)
{
    const int seconds = work_progress()->seconds;

    if (seconds < 0)
        text[0] = 0;
    else
        SDL_snprintf(text, size, tr(seconds > 90 ? L_MINUTES : L_SECONDS), seconds > 90 ? (seconds + 30) / 60 : seconds);
}

void disc_step_text(char *text, size_t size)
{
    char left[60];

    time_left(left, sizeof left);
    SDL_snprintf(text, size, "%s%s%s", tr(work_step_text(work_progress()->step)), left[0] ? ", " : "", left);
}

int discs_page_show(int disc_number)
{
    int owned[MOST_OWNED];
    const int count = discs_owned(owned);
    int at = 0;

    shown = disc_number;
    while (at < count && owned[at] != disc_number)
        at++;
    return disc_number < 0 ? count - in_work(-1) : at;
}

enum { STONE_X = LINES_X + 205, STONE_Y = 556, TEXT_X = LINES_X + 470, TEXT_W = 700 };

static void draw_work(void)
{
    const WorkProgress *now = work_progress();
    char text[80];

    ui_ring(STONE_X, STONE_Y, 232, now->done);
    SDL_snprintf(text, sizeof text, "%d%%", (int)(100 * now->done));
    ui_text(FONT_TITLE, STONE_X, STONE_Y - 2, ALIGN_MIDDLE, INK_WHITE, text);
    ui_text_in(FONT_ROW, TEXT_X, 360, TEXT_W, ALIGN_LEFT, INK_GREEN, tr(work_step_text(now->step)));
    time_left(text, sizeof text);
    ui_text(FONT_TEXT, TEXT_X, 416, ALIGN_LEFT, INK_WHITE, text);
    ui_bar(TEXT_X + 330, 478, 660, now->done);
    if (box_button(TEXT_X + 210, 600, 420, tr(L_CANCEL)))
        work_cancel();
}

static void draw_adding(void)
{
    const bool busy = work_is_preparing();
    float used;

    disc_stone(-1, STONE_X, STONE_Y, 0.96f, true, 0);
    if (in_work(-1)) {
        draw_work();
        return;
    }
    ui_part(KIT_ICON_PLUS, STONE_X, STONE_Y, 1.15f);
    used = ui_paragraph(FONT_TEXT, TEXT_X, 330, TEXT_W, INK_WHITE, tr(busy ? L_IN_USE : L_HOW));
    if (!busy && box_button(TEXT_X + 290, 330 + used + 84, 580, tr(L_CHOOSE_IMAGE)))
        ask_for_image();
}

static void draw_disc(int disc_number)
{
    const bool ready = work_ready(disc_number);

    if (ready)
        ui_glow(STONE_X, STONE_Y, 470, 430, 0.8f);
    disc_stone(disc_number, STONE_X, STONE_Y, 0.96f, true, ready ? 1 : 0.15f + 0.6f * work_progress()->done);
    if (in_work(disc_number)) {
        draw_work();
        return;
    }
    ui_text(FONT_ROW, TEXT_X, 350, ALIGN_LEFT, INK_GREEN, tr(L_READY));
    ui_text_in(FONT_TEXT, TEXT_X, 402, TEXT_W, ALIGN_LEFT, INK_WHITE, tr(disc_look(disc_number)->about));
    if (box_button(TEXT_X + 250, 510, 500, tr(L_PLAY)))
        play_disc(disc_number);
    if (!work_is_preparing() && box_button(TEXT_X + 250, 616, 500, tr(L_AGAIN)))
        prepare_disc(NULL, disc_number);
}

void draw_discs(void)
{
    BoxTab tabs[MOST_OWNED + 1];
    SDL_FColor shines[MOST_OWNED];
    int owned[MOST_OWNED], count = discs_owned(owned), open;

    /* The one that is still being read is the page for adding one. */
    if (count && owned[count - 1] < 0)
        count--;
    /* It has a page of its own as soon as it is recognised. */
    if (shown < 0 && work_is_preparing())
        shown = work_progress()->disc;
    open = count;
    for (int i = 0; i < count; i++) {
        const DiscLook *look = disc_look(owned[i]);

        shines[i] = (SDL_FColor){ look->tint.shine[0], look->tint.shine[1], look->tint.shine[2], work_ready(owned[i]) ? 1 : 0.3f };
        tabs[i] = (BoxTab){ KIT_SMALL_STONE, tr(look->name), false, &shines[i] };
        if (owned[i] == shown)
            open = i;
    }
    tabs[count] = (BoxTab){ KIT_ICON_PLUS, tr(L_ADD_DISC), false, NULL };
    open = boxes_open(KIT_ICON_DISCS, tr(L_DISCS), tabs, count + 1, open, open < count ? tabs[open].text : tr(L_ADD_DISC));
    shown = open < count ? owned[open] : -1;
    if (shown < 0)
        draw_adding();
    else
        draw_disc(shown);
    boxes_close();
}
