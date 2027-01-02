#include "menu_pointer.h"

#include <stdio.h>
#include <stdlib.h>

#include <SDL3/SDL_atomic.h>
#include <SDL3/SDL_stdinc.h>

#include "controls.h"
#include "engine.h"
#include "recomp_types.h"

/* docs/game-notes/menus.md */
enum {
    MENU_STATE = 0x16C, MENU_RUNS = 1, MENU_ROWS = 0x15C, MENU_FLAGS = 0x1A0, MENU_OPEN = 1, MENU_CHOSEN = 0x1A8,
    NEXT = 0x0, NODE_ROW = 0xC,
    ROW_NUMBER = 0x48, ROW_LOOK = 0xB4, ROW_LIT = 2, ROW_FLAGS = 0x2EC, ROW_OFF = 1, ROW_HIDDEN = 2,
    ROW_FRAME = 0xA4,
    CHOICE_NEXT = 0xC0,
    BAR_VALUE = 0x2F0, BAR_MOVES = 0x2F4, BAR_CHANGED = 0xAC, BAR_SET = 0xBC, BAR_EDGE = 6,

    SAVING_BUTTONS = 0x1D0, SAVING_NUMBERED = 0x1C0,

    FACE_BUTTONS = 0xF000,
    SOUND_MOVE = 0x1AF00010, SOUND_CHANGE = 0x1AF00017
};

/* In 1/16 of the game's pixels, both in one word. */
static SDL_AtomicInt place;
static SDL_AtomicInt moves;
/* The frame in which it was last on something, and the one there is. */
static SDL_AtomicInt over_frame, now_frame;

/* The game's thread. */
static uint32_t frame, menu_frame, page_frame, dragged;
/* The bar that was dragged until this frame. */
static uint32_t let_go;
/* Whether the chosen row of the menu in this frame has one above it and below it that can be chosen. */
static struct { uint32_t frame; bool above, below; } beside;
/* The menu with a row under the pointer, which stays there until it moves. */
static uint32_t over_menu;
static bool held, clicked, has_moved;

void menu_pointer_moved(float x, float y)
{
    SDL_SetAtomicInt(&place, (int)((uint32_t)(uint16_t)(int16_t)SDL_clamp(x * 16, -32000.0f, 32000.0f) << 16
                                   | (uint16_t)(int16_t)SDL_clamp(y * 16, -32000.0f, 32000.0f)));
    SDL_AddAtomicInt(&moves, 1);
}

bool menu_pointer_next_frame(bool down, bool pressed)
{
    static int seen;
    const int now = SDL_GetAtomicInt(&moves);

    frame++;
    SDL_SetAtomicInt(&now_frame, (int)frame);
    has_moved = now != seen;
    seen = now;
    held = down;
    clicked = pressed;
    let_go = down ? 0 : dragged;
    if (!down)
        dragged = 0;
    return menu_frame && frame - menu_frame <= 2;
}

void menu_pointer_claim(void)
{
    menu_frame = page_frame = frame;
}

bool menu_pointer_on_page(void)
{
    return page_frame && frame - page_frame <= 2;
}

bool menu_pointer_is_over(void)
{
    return (uint32_t)SDL_GetAtomicInt(&now_frame) - (uint32_t)SDL_GetAtomicInt(&over_frame) <= 2;
}

static void note_over(void)
{
    SDL_SetAtomicInt(&over_frame, (int)frame);
}

bool menu_pointer_at(float *x, float *y)
{
    const int at = SDL_GetAtomicInt(&place);

    *x = (float)(at >> 16) / 16;
    *y = (float)(int16_t)at / 16;
    return held;
}

static bool inside(MenuBox box, float x, float y)
{
    return x >= (float)box.x && x < (float)(box.x + box.w) && y >= (float)box.y && y < (float)(box.y + box.h);
}

bool menu_pointer_clicks(MenuBox box)
{
    float x, y;

    menu_pointer_at(&x, &y);
    if (!inside(box, x, y))
        return false;
    note_over();
    if (!clicked)
        return false;
    clicked = false;
    return true;
}

bool menu_pointer_comes(MenuBox box)
{
    float x, y;

    menu_pointer_at(&x, &y);
    if (!inside(box, x, y))
        return false;
    note_over();
    return has_moved || clicked;
}

bool menu_pointer_holds(MenuBox box)
{
    static MenuBox holding;
    float x, y;

    if (!menu_pointer_at(&x, &y))
        holding = (MenuBox){ 0 };
    if (menu_pointer_clicks(box))
        holding = box;
    return holding.w && inside(box, x, y) && !SDL_memcmp(&holding, &box, sizeof box);
}

