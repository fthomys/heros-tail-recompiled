#include "screens.h"

#include "../saves.h"
#include "../settings.h"
#include "work.h"

/* A tab for each place, what is in it, and what was saved over there. */

enum { MOST_BACKUPS = 60 };
static struct {
    bool used;
    SavedGame game, backups[MOST_BACKUPS];
    int count;
} places[SAVE_PLACES];
static int open_place;

/* What stands in the box in front of the page: whether a backup is brought back, which game of a file is meant, whether
 * it may take the place of another one. */
static struct {
    enum { ASKS_NOTHING, ASKS_BACK, ASKS_WHICH, ASKS_REPLACE } what;
    SavedGame games[SAVE_PLACES];
    int numbers[SAVE_PLACES], count, chosen;
    char path[2048];
} question;
static bool wants_file;

static void look(void)
{
    for (int i = 0; i < SAVE_PLACES; i++) {
        places[i].used = saves_look(i, &places[i].game);
        places[i].count = saves_backups(i, places[i].backups, MOST_BACKUPS);
    }
}

void saves_page_open(void)
{
    saves_open(work_user_folder());
    look();
}

/* As the language of the launcher writes it; English is written in more than one way, so there the computer decides. */
static void date_text(SDL_Time time, bool with_clock, char *text, size_t size)
{
    static const char marks[LANGUAGES] = { [LANGUAGE_GERMAN] = '.', [LANGUAGE_DUTCH] = '-' };
    const Language language = setting_language();
    const char mark = marks[language] ? marks[language] : '/';
    SDL_DateTime at = { 0 };
    SDL_DateFormat days = SDL_DATE_FORMAT_YYYYMMDD;
    SDL_TimeFormat hours = SDL_TIME_FORMAT_24HR;
    size_t used;

    SDL_GetDateTimeLocalePreferences(&days, &hours);
    SDL_TimeToDateTime(time, &at, true);
    if (language != LANGUAGE_ENGLISH)
        days = SDL_DATE_FORMAT_DDMMYYYY;
    used = (size_t)(days == SDL_DATE_FORMAT_DDMMYYYY ? SDL_snprintf(text, size, "%d%c%d%c%d", at.day, mark, at.month, mark, at.year)
                    : days == SDL_DATE_FORMAT_MMDDYYYY ? SDL_snprintf(text, size, "%d/%d/%d", at.month, at.day, at.year)
                    : SDL_snprintf(text, size, "%04d-%02d-%02d", at.year, at.month, at.day));
    if (with_clock && hours == SDL_TIME_FORMAT_12HR)
        SDL_snprintf(text + used, size - used, ", %d:%02d %s", (at.hour + 11) % 12 + 1, at.minute, at.hour < 12 ? "am" : "pm");
    else if (with_clock)
        SDL_snprintf(text + used, size - used, ", %d:%02d", at.hour, at.minute);
}

static void played_text(const SavedGame *game, char *text, size_t size)
{
    SDL_snprintf(text, size, tr(L_HOURS), game->seconds / 3600, game->seconds / 60 % 60);
}

static const char *title_of(const SavedGame *game)
{
    return game->title[0] ? game->title : tr(L_IMPORTED);
}

static void ask(int what)
{
    question.what = what;
}

static void answer(void)
{
    question.what = ASKS_NOTHING;
    box_alone_over();
}

static void take(void)
{
    if (!saves_take(question.path, question.numbers[question.chosen], open_place))
        show_fault(L_NOT_WRITTEN);
    look();
}

/* A game of the file was chosen, or there is only one. */
static void take_or_ask(int number)
{
    question.chosen = number;
    if (places[open_place].used)
        ask(ASKS_REPLACE);
    else
        take();
}

static void take_file(void)
{
    if (!wants_file || !file_answered(question.path, sizeof question.path))
        return;
    wants_file = false;
    question.count = saves_in_file(question.path, question.games, question.numbers);
    if (!question.count)
        show_fault(L_NO_GAME_HERE);
    else if (question.count == 1)
        take_or_ask(0);
    else
        ask(ASKS_WHICH);
}

static void draw_fact(float y, LauncherText name, const char *value)
{
    enum { X = LINES_X + 236 };
    const float w = ui_text(FONT_TEXT, X, y, ALIGN_LEFT, INK_VIOLET, tr(name));

    ui_text(FONT_TEXT, X + SDL_max(w + 24, 210.0f), y, ALIGN_LEFT, INK_WHITE, value);
}

/* The hatchling's egg is open where somebody plays. */
static void draw_place(int number)
{
    enum { X = LINES_X + 100, Y = 380 };
    const SavedGame *game = &places[number].game;
    char text[80];

    ui_spot(X, Y + 76, 260, 70, (SDL_FColor){ 0, 0, 0, 0.7f }, false);
    if (places[number].used)
        ui_glow(X, Y, 210, 170, 0.7f);
    ui_part(places[number].used ? KIT_EGG_OPEN : KIT_EGG_WHOLE, X, Y, 1.42f);
    if (!places[number].used) {
        ui_paragraph(FONT_TEXT, X + 136, 334, LINES_W - 260, INK_WHITE, tr(L_ABOUT_EMPTY));
        return;
    }
    played_text(game, text, sizeof text);
    draw_fact(330, L_PLAYED, text);
    date_text(game->saved, true, text, sizeof text);
    draw_fact(380, L_SAVED, text);
    if (game->month) {
        SDL_DateTime at = { .year = game->year, .month = game->month, .day = game->day, .hour = 12 };
        SDL_Time begun = 0;

        if (SDL_DateTimeToTime(&at, &begun)) {
            date_text(begun, false, text, sizeof text);
            draw_fact(430, L_BEGUN, text);
        }
    }
}

