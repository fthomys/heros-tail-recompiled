#include "screens.h"

#include <math.h>

#include "../gpu/texture_packs.h"
#include "../menu_texts.h"
#include "../packs.h"
#include "../settings.h"
#include "discs.h"
#include "pack_list.h"
#include "remaster.h"
#include "work.h"

/* The texture packs, the remaster, which makes one, and writing out the game's own. */
typedef enum { TAB_PACKS, TAB_REMASTER, TAB_ORIGINALS, TABS } Tab;
static int open_tab, model;
/* The pack that is to be deleted when somebody says so, -1 for none. */
static int doomed = -1;
static bool was_deleting;

static void look(void)
{
    pack_list_open(work_user_folder(), work_chosen() >= 0 ? work_disc_folder(work_chosen()) : NULL);
}

void textures_page_open(void)
{
    look();
}

static void open_folder(const char *name)
{
    char path[1200];

    SDL_snprintf(path, sizeof path, "%s/%s", work_user_folder(), name);
    SDL_CreateDirectory(path);
    show_path(path);
}

/* ---- packs ---- */

static void size_text(char *text, size_t size, const PackEntry *pack)
{
    const double megabytes = (double)pack->bytes / (1 << 20);

    if (!pack->counted)
        SDL_strlcpy(text, "...", size);
    else if (megabytes < 1024)
        SDL_snprintf(text, size, tr(L_PICTURES_MB), pack->pictures, SDL_max(1, (int)(megabytes + 0.5)));
    else
        SDL_snprintf(text, size, tr(L_PICTURES_GB), pack->pictures, (int)(megabytes / 1024), (int)(megabytes / 102.4) % 10);
}

static int entry_named(const char *name, PackEntry *pack)
{
    for (int i = 0; name && pack_list_get(i, pack); i++)
        if (!SDL_strcmp(pack->name, name))
            return i;
    return -1;
}

static void draw_packs(void)
{
    const int choices = packs_choices(), chosen = packs_choice();
    UiTouch touch;

    box_list_open(choices + 1 + (choices == 1), 0);
    for (int i = 0; i < choices; i++) {
        const char *name = packs_name(i);
        PackEntry pack = { 0 };
        const int number = entry_named(name, &pack);
        char size[80] = "", about[300];

        if (number >= 0)
            size_text(size, sizeof size, &pack);
        touch = box_line(box_list_line(i), i == chosen ? KIT_DOT_ON : KIT_DOT_OFF, name ? name : tr(i ? L_ALL_PACKS : L_NO_PACK), size,
                         i == chosen ? INK_GREEN : INK_FADED, false);
        if (touch.chosen)
            packs_choose(i);
        if (!touch.hot)
            continue;
        if (number >= 0) {
            SDL_snprintf(about, sizeof about, tr(pack.missing ? L_ABOUT_PACK_MISSING : L_ABOUT_ONE_PACK), pack.missing);
            box_about(about);
            box_removes();
            if (ui_key(SDLK_DELETE))
                doomed = number;
        } else {
            box_about(tr(i ? L_ABOUT_ALL_PACKS : L_ABOUT_NO_PACK));
        }
    }
    if (choices == 1)
        ui_text_in(FONT_TEXT, LINES_X + 80, box_list_line(1), LINES_W - 90, ALIGN_LEFT, INK_FADED, tr(L_NO_PACKS_YET));
    touch = box_line(box_list_line(choices + (choices == 1)), KIT_ICON_FOLDER, tr(L_OPEN_FOLDER), NULL, INK_WHITE, false);
    if (touch.hot)
        box_about(tr(L_ABOUT_PACKS_FOLDER));
    if (touch.chosen)
        open_folder("Texture packs");
    box_list_close();
}