/* The three places for saved games, which their menu draws by numbers of its own. */
static MenuBox place_box(uint32_t number)
{
    return (MenuBox){ 51, 87 + 59 * (int32_t)number, 204, 59 };
}

MenuBox menu_pointer_box(const MenuAddresses *game, uint32_t object)
{
    const uint32_t room = g_esp - 0x40;
    const RecompRegs before = g_recomp_regs;
    MenuBox box;

    g_esp = room;
    engine_call(game->place, object, 1, &room);
    g_recomp_regs = before;
    box = (MenuBox){ (int32_t)MEM32(room), (int32_t)MEM32(room + 4), (int32_t)MEM32(room + 8), (int32_t)MEM32(room + 12) };
    return box;
}

static MenuBox box_of(const MenuAddresses *game, uint32_t menu, uint32_t object)
{
    if (engine_is(menu, "MemCardSlotMenu"))
        return place_box(MEM32(object + ROW_NUMBER));
    return menu_pointer_box(game, object);
}

static bool has_places(const MenuAddresses *game, uint32_t menu)
{
    for (uint32_t node = MEM32(menu + MENU_ROWS); node; node = MEM32(node + NEXT))
        if (box_of(game, menu, MEM32(node + NODE_ROW)).w > 0)
            return true;
    return false;
}

/* HT_MENUS=1 writes down every menu with the places of its rows. */
static void list(const MenuAddresses *game, uint32_t menu)
{
    static uint32_t last_menu, last_sum;
    uint32_t sum = MEM32(menu + MENU_CHOSEN);
    char name[64];

    for (uint32_t node = MEM32(menu + MENU_ROWS); node; node = MEM32(node + NEXT)) {
        const MenuBox box = box_of(game, menu, MEM32(node + NODE_ROW));

        sum = sum * 31 + (uint32_t)(box.x + 7 * box.y + 49 * box.w + 343 * box.h) + MEM32(MEM32(node + NODE_ROW) + ROW_FLAGS);
    }
    if (menu == last_menu && sum == last_sum)
        return;
    last_menu = menu;
    last_sum = sum;
    engine_name(menu, name, sizeof name);
    fprintf(stderr, "[MENU] %s %08X, chosen %d, flags %X, pointer %.1f %.1f\n", name, menu, (int)MEM32(menu + MENU_CHOSEN),
            MEM32(menu + MENU_FLAGS), (float)(SDL_GetAtomicInt(&place) >> 16) / 16, (float)(int16_t)SDL_GetAtomicInt(&place) / 16);
    for (uint32_t node = MEM32(menu + MENU_ROWS); node; node = MEM32(node + NEXT)) {
        const uint32_t row = MEM32(node + NODE_ROW);
        const MenuBox box = box_of(game, menu, row);

        engine_name(row, name, sizeof name);
        fprintf(stderr, "[MENU]   %s %d, flags %X, at %d %d, %d x %d\n", name, (int)MEM32(row + ROW_NUMBER),
                MEM32(row + ROW_FLAGS), box.x, box.y, box.w, box.h);
    }
}

/* The bar of the effects makes a sound with every eighth change in a row, and none while this is not a multiple of 8. */
static void set_bar(uint32_t row, uint32_t moves)
{
    const uint32_t value = MEM32(row + BAR_VALUE);

    MEM32(row + BAR_MOVES) = moves;
    engine_call_own(BAR_SET, row, 1, &value);
    MEM32(row + BAR_MOVES) = 0;
}

/* The bar goes to the pointer as long as the button is down. It is only heard when it is let go. */
static void drag(uint32_t row, const MenuBox *box, float x)
{
    const float part = (x - (float)(box->x + BAR_EDGE)) / (float)SDL_max(box->w - 2 * BAR_EDGE, 1);
    const float value = SDL_clamp(part * 100, 0.0f, 100.0f);

    if (value == MEMF(row + BAR_VALUE))
        return;
    MEMF(row + BAR_VALUE) = value;
    set_bar(row, 1);
    engine_call_own(BAR_CHANGED, row, 0, NULL);
}

static bool has_buttons(uint32_t menu)
{
    return engine_is(menu, "GUI_Confirm") || engine_is(menu, "GUI_ButtonMenu")
           || (engine_is(menu, "MemCardMenu") && MEM8(menu + SAVING_BUTTONS) & 1);
}

/* The button that stands for a row. Confirming would say yes to every question. */
static uint32_t button_of(const MenuAddresses *game, uint32_t menu, uint32_t number, uint32_t order)
{
    const bool saving = engine_is(menu, "MemCardMenu"), in_order = saving && game->saving_in_order && !MEM32(menu + SAVING_NUMBERED);
    const uint32_t table = in_order ? game->saving_in_order : saving ? game->saving : game->question;
    const uint32_t count = saving ? 4 : 2;

    for (uint32_t i = 0; i < count; i++)
        if ((in_order ? i : MEM32(table + 8 * i + 4)) == (in_order ? order : number))
            return MEM32(table + 8 * i) & FACE_BUTTONS;
    return 0;
}