static void draw_list(int number)
{
    const int count = places[number].count;
    UiTouch touch;

    box_list_open(3 + SDL_max(count, 1), 196);
    touch = box_line(box_list_line(0), KIT_ICON_PLUS, tr(L_IMPORT), NULL, INK_WHITE, false);
    if (touch.hot)
        box_about(tr(L_ABOUT_IMPORT));
    if (touch.chosen) {
        wants_file = true;
        ask_for_file(L_SAVES, NULL);
    }
    touch = box_line(box_list_line(1), KIT_ICON_FOLDER, tr(L_OPEN_FOLDER), NULL, INK_WHITE, false);
    if (touch.hot)
        box_about(tr(L_ABOUT_SAVES_FOLDER));
    if (touch.chosen) {
        SDL_CreateDirectory(saves_folder());
        show_path(saves_folder());
    }
    box_heading(box_list_line(2), tr(L_EARLIER));
    if (!count)
        ui_text_in(FONT_TEXT, LINES_X + 14, box_list_line(3), LINES_W - 20, ALIGN_LEFT, INK_FADED, tr(L_NO_EARLIER));
    for (int i = 0; i < count; i++) {
        const SavedGame *game = &places[number].backups[i];
        char when[80], what[200], played[60];

        date_text(game->replaced, true, when, sizeof when);
        played_text(game, played, sizeof played);
        SDL_snprintf(what, sizeof what, "%s, %s", title_of(game), played);
        touch = box_line(box_list_line(3 + i), KIT_ICON_BACK, when, what, INK_GOLD, false);
        if (touch.hot)
            box_about(tr(L_ABOUT_EARLIER));
        if (touch.chosen) {
            question.games[0] = *game;
            ask(ASKS_BACK);
        }
    }
    box_list_close();
}

/* Bringing a backup back, or an import where there is a game already. */
static void draw_question(void)
{
    enum { W = 980, H = 430 };
    const bool back = question.what == ASKS_BACK;
    const SavedGame *game = &question.games[back ? 0 : question.chosen];
    char text[200], played[60];

    played_text(game, played, sizeof played);
    SDL_snprintf(text, sizeof text, "%s, %s", title_of(game), played);
    box_alone_open(W, H, EDGE_VIOLET, KIT_ICON_SAVES, tr(back ? L_BRING_BACK : L_REPLACE));
    ui_text_in(FONT_ROW, W / 2, 128, W - 140, ALIGN_MIDDLE, INK_GOLD, text);
    if (places[open_place].used)
        ui_paragraph(FONT_TEXT, 80, 178, W - 160, INK_WHITE, tr(L_PLACE_TAKEN));
    if (box_button(W / 2 - 225, H - 84, 400, tr(L_CANCEL)) || ui_take_back()) {
        answer();
    } else if (box_button(W / 2 + 225, H - 84, 400, tr(back ? L_BRING_BACK : L_REPLACE))) {
        answer();
        if (!back)
            take();
        else if (!saves_restore(open_place, game))
            show_fault(L_NOT_WRITTEN);
        look();
    }
    box_alone_close();
}

static void draw_which(void)
{
    enum { W = 980, H = 520 };

    box_alone_open(W, H, EDGE_VIOLET, KIT_ICON_SAVES, tr(L_WHICH_GAME));
    for (int i = 0; i < question.count; i++) {
        char text[200], played[60];

        played_text(&question.games[i], played, sizeof played);
        SDL_snprintf(text, sizeof text, "%d: %s, %s", question.numbers[i] + 1, title_of(&question.games[i]), played);
        if (box_button(W / 2, 128 + 88 * i, W - 180, text)) {
            answer();
            take_or_ask(i);
        }
    }
    if (box_button(W / 2, H - 84, 400, tr(L_CANCEL)) || ui_take_back())
        answer();
    box_alone_close();
}

void draw_saves(void)
{
    BoxTab tabs[SAVE_PLACES];
    const bool asks = question.what != ASKS_NOTHING;

    take_file();
    for (int i = 0; i < SAVE_PLACES; i++)
        tabs[i] = (BoxTab){ places[i].used ? KIT_EGG_OPEN : KIT_EGG_WHOLE, places[i].used ? title_of(&places[i].game) : tr(L_EMPTY), false, NULL };
    if (asks)
        ui_disabled(true);
    open_place = boxes_open(KIT_ICON_SAVES, tr(L_SAVES), tabs, SAVE_PLACES, open_place, tabs[open_place].text);
    draw_place(open_place);
    draw_list(open_place);
    boxes_close();
    if (!asks)
        return;
    ui_disabled(false);
    if (question.what == ASKS_WHICH)
        draw_which();
    else if (question.what != ASKS_NOTHING)
        draw_question();
}
