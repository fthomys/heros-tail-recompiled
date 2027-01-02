#include "game_menu.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <SDL3/SDL_scancode.h>
#include <SDL3/SDL_stdinc.h>
#include <SDL3/SDL_timer.h>
#include <xbox/xboxrecomp.h>

#include "button_pictures.h"
#include "console.h"
#include "controls.h"
#include "engine.h"
#include "imports.h"
#include "launcher/texts.h"
#include "links.h"
#include "library_host.h"
#include "game_options.h"
#include "gamepads.h"
#include "menu_texts.h"
#include "option_pages.h"
#include "screen_text.h"
#include "start_word.h"
#include "xbox_words.h"
#include "window.h"

/* docs/game-notes/menus.md */
enum {
    MENU_SIZE = 0x1C0, MENU_ROWS = 0x174, MENU_COUNT = 0x178, MENU_TITLE = 0x18C, MENU_LAST_LINE = 0x190,
    MENU_BOX = 0xC0, MENU_EDGE = 0x17C, MENU_MIDDLE = 0x184,
    MENU_LIST = 0x15C, MENU_FLAGS = 0x1A0, MENU_OPEN = 1, MENU_GOES_BACK = 4,
    NEXT = 0x0, NODE_ROW = 0xC,

    MENU_STATE = 0x16C, MENU_RUNS = 1, MENU_CHOSEN = 0x1A8,
    ROW_SIZE = 0x48, ROW_NUMBER = 0x4, ROW_CLASS = 0x10, ROW_ARCHIVE = 0x14, ROW_TEXT = 0x18, ROW_LABEL = 0x24, ROW_FLAGS = 0x44,
    ROW_OFF = 1,
    TEXT_ARCHIVE = 0x0100002D, TEXT_SELECT_EXIT = 0x280005BE,

    ITEM_BOX = 0xC0, ITEM_LOOK = 0xB4, NOT_LAID = 0x800,
    ITEM_NUMBER = 0x48, ITEM_VALUE = 0x2F0, ITEM_WIDEST = 0x2F4, ITEM_COUNT = 0x2FC, ITEM_VALUES = 0x300,
    ITEM_MENU = 0x2E8, ITEM_FLAGS = 0x2EC, ITEM_LANGUAGE = 0x314,

    MENU_WORDS = 44, CHOICE_WORDS = 50,
    IN_MENU_CLOSE = 0x10, IN_MENU_ROWS = 0x30, IN_MENU_FRAME = 0x40, IN_MENU_DELETE = 0x70, IN_MENU_CONFIRM = 0xA0,
    IN_ROW_FRAME = 0xA4, IN_CHOICE_SET = 0xB8, IN_CHOICE_GET = 0xBC,
    CLASS_MAKES = 0xC,

    /* Numbers the game does not use: of our texts, those with a colon behind them, and of our rows. */
    TEXTS = 0x2800F000, LABELS = 0x2800F800, ROWS = 0x5000, ROWS_OF_A_PAGE = 0x40, FIRST_ROWS = 0x5F00, ROW_LEAVE = 0x5FFE, ROW_LINKS = 0x5FF0,

    LIST_MOST = 16, TEXT_LENGTH = 96
};

/* Where the game finds our functions. */
#define OURS 0xFE200000u
enum { MAKE_CHOICE = 0x0, GET_CHOICE = 0x4, SET_CHOICE = 0x8, MAKE_ROWS = 0xC, CONFIRM = 0x10, KEEP = 0x14, FRAME = 0x18, MAKE_KEY = 0x1C,
       PAUSE_CONFIRM = 0x20 };

/* Everything of ours the game reads, for good and in memory of our own: its heap is emptied with every level. */
static struct {
    uint32_t menus, menu_table, choice_table, choice_class, key_table, key_class;
    uint32_t rows, titles, last_line, values, options, title_rows, pause_rows, pause_table, label;
    uint32_t texts[2];          /* a place for each text without and with a colon */
    uint32_t music_class, effects_class;    /* the game's rows with a bar */
} ours;
static const GameMenuAddresses *game;
/* What the pause menu does with a row that was confirmed. */
static uint32_t pause_confirms;
static MenuPage making;
static int making_row;
/* The row that waits for a key, 0 for none. */
static uint32_t waits_for_key;

static uint32_t menu_of(MenuPage page)
{
    return ours.menus + (uint32_t)page * MENU_SIZE;
}