static void draw_doom(void)
{
    enum { W = 980, H = 430 };
    PackEntry pack;
    char size[80];

    if (!pack_list_get(doomed, &pack)) {
        doomed = -1;
        return;
    }
    size_text(size, sizeof size, &pack);
    box_alone_open(W, H, EDGE_RED, KIT_ICON_TEXTURES, tr(L_DELETE));
    ui_text_in(FONT_ROW, W / 2, 128, W - 140, ALIGN_MIDDLE, INK_GOLD, pack.name);
    ui_text(FONT_TEXT, W / 2, 178, ALIGN_MIDDLE, INK_WHITE, size);
    ui_paragraph(FONT_TEXT, 80, 212, W - 160, INK_WHITE, tr(L_FOR_GOOD));
    if (box_button(W / 2 - 225, H - 84, 400, tr(L_CANCEL)) || ui_take_back()) {
        doomed = -1;
        box_alone_over();
    } else if (box_button(W / 2 + 225, H - 84, 400, tr(L_DELETE))) {
        if (setting(SETTING_TEXTURE_PACKS) == texture_pack_key(pack.name))
            packs_choose(0);
        pack_list_delete(doomed);
        was_deleting = true;
        doomed = -1;
        box_alone_over();
    }
    box_alone_close();
}

/* ---- the remaster ---- */

enum { VIEW_X = LINES_X + 212, VIEW_Y = 556, VIEW = 372, TEXT_X = LINES_X + 470, TEXT_W = 700 };

/* The texture that is looked at, as it was and as it is now, and since when. */
static struct { SDL_Texture *before, *after; float w, h; Uint64 since; } view;

static void drop_view(void)
{
    SDL_DestroyTexture(view.before);
    SDL_DestroyTexture(view.after);
    SDL_zero(view);
}

static void next_view(void)
{
    SDL_Surface *before, *after;
    float larger;

    if ((view.after && SDL_GetTicks() - view.since < 3400) || !remaster_look(&before, &after))
        return;
    drop_view();
    larger = (float)VIEW / SDL_max(after->w, after->h);
    view.w = after->w * larger;
    view.h = after->h * larger;
    view.before = ui_picture(before);
    view.after = ui_picture(after);
    view.since = SDL_GetTicks();
}

/* On the left as it was, on the right as it is now; the line between them wanders. */
static void draw_view(void)
{
    const float x = VIEW_X - view.w / 2, y = VIEW_Y - view.h / 2;
    const float share = 0.5f - 0.46f * cosf((SDL_GetTicks() - view.since) / 1000.0f * 1.85f), line = x + view.w * share;

    ui_box(x - 22, y - 22, view.w + 44, view.h + 44, EDGE_GREEN, 17);
    ui_picture_draw(view.before, x, y, view.w, view.h, 0, share);
    ui_picture_draw(view.after, x, y, view.w, view.h, share, 1);
    ui_line(line, y - 8, line, y + view.h + 8, 5, INK_GOLD);
    box_gem(line, y - 14, 0.62f);
}

/* Until there is something to see. */
static void draw_easel(float done)
{
    ui_spot(VIEW_X, VIEW_Y, 420, 400, (SDL_FColor){ 0.62f, 0.22f, 1, 0.5f }, true);
    if (done >= 0)
        ui_ring(VIEW_X, VIEW_Y, 260, done);
    ui_part(KIT_ICON_TEXTURES, VIEW_X, VIEW_Y, 1.5f);
}

static void minutes_text(char *text, size_t size, int seconds)
{
    SDL_snprintf(text, size, tr(seconds > 90 ? L_MINUTES : L_SECONDS), seconds > 90 ? (seconds + 30) / 60 : SDL_max(seconds, 1));
}

static void begin_test(void)
{
    remaster_test(model, work_user_folder(), work_disc_folder(work_chosen()));
}