/* The game's own light, which no row has where rows are buttons. */
static void light(uint32_t menu, uint32_t lit)
{
    for (uint32_t node = MEM32(menu + MENU_ROWS); node; node = MEM32(node + NEXT)) {
        const uint32_t row = MEM32(node + NODE_ROW);

        MEM32(row + ROW_LOOK) = (MEM32(row + ROW_LOOK) & ~(uint32_t)ROW_LIT) | (row == lit ? ROW_LIT : 0);
    }
}

bool menu_pointer_has_more(bool up)
{
    return beside.frame && frame - beside.frame <= 2 && (up ? beside.above : beside.below);
}

static void look_beside(uint32_t menu)
{
    const uint32_t chosen = MEM32(menu + MENU_CHOSEN);
    bool passed = false;

    beside.frame = frame;
    beside.above = beside.below = false;
    for (uint32_t node = MEM32(menu + MENU_ROWS); node; node = MEM32(node + NEXT)) {
        const uint32_t row = MEM32(node + NODE_ROW);

        if (MEM32(row + ROW_NUMBER) == chosen)
            passed = true;
        else if (!(MEM32(row + ROW_FLAGS) & (ROW_OFF | ROW_HIDDEN)))
            *(passed ? &beside.below : &beside.above) = true;
    }
}

void menu_pointer_menu(const MenuAddresses *game)
{
    static int listing = -1;
    static uint32_t buttons_frame;
    const uint32_t menu = g_ecx;
    uint32_t order = 0;
    bool buttons;
    float x, y;

    if (listing < 0)
        listing = getenv("HT_MENUS") != NULL;
    if (MEM32(menu + MENU_STATE) != MENU_RUNS || !(MEM32(menu + MENU_FLAGS) & MENU_OPEN) || !MEM32(menu + MENU_ROWS))
        return;
    if (listing)
        list(game, menu);
    /* A message has one row without a size: a click anywhere confirms it. */
    if (!has_places(game, menu))
        return;
    buttons = has_buttons(menu);
    if (buttons) {
        /* One that opens again is the same object. */
        if (frame - buttons_frame > 2 || !controls_by_keys()) {
            light(menu, 0);
            over_menu = 0;
        }
        buttons_frame = frame;
    } else {
        look_beside(menu);
    }
    menu_frame = frame;
    for (uint32_t node = MEM32(menu + MENU_ROWS); let_go && node; node = MEM32(node + NEXT))
        if (MEM32(node + NODE_ROW) == let_go)
            set_bar(let_go, 0);
    menu_pointer_at(&x, &y);
    if (!has_moved && !clicked && !(held && dragged)) {
        if (menu == over_menu)
            note_over();
        return;
    }
    over_menu = 0;
    for (uint32_t node = MEM32(menu + MENU_ROWS); node; node = MEM32(node + NEXT), order++) {
        const uint32_t row = MEM32(node + NODE_ROW), number = MEM32(row + ROW_NUMBER), sound = SOUND_MOVE;
        const MenuBox box = box_of(game, menu, row);
        const bool bar = MEM32(MEM32(row) + ROW_FRAME) == game->bar_frame;

        if (row == dragged) {
            note_over();
            drag(row, &box, x);
            return;
        }
        if (dragged || MEM32(row + ROW_FLAGS) & ROW_OFF || !inside(box, x, y))
            continue;
        note_over();
        over_menu = menu;
        if (!buttons && number != MEM32(menu + MENU_CHOSEN)) {
            engine_call(game->choose, menu, 1, &number);
            engine_call(game->sound, 0, 1, &sound);
        } else if (buttons && !(MEM32(row + ROW_LOOK) & ROW_LIT)) {
            light(menu, row);
            engine_call(game->sound, 0, 1, &sound);
        }
        if (clicked && bar) {
            dragged = row;
            drag(row, &box, x);
        } else if (clicked && MEM32(MEM32(row) + ROW_FRAME) == game->choice_frame) {
            /* The game changes these with left and right alone. */
            const uint32_t change = SOUND_CHANGE;

            engine_call_own(CHOICE_NEXT, row, 0, NULL);
            engine_call(game->sound, 0, 1, &change);
        } else if (clicked) {
            if (buttons)
                controls_menu_press(button_of(game, menu, number, order));
            else
                controls_menu_act(MENU_CONFIRM);
        }
        clicked = false;
        return;
    }
    if (buttons)
        light(menu, 0);
}