static MenuPage page_of(uint32_t menu)
{
    return (MenuPage)((menu - ours.menus) / MENU_SIZE);
}

static uint32_t row_at(MenuPage page, int row)
{
    return ours.rows + ((uint32_t)page * PAGE_ROWS + (uint32_t)row) * ROW_SIZE;
}

static uint32_t values_at(MenuPage page, int row)
{
    return ours.values + ((uint32_t)page * PAGE_ROWS + (uint32_t)row) * 4 * ROW_VALUES;
}

static void copy_words(uint32_t to, uint32_t from, int count)
{
    for (int i = 0; i < count; i++)
        MEM32(to + 4 * (uint32_t)i) = MEM32(from + 4 * (uint32_t)i);
}

static void describe(uint32_t row, uint32_t number, uint32_t class_record, uint32_t text, bool off)
{
    for (uint32_t i = 0; i < ROW_SIZE; i += 4)
        MEM32(row + i) = 0;
    MEM32(row) = game->row_table;
    MEM32(row + ROW_NUMBER) = number;
    MEM32(row + ROW_CLASS) = class_record;
    MEM32(row + ROW_ARCHIVE) = TEXT_ARCHIVE;
    MEM32(row + ROW_TEXT) = text;
    MEM32(row + ROW_LABEL) = ours.label;
    MEM32(row + ROW_FLAGS) = off ? ROW_OFF : 0;
}

static bool prepare(const GameMenuAddresses *addresses)
{
    static bool tried;
    const uint32_t texts = TEXT_NUMBERS * TEXT_LENGTH * 2;
    const uint32_t sizes[] = { PAGES * MENU_SIZE, MENU_WORDS * 4, CHOICE_WORDS * 4, 4 * 4, CHOICE_WORDS * 4, 4 * 4, PAGES * PAGE_ROWS * ROW_SIZE,
                               PAGES * ROW_SIZE, 2 * ROW_SIZE, PAGES * PAGE_ROWS * ROW_VALUES * 4, LIST_MOST * ROW_SIZE,
                               LIST_MOST * ROW_SIZE, LIST_MOST * ROW_SIZE, MENU_WORDS * 4, 4,
                               texts, texts };
    uint32_t *const places[] = { &ours.menus, &ours.menu_table, &ours.choice_table, &ours.choice_class, &ours.key_table,
                                 &ours.key_class, &ours.rows, &ours.titles, &ours.last_line, &ours.values, &ours.options, &ours.title_rows,
                                 &ours.pause_rows, &ours.pause_table, &ours.label, &ours.texts[0], &ours.texts[1] };
    uint32_t size = 0, at;

    if (tried)
        return ours.menus != 0;
    tried = true;
    game = addresses;
    for (size_t i = 0; i < SDL_arraysize(sizes); i++)
        size += (sizes[i] + 15) & ~15u;
    at = xbox_HeapAlloc(size, 16);
    if (!at) {
        fprintf(stderr, "[MENU] no memory for our options\n");
        return false;
    }
    for (uint32_t i = 0; i < size; i += 4)
        MEM32(at + i) = 0;
    for (size_t i = 0; i < SDL_arraysize(sizes); i++) {
        *places[i] = at;
        at += (sizes[i] + 15) & ~15u;
    }

    copy_words(ours.menu_table, game->menu_table, MENU_WORDS);
    MEM32(ours.menu_table + IN_MENU_ROWS) = OURS + MAKE_ROWS;
    MEM32(ours.menu_table + IN_MENU_FRAME) = OURS + FRAME;
    MEM32(ours.menu_table + IN_MENU_DELETE) = OURS + KEEP;
    MEM32(ours.menu_table + IN_MENU_CONFIRM) = OURS + CONFIRM;
    copy_words(ours.choice_table, game->choice_table, CHOICE_WORDS);
    MEM32(ours.choice_table + IN_CHOICE_GET) = OURS + GET_CHOICE;
    MEM32(ours.choice_table + IN_CHOICE_SET) = OURS + SET_CHOICE;
    copy_words(ours.choice_class, game->row_class, 4);
    MEM32(ours.choice_class + CLASS_MAKES) = OURS + MAKE_CHOICE;
    /* A key looks like a choice, but is confirmed like any row. */
    copy_words(ours.key_table, ours.choice_table, CHOICE_WORDS);
    MEM32(ours.key_table + IN_ROW_FRAME) = game->row_frame;
    copy_words(ours.key_class, game->row_class, 4);
    MEM32(ours.key_class + CLASS_MAKES) = OURS + MAKE_KEY;

    engine_call(game->title_make, ours.last_line, 4, (const uint32_t[4]){ ours.label, TEXT_SELECT_EXIT, 0x28, 0x3C });
    /* Under a question to exit, "Exit" would sound like its answer. */
    engine_call(game->title_make, ours.last_line + ROW_SIZE, 4,
                (const uint32_t[4]){ ours.label, TEXTS + T_SELECT_CANCEL, 0x28, 0x3C });
    for (int page = 0; page < PAGES; page++) {
        const uint32_t menu = menu_of((MenuPage)page), title = ours.titles + (uint32_t)page * ROW_SIZE;

        engine_call(game->menu_init, menu, 0, NULL);
        for (uint32_t i = 0; i < 16; i += 4)
            MEM32(menu + MENU_LIST + i) = 0;
        engine_call(game->menu_setup, menu, 0, NULL);
        MEM32(menu) = ours.menu_table;
        engine_call(game->title_make, title, 4,
                    (const uint32_t[4]){ ours.label, TEXTS + (uint32_t)page_title((MenuPage)page), 0xF, 0x1E });
    }
    return true;
}