static void draw_choice(void)
{
    static const LauncherText abouts[REMASTER_MODELS] = {
        [REMASTER_ULTRASHARP] = L_ABOUT_ULTRASHARP, [REMASTER_HDCUBE] = L_ABOUT_HDCUBE, [REMASTER_REMACRI] = L_ABOUT_REMACRI,
        [REMASTER_NOMOS] = L_ABOUT_NOMOS
    };
    const RemasterModel *about = &remaster_models[model];
    const int missing = remaster_missing(model, work_user_folder());
    const BoxChange change = box_value(LINES_Y + 36, tr(L_MODEL), about->name, model, REMASTER_MODELS, false);
    char text[300];
    float y = 384;

    draw_easel(-1);
    y += ui_paragraph(FONT_TEXT, TEXT_X, y, TEXT_W, INK_GOLD, tr(abouts[model])) + 10;
    y += ui_paragraph(FONT_TEXT, TEXT_X, y, TEXT_W, INK_WHITE, tr(L_REMASTER_HOW)) + 10;
    if (missing)
        SDL_snprintf(text, sizeof text, tr(L_WILL_LOAD), missing);
    else
        SDL_strlcpy(text, tr(L_ALL_LOADED), sizeof text);
    ui_paragraph(FONT_SMALL, TEXT_X, y, TEXT_W, INK_VIOLET, text);
    SDL_snprintf(text, sizeof text, tr(about->commercial ? L_MODEL_FROM : L_MODEL_NOT_SOLD), about->name, about->author, about->license);
    box_about(text);
    if (box_button(TEXT_X + 290, 746, 580, tr(missing ? L_LOAD_AND_TEST : L_TEST)))
        begin_test();
    if (change.step)
        model = (model + change.step + REMASTER_MODELS) % REMASTER_MODELS;
}

static void draw_ready(const RemasterReport *report)
{
    char text[300], time[80];

    draw_easel(-1);
    ui_text_in(FONT_ROW, TEXT_X, 350, TEXT_W, ALIGN_LEFT, INK_GREEN, tr(L_CARD_WORKS));
    ui_text_in(FONT_TEXT, TEXT_X, 402, TEXT_W, ALIGN_LEFT, INK_WHITE, report->card[0] ? report->card : tr(L_CARD));
    SDL_snprintf(time, sizeof time, tr(L_ABOUT_MINUTES), SDL_max(1, (report->seconds + 30) / 60));
    SDL_snprintf(text, sizeof text, tr(L_WORK_AHEAD), report->all, time);
    ui_paragraph(FONT_TEXT, TEXT_X, 444, TEXT_W, INK_WHITE, text);
    if (box_button(TEXT_X + 210, 640, 420, tr(L_BEGIN)))
        remaster_start();
    if (box_button(TEXT_X + 210, 736, 420, tr(L_CANCEL)))
        remaster_forget();
}

static void draw_remaster_work(RemasterState state, const RemasterReport *report)
{
    const LauncherText what = state == REMASTER_LOADING ? L_LOADING : state == REMASTER_UNPACKING ? L_UNPACKING
                              : state == REMASTER_TESTING ? L_TESTING : L_REMASTERING;
    const bool counts = state == REMASTER_LOADING || state == REMASTER_WORKING;
    const float done = counts && report->all ? SDL_min(1.0f, (float)report->done / report->all) : 0;
    char text[120];

    next_view();
    if (view.after && state == REMASTER_WORKING)
        draw_view();
    else
        draw_easel(counts ? done : 0.5f - 0.5f * cosf(ui_now() * 2));
    ui_text_in(FONT_ROW, TEXT_X, 360, TEXT_W, ALIGN_LEFT, INK_GREEN, tr(what));
    if (counts) {
        SDL_snprintf(text, sizeof text, tr(state == REMASTER_LOADING ? L_MEGABYTES : L_TEXTURES_DONE), report->done, report->all);
        ui_text(FONT_TEXT, TEXT_X, 416, ALIGN_LEFT, INK_WHITE, text);
        ui_bar(TEXT_X + 330, 478, 660, done);
    }
    if (state == REMASTER_WORKING && report->seconds >= 0) {
        minutes_text(text, sizeof text, report->seconds);
        ui_text(FONT_TEXT, TEXT_X, 532, ALIGN_LEFT, INK_WHITE, text);
    }
    if (state == REMASTER_WORKING)
        ui_paragraph(FONT_TEXT, TEXT_X, 560, TEXT_W, INK_VIOLET, tr(L_GOES_ON));
    if (box_button(TEXT_X + 210, 720, 420, tr(L_CANCEL)))
        remaster_cancel();
}

static void draw_problem(const RemasterReport *report)
{
    static const LauncherText problems[] = {
        [REMASTER_NO_SYSTEM] = L_NO_UPSCALER, [REMASTER_NO_NET] = L_NO_NET, [REMASTER_DAMAGED] = L_BAD_DOWNLOAD,
        [REMASTER_NOT_UNPACKED] = L_NOT_UNPACKED, [REMASTER_NO_SPACE] = L_NO_SPACE, [REMASTER_NO_CARD] = L_NO_CARD,
        [REMASTER_SOFTWARE_CARD] = L_SOFTWARE_CARD, [REMASTER_TOO_SLOW] = L_TOO_SLOW, [REMASTER_WRONG_PICTURE] = L_WRONG_PICTURE,
        [REMASTER_ENDED] = L_UPSCALER_ENDED, [REMASTER_NO_DISC] = L_DISC_UNREADABLE, [REMASTER_NOT_WRITTEN] = L_NOT_WRITTEN
    };
    float used;

    ui_part(KIT_ICON_CROSS, VIEW_X, VIEW_Y, 1.8f);
    ui_text(FONT_ROW, TEXT_X, 350, ALIGN_LEFT, INK_RED, tr(L_FAULT));
    used = ui_paragraph(FONT_TEXT, TEXT_X, 390, TEXT_W, INK_WHITE, tr(problems[report->problem]));
    if (report->detail[0])
        ui_paragraph(FONT_SMALL, TEXT_X, 402 + used, TEXT_W, INK_FADED, report->detail);
    if (report->problem != REMASTER_NO_SYSTEM && box_button(TEXT_X + 210, 640, 420, tr(L_TRY_AGAIN)))
        begin_test();
    if (box_button(TEXT_X + 210, 736, 420, tr(L_CLOSE)))
        remaster_forget();
}

static void draw_done(void)
{
    char text[200];

    if (view.after)
        draw_view();
    else
        draw_easel(1);
    ui_text(FONT_ROW, TEXT_X, 350, ALIGN_LEFT, INK_GREEN, tr(L_PACK_DONE));
    SDL_snprintf(text, sizeof text, tr(L_PACK_IS_ON), remaster_pack(model));
    ui_paragraph(FONT_TEXT, TEXT_X, 390, TEXT_W, INK_WHITE, text);
    if (box_button(TEXT_X + 210, 640, 420, tr(L_CLOSE))) {
        remaster_forget();
        drop_view();
        look();
    }
}

/* The new pack is the one that is drawn from now on. */
static void switch_on(void)
{
    look();
    for (int i = 0; i < packs_choices(); i++)
        if (packs_name(i) && !SDL_strcmp(packs_name(i), remaster_pack(model)))
            packs_choose(i);
}

static void draw_remaster(void)
{
    static RemasterState before;
    RemasterReport report;
    const RemasterState state = remaster_state(&report);
    const bool done = state == REMASTER_DONE || (state == REMASTER_READY && !report.all);

    if (state != before && done)
        switch_on();
    before = state;
    if (work_chosen() < 0 && !remaster_working()) {
        draw_easel(-1);
        ui_paragraph(FONT_TEXT, TEXT_X, 350, TEXT_W, INK_WHITE, tr(L_NEEDS_DISC));
        if (box_button(TEXT_X + 250, 520, 500, tr(L_DISCS)))
            screen_open(SCREEN_DISCS);
    } else if (remaster_working()) {
        draw_remaster_work(state, &report);
    } else if (done) {
        draw_done();
    } else if (state == REMASTER_READY) {
        draw_ready(&report);
    } else if (state == REMASTER_FAILED) {
        draw_problem(&report);
    } else {
        draw_choice();
    }
}

/* ---- the game's own ---- */

static struct { SDL_Thread *thread; SDL_AtomicInt done, total, runs, written; char game[1200], user[1100]; } writing;