static uint32_t row_numbered(uint32_t rows, uint32_t count, uint32_t number)
{
    for (uint32_t i = 0; i < count; i++)
        if (MEM32(rows + i * ROW_SIZE + ROW_NUMBER) == number)
            return rows + i * ROW_SIZE;
    return 0;
}

/* The game's list in a copy with one more row at its end. */
static void add_row(uint32_t menu, uint32_t copy, uint32_t number, MenuText text)
{
    const uint32_t rows = MEM32(menu + MENU_ROWS), count = MEM32(menu + MENU_COUNT);

    if (count + 1 > LIST_MOST || row_numbered(rows, count, number))
        return;
    if (rows != copy)
        copy_words(copy, rows, (int)(count * ROW_SIZE / 4));
    describe(copy + count * ROW_SIZE, number, game->row_class, TEXTS + (uint32_t)text, false);
    MEM32(menu + MENU_ROWS) = copy;
    MEM32(menu + MENU_COUNT) = count + 1;
}

/* Our pages take the place of the game's options, which are on them too. Only what opens something of the game's own stays:
 * the languages, which the game hides in the pause, and saving, which it hides in the title. */
static void lead_to_pages(uint32_t menu)
{
    const uint32_t stays[] = { game->rows.language, game->rows.save };
    const uint32_t rows = MEM32(menu + MENU_ROWS), count = MEM32(menu + MENU_COUNT);
    uint32_t at = ours.options;

    if (rows == ours.options)
        return;
    ours.music_class = MEM32(row_numbered(rows, count, game->rows.music) + ROW_CLASS);
    ours.effects_class = MEM32(row_numbered(rows, count, game->rows.effects) + ROW_CLASS);
    for (int page = 0; page < FIRST_PAGES; page++, at += ROW_SIZE)
        describe(at, FIRST_ROWS + (uint32_t)page, game->row_class, TEXTS + (uint32_t)page_title((MenuPage)page), false);
    for (size_t i = 0; i < SDL_arraysize(stays); i++)
        if (stays[i]) {
            copy_words(at, row_numbered(rows, count, stays[i]), ROW_SIZE / 4);
            at += ROW_SIZE;
        }
    MEM32(menu + MENU_ROWS) = ours.options;
    MEM32(menu + MENU_COUNT) = (at - ours.options) / ROW_SIZE;
}

/* The menu's own table with our answer to a row in it, which needs no address of either disc. */
static void answer_pause(uint32_t menu)
{
    const uint32_t table = MEM32(menu);

    if (table == ours.pause_table)
        return;
    copy_words(ours.pause_table, table, MENU_WORDS);
    pause_confirms = MEM32(table + IN_MENU_CONFIRM);
    MEM32(ours.pause_table + IN_MENU_CONFIRM) = OURS + PAUSE_CONFIRM;
    MEM32(menu) = ours.pause_table;
}

void game_menu_rows(const GameMenuAddresses *addresses)
{
    const uint32_t menu = g_ecx;
    const bool options = engine_is(menu, "OptionsMenu"), title = engine_is(menu, "TitleMenu"), pause = engine_is(menu, "GUI_PauseMenu");

    if ((!options && !title && !pause) || !prepare(addresses))
        return;
    if (options) {
        lead_to_pages(menu);
    } else if (title) {
        add_row(menu, ours.title_rows, ROW_LEAVE, T_EXIT_GAME);
        for (uint32_t link = 0; link < LINKS; link++)
            add_row(menu, ours.title_rows, ROW_LINKS + link, T_NOTHING);
    } else {
        add_row(menu, ours.pause_rows, ROW_LEAVE, T_TO_DESKTOP);
        answer_pause(menu);
    }
}

/* A menu that closes wakes the one below it. */
static void open_over(uint32_t menu, MenuPage page)
{
    const uint32_t yes = 1;

    engine_call(game->hold, menu, 1, &yes);
    MEM32(menu + MENU_FLAGS) &= ~(uint32_t)MENU_OPEN;
    engine_call(game->attach, menu, 2, (const uint32_t[2]){ menu_of(page), 0 });
}

void game_menu_answer(void)
{
    const uint32_t page = ARGUMENT(0) - FIRST_ROWS;

    if (!ours.menus || page >= FIRST_PAGES) {
        library_original(game->answer);
        return;
    }
    open_over(g_ecx, (MenuPage)page);
    g_esp += 4 + 4;
}

void game_menu_title_confirm(void)
{
    const uint32_t number = MEM32(ARGUMENT(0) + ITEM_NUMBER);

    const uint32_t link = number - ROW_LINKS;

    if (!ours.menus || (number != ROW_LEAVE && link >= LINKS)) {
        library_original(game->title_confirm);
        return;
    }
    if (number == ROW_LEAVE)
        open_over(g_ecx, PAGE_EXIT);
    else
        link_open((Link)link);
    g_eax = 1;
    g_esp += 4 + 4;
}

static void pause_confirm(void)
{
    if (MEM32(ARGUMENT(0) + ITEM_NUMBER) != ROW_LEAVE) {
        recomp_lookup(pause_confirms)();
        return;
    }
    open_over(g_ecx, PAGE_EXIT_PLAYING);
    g_eax = 1;
    g_esp += 4 + 4;
}

/* HT_TEXTS=1 writes down every text the game asks for, once. */
static void list_text(uint32_t number, uint32_t text)
{
    static int listing = -1;
    static uint32_t seen[4096];
    static int count;

    if (listing < 0)
        listing = getenv("HT_TEXTS") != NULL;
    if (!listing || !text)
        return;
    for (int i = 0; i < count; i++)
        if (seen[i] == number)
            return;
    if (count < (int)SDL_arraysize(seen))
        seen[count++] = number;
    fprintf(stderr, "[TEXT] %08X ", number);
    for (uint32_t character; (character = MEM16(text)); text += 2)
        fprintf(stderr, character >= 32 && character < 127 ? "%c" : "<%X>", character);
    fprintf(stderr, "\n");
}

void game_menu_text(const GameMenuAddresses *addresses)
{
    const uint32_t wanted = ARGUMENT(0);
    const bool label = wanted >= LABELS;
    const uint32_t number = wanted - (label ? LABELS : TEXTS);
    uint32_t place;
    const char *text;
    Language language;
    int length = 0;

    if (!ours.menus || wanted < TEXTS || number >= TEXT_NUMBERS) {
        library_original(addresses->text);
        list_text(wanted, g_eax);
        g_eax = xbox_words_text(wanted, g_eax, console_language_of(MEM8(addresses->language)));
        g_eax = start_word_text(wanted, g_eax);
        button_pictures_text(wanted, g_eax);
        return;
    }
    place = ours.texts[label] + number * TEXT_LENGTH * 2;
    language = console_language_of(MEM8(addresses->language));
    text = options_text((int)number, language);
    for (uint32_t character; length < TEXT_LENGTH - 4 && (character = SDL_StepUTF8(&text, NULL)); length++)
        MEM16(place + 2 * (uint32_t)length) = (uint16_t)(character < 0x10000 ? character : '?');
    if (label) {
        if (language == LANGUAGE_FRENCH)
            MEM16(place + 2 * (uint32_t)length++) = ' ';
        MEM16(place + 2 * (uint32_t)length++) = ':';
        MEM16(place + 2 * (uint32_t)length++) = ' ';
    }
    MEM16(place + 2 * (uint32_t)length) = 0;
    for (int i = 1; i < 3; i++)
        if (ARGUMENT(i))
            MEM32(ARGUMENT(i)) = 0;
    g_eax = place;
    g_esp += 4 + 3 * 4;
}