static int SDLCALL write_all(void *unused)
{
    (void)unused;
    SDL_SetAtomicInt(&writing.written, texture_packs_write_all(writing.game, writing.user, &writing.done, &writing.total));
    SDL_SetAtomicInt(&writing.runs, 0);
    return 0;
}

static void begin_writing(void)
{
    SDL_WaitThread(writing.thread, NULL);
    SDL_strlcpy(writing.game, work_disc_folder(work_chosen()), sizeof writing.game);
    SDL_strlcpy(writing.user, work_user_folder(), sizeof writing.user);
    SDL_SetAtomicInt(&writing.done, 0);
    SDL_SetAtomicInt(&writing.total, 0);
    SDL_SetAtomicInt(&writing.runs, 1);
    writing.thread = SDL_CreateThread(write_all, "write textures", NULL);
    if (!writing.thread)
        SDL_SetAtomicInt(&writing.runs, 0);
}

static void draw_originals(void)
{
    const bool runs = SDL_GetAtomicInt(&writing.runs) != 0, on = setting(SETTING_WRITE_TEXTURES) != 0;
    const int total = SDL_GetAtomicInt(&writing.total);
    BoxChange change;
    UiTouch touch;
    char text[40] = "";

    if (runs)
        SDL_snprintf(text, sizeof text, "%d%%", total ? 100 * SDL_GetAtomicInt(&writing.done) / total : 0);
    else if (writing.thread)
        SDL_strlcpy(text, tr(SDL_GetAtomicInt(&writing.written) < 0 ? L_FAULT : L_FINISHED), sizeof text);
    box_list_open(3, 0);
    touch = box_line(box_list_line(0), KIT_ICON_TEXTURES, tr(L_WRITE_ALL), text, SDL_GetAtomicInt(&writing.written) < 0 ? INK_RED : INK_GREEN,
                     runs || work_chosen() < 0);
    if (touch.hot)
        box_about(tr(L_ABOUT_WRITE_ALL));
    if (touch.chosen)
        begin_writing();
    touch = box_line(box_list_line(1), KIT_ICON_FOLDER, tr(L_OPEN_FOLDER), NULL, INK_WHITE, false);
    if (touch.hot)
        box_about(tr(L_ABOUT_ORIGINALS));
    if (touch.chosen)
        open_folder("Textures of the game");
    change = box_switch(box_list_line(2), tr(L_WRITE_PLAYING), menu_text(on ? T_ON : T_OFF, setting_language()), on, false);
    if (change.hot)
        box_about(tr(L_ABOUT_WRITE_PLAYING));
    if (change.step)
        setting_change(SETTING_WRITE_TEXTURES, !on);
    box_list_close();
}

/* ---- */

int textures_progress(void)
{
    RemasterReport report;

    if (remaster_state(&report) != REMASTER_WORKING || !report.all)
        return -1;
    return 100 * report.done / report.all;
}

void textures_page_close(void)
{
    remaster_close();
    pack_list_close();
    SDL_WaitThread(writing.thread, NULL);
    drop_view();
}

void draw_textures(void)
{
    const BoxTab tabs[TABS] = {
        { KIT_ICON_TEXTURES, tr(L_PACKS), false, NULL }, { KIT_ICON_STAR, tr(L_REMASTER), false, NULL }, { KIT_ICON_FOLDER, tr(L_ORIGINALS), false, NULL }
    };

    if (was_deleting && !pack_list_deleting()) {
        was_deleting = false;
        if (!pack_list_deleted())
            show_fault(L_NOT_DELETED);
        look();
    }
    if (doomed >= 0)
        ui_disabled(true);
    open_tab = boxes_open(KIT_ICON_TEXTURES, tr(L_TEXTURES), tabs, TABS, open_tab, tabs[open_tab].text);
    if (open_tab == TAB_PACKS)
        draw_packs();
    else if (open_tab == TAB_REMASTER)
        draw_remaster();
    else
        draw_originals();
    boxes_close();
    if (doomed >= 0) {
        ui_disabled(false);
        draw_doom();
    }
}