static int row_of(uint32_t item, MenuPage *page)
{
    const uint32_t number = MEM32(item + ITEM_NUMBER) - ROWS;

    *page = (MenuPage)(number / ROWS_OF_A_PAGE);
    return (int)(number % ROWS_OF_A_PAGE);
}

/* A row that waits for a key or a button once it is chosen. */
static bool asks(RowKind kind)
{
    return kind == ROW_KEY || kind == ROW_PAD;
}

static bool has_value(MenuPage page, int row)
{
    return row_kind(page, row) == ROW_CHOICE || asks(row_kind(page, row));
}

/* Measures the rows again and puts all of them in their places, as the game does once a menu has its rows. */
static void lay_out(uint32_t menu)
{
    for (uint32_t i = 0; i < 0x24; i += 4)
        MEM32(menu + MENU_BOX + i) = 0;
    MEMF(menu + MENU_BOX + 0x18) = 1280;
    MEMF(menu + MENU_BOX + 0x1C) = 960;
    engine_call(game->lay_out, menu, 4,
                (const uint32_t[4]){ MEM32(menu + MENU_EDGE), MEM32(menu + MENU_EDGE + 4), MEM32(menu + MENU_MIDDLE),
                                     MEM32(menu + MENU_MIDDLE + 4) });
}

/* The box of a row in the game's 1280 by 960, counted from the picture and not from its menu. True when it was there already. */
static bool put_row(uint32_t item, LinkPlace place)
{
    const float box[4] = { 2.0f * (float)place.x, 2.0f * (float)place.y, 2.0f * (float)place.w, 2.0f * (float)place.h };
    static const uint32_t at[4] = { 0xC, 0x10, 0x18, 0x1C };
    bool there = !MEM32(item + ITEM_BOX);

    for (int i = 0; i < 4; i++)
        there &= MEMF(item + ITEM_BOX + at[i]) == box[i];
    for (uint32_t i = 0; !there && i < 0x24; i += 4)
        MEM32(item + ITEM_BOX + i) = 0;
    for (int i = 0; i < 4; i++)
        MEMF(item + ITEM_BOX + at[i]) = box[i];
    return there;
}

/* The last rows of the title's menu stand beside its box, which is laid out as if they were not there. */
void game_menu_title_frame(void)
{
    const uint32_t menu = g_ecx, chosen = MEM32(menu + MENU_CHOSEN) - ROW_LINKS;
    uint32_t items[LINKS] = { 0 };
    bool there = true;

    if (!ours.menus || !engine_is(menu, "TitleMenu"))
        return;
    for (uint32_t node = MEM32(menu + MENU_LIST); node; node = MEM32(node + NEXT)) {
        const uint32_t item = MEM32(node + NODE_ROW), link = MEM32(item + ITEM_NUMBER) - ROW_LINKS;

        if (link < LINKS)
            items[link] = item;
    }
    for (int link = 0; link < LINKS; link++) {
        if (!items[link])
            return;
        there &= put_row(items[link], link_place((Link)link));
        MEM32(items[link] + ITEM_LOOK) |= NOT_LAID;
    }
    if (!there)
        lay_out(menu);
    for (int link = 0; link < LINKS; link++) {
        put_row(items[link], link_place((Link)link));
        MEM32(items[link] + ITEM_LOOK) &= ~(uint32_t)NOT_LAID;
    }
    if (MEM32(menu + MENU_STATE) == MENU_RUNS && MEM32(menu + MENU_FLAGS) & MENU_OPEN)
        links_shown(chosen < LINKS ? (Link)chosen : LINKS);
}

static void name_values(MenuPage page, int row)
{
    for (int value = 0; value < row_values(page, row); value++)
        MEM32(values_at(page, row) + 4 * (uint32_t)value) = TEXTS + (uint32_t)row_value_text(page, row, value);
}

/* Every choice of a menu shows what is set, and what depends on another one is on or off. */
static void refresh(uint32_t menu)
{
    bool new_texts = false;

    for (uint32_t node = MEM32(menu + MENU_LIST); node; node = MEM32(node + NEXT)) {
        const uint32_t item = MEM32(node + NODE_ROW);
        MenuPage page;
        const int row = row_of(item, &page);

        MEM32(item + ITEM_FLAGS) = (MEM32(item + ITEM_FLAGS) & ~(uint32_t)ROW_OFF) | (row_off(page, row) ? ROW_OFF : 0);
        if (row_kind(page, row) == ROW_VOLUME && !game_options_bar_moves())
            MEMF(item + ITEM_VALUE) = (float)setting((SettingId)row_act(page, row));
        if (!has_value(page, row))
            continue;
        MEM32(item + ITEM_VALUE) = (uint32_t)row_value(page, row);
        if (asks(row_kind(page, row)) || MEM32(values_at(page, row)) != TEXTS + (uint32_t)row_value_text(page, row, 0)) {
            name_values(page, row);
            /* It keeps its text until the language changes. */
            MEM32(item + ITEM_LANGUAGE) = 0xFFFFFFFFu;
            MEM32(item + ITEM_WIDEST) = 0;
            new_texts = true;
        }
    }
    if (new_texts)
        lay_out(menu);
}

/* The game asks for the choices and keys of a page in their order. */
static void make(uint32_t table)
{
    const uint32_t item = engine_call(game->choice_make, 0, 0, NULL);

    while (making_row < page_rows(making) && !has_value(making, making_row))
        making_row++;
    if (item && making_row < page_rows(making)) {
        MEM32(item) = table;
        MEM32(item + ITEM_COUNT) = (uint32_t)row_values(making, making_row);
        MEM32(item + ITEM_VALUES) = values_at(making, making_row);
        making_row++;
    }
    g_eax = item;
    g_esp += 4;
}

static void make_choice(void)
{
    make(ours.choice_table);
}

static void make_key(void)
{
    make(ours.key_table);
}

static void get_choice(void)
{
    MenuPage page;
    const int row = row_of(g_ecx, &page);

    g_eax = (uint32_t)row_value(page, row);
    g_esp += 4;
}

static void set_choice(void)
{
    MenuPage page;
    const int row = row_of(g_ecx, &page), value = (int)ARGUMENT(0);

    if (value >= 0 && value < row_values(page, row) && value != row_value(page, row))
        row_choose(page, row, value);
    refresh(MEM32(g_ecx + ITEM_MENU));
    g_esp += 4 + 4;
}

static void make_rows(void)
{
    const uint32_t menu = g_ecx;
    const MenuPage page = page_of(menu);
    int shown = 0;

    for (int row = 0; row < page_rows(page); row++) {
        const bool choice = has_value(page, row), volume = row_kind(page, row) == ROW_VOLUME;
        const uint32_t text = (uint32_t)row_text(page, row);

        if (row_hidden(page, row))
            continue;
        describe(row_at(page, shown++), ROWS + (uint32_t)page * ROWS_OF_A_PAGE + (uint32_t)row,
                 volume ? (row_act(page, row) == SETTING_MUSIC_VOLUME ? ours.music_class : ours.effects_class)
                 : !choice ? game->row_class : asks(row_kind(page, row)) ? ours.key_class : ours.choice_class,
                 choice || volume ? LABELS + text : TEXTS + text, row_off(page, row));
        if (choice)
            name_values(page, row);
    }
    MEM32(menu + MENU_ROWS) = row_at(page, 0);
    MEM32(menu + MENU_COUNT) = (uint32_t)shown;
    MEM32(menu + MENU_TITLE) = ours.titles + (uint32_t)page * ROW_SIZE;
    MEM32(menu + MENU_LAST_LINE) = ours.last_line + (page == PAGE_EXIT || page == PAGE_EXIT_PLAYING ? ROW_SIZE : 0);
    MEM32(menu + MENU_FLAGS) |= MENU_GOES_BACK;
    making = page;
    making_row = 0;
    engine_call(game->menu_rows, menu, 0, NULL);
    g_esp += 4;
}

static void confirm(void)
{
    const uint32_t menu = g_ecx, now = 0;
    MenuPage page;
    const int row = row_of(ARGUMENT(0), &page);
    const RowKind kind = row_kind(page, row);

    if (kind == ROW_PAGE) {
        open_over(menu, row_page(page, row));
    } else if (asks(kind)) {
        waits_for_key = ARGUMENT(0);
        row_wait(page, row, true);
        controls_catch();
        if (kind == ROW_PAD)
            gamepads_catch(true);
        refresh(menu);
    } else if (kind == ROW_DEFAULTS) {
        page_defaults(page);
        refresh(menu);
    } else if (kind == ROW_BACK) {
        engine_call_own(IN_MENU_CLOSE, menu, 1, &now);
    } else if (kind == ROW_EXIT) {
        window_close_game();
    }
    /* The game makes a sound for whatever is not 0. */
    g_eax = kind != ROW_CHOICE && kind != ROW_VOLUME;
    g_esp += 4 + 4;
}

/* The row somebody is on, and when that was seen last. */
static struct { MenuPage page; int row; Uint64 seen; } on;

static void note_chosen(uint32_t menu)
{
    const uint32_t number = MEM32(menu + MENU_CHOSEN) - ROWS - page_of(menu) * ROWS_OF_A_PAGE;

    if (MEM32(menu + MENU_STATE) != MENU_RUNS || number >= (uint32_t)page_rows(page_of(menu)))
        return;
    on.page = page_of(menu);
    on.row = (int)number;
    on.seen = SDL_GetTicks();
}

static LauncherText about_row(MenuPage page, int row)
{
    switch (row_kind(page, row)) {
    case ROW_CHOICE: case ROW_VOLUME: return text_about(row_act(page, row));
    case ROW_KEY:                     return L_ABOUT_KEY;
    case ROW_PAD:                     return L_ABOUT_PAD;
    case ROW_DEFAULTS:                return page_leads_on(page) ? L_ABOUT_DEFAULTS_BELOW : L_ABOUT_DEFAULTS;
    default:                          return LAUNCHER_TEXT_COUNT;
    }
}

void game_menu_paint(const SkipAddresses *drawing, uint32_t painter)
{
    enum { BOTTOM = 461, STRENGTH = 0x68, GONE = 100 };
    const LauncherText about = about_row(on.page, on.row);

    if (on.seen && SDL_GetTicks() - on.seen <= GONE && about != LAUNCHER_TEXT_COUNT)
        screen_text_sentence(drawing, painter, tr_in(about, console_language_of(MEM8(game->language))), BOTTOM, STRENGTH);
}

/* Any menu's frame, and what came in for a row that waits for a key or a button. Escape, and for a button any key, leaves it
 * as it was, and so does a controller for a key. */
static void menu_frame(void)
{
    static int seen[PAGES];
    const uint32_t menu = g_ecx;
    const bool waits = waits_for_key && MEM32(waits_for_key + ITEM_MENU) == menu;
    const int code = waits ? controls_caught() : 0, button = waits ? gamepads_caught() : 0;

    if (code || button) {
        MenuPage page;
        const int row = row_of(waits_for_key, &page);

        if (row_kind(page, row) == ROW_PAD) {
            if (button)
                row_take_key(page, row, button);
            gamepads_catch(false);
            controls_let_go();
            row_wait(page, row, false);
            waits_for_key = 0;
        } else if (code < 0 || code == SDL_SCANCODE_ESCAPE || row_take_key(page, row, code)) {
            row_wait(page, row, false);
            waits_for_key = 0;
        } else {
            controls_catch();
        }
        refresh(menu);
    }
    /* F3, F9 and F11 change settings behind its back. The page below this one has its frames too. */
    if (seen[page_of(menu)] != settings_revision())
        refresh(menu);
    seen[page_of(menu)] = settings_revision();
    note_chosen(menu);
    recomp_lookup(game->menu_frame)();
}

static void keep(void)
{
    g_eax = g_ecx;
    g_esp += 4 + 4;
}

recomp_func_t game_menu_lookup(uint32_t va)
{
    switch (va - OURS) {
    case MAKE_CHOICE: return make_choice;
    case GET_CHOICE:  return get_choice;
    case SET_CHOICE:  return set_choice;
    case MAKE_ROWS:   return make_rows;
    case CONFIRM:     return confirm;
    case KEEP:        return keep;
    case FRAME:       return menu_frame;
    case MAKE_KEY:    return make_key;
    case PAUSE_CONFIRM: return pause_confirm;
    default:          return NULL;
    }
}
